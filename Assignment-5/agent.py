#!/usr/bin/env python3
"""Goal-oriented coding agent for Dark Touch (Assignment 5).

It reads the GDD and the canon, scans the game's C++, finds the GDD features whose code is missing, ranks them with
priority_score(), writes the missing code with Claude, builds it, re-scans, and stops when every feature it may write
is met and the game's own automation tests pass.

  python agent.py --plan                 scan + gaps + ranking only, writes nothing
  python agent.py --strip a,b,c          experiment set-up: replaces the bodies of features a,b,c with gap stubs
  python agent.py --live                 the full loop: Claude writes, build.ps1 builds, run-tests.ps1 judges
  python agent.py --replay [RUN]         the same loop on the recorded run: no Unreal, no login, no key
  python agent.py --self-test            proves the scanner, the gap pass, the score, the writer and the loop, no model

Python 3.9+, standard library only.
"""
import argparse
import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
RUNS = HERE / "runs"
GAP_MARK = "[agent-gap]"
MAX_REPAIRS = 3          # CLAUDE.md: 3 tries on the same error, then stop and write to the designer
MAX_ITERATIONS = 12


# --------------------------------------------------------------------------------------------------------------------
# Workspaces: where the agent reads and writes code. Live = the repository; snapshot = a recorded copy (replay, tests).
# --------------------------------------------------------------------------------------------------------------------

class LiveWorkspace:
    def __init__(self, root):
        self.root = Path(root)

    def exists(self, rel):
        return (self.root / rel).is_file()

    def read(self, rel):
        return (self.root / rel).read_bytes().decode("utf-8-sig").replace("\r\n", "\n")

    def write(self, rel, text):
        path = self.root / rel
        raw = path.read_bytes() if path.exists() else b""
        bom = raw.startswith(b"\xef\xbb\xbf")
        crlf = b"\r\n" in raw
        out = text.replace("\n", "\r\n") if crlf else text
        path.write_bytes((b"\xef\xbb\xbf" if bom else b"") + out.encode("utf-8"))

    def list_code(self, roots):
        files = []
        for root in roots:
            base = self.root / root
            for path in sorted(base.rglob("*")):
                if path.suffix in (".h", ".cpp") and path.is_file():
                    files.append(path.relative_to(self.root).as_posix())
        return files


class SnapshotWorkspace:
    def __init__(self, files):
        self.files = dict(files)

    @classmethod
    def load(cls, folder):
        folder = Path(folder)
        return cls({p.relative_to(folder).as_posix(): p.read_text(encoding="utf-8") for p in folder.rglob("*") if p.is_file()})

    def exists(self, rel):
        return rel in self.files

    def read(self, rel):
        return self.files[rel]

    def write(self, rel, text):
        self.files[rel] = text

    def list_code(self, roots):
        return sorted(f for f in self.files if f.endswith((".h", ".cpp")) and any(f.startswith(r + "/") for r in roots))


def save_files(ws, rels, folder):
    folder = Path(folder)
    for rel in sorted(set(rels)):
        if ws.exists(rel):
            out = folder / rel
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_text(ws.read(rel), encoding="utf-8", newline="\n")


def digest(text):
    return hashlib.sha256(text.encode("utf-8")).hexdigest()[:16]


# --------------------------------------------------------------------------------------------------------------------
# The scanner: finds every function defined in a C++ file (Class::Name), with its exact span, skipping comments,
# strings and namespaces.
# --------------------------------------------------------------------------------------------------------------------

QUALIFIED = re.compile(r"([A-Za-z_]\w*)\s*::\s*(~?[A-Za-z_]\w*)\s*\(")


def _skip_comment_or_string(text, i):
    """If text[i] opens a comment, string or char literal, returns the index right after it; else None."""
    if text.startswith("//", i):
        end = text.find("\n", i)
        return len(text) if end < 0 else end
    if text.startswith("/*", i):
        end = text.find("*/", i + 2)
        return len(text) if end < 0 else end + 2
    if text[i] in "\"'":
        quote = text[i]
        j = i + 1
        while j < len(text) and text[j] != quote:
            j += 2 if text[j] == "\\" else 1
        return j + 1
    return None


def _code_only(head):
    """The head of a definition with its comments removed (to read the signature)."""
    out, i = [], 0
    while i < len(head):
        nxt = _skip_comment_or_string(head, i)
        if nxt is not None and head[i] in "/":
            out.append(" ")
            i = nxt
            continue
        out.append(head[i])
        i += 1
    return "".join(out)


def find_definitions(text):
    """Returns [{qualname, class, name, start, body_start, end, head}] for each top-level Class::Name(...) { ... }."""
    defs = []
    depth = 0
    transparent = []        # depth levels opened by a namespace: their content counts as top level
    head_start = 0
    body_open = None
    i = 0
    while i < len(text):
        nxt = _skip_comment_or_string(text, i)
        if nxt is not None:
            i = nxt
            continue
        c = text[i]
        level = depth - len(transparent)
        if c == "#" and level == 0 and text[text.rfind("\n", 0, i) + 1:i].strip() == "":
            # a preprocessor line (#include, #if...): never part of a definition
            end = i
            while True:
                end = text.find("\n", end)
                if end < 0 or text[end - 1] != "\\":
                    break
                end += 1
            i = len(text) if end < 0 else end
            head_start = i
            continue
        if c == "{":
            if level == 0:
                head = text[head_start:i]
                code = _code_only(head)
                if re.search(r"\bnamespace\b[\w\s]*$", code):
                    transparent.append(depth + 1)
                    head_start = i + 1
                else:
                    body_open = (head_start, head, i)
            depth += 1
        elif c == "}":
            if transparent and transparent[-1] == depth:
                transparent.pop()
                depth -= 1
                head_start = i + 1
            else:
                depth -= 1
                if depth - len(transparent) == 0 and body_open:
                    start, head, body_start = body_open
                    body_open = None
                    code = _code_only(head)
                    # Class::Name( must be the first parenthesis of the head (not a call inside an initialiser)
                    match = QUALIFIED.search(code)
                    if match and match.end() - 1 == code.find("(") and "=" not in code[:match.start()]:
                        # the definition starts at its first code character (comments above it stay where they are)
                        offset = 0
                        while offset < len(head):
                            skip = _skip_comment_or_string(head, offset)
                            if skip is not None and head[offset] == "/":
                                offset = skip
                            elif head[offset].isspace():
                                offset += 1
                            else:
                                break
                        defs.append({"qualname": f"{match.group(1)}::{match.group(2)}", "class": match.group(1),
                                     "name": match.group(2), "start": start + offset, "body_start": body_start,
                                     "end": i + 1, "head": code.strip()})
                    head_start = i + 1
        elif c == ";" and level == 0:
            head_start = i + 1
        i += 1
    return defs


def is_stub(text, definition):
    return GAP_MARK in text[definition["body_start"]:definition["end"]]


def scan_codebase(ws, roots):
    """The inventory: every .h/.cpp under the roots, every function defined in them, how many UCLASSes."""
    inventory = {"files": [], "definitions": {}, "uclasses": 0}
    for rel in ws.list_code(roots):
        text = ws.read(rel)
        inventory["files"].append(rel)
        inventory["uclasses"] += len(re.findall(r"^\s*UCLASS\s*\(", text, re.M))
        if rel.endswith(".cpp"):
            for d in find_definitions(text):
                inventory["definitions"].setdefault(d["qualname"], []).append({"file": rel, "stub": is_stub(text, d)})
    return inventory


# --------------------------------------------------------------------------------------------------------------------
# Reading the GDD and the canon.
# --------------------------------------------------------------------------------------------------------------------

def gdd_sections(gdd_text):
    """{"6. Necromancy: Raise and Reap": "...section text..."} for every '## ' heading of the GDD."""
    sections, current, lines = {}, None, []
    for line in gdd_text.split("\n"):
        if line.startswith("## "):
            if current:
                sections[current] = "\n".join(lines).strip()
            current, lines = line[3:].strip(), []
        elif current:
            lines.append(line)
    if current:
        sections[current] = "\n".join(lines).strip()
    return sections


def canon_lines(canon_text, keywords, limit=40):
    found = []
    for line in canon_text.split("\n"):
        if line.startswith("- ") and any(k.lower() in line.lower() for k in keywords):
            found.append(line)
    return found[:limit]


# --------------------------------------------------------------------------------------------------------------------
# The gap-detection pass: each GDD feature against the scanned code.
# --------------------------------------------------------------------------------------------------------------------

def declares(header_text, qualname):
    cls, name = qualname.split("::")
    if name == cls:  # constructor
        return re.search(r"\b" + re.escape(cls) + r"\s*\(", header_text) is not None
    return re.search(r"\b" + re.escape(name) + r"\s*\(", header_text) is not None


def detect_gaps(features, inventory, ws):
    """For each feature: met, gap (with the functions to write), contract-broken, or no-contract."""
    result = {}
    for f in features:
        c = f.get("contract")
        if not c:
            result[f["id"]] = {"status": "no-contract", "missing": []}
            continue
        headers = [h for h in c["headers"] if ws.exists(h)]
        header_text = "\n".join(ws.read(h) for h in headers)
        undeclared = [q for q in c["functions"] if not declares(header_text, q)]
        if len(headers) != len(c["headers"]) or undeclared:
            result[f["id"]] = {"status": "contract-broken", "missing": undeclared}
            continue
        missing = []
        for q in c["functions"]:
            defs = inventory["definitions"].get(q, [])
            if not any(not d["stub"] for d in defs):
                missing.append(q)
        result[f["id"]] = {"status": "gap" if missing else "met", "missing": missing}
    return result


# --------------------------------------------------------------------------------------------------------------------
# The priority score: which gap to build first.
# --------------------------------------------------------------------------------------------------------------------

WEIGHTS = {
    "in_demo": 30,          # the 7-week plan's demo needs it
    "core_loop": 25,        # part of the core loop: kill, raise, command
    "unblocks": 10,         # per other feature that waits for it (directly or not)
    "judged": 10,           # existing automation tests can tell whether it works
    "per_function": -2,     # smaller first: each function still to write
    "waiting": -100,        # a feature it depends on is not met yet: build that one first
}


def dependents(feature_id, features):
    """Every feature that needs this one, directly or through another feature."""
    found, todo = set(), [feature_id]
    while todo:
        current = todo.pop()
        for f in features:
            if current in f.get("depends_on", []) and f["id"] not in found:
                found.add(f["id"])
                todo.append(f["id"])
    return found


def priority_score(feature, features, gaps):
    """Returns (score, terms): terms explain every point of the score, so the order can be read and argued."""
    terms = {}
    if feature.get("in_demo"):
        terms["in_demo"] = WEIGHTS["in_demo"]
    if feature.get("core_loop"):
        terms["core_loop"] = WEIGHTS["core_loop"]
    waiting_for_it = [d for d in dependents(feature["id"], features) if gaps.get(d, {}).get("status") != "met"]
    if waiting_for_it:
        terms["unblocks"] = WEIGHTS["unblocks"] * len(waiting_for_it)
    if (feature.get("contract") or {}).get("judges"):
        terms["judged"] = WEIGHTS["judged"]
    missing = len(gaps.get(feature["id"], {}).get("missing", []))
    if missing:
        terms["per_function"] = WEIGHTS["per_function"] * missing
    unmet = [d for d in feature.get("depends_on", []) if gaps.get(d, {}).get("status") != "met"]
    if unmet:
        terms["waiting"] = WEIGHTS["waiting"]
    return sum(terms.values()), terms


def rank(features, gaps):
    """The features that are not met, best first, with their score; writable = has a contract the agent may fill."""
    rows = []
    for f in features:
        g = gaps[f["id"]]
        if g["status"] == "met":
            continue
        score, terms = priority_score(f, features, gaps)
        rows.append({"id": f["id"], "score": score, "terms": terms, "status": g["status"],
                     "writable": g["status"] == "gap" and "waiting" not in terms, "missing": g["missing"]})
    rows.sort(key=lambda r: (-r["score"], r["id"]))
    return rows


# --------------------------------------------------------------------------------------------------------------------
# The code-writing step.
# --------------------------------------------------------------------------------------------------------------------

def agent_system_prompt(ws, agent_file):
    text = ws.read(agent_file) if ws.exists(agent_file) else ""
    body = re.sub(r"^---.*?---\s*", "", text, flags=re.S)
    model = re.search(r"^model:\s*(\S+)", text, re.M)
    return (model.group(1) if model else "opus"), body.strip() + """

## This task (Assignment 5 coding agent)
The plan is already validated: the header is the contract the designer accepted, and it does not change. You write
only the bodies of the functions you are asked for, in Unreal-style C++ (UE 5.8), following the GDD and the canon
quoted below. Check every pointer before use. Numbers come from the properties of the class, never from literals,
unless the comment of the header says otherwise. You cannot run anything: someone else builds your code and runs the
game's tests, and sends you the errors.

Reply with one block per function, exactly in this form, and nothing else:
=== BEGIN Class::Name ===
<the complete definition: signature and body>
=== END Class::Name ===
If you need a file-local helper (a static function or a constant), put it in a block named helpers:
=== BEGIN helpers ===
...
=== END helpers ===

Never guess a name you were not shown. If you need a file of the codebase you were not given (a header, to know a
property's exact name), reply with only one line per file, and you will get it with the same task:
=== NEED FileName.h ===
When you are asked for a fix and your functions are not the cause of the failure, reply with only:
=== UNCHANGED ===
"""


def write_prompt(feature, missing, ws, gdd, canon):
    c = feature["contract"]
    parts = [f"# Feature to write: {feature['title']}", "",
             "## Functions to write (their bodies are missing; a body marked " + GAP_MARK + " is a gap)",
             *[f"- {q}" for q in missing], "",
             f"## GDD, section {feature['gdd_section']}", gdd_sections(gdd).get(feature["gdd_section"], "(section not found)"), "",
             "## Canon (validated rules and numbers)", *canon_lines(canon, feature.get("canon_keywords", [])), ""]
    for h in c["headers"]:
        parts += [f"## Contract header: {h}", "```cpp", ws.read(h), "```", ""]
    parts += [f"## The file to complete: {c['file']}", "```cpp", ws.read(c["file"]), "```", ""]
    for x in c.get("context", []):
        if ws.exists(x):
            parts += [f"## Context: {x}", "```", ws.read(x), "```", ""]
    return "\n".join(parts)


def repair_prompt(feature, missing, ws, problem):
    c = feature["contract"]
    text = ws.read(c["file"])
    current = [text[d["start"]:d["end"]] for d in find_definitions(text) if d["qualname"] in missing]
    return "\n".join([f"# Fix: {feature['title']}", "",
                      "Your code was built and run. It is not right yet:", "", "```text", problem.strip(), "```", "",
                      "Your current definitions:", "```cpp", "\n\n".join(current), "```", "",
                      "Reply with the corrected definitions of these functions, in the same block format:",
                      *[f"- {q}" for q in missing], "",
                      f"The whole file as it is now, for reference ({c['file']}):", "```cpp", text, "```"])


BLOCK = re.compile(r"^=== BEGIN (\S+) ===\s*\n(.*?)\n=== END \1 ===", re.S | re.M)
NEED = re.compile(r"^=== NEED (\S+) ===\s*$", re.M)
UNCHANGED = re.compile(r"^=== UNCHANGED ===\s*$", re.M)
MAX_CONTEXT_ROUNDS = 3


def context_section(ws, files):
    parts = []
    for rel in files:
        parts += [f"## File you asked for: {rel}", "```cpp", ws.read(rel), "```", ""]
    return "\n".join(parts)


def parse_reply(reply, wanted):
    """{qualname: code}, the helpers (or ''), and what is missing or wrong in the reply."""
    blocks, helpers, problems = {}, "", []
    for name, code in BLOCK.findall(reply):
        code = "\n".join(l for l in code.split("\n") if not l.strip().startswith("```")).strip("\n")
        if name == "helpers":
            helpers = code
        else:
            blocks[name] = code
    for q in wanted:
        if q not in blocks:
            problems.append(f"no block for {q}")
            continue
        cls, name = q.split("::")
        defs = [d for d in find_definitions(blocks[q]) if d["qualname"] == q]
        if len(defs) != 1:
            problems.append(f"the block for {q} does not hold exactly one definition of {q}")
    return blocks, helpers, problems


def apply_reply(text, blocks, helpers):
    """Replaces each function's current definition (or stub) by the new one; a function not in the file is appended.
    Helpers go right before the first replaced function, once."""
    defs = {d["qualname"]: d for d in find_definitions(text)}
    edits = []
    for q, code in blocks.items():
        if q in defs:
            edits.append((defs[q]["start"], defs[q]["end"], code))
        else:
            edits.append((len(text), len(text), "\n" + code + "\n"))
    edits.sort(key=lambda e: e[0])
    if helpers.strip() and edits and helpers.strip() not in text:
        start, end, code = edits[0]
        edits[0] = (start, end, helpers.strip() + "\n\n" + code)
    for start, end, code in reversed(edits):
        text = text[:start] + code + text[end:]
    return text


# --------------------------------------------------------------------------------------------------------------------
# The experiment set-up: remove a feature's code, leaving compilable gap stubs (the header contract stays).
# --------------------------------------------------------------------------------------------------------------------

def stub_body(definition):
    head = definition["head"]
    returns_nothing = (definition["name"] == definition["class"] or definition["name"].startswith("~")
                       or re.match(r"^\s*(virtual\s+|static\s+|inline\s+)*void\s", head) is not None)
    line = "\t// " + GAP_MARK + " body removed before the Assignment 5 run: the agent writes it from the GDD"
    return "{\n" + line + ("\n" if returns_nothing else "\n\treturn {};\n") + "}"


def strip_feature(text, qualnames):
    """Returns (stripped text, {qualname: original definition})."""
    defs = [d for d in find_definitions(text) if d["qualname"] in qualnames]
    originals = {}
    for d in sorted(defs, key=lambda d: -d["start"]):
        originals[d["qualname"]] = text[d["start"]:d["end"]]
        head = text[d["start"]:d["body_start"]].rstrip()
        text = text[:d["start"]] + head + "\n" + stub_body(d) + text[d["end"]:]
    return text, originals


# --------------------------------------------------------------------------------------------------------------------
# Talking to the model, building, testing: live (and recorded) or replayed.
# --------------------------------------------------------------------------------------------------------------------

class Recorder:
    def __init__(self, folder):
        self.folder = Path(folder)
        self.count = 0

    def next(self, kind):
        self.count += 1
        return f"{self.count:02d}_{kind}"


class LiveModel:
    def __init__(self, recorder):
        self.claude = shutil.which("claude")
        if not self.claude:
            sys.exit("The `claude` CLI was not found. Install Claude Code and log in, or run with --replay.")
        self.recorder = recorder
        self.cost = 0.0

    def __call__(self, step, model, system, prompt):
        # Outside the repository, so the project's hooks and CLAUDE.md never run for these calls; no tools: text only.
        with tempfile.TemporaryDirectory() as work:
            system_file = Path(work) / "system.md"
            system_file.write_text(system, encoding="utf-8")
            command = [self.claude, "-p", "--model", model, "--tools", "", "--strict-mcp-config", "--no-session-persistence",
                       "--output-format", "json", "--system-prompt-file", str(system_file)]
            last_error = ""
            for _ in range(2):
                result = subprocess.run(command, input=prompt, capture_output=True, text=True, encoding="utf-8", cwd=work, timeout=1800)
                if result.returncode == 0:
                    reply = json.loads(result.stdout)
                    if not reply.get("is_error"):
                        self.cost += float(reply.get("total_cost_usd") or 0)
                        rec = self.recorder.folder / "recordings"
                        rec.mkdir(parents=True, exist_ok=True)
                        (rec / f"{step}.request.md").write_text(f"# Request: {step}\n\nModel: {model}\n\n## System prompt\n\n{system}\n\n## Message\n\n{prompt}\n", encoding="utf-8")
                        (rec / f"{step}.reply.txt").write_text(reply["result"], encoding="utf-8")
                        (rec / f"{step}.meta.json").write_text(json.dumps({"model": model, "cost_usd": reply.get("total_cost_usd"),
                                                                            "duration_ms": reply.get("duration_ms"), "usage": reply.get("usage"),
                                                                            "model_usage": reply.get("modelUsage")}, indent=2), encoding="utf-8")
                        return reply["result"]
                    last_error = str(reply.get("result"))
                else:
                    last_error = (result.stderr or result.stdout)[-800:]
            raise RuntimeError(f"{step}: the claude CLI failed twice: {last_error}")


class ReplayModel:
    def __init__(self, folder):
        self.folder = Path(folder) / "recordings"
        self.cost = 0.0

    def __call__(self, step, model, system, prompt):
        path = self.folder / f"{step}.reply.txt"
        if not path.exists():
            raise RuntimeError(f"no recording for {step}: the replay took another path than the live run")
        return path.read_text(encoding="utf-8")


class LiveTools:
    """build.ps1 and run-tests.ps1 of the project, their output recorded for the replay."""

    def __init__(self, repo, recorder, requirements):
        self.repo = Path(repo)
        self.recorder = recorder
        self.build_script = requirements["build_script"]
        self.test_script = requirements["test_script"]

    def _run(self, step, args):
        command = ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File"] + args
        result = subprocess.run(command, capture_output=True, cwd=self.repo, timeout=3600)
        output = (result.stdout or b"").decode("utf-8", "replace") + (result.stderr or b"").decode("utf-8", "replace")
        output = output.replace("\r\n", "\n")
        folder = self.recorder.folder / "tools"
        folder.mkdir(parents=True, exist_ok=True)
        (folder / f"{step}.txt").write_text(output, encoding="utf-8")
        (folder / f"{step}.json").write_text(json.dumps({"exit": result.returncode, "command": " ".join(args)}), encoding="utf-8")
        return result.returncode == 0, output

    def build(self, step):
        return self._run(step, [self.build_script])

    def test(self, step, filters):
        return self._run(step, [self.test_script, "-Filter", "+".join(filters)])


class ReplayTools:
    def __init__(self, folder):
        self.folder = Path(folder) / "tools"

    def _load(self, step):
        meta = self.folder / f"{step}.json"
        if not meta.exists():
            raise RuntimeError(f"no recorded result for {step}: the replay took another path than the live run")
        return json.loads(meta.read_text(encoding="utf-8"))["exit"] == 0, (self.folder / f"{step}.txt").read_text(encoding="utf-8")

    def build(self, step):
        return self._load(step)

    def test(self, step, filters):
        return self._load(step)


# --------------------------------------------------------------------------------------------------------------------
# Reading build and test results.
# --------------------------------------------------------------------------------------------------------------------

def build_errors_for(output, feature):
    """The build errors that belong to this feature: in its file, or an unresolved symbol of its functions."""
    c = feature["contract"]
    base = Path(c["file"]).name
    names = [q.split("::") for q in c["functions"]]
    lines = []
    for line in output.split("\n"):
        if "error" not in line.lower():
            continue
        if base in line or any(f"{cls}::{n}" in line for cls, n in names):
            lines.append(line.strip())
    return lines


def failed_tests(output):
    """{test path: [messages]} from run-tests.ps1's report."""
    fails, current = {}, None
    for line in output.split("\n"):
        m = re.match(r"^FAIL (\S+)", line.strip())
        if m:
            current = m.group(1)
            fails[current] = []
        elif current and line.startswith("     "):
            fails[current].append(line.strip())
        else:
            current = None
    return fails


def tests_summary(output):
    m = re.search(r"Tests: (\d+) passed, (\d+) failed", output)
    return (int(m.group(1)), int(m.group(2))) if m else (0, 0)


# --------------------------------------------------------------------------------------------------------------------
# The goal loop.
# --------------------------------------------------------------------------------------------------------------------

class Agent:
    def __init__(self, requirements, ws, model, tools, recorder, log=print):
        self.req = requirements
        self.features = requirements["features"]
        self.by_id = {f["id"]: f for f in self.features}
        self.ws = ws
        self.model = model
        self.tools = tools
        self.recorder = recorder
        self.log = log
        self.journal = {"iterations": [], "result": None}
        self.context = {}           # feature id -> files the model asked for (kept for its later calls)
        self.inventory = {"files": []}
        self.gdd = ws.read(requirements["gdd"]) if ws.exists(requirements["gdd"]) else ""
        self.canon = ws.read(requirements["canon"]) if ws.exists(requirements["canon"]) else ""
        self.model_name, self.system = agent_system_prompt(ws, requirements.get("agent_file", ""))

    def scan(self):
        inventory = scan_codebase(self.ws, self.req["scan_roots"])
        self.inventory = inventory
        gaps = detect_gaps(self.features, inventory, self.ws)
        return inventory, gaps, rank(self.features, gaps)

    def check_gdd(self):
        """Every GDD section the features rely on must exist; the GDD sections no feature covers are listed."""
        sections = gdd_sections(self.gdd)
        missing = sorted({f["gdd_section"] for f in self.features if f["gdd_section"] not in sections})
        covered = {f["gdd_section"] for f in self.features}
        return {"sections": len(sections), "missing_sections": missing,
                "not_covered": [s for s in sections if s not in covered]}

    def find_file(self, name):
        """A file of the scanned codebase by its name (FileName.h) or its end of path."""
        name = name.strip().strip("`").replace("\\", "/")
        hits = [f for f in self.inventory["files"] if f == name or f.endswith("/" + name)]
        return hits[0] if len(hits) == 1 else None

    def write(self, feature, missing, problem=None):
        """One model call (plus the files it asks for), then its definitions go into the feature's file."""
        kind = "write" if problem is None else "repair"
        step = self.recorder.next(f"{feature['id']}_{kind}")
        base = write_prompt(feature, missing, self.ws, self.gdd, self.canon) if problem is None else repair_prompt(feature, missing, self.ws, problem)
        extra = self.context.setdefault(feature["id"], [])
        for round_ in range(MAX_CONTEXT_ROUNDS + 1):
            prompt = base + ("\n\n" + context_section(self.ws, extra) if extra else "")
            reply = self.model(step if round_ == 0 else f"{step}_context{round_}", self.model_name, self.system, prompt)
            needs = NEED.findall(reply)
            if not needs or BLOCK.search(reply) or round_ == MAX_CONTEXT_ROUNDS:
                break
            found = [self.find_file(n) for n in needs]
            new = [f for f in found if f and f not in extra]
            self.log(f"  {step}: asks for {needs} -> " + (", ".join(Path(f).name for f in new) if new else "nothing new found"))
            if not new:
                base += "\n\nNot found in the codebase: " + ", ".join(needs) + ". Write with what you have, or say so."
            extra.extend(new)
        if problem is not None and UNCHANGED.search(reply) and not BLOCK.search(reply):
            self.log(f"  {step}: unchanged (its functions are not the cause)")
            return step, []
        blocks, helpers, problems = parse_reply(reply, missing)
        path = feature["contract"]["file"]
        if blocks:
            self.ws.write(path, apply_reply(self.ws.read(path), {q: blocks[q] for q in missing if q in blocks}, helpers))
        self.log(f"  {step}: {len(blocks)} definition(s) written into {Path(path).name}" + (f"; reply problems: {problems}" if problems else ""))
        return step, problems

    def run(self, max_iterations=MAX_ITERATIONS):
        gdd_check = self.check_gdd()
        self.journal["gdd"] = gdd_check
        self.log(f"GDD: {gdd_check['sections']} sections; missing sections: {gdd_check['missing_sections'] or 'none'}")
        repairs = {}
        written = []
        for iteration in range(1, max_iterations + 1):
            inventory, gaps, ranking = self.scan()
            entry = {"iteration": iteration, "files": len(inventory["files"]), "definitions": len(inventory["definitions"]),
                     "gaps": gaps, "ranking": ranking}
            self.journal["iterations"].append(entry)
            self.log(f"\nIteration {iteration}: scanned {len(inventory['files'])} files, {len(inventory['definitions'])} functions defined")
            for r in ranking:
                self.log(f"  {r['score']:>5}  {r['id']:<16} {r['status']:<12} {'WRITE' if r['writable'] else '':<5} {r['terms']}")
            todo = [r for r in ranking if r["writable"]]
            if todo:
                target = self.by_id[todo[0]["id"]]
                missing = todo[0]["missing"]
                entry["chosen"] = target["id"]
                self.log(f"  -> writes {target['id']} ({len(missing)} function(s))")
                step, problems = self.write(target, missing)
                entry["steps"] = [step]
                if target["id"] not in written:
                    written.append(target["id"])
                stop = self._build_until_clean({target["id"]: (missing, problems)}, repairs, entry)
                if stop:
                    return stop
                continue
            # No gap left that the agent may write: the game's tests judge everything it wrote.
            blocked = [r for r in ranking if r["status"] == "gap"]
            if not written:
                self.journal["result"] = {"status": "NOTHING_TO_DO" if not blocked else "BLOCKED", "left": ranking}
                self.log("  nothing the agent may write")
                return self.journal
            filters = sorted({self.by_id[w]["contract"]["judges"] for w in written})
            ok, output = self.tools.test(self.recorder.next("tests"), filters)
            passed, failed = tests_summary(output)
            entry["tests"] = {"filters": filters, "passed": passed, "failed": failed, "ok": ok}
            self.log(f"  tests {'+'.join(filters)}: {passed} passed, {failed} failed")
            if ok:
                left = [r for r in ranking if r["status"] != "met"]
                self.journal["result"] = {"status": "DONE", "written": written, "tests": entry["tests"],
                                          "left_for_the_designer": [{"id": r["id"], "status": r["status"], "score": r["score"]} for r in left]}
                self.log("  every feature the agent may write is met and its tests pass: done")
                return self.journal
            fails = failed_tests(output)
            owners = self._owners(fails, written)
            if not owners:
                self.journal["result"] = {"status": "NEEDS_DESIGNER", "why": "tests fail that no written feature owns", "fails": fails}
                return self.journal
            pending = {}
            for fid, problem in owners.items():
                repairs[fid] = repairs.get(fid, 0) + 1
                if repairs[fid] > MAX_REPAIRS:
                    self.journal["result"] = {"status": "NEEDS_DESIGNER", "feature": fid, "why": f"tests still fail after {MAX_REPAIRS} repairs", "fails": fails}
                    self.log(f"  {fid}: tests still fail after {MAX_REPAIRS} repairs: stop, the designer is told")
                    return self.journal
                feature = self.by_id[fid]
                self.log(f"  tests: {fid} repair {repairs[fid]}/{MAX_REPAIRS}")
                step, problems = self.write(feature, feature["contract"]["functions"], problem)
                entry.setdefault("steps", []).append(step)
                pending[fid] = (feature["contract"]["functions"], problems)
            stop = self._build_until_clean(pending, repairs, entry)
            if stop:
                return stop
        self.journal["result"] = {"status": "NEEDS_DESIGNER", "why": f"not done after {max_iterations} iterations"}
        return self.journal

    def _build_until_clean(self, pending, repairs, entry):
        """Builds; each written feature with errors (or a malformed reply) gets them back, 3 repairs at most.
        Returns None once the build is clean, or the journal when the run must stop."""
        while True:
            ok, output = self.tools.build(self.recorder.next("build"))
            faulty = {}
            for fid, (functions, problems) in pending.items():
                errors = [f"reply: {p}" for p in problems] + build_errors_for(output, self.by_id[fid])
                if errors:
                    faulty[fid] = (functions, errors)
            if ok and not faulty:
                entry["build"] = "ok"
                return None
            if not faulty:
                entry["build"] = "failed outside the agent's files"
                self.journal["result"] = {"status": "NEEDS_DESIGNER", "why": "the build fails outside the files the agent writes", "output": output[-3000:]}
                self.log("  BUILD FAILED outside the agent's files: stop")
                return self.journal
            pending = {}
            for fid, (functions, errors) in faulty.items():
                repairs[fid] = repairs.get(fid, 0) + 1
                if repairs[fid] > MAX_REPAIRS:
                    self.journal["result"] = {"status": "NEEDS_DESIGNER", "feature": fid, "why": f"still failing after {MAX_REPAIRS} repairs", "errors": errors[:40]}
                    self.log(f"  {fid}: still failing after {MAX_REPAIRS} repairs: stop, the designer is told")
                    return self.journal
                self.log(f"  build: {len(errors)} error(s) in {fid}, repair {repairs[fid]}/{MAX_REPAIRS}")
                step, problems = self.write(self.by_id[fid], functions, "\n".join(errors[:60]))
                entry.setdefault("steps", []).append(step)
                pending[fid] = (functions, problems)

    def _owners(self, fails, written):
        """Each failing test goes to the written features whose judges cover it; its messages are their problem."""
        owners = {}
        for test, messages in fails.items():
            for fid in written:
                if test.startswith(self.by_id[fid]["contract"]["judges"]):
                    owners.setdefault(fid, []).append(f"FAIL {test}\n" + "\n".join(f"  {m}" for m in messages))
        return {fid: "Tests of the game that fail (you cannot see their code):\n" + "\n".join(v) for fid, v in owners.items()}


# --------------------------------------------------------------------------------------------------------------------
# Command line.
# --------------------------------------------------------------------------------------------------------------------

def load_requirements():
    return json.loads((HERE / "requirements.json").read_text(encoding="utf-8"))


def relevant_files(requirements, inventory):
    files = {requirements["gdd"], requirements["canon"], requirements["agent_file"]}
    names = set()
    for f in requirements["features"]:
        c = f.get("contract")
        if c:
            files |= {c["file"], *c["headers"], *c.get("context", [])}
            names |= set(c["functions"])
    for q in names:
        files |= {d["file"] for d in inventory["definitions"].get(q, [])}
    return sorted(files)


def cmd_plan(repo):
    req = load_requirements()
    ws = LiveWorkspace(repo)
    agent = Agent(req, ws, None, None, Recorder(tempfile.mkdtemp()))
    g = agent.check_gdd()
    inventory, gaps, ranking = agent.scan()
    print(f"GDD: {g['sections']} sections, missing: {g['missing_sections'] or 'none'}; not covered by a feature: {g['not_covered']}")
    print(f"Code: {len(inventory['files'])} files, {inventory['uclasses']} UCLASSes, {len(inventory['definitions'])} functions defined")
    for f in req["features"]:
        print(f"  {f['id']:<16} {gaps[f['id']]['status']:<15} {gaps[f['id']]['missing'] or ''}")
    print("Ranking of what is not met:")
    for r in ranking:
        print(f"  {r['score']:>5}  {r['id']:<16} {r['status']:<15} {'WRITE' if r['writable'] else '':<5} {r['terms']}")


def cmd_strip(repo, ids):
    req = load_requirements()
    ws = LiveWorkspace(repo)
    by_id = {f["id"]: f for f in req["features"]}
    out = HERE / "experiment" / "original"
    for fid in ids:
        c = by_id[fid]["contract"]
        text, originals = strip_feature(ws.read(c["file"]), set(c["functions"]))
        if set(originals) != set(c["functions"]):
            sys.exit(f"{fid}: not every function was found: {sorted(set(c['functions']) - set(originals))}")
        ws.write(c["file"], text)
        out.mkdir(parents=True, exist_ok=True)
        (out / f"{fid}.cpp").write_text("\n\n".join(originals[q] for q in c["functions"]) + "\n", encoding="utf-8")
        print(f"{fid}: {len(originals)} bodies replaced by gap stubs in {c['file']}; originals in experiment/original/{fid}.cpp")


def cmd_live(repo):
    req = load_requirements()
    ws = LiveWorkspace(repo)
    run_id = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    folder = RUNS / run_id
    folder.mkdir(parents=True)
    inventory = scan_codebase(ws, req["scan_roots"])
    files = relevant_files(req, inventory)
    save_files(ws, files, folder / "snapshot")
    recorder = Recorder(folder)
    lines = []

    def log(msg):
        print(msg, flush=True)
        lines.append(msg)

    model = LiveModel(recorder)
    agent = Agent(req, ws, model, LiveTools(repo, recorder, req), recorder, log)
    started = datetime.datetime.now()
    journal = agent.run()
    journal["run"] = {"id": run_id, "started": started.isoformat(timespec="seconds"),
                      "ended": datetime.datetime.now().isoformat(timespec="seconds"), "model": agent.model_name, "cost_usd": round(model.cost, 4)}
    asked = [f for fs in agent.context.values() for f in fs if f not in files]
    save_files(ws, asked, folder / "snapshot")   # files the model asked for: the agent never writes them
    files += asked
    journal["asked_for"] = agent.context
    save_files(ws, files, folder / "final")
    journal["final"] = {rel: digest(ws.read(rel)) for rel in files if ws.exists(rel)}
    (folder / "journal.json").write_text(json.dumps(journal, indent=2, ensure_ascii=False), encoding="utf-8")
    (folder / "log.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"\nResult: {journal['result']['status']}. Run folder: {folder}")


def cmd_replay(run):
    runs = sorted(p for p in RUNS.iterdir() if (p / "journal.json").exists()) if RUNS.exists() else []
    folder = (RUNS / run) if run else (runs[-1] if runs else None)
    if not folder or not (folder / "journal.json").exists():
        sys.exit("No recorded run found in runs/.")
    recorded = json.loads((folder / "journal.json").read_text(encoding="utf-8"))
    req = load_requirements()
    ws = SnapshotWorkspace.load(folder / "snapshot")
    agent = Agent(req, ws, ReplayModel(folder), ReplayTools(folder), Recorder(folder))
    journal = agent.run()
    same_path = [i.get("chosen") for i in journal["iterations"]] == [i.get("chosen") for i in recorded["iterations"]]
    print(f"Replay of run {folder.name}: {journal['result']['status']} (live run: {recorded['result']['status']})")
    print(f"  same choices, in the same order: {'yes' if same_path else 'NO'}")
    for it in journal["iterations"]:
        top = it["ranking"][0] if it["ranking"] else None
        print(f"  iteration {it['iteration']}: chose {it.get('chosen', '-')}" + (f" (score {top['score']})" if top and it.get('chosen') else ""))
    identical = True
    for rel, h in sorted(recorded["final"].items()):
        mine = digest(ws.read(rel)) if ws.exists(rel) else None
        if rel.endswith(".cpp") or mine != h:
            print(f"  {rel}: {'identical to the live run' if mine == h else 'DIFFERENT from the live run'}")
        identical &= mine == h
    if not (identical and same_path and journal["result"]["status"] == recorded["result"]["status"]):
        sys.exit(1)


# --------------------------------------------------------------------------------------------------------------------
# Self-test: no model, no Unreal.
# --------------------------------------------------------------------------------------------------------------------

FIXTURE_H = """#pragma once
UCLASS()
class UThing : public UObject
{
	UThing();
	bool Add(AActor* A);
	int32 Count() const;
	void Reset();
	static UThing* Find(const AActor* Owner);
	int32 Inline() const { return 1; }
};
"""

FIXTURE_CPP = """#include "Thing.h"
#include "Other.h"
#define TWICE(X) \\
	((X) * 2)

namespace
{
	// a helper with braces in a string: "{ not a body }"
	int32 Helper() { return 2; }
}

UThing::UThing()
{
	/* a comment with a } brace */
}

// Adds A.
bool UThing::Add(AActor* A)
{
	if (A) { return true; }
	return false;
}

int32 UThing::Count() const
{
	const TCHAR* S = TEXT("}");
	return 0;
}

void UThing::Reset()
{
}

UThing* UThing::Find(const AActor* Owner)
{
	return nullptr;
}
"""


def self_test():
    results = []

    def check(name, ok):
        results.append(ok)
        print(f"{'ok  ' if ok else 'FAIL'} {name}")

    defs = {d["qualname"]: d for d in find_definitions(FIXTURE_CPP)}
    check("scanner finds the 5 member definitions, not the helper in a namespace", sorted(defs) == sorted(["UThing::UThing", "UThing::Add", "UThing::Count", "UThing::Reset", "UThing::Find"]))
    check("scanner: braces inside strings and comments do not end a body", FIXTURE_CPP[defs["UThing::Count"]["start"]:defs["UThing::Count"]["end"]].endswith("return 0;\n}"))
    check("scanner: a definition starts at its signature, the comment above stays", FIXTURE_CPP[defs["UThing::Add"]["start"]:].startswith("bool UThing::Add("))

    names = ["UThing::UThing", "UThing::Add", "UThing::Count", "UThing::Reset", "UThing::Find"]
    stripped, originals = strip_feature(FIXTURE_CPP, set(names))
    sdefs = {d["qualname"]: d for d in find_definitions(stripped)}
    check("strip: every body becomes a gap stub, the signatures stay", sorted(sdefs) == sorted(names) and all(is_stub(stripped, d) for d in sdefs.values()))
    check("strip: void functions and constructors get no return, the others return {}", "return {}" not in stripped[sdefs["UThing::Reset"]["start"]:sdefs["UThing::Reset"]["end"]]
          and "return {}" not in stripped[sdefs["UThing::UThing"]["start"]:sdefs["UThing::UThing"]["end"]]
          and "return {}" in stripped[sdefs["UThing::Add"]["start"]:sdefs["UThing::Add"]["end"]])
    check("strip: the helper, the includes, the macro and the comments are untouched", "int32 Helper() { return 2; }" in stripped and "// Adds A." in stripped
          and stripped.startswith('#include "Thing.h"\n#include "Other.h"\n#define TWICE(X)'))
    check("strip keeps the originals for the comparison", originals["UThing::Add"].startswith("bool UThing::Add(AActor* A)") and len(originals) == 5)

    req = {"features": [
        {"id": "base", "title": "Base", "gdd_section": "1", "in_demo": True, "core_loop": True, "depends_on": [],
         "contract": {"file": "Src/Thing.cpp", "headers": ["Src/Thing.h"], "functions": names, "judges": "Game.Thing"}},
        {"id": "user", "title": "User", "gdd_section": "1", "in_demo": True, "core_loop": True, "depends_on": ["base"],
         "contract": {"file": "Src/User.cpp", "headers": ["Src/User.h"], "functions": ["UUser::Go"], "judges": "Game.User"}},
        {"id": "idea", "title": "Idea", "gdd_section": "2", "in_demo": True, "core_loop": False, "depends_on": [], "contract": None},
        {"id": "broken", "title": "Broken", "gdd_section": "2", "in_demo": False, "core_loop": False, "depends_on": [],
         "contract": {"file": "Src/Thing.cpp", "headers": ["Src/Thing.h"], "functions": ["UThing::Fly"], "judges": "Game.Thing"}},
    ]}
    user_h = "class UUser { void Go(); };\n"
    user_cpp_stub = '#include "User.h"\n\nvoid UUser::Go()\n{\n\t// ' + GAP_MARK + '\n}\n'
    ws = SnapshotWorkspace({"Src/Thing.h": FIXTURE_H, "Src/Thing.cpp": stripped, "Src/User.h": user_h, "Src/User.cpp": user_cpp_stub})
    inv = scan_codebase(ws, ["Src"])
    gaps = detect_gaps(req["features"], inv, ws)
    check("gap pass: stubs count as missing", gaps["base"]["status"] == "gap" and len(gaps["base"]["missing"]) == 5 and gaps["user"]["status"] == "gap")
    check("gap pass: no contract and broken contract are told apart", gaps["idea"]["status"] == "no-contract" and gaps["broken"]["status"] == "contract-broken")
    full = SnapshotWorkspace({"Src/Thing.h": FIXTURE_H, "Src/Thing.cpp": FIXTURE_CPP})
    check("gap pass: the original code is met", detect_gaps(req["features"][:1], scan_codebase(full, ["Src"]), full)["base"]["status"] == "met")

    ranking = rank(req["features"], gaps)
    check("score: the feature others wait for comes first", ranking[0]["id"] == "base" and ranking[0]["writable"])
    check("score: a feature waiting for another is not writable yet", not [r for r in ranking if r["id"] == "user"][0]["writable"])
    check("score: features with no contract are scored but never written", any(r["id"] == "idea" and not r["writable"] for r in ranking))
    s, terms = priority_score(req["features"][0], req["features"], gaps)
    check("score: every point is explained by a term", s == sum(terms.values()) and terms["unblocks"] == 10 and terms["per_function"] == -10)

    reply = "\n".join(["=== BEGIN helpers ===", "static int32 Twice(int32 X) { return 2 * X; }", "=== END helpers ===",
                       *[f"=== BEGIN {q} ===\n" + originals[q] + f"\n=== END {q} ===" for q in names]])
    blocks, helpers, problems = parse_reply(reply, names)
    check("writer: a well-formed reply parses, helpers apart", not problems and len(blocks) == 5 and "Twice" in helpers)
    written = apply_reply(stripped, blocks, helpers)
    wdefs = [d for d in find_definitions(written) if d["qualname"] in names]
    check("writer: every stub is replaced, the helper is added once", len(wdefs) == 5 and not any(is_stub(written, d) for d in wdefs) and written.count("Twice") == 1)
    _, _, bad = parse_reply("=== BEGIN UThing::Add ===\nint32 Other() { return 1; }\n=== END UThing::Add ===", ["UThing::Add", "UThing::Count"])
    check("writer: a missing block or a wrong definition is reported", len(bad) == 2)

    out = "E:\\x\\Src\\Thing.cpp(12): error C2065: 'Foo': undeclared identifier\nE:\\x\\Other.cpp(3): error C1: no\nerror LNK2019: unresolved external symbol \"bool __cdecl UThing::Add(class AActor *)\"\n"
    check("build errors are sorted by feature", len(build_errors_for(out, req["features"][0])) == 2)
    tout = "Tests: 3 passed, 1 failed, 0 not run.\nFAIL Game.Thing.AddsOnce\n     Expected 1, got 2\n"
    check("test report: failures and their messages", failed_tests(tout) == {"Game.Thing.AddsOnce": ["Expected 1, got 2"]} and tests_summary(tout) == (3, 1))

    # The loop, with a scripted model and scripted build/test results.
    class FakeModel:
        def __init__(self, replies):
            self.replies = list(replies)
            self.prompts = []
            self.cost = 0.0

        def __call__(self, step, model, system, prompt):
            self.prompts.append((step, prompt))
            return self.replies.pop(0)

    class FakeTools:
        def __init__(self, builds, tests):
            self.builds, self.tests_ = list(builds), list(tests)
            self.calls = []

        def build(self, step):
            self.calls.append(step)
            return self.builds.pop(0)

        def test(self, step, filters):
            self.calls.append(step)
            return self.tests_.pop(0)

    good_user = "=== BEGIN UUser::Go ===\nvoid UUser::Go()\n{\n}\n=== END UUser::Go ==="
    loop_req = {"features": req["features"][:3], "scan_roots": ["Src"], "gdd": "GDD.md", "canon": "canon.md"}

    def fresh():
        return SnapshotWorkspace({"Src/Thing.h": FIXTURE_H, "Src/Thing.cpp": stripped, "Src/User.h": user_h, "Src/User.cpp": user_cpp_stub,
                                  "GDD.md": "## 1\nRules.\n## 2\nMore.\n", "canon.md": "- rule\n"})

    model = FakeModel([reply, good_user])
    tools = FakeTools([(True, "BUILD OK"), (True, "BUILD OK")], [(True, "Tests: 9 passed, 0 failed, 0 not run.")])
    j = Agent(loop_req, fresh(), model, tools, Recorder(tempfile.mkdtemp()), log=lambda m: None).run()
    check("loop: writes base, re-scans, writes user, then the tests judge: DONE", j["result"]["status"] == "DONE"
          and [i.get("chosen") for i in j["iterations"]] == ["base", "user", None] and j["result"]["written"] == ["base", "user"])
    check("loop: features with no contract are left for the designer", [x["id"] for x in j["result"]["left_for_the_designer"]] == ["idea"])

    bad_build = "E:\\x\\Src\\User.cpp(4): error C2065: 'Bar': undeclared identifier"
    model = FakeModel([reply, good_user, good_user])
    tools = FakeTools([(True, "BUILD OK"), (False, bad_build), (True, "BUILD OK")], [(True, "Tests: 9 passed, 0 failed, 0 not run.")])
    j = Agent(loop_req, fresh(), model, tools, Recorder(tempfile.mkdtemp()), log=lambda m: None).run()
    check("loop: a build error goes back to the model with the error, then passes", j["result"]["status"] == "DONE" and "Bar" in model.prompts[2][1])

    model = FakeModel([reply, good_user] + [good_user] * 4)
    tools = FakeTools([(True, "BUILD OK")] + [(False, bad_build)] * 5, [])
    j = Agent(loop_req, fresh(), model, tools, Recorder(tempfile.mkdtemp()), log=lambda m: None).run()
    check("loop: 3 failed repairs on the same feature stop the run for the designer", j["result"]["status"] == "NEEDS_DESIGNER" and j["result"]["feature"] == "user")

    fail = "Tests: 8 passed, 1 failed, 0 not run.\nFAIL Game.User.GoesOut\n     Expected it to go\n"
    model = FakeModel([reply, good_user, good_user])
    tools = FakeTools([(True, "BUILD OK"), (True, "BUILD OK"), (True, "BUILD OK")], [(False, fail), (True, "Tests: 9 passed, 0 failed, 0 not run.")])
    j = Agent(loop_req, fresh(), model, tools, Recorder(tempfile.mkdtemp()), log=lambda m: None).run()
    check("loop: a failing test goes to the feature it judges, with its messages, then passes", j["result"]["status"] == "DONE"
          and "Expected it to go" in model.prompts[2][1] and model.prompts[2][0].endswith("_user_repair"))
    check("the model never sees a test's source", all("IMPLEMENT_SIMPLE_AUTOMATION_TEST" not in p for _, p in model.prompts))

    model = FakeModel([reply, "I need a name I was not shown.\n=== NEED Thing.h ===", good_user])
    tools = FakeTools([(True, "BUILD OK"), (True, "BUILD OK")], [(True, "Tests: 9 passed, 0 failed, 0 not run.")])
    j = Agent(loop_req, fresh(), model, tools, Recorder(tempfile.mkdtemp()), log=lambda m: None).run()
    check("context: a file the model asks for is found in the scan and sent with the same task", j["result"]["status"] == "DONE"
          and model.prompts[2][0].endswith("_context1") and "## File you asked for: Src/Thing.h" in model.prompts[2][1])

    fail_thing = "Tests: 8 passed, 1 failed, 0 not run.\nFAIL Game.Thing.Counts\n     Expected 1\n"
    model = FakeModel([reply, good_user, "=== UNCHANGED ===", good_user])
    tools = FakeTools([(True, "BUILD OK")] * 3, [(False, fail_thing), (True, "Tests: 9 passed, 0 failed, 0 not run.")])
    ws_u = fresh()
    j = Agent(loop_req, ws_u, model, tools, Recorder(tempfile.mkdtemp()), log=lambda m: None).run()
    check("repair: a model that says its code is not the cause leaves the file as it is", j["result"]["status"] == "DONE"
          and apply_reply(stripped, blocks, helpers) == ws_u.read("Src/Thing.cpp"))

    passed = sum(results)
    print(f"\n{passed}/{len(results)} self-tests passed")
    return passed == len(results)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--plan", action="store_true")
    mode.add_argument("--strip")
    mode.add_argument("--live", action="store_true")
    mode.add_argument("--replay", nargs="?", const="", default=None)
    mode.add_argument("--self-test", action="store_true")
    parser.add_argument("--repo", default=str(HERE.parent), help="the Dark Touch repository (default: the folder above)")
    args = parser.parse_args()
    if args.self_test:
        sys.exit(0 if self_test() else 1)
    if args.plan:
        cmd_plan(args.repo)
    elif args.strip:
        cmd_strip(args.repo, [s.strip() for s in args.strip.split(",") if s.strip()])
    elif args.live:
        cmd_live(args.repo)
    elif args.replay is not None:
        cmd_replay(args.replay or None)


if __name__ == "__main__":
    main()
