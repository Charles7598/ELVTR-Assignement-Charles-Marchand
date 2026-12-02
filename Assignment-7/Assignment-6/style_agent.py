#!/usr/bin/env python3
"""Style Guide Agent for Dark Touch (Assignment 6).

A self-correcting loop, with no human in it:

    GENERATOR  ->  draft
    EVALUATOR  ->  a score (0-10) and a reason for every rule of style-guide.md
                   ([auto] rules scored by Python, the others by a separate Claude call)
    REFINER    ->  fixes only the rules that scored below 9, then back to the EVALUATOR

It stops when the weighted score reaches 90/100 with no applicable rule below 7 (ACCEPTED), or after 5 refinement
rounds with the best version kept (BEST_EFFORT). It never asks the designer anything.

  python style_agent.py --live                  the full loop with Claude (a logged-in Claude Code CLI, `claude -p`)
  python style_agent.py --replay [RUN]          the same loop on a recorded run: no login, no key
  python style_agent.py --self-test             the rule checks and the loop, with a scripted model
  python style_agent.py --check FILE.json       scores one file with the [auto] rules only

Python 3.9+, standard library only.
"""
import argparse
import datetime
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent
SOURCES = HERE / "sources"          # copies of every document the agent reads (refreshed by --live)
RUNS = HERE / "runs"
OUTPUTS = HERE / "outputs"
GUIDE = HERE / "style-guide.md"

THRESHOLD = 90                      # weighted score out of 100
FLOOR = 7                           # no applicable rule below this
FLAG_BELOW = 9                      # a rule under this goes to the Refiner
MAX_ROUNDS = 5                      # refinement rounds
EVALUATOR_MODEL = "opus"

# Each live run found holes in the agent itself; each fix is tied to the version that brought it, and the version is
# written in the run's journal, so --replay of an older run behaves exactly as that run did.
#   1  run 1 (20261122-190633)
#   2  possessives ("Tank's") are not inventions; the Refiner gets the 200 names when CHR-10 fails     (run 2)
#   3  a tooltip's own spell counts for its numbers; "energy" is banned only as a resource ("20 energy",
#      "energy bar"), since the arm is "swirling spectral energy"; the Evaluator gets canon.md for the decided facts
VERSION = 3
_version = [VERSION]


def since(v):
    return _version[0] >= v

SOURCE_FILES = [
    "Agentic Documentation/canon.md", "Agentic Documentation/art-direction.md", "Agentic Documentation/lore.md",
    "Agentic Documentation/GDD-full.md", "Agentic Documentation/open-questions.md",
    "Agentic Documentation/audio-and-music.md", "Agentic Documentation/ui/ui_spec.md",
    "Agentic Documentation/ui/cast-bar-spec.md", "Agentic Documentation/data/mob-names.csv", "HANDOFF.md",
    ".claude/agents/game-director.md", ".claude/agents/ui-designer.md",
]

SPELLS = ["Deathbolt", "Unholy Impale", "Splinters", "Raw Nova", "Grasp", "Swap", "Frenzy", "Hunger", "Rot",
          "Power of Below", "Raise", "Reap"]
RETIRED = ["Death Nova", "Death Trap", "Flying Filthy Dagger"]
ROSTER = ["Guard", "Mage", "Rogue", "Tank", "Blademaster", "Berserker"]

# --------------------------------------------------------------------------------------------------------------------
# What the loop writes. The brief gives the Generator the GDD sections the task touches, not the rule list:
# the style guide belongs to the Evaluator.
# --------------------------------------------------------------------------------------------------------------------

TARGETS = {
    "A_spell_tooltips": {
        "title": "Tooltips for the 12 spells",
        "agent": ".claude/agents/ui-designer.md",
        "required": [s.lower().replace(" ", "_") for s in SPELLS],
        "task": "Write the in-game tooltip of each of the 12 spells, in English. For each spell: its exact name, a "
                "short cast line (Instant, or the cast time; cooldown or charges when it has one), and a description "
                "of 1-3 sentences saying what the player sees and what it does, with its numbers.",
        "format": '{"items": [{"id": "deathbolt", "name": "Deathbolt", "cast": "...", "text": "..."}, ...]}  '
                  "(ids: the spell name in lower case, spaces as underscores)",
        "ranges": [("Agentic Documentation/GDD-full.md", 85, 181), ("Agentic Documentation/GDD-full.md", 182, 202),
                   ("Agentic Documentation/GDD-full.md", 391, 396)],
    },
    "B_bestiary": {
        "title": "Bestiary entries for the 6 roster types",
        "agent": ".claude/agents/game-director.md",
        "required": [r.lower() for r in ROSTER],
        "task": "Write the bestiary entry of each of the 6 soldier types, in English: who they are and how they look "
                "and fight as a living enemy (2-3 sentences), then how they look and fight once raised into the "
                "player's army (2-3 sentences), and one example name as it would show on a corpse widget.",
        "format": '{"items": [{"id": "guard", "type": "Guard", "people": "...", "enemy": "...", "raised": "...", '
                  '"example_name": "..."}, ...]}',
        "ranges": [("Agentic Documentation/GDD-full.md", 73, 83), ("Agentic Documentation/GDD-full.md", 238, 296),
                   ("Agentic Documentation/GDD-full.md", 317, 324), ("Agentic Documentation/GDD-full.md", 382, 404),
                   ("Agentic Documentation/lore.md", 1, 30)],
    },
    "D_loading_tips": {
        "title": "10 loading-screen tips",
        "agent": ".claude/agents/game-director.md",
        "required": [f"tip_{i:02d}" for i in range(1, 11)],
        "task": "Write 10 loading-screen tips, in English, one or two sentences each. Each teaches one rule of the "
                "game a new player needs, in the game's own words.",
        "format": '{"items": [{"id": "tip_01", "text": "..."}, ...]}',
        "ranges": [("Agentic Documentation/GDD-full.md", 37, 71), ("Agentic Documentation/GDD-full.md", 85, 143),
                   ("Agentic Documentation/GDD-full.md", 182, 237), ("Agentic Documentation/GDD-full.md", 334, 372)],
    },
    "S_seed_control": {
        "title": "Control: a generic draft written without the guide",
        "agent": ".claude/agents/game-director.md",
        "required": ["tooltip_nova", "tooltip_bolt", "beast_guard", "tip_shop"],
        "seed": "inputs/seed_generic.json",   # not generated: a deliberately generic draft, to prove the Refiner
        "task": "Two tooltips, one bestiary entry and one loading-screen tip, in English.",
        "format": '{"items": [{"id": "...", "text": "..."}, ...]}',
        "ranges": [],
    },
}

# --------------------------------------------------------------------------------------------------------------------
# Documents: the style guide, its citations, the lexicon.
# --------------------------------------------------------------------------------------------------------------------

def read_source(rel):
    path = SOURCES / rel
    return path.read_bytes().decode("utf-8-sig").replace("\r\n", "\n") if path.exists() else None


def load_guide(text=None):
    text = text if text is not None else GUIDE.read_text(encoding="utf-8")
    rules = []
    for line in text.split("\n"):
        m = re.match(r"^\| ([A-Z]{2,3}-\d{2})( \[([^\]]+)\])? \| (.+) \| ([123]) \| (.+) \|$", line)
        if not m:
            continue
        tag = (m.group(3) or "").strip()
        kind = "both" if "judged" in tag else ("auto" if tag == "auto" else "judged")
        rules.append({"id": m.group(1), "kind": kind, "rule": m.group(4).strip(), "weight": int(m.group(5)),
                      "sources": m.group(6).strip()})
    return rules


def citations(sources):
    """`AD/canon.md:72`, `:35` (same file), `AD/art-direction.md:66-72` -> [(file, first, last)]."""
    out, current = [], None
    for ref in re.findall(r"`([^`]+)`", sources):
        m = re.match(r"^(?:(.+?))?:(\d+)(?:-(\d+))?$", ref)
        if not m:
            continue
        name = m.group(1)
        if name:
            current = name.replace("AD/", "Agentic Documentation/", 1) if name.startswith("AD/") else name
        if current:
            first = int(m.group(2))
            out.append((current, first, int(m.group(3) or first)))
    return out


def cited_text(rule):
    parts = []
    for rel, first, last in citations(rule["sources"]):
        text = read_source(rel)
        if text is None:
            parts.append(f"{rel}:{first}: (not copied into sources/)")
            continue
        lines = text.split("\n")
        for n in range(first, min(last, len(lines)) + 1):
            parts.append(f"{rel}:{n}: {lines[n - 1].strip()}")
    return "\n".join(parts)


def excerpt(rel, first, last):
    lines = (read_source(rel) or "").split("\n")
    return "\n".join(f"{n}: {lines[n - 1]}" for n in range(first, min(last, len(lines)) + 1))


def mob_names():
    text = read_source("Agentic Documentation/data/mob-names.csv") or ""
    return {row.split(",")[1].strip() for row in text.split("\n")[1:] if row.count(",") >= 2}


def lexicon():
    words = set()
    for rel in SOURCE_FILES:
        words |= {w.lower() for w in re.findall(r"[A-Za-z][A-Za-z'’]*", read_source(rel) or "")}
    words |= {w.lower() for w in re.findall(r"[A-Za-z][A-Za-z'’]*", GUIDE.read_text(encoding="utf-8"))}
    return words


def documented_hex():
    found = set()
    for rel in ("Agentic Documentation/art-direction.md", "Agentic Documentation/ui/ui_spec.md",
                "Agentic Documentation/ui/cast-bar-spec.md", "Agentic Documentation/canon.md"):
        found |= {h.upper() for h in re.findall(r"#[0-9A-Fa-f]{6}\b", read_source(rel) or "")}
    return found

# --------------------------------------------------------------------------------------------------------------------
# The [auto] rules: deterministic, no model. Each returns {"score": 0-10 or None (N/A), "reason", "items"}.
# --------------------------------------------------------------------------------------------------------------------

def item_text(item):
    return " ".join(str(v) for k, v in item.items() if k != "id" and isinstance(v, (str, int, float)))


def hits(items, pattern, flags=re.I):
    out = []
    for it in items:
        for m in re.finditer(pattern, item_text(it), flags):
            out.append((it.get("id", "?"), m.group(0)))
    return out


def verdict(score, reason, found=()):
    return {"score": score, "reason": reason, "items": sorted({i for i, _ in found})}


def quote(found, limit=6):
    return "; ".join(f"{i}: \"{w}\"" for i, w in found[:limit]) + (" ..." if len(found) > limit else "")


def check_hex(items, ctx):
    found = hits(items, r"#[0-9A-Fa-f]{6}\b", 0)
    if not found:
        return verdict(None, "no hex colour in the text")
    bad = [(i, w) for i, w in found if w.upper() not in ctx["hex"]]
    if not bad:
        return verdict(10, f"{len(found)} hex colour(s), all from the documented tables")
    return verdict(max(0, 10 - 5 * len(bad)), "hex colour(s) found in no palette table: " + quote(bad), bad)


def check_names(items, ctx):
    bad = []
    for it in items:
        name = str(it.get("example_name", "")).strip()
        if name and name not in ctx["names"]:
            bad.append((it.get("id", "?"), name))
    unknown = []
    for it in items:
        for key, value in it.items():
            if key in ("id", "example_name", "name", "type") or not isinstance(value, str):
                continue
            for m in re.finditer(r"[A-Z][a-z]+(?:['’][a-z]+)?", value):
                before = value[:m.start()].rstrip()
                if not before or before[-1] in ".!?:;\"“(—–-" or (m.start() > 0 and value[m.start() - 1].isalpha()):
                    continue
                word = re.sub(r"['’]s$", "", m.group(0)) if since(2) else m.group(0)     # "Tank's" is the Tank
                if word.lower() not in ctx["lexicon"] and word not in ctx["names"]:
                    unknown.append((it.get("id", "?"), word))
    found = bad + unknown
    if not found:
        return verdict(10, "every name is from the 200-name list; no unknown proper noun in the text")
    parts = []
    if bad:
        parts.append("names not in data/mob-names.csv: " + quote(bad))
    if unknown:
        parts.append("proper nouns found in no game document (possible inventions): " + quote(unknown))
    return verdict(max(0, 10 - 3 * len(found)), "; ".join(parts), found)


def check_celardor(items, ctx):
    found = hits(items, r"cel.?ardor")
    if not found:
        return verdict(None, "the world is not named")
    bad = [(i, w) for i, w in found if w not in ("Cel'ardor", "Cel’ardor")]
    return verdict(0 if bad else 10, ("misspelled: " + quote(bad)) if bad else "spelled Cel'ardor", bad)


def check_no_currency(items, ctx):
    found = hits(items, r"\b(shops?|merchants?|vendors?|coins?|currency|buy|buying|bought|sell|selling|purchase\w*)\b"
                        r"|\b(earn|spend|pay|loot|collect|gain)\w*\s+(\w+\s+)?gold\b"
                        r"|\b(equip|drop|find|loot|wear)\w*\s+(\w+\s+){0,2}armou?r\b")
    if not found:
        return verdict(10, "no shop, coin, buying or armour gear")
    return verdict(max(0, 10 - 4 * len(found)), "currency or armour gear, which the game has none of: " + quote(found), found)


def check_spell_names(items, ctx):
    retired = hits(items, r"\b(" + "|".join(RETIRED) + r")\b")
    wrong = []
    for name in ("Deathbolt", "Unholy Impale", "Raw Nova", "Power of Below"):
        loose = r"\b" + r"[\s-]*".join(re.escape(part) for part in re.findall(r"[A-Za-z]+", name.replace("Deathbolt", "Death bolt"))) + r"\b"
        for i, w in hits(items, loose):
            if w != name:
                wrong.append((i, w))
    found = retired + wrong
    mentioned = hits(items, r"\b(" + "|".join(SPELLS) + r")\b", 0)
    if not found and not mentioned:
        return verdict(None, "no spell named")
    if not found:
        return verdict(10, "every spell name is final and spelled exactly")
    score = 0 if retired else max(0, 10 - 3 * len(wrong))
    reason = []
    if retired:
        reason.append("retired names: " + quote(retired))
    if wrong:
        reason.append("misspelled names: " + quote(wrong))
    return verdict(score, "; ".join(reason), found)


# Canon numbers (canon.md lines 25-100). A number with a unit next to a spell's name must be one of that spell's.
UNIT = r"(\d+(?:[.,]\d+)?)\s*(seconds?|secs?|s\b|metres?|meters?|m\b|%|°|degrees?|souls?\b|spirit\b|hp\b|charges?\b)"
GLOBAL_NUMBERS = {"1 s", "0.5 s", "1.5 s", "6 soul", "3 soul", "1 soul", "100 spirit", "20 spirit", "380 spirit",
                  "50 spirit", "5 spirit", "60 %", "4 m", "20 m", "30 m", "50 m", "8 m", "10 s", "2 s", "1.25 %"}
SPELL_NUMBERS = {
    "Deathbolt": {"1.5 s", "1 soul", "1 s", "0.75 s"},
    "Unholy Impale": {"2 s", "3 soul", "10 s", "1 s"},
    "Splinters": {"30 °", "2 charge", "5 s", "3 s", "40 m", "1 soul", "2 soul", "10 %", "5 %", "1 %"},
    "Raw Nova": {"2 s", "3 soul", "1 s"},
    "Grasp": {"4 s"},
    "Swap": {"30 m", "15 s", "0.4 s"},
    "Frenzy": {"10 s", "60 s", "30 %"},
    "Hunger": {"10 s", "30 m", "30 %", "40 %", "50 %", "60 %"},
    "Rot": {"1 s", "10 s", "40 m", "6 °", "1 m", "10 %", "1 %", "0 soul"},
    "Power of Below": {"15 s", "120 s", "0.75 s", "3 s"},
    "Raise": {"2 s", "8 m", "50 spirit", "75 spirit", "110 spirit", "150 spirit", "10 spirit", "20 spirit",
              "180 spirit", "60 %"},
    "Reap": {"5 spirit", "20 %", "2 s", "10 s", "8 m", "1 %", "0.5 s"},
}
ALL_NUMBERS = set(GLOBAL_NUMBERS).union(*SPELL_NUMBERS.values())


def norm_number(value, unit):
    value = value.replace(",", ".")
    value = value[:-2] if value.endswith(".0") else value
    unit = unit.lower()
    unit = ("s" if unit.startswith("s") and not unit.startswith("so") and not unit.startswith("sp") else
            "m" if unit.startswith("m") else "°" if unit in ("°",) or unit.startswith("deg") else
            "soul" if unit.startswith("soul") else "spirit" if unit.startswith("spirit") else
            "charge" if unit.startswith("charge") else unit)
    return f"{value} {unit}"


def check_numbers(items, ctx):
    bad, seen = [], 0
    for it in items:
        for sentence in re.split(r"(?<=[.!?;])\s+", item_text(it)):
            named = [s for s in SPELLS if re.search(r"\b" + re.escape(s) + r"\b", sentence)]
            if since(3) and it.get("name") in SPELLS and it["name"] not in named:
                named.append(it["name"])          # a tooltip's numbers are its own spell's
            allowed = set(GLOBAL_NUMBERS).union(*(SPELL_NUMBERS[s] for s in named)) if named else ALL_NUMBERS
            for m in re.finditer(UNIT, sentence, re.I):
                seen += 1
                token = norm_number(m.group(1), m.group(2))
                if token not in allowed:
                    bad.append((it.get("id", "?"), m.group(0) + (f" (with {', '.join(named)})" if named else "")))
    if not seen:
        return verdict(None, "no number with a unit")
    if not bad:
        return verdict(10, f"{seen} number(s), all match canon.md")
    return verdict(max(0, 10 - 4 * len(bad)), "numbers that are not the canon's: " + quote(bad), bad)


def check_rank_level(items, ctx):
    bad = []
    for it in items:
        text = item_text(it)
        for m in re.finditer(r"\blevels?\b", text, re.I):
            window = text[max(0, m.start() - 40):m.end() + 40]
            if re.search(r"\b(Shadow|Asset|Ace|General|rank|grade|soldier's|elite)\b", window) and not re.search(r"\bplayer\b|\byour\b|\bhis\b", window, re.I):
                bad.append((it.get("id", "?"), window.strip()))
    wrong_rank = hits(items, r"\b(S|A|B)[- ]rank\b|\brank (S|A|B)\b", 0)
    on_unit = hits(items, r"\blevel[- ]?\d+\s+(\w+\s+)?(" + "|".join(ROSTER) + r"|soldiers?|enem(y|ies)|mobs?|corpses?|elites?)\b")
    found = bad + wrong_rank + on_unit
    if not found:
        return verdict(10, "ranks are Shadow, Asset, Ace, General; 'level' is only the player's")
    return verdict(max(0, 10 - 4 * len(found)), "'level' or a letter used for a rank: " + quote(found), found)


def check_resources(items, ctx):
    energy = r"\d+\s+energy|energy (bar|points?|cost|meter)" if since(3) else "energy"
    found = hits(items, r"\b(mana|stamina|" + energy + r"|rage (bar|meter)|essence points?|gold coins?)\b")
    if not found:
        return verdict(10, "only Spirit, Souls and HP as resources")
    return verdict(max(0, 10 - 4 * len(found)), "resources the game does not have: " + quote(found), found)


ANCHORS = SPELLS + ["Cel'ardor", "Cel’ardor", "Shadow", "Asset", "Ace", "General", "Spirit", "Souls", "Soul", "cyan",
                    "dragonkin", "bull warrior", "Chosen", "the arm", "spectral arm", "cursed arm", "half-dragonkin"] + ROSTER


def check_specificity(items, ctx):
    weak = []
    for it in items:
        text = item_text(it)
        found = {a.lower() for a in ANCHORS if re.search(r"\b" + re.escape(a) + r"\b", text, re.I if a.islower() else 0)}
        if len(found) < 3:
            weak.append((it.get("id", "?"), f"{len(found)} anchor(s)"))
    if not items:
        return verdict(0, "no items")
    score = round(10 * (len(items) - len(weak)) / len(items))
    if not weak:
        return verdict(10, "every entry has at least 3 anchors only Dark Touch has")
    return verdict(score, "entries with fewer than 3 Dark Touch anchors: " + quote(weak), weak)


AUTO_CHECKS = {"PAL-12": check_hex, "CHR-10": check_names, "SET-01": check_celardor, "SET-05": check_no_currency,
               "SPL-01": check_spell_names, "SPL-12": check_numbers, "NAM-01": check_rank_level,
               "NAM-03": check_resources, "TON-03": check_specificity}


def check_format(items, required):
    ids = [str(it.get("id", "")) for it in items]
    missing = [r for r in required if r not in ids]
    extra = [i for i in ids if i not in required]
    if not missing and not extra:
        return verdict(10, f"all {len(required)} entries present")
    return verdict(0 if missing else 7, f"missing entries: {missing}; unexpected: {extra}", [(i, i) for i in missing + extra])


def make_context():
    return {"hex": documented_hex(), "names": mob_names(), "lexicon": lexicon()}

# --------------------------------------------------------------------------------------------------------------------
# Scoring.
# --------------------------------------------------------------------------------------------------------------------

def combine(rules, items, required, judged, ctx):
    """judged: {rule id: {"score", "reason", "items"}} from the Evaluator model. Returns the scorecard."""
    card = [{"id": "FMT-00", "kind": "auto", "weight": 3, **check_format(items, required)}]
    for rule in rules:
        entry = {"id": rule["id"], "kind": rule["kind"], "weight": rule["weight"]}
        auto = AUTO_CHECKS[rule["id"]](items, ctx) if rule["kind"] in ("auto", "both") and rule["id"] in AUTO_CHECKS else None
        model = judged.get(rule["id"]) if rule["kind"] in ("judged", "both") else None
        if rule["kind"] == "auto":
            entry.update(auto or verdict(None, "no auto check"))
        elif rule["kind"] == "judged":
            entry.update(model or verdict(None, "the Evaluator did not score it"))
        else:
            scored = [v for v in (auto, model) if v and v["score"] is not None]
            if not scored:
                entry.update(verdict(None, "N/A"))
            else:
                low = min(scored, key=lambda v: v["score"])
                entry.update({"score": low["score"],
                              "reason": " | ".join(f"{name}: {v['reason']}" for name, v in (("auto", auto), ("judged", model)) if v),
                              "items": sorted(set().union(*(v["items"] for v in scored)))})
        card.append(entry)
    return card


def total(card):
    scored = [e for e in card if e["score"] is not None]
    weight = sum(e["weight"] for e in scored)
    return round(10 * sum(e["weight"] * e["score"] for e in scored) / weight, 1) if weight else 0.0


def passes(card):
    return total(card) >= THRESHOLD and all(e["score"] >= FLOOR for e in card if e["score"] is not None)


def flagged(card):
    return sorted((e for e in card if e["score"] is not None and e["score"] < FLAG_BELOW),
                  key=lambda e: (e["score"], -e["weight"], e["id"]))

# --------------------------------------------------------------------------------------------------------------------
# The three roles: prompts and reply parsing.
# --------------------------------------------------------------------------------------------------------------------

def agent_prompt(agent_file):
    text = read_source(agent_file) or ""
    body = re.sub(r"^---.*?---\s*", "", text, flags=re.S).strip()
    model = re.search(r"^model:\s*(\S+)", text, re.M)
    model = model.group(1) if model else "sonnet"
    return ("sonnet" if model == "inherit" else model), body


def generator_call(target):
    model, body = agent_prompt(target["agent"])
    system = body + "\n\n## This task (Assignment 6, Generator)\nYou write game text for Dark Touch from the GDD sections you are given. " \
                    "You have no tools. Reply with the JSON only, in a ```json block."
    sources = "\n\n".join(f"### {rel}, lines {a}-{b}\n{excerpt(rel, a, b)}" for rel, a, b in target["ranges"])
    prompt = f"# Task\n{target['task']}\n\n# Reply format\n{target['format']}\n\n# GDD sections\n{sources}\n"
    return model, system, prompt


EVALUATOR_SYSTEM = """You are the Evaluator of the Dark Touch Style Guide Agent. You did not write the text and you do
not fix it. You score it against the style guide: every rule gets a score from 0 to 10 and a reason.

Scoring:
- 10: the rule is fully respected wherever the text touches it.
- 7-9: respected, with a weak or vague spot (say which).
- 4-6: partly broken (quote the words).
- 0-3: broken, or the text contradicts the rule (quote the words).
- null: the text does not touch this rule at all (N/A). Do not give 10 to a rule the text never touches.
A rule about looks applies only where the text describes a look. Never reward a text for what it leaves out, except for
the prohibitions (SET-03, SET-04), which apply to every text: inventing or settling what is open scores 0.
Each rule comes with its source lines from the game's documents. What those lines state is decided, not open: a text
that repeats a decided fact (for example the talismans' 2 slots and where they are found) does not break SET-04.
The reason quotes the offending words and names the entries (their ids). Keep each reason to one or two sentences.
Reply with JSON only, in a ```json block:
{"scores": [{"id": "PAL-01", "score": 8, "reason": "...", "items": ["deathbolt"]}, ...]}
Score every rule you are given, in the order given."""


def evaluator_call(rules, items):
    judged = [r for r in rules if r["kind"] in ("judged", "both")]
    listing = "\n\n".join(f"- {r['id']} (weight {r['weight']}): {r['rule']}\n  Source lines:\n"
                          + "\n".join("    " + line for line in cited_text(r).split("\n")) for r in judged)
    prompt = f"# Style guide rules to score ({len(judged)})\n{listing}\n\n# The text to score\n```json\n" \
             f"{json.dumps({'items': items}, ensure_ascii=False, indent=1)}\n```\n"
    if since(3):
        prompt += ("\n# Decided facts: canon.md, the designer's validated facts. Anything stated here is decided, not open "
                   "(SET-04), and is not an invention.\n" + (read_source("Agentic Documentation/canon.md") or ""))
    return EVALUATOR_MODEL, EVALUATOR_SYSTEM, prompt


def refiner_call(target, rules, items, card, note):
    model, body = agent_prompt(target["agent"])
    system = body + """

## This task (Assignment 6, Refiner)
An Evaluator scored a draft against the Dark Touch style guide. You fix the rules it flagged, and only those: change the
entries named in each flag, keep every other entry and every unflagged sentence exactly as it is, keep all the ids. Use
the cited source lines as the truth: when they disagree with the draft, the source wins. Never invent what the sources
leave open (the dark entity, the war, factions, abilities still to define): remove it instead. You have no tools and
nobody to ask. Reply with JSON only, in a ```json block:
{"items": [...all entries...], "changes": [{"item": "id", "rule": "RULE-ID", "what": "one line"}]}"""
    by_id = {r["id"]: r for r in rules}
    blocks = []
    for e in flagged(card):
        rule = by_id.get(e["id"], {"rule": "Every required entry is present, with its id.", "sources": ""})
        blocks.append(f"## {e['id']} — score {e['score']}/10 (weight {e['weight']})\nRule: {rule['rule']}\n"
                      f"Reason: {e['reason']}\nEntries: {', '.join(e['items']) or '(all)'}\n"
                      f"Sources:\n{cited_text(rule) if rule.get('sources') else '-'}"
                      + (f"\nThe 200 names allowed (data/mob-names.csv): {', '.join(sorted(mob_names()))}" if e["id"] == "CHR-10" and since(2) else ""))
    prompt = (f"# Task of the text\n{target['task']}\nRequired ids: {', '.join(target['required'])}\n\n"
              + (f"# Note from the loop\n{note}\n\n" if note else "")
              + "# Flagged rules\n" + "\n\n".join(blocks)
              + f"\n\n# The draft\n```json\n{json.dumps({'items': items}, ensure_ascii=False, indent=1)}\n```\n")
    return model, system, prompt


def parse_json(reply):
    m = re.search(r"```json\s*(.*?)```", reply, re.S)
    text = m.group(1) if m else reply[reply.find("{"):reply.rfind("}") + 1]
    return json.loads(text)


def parse_scores(reply, rules):
    data = parse_json(reply)
    wanted = {r["id"] for r in rules if r["kind"] in ("judged", "both")}
    out = {}
    for s in data.get("scores", []):
        if s.get("id") in wanted:
            score = s.get("score")
            score = None if score is None else max(0, min(10, int(round(float(score)))))
            out[s["id"]] = {"score": score, "reason": str(s.get("reason", "")).strip(),
                            "items": [str(i) for i in s.get("items", []) or []]}
    missing = sorted(wanted - set(out))
    if missing:
        raise ValueError(f"the Evaluator did not score {missing}")
    return out

# --------------------------------------------------------------------------------------------------------------------
# Models: live (recorded) or replayed.
# --------------------------------------------------------------------------------------------------------------------

class LiveModel:
    def __init__(self, folder):
        self.claude = shutil.which("claude")
        if not self.claude:
            sys.exit("The `claude` CLI was not found. Install Claude Code and log in, or run with --replay.")
        self.folder = Path(folder) / "recordings"
        self.cost = 0.0

    def __call__(self, step, model, system, prompt):
        # Outside the repository, so the project's hooks and CLAUDE.md never run; no tools: text in, text out.
        with tempfile.TemporaryDirectory() as work:
            system_file = Path(work) / "system.md"
            system_file.write_text(system, encoding="utf-8")
            command = [self.claude, "-p", "--model", model, "--tools", "", "--strict-mcp-config", "--no-session-persistence",
                       "--output-format", "json", "--system-prompt-file", str(system_file)]
            last = ""
            for _ in range(2):
                result = subprocess.run(command, input=prompt, capture_output=True, text=True, encoding="utf-8", cwd=work, timeout=1800)
                if result.returncode == 0:
                    reply = json.loads(result.stdout)
                    if not reply.get("is_error"):
                        self.cost += float(reply.get("total_cost_usd") or 0)
                        self.folder.mkdir(parents=True, exist_ok=True)
                        (self.folder / f"{step}.request.md").write_text(
                            f"# Request: {step}\n\nModel: {model}\n\n## System prompt\n\n{system}\n\n## Message\n\n{prompt}\n", encoding="utf-8")
                        (self.folder / f"{step}.reply.txt").write_text(reply["result"], encoding="utf-8")
                        (self.folder / f"{step}.meta.json").write_text(json.dumps(
                            {"model": model, "cost_usd": reply.get("total_cost_usd"), "duration_ms": reply.get("duration_ms"),
                             "usage": reply.get("usage"), "model_usage": reply.get("modelUsage")}, indent=2), encoding="utf-8")
                        return reply["result"]
                    last = str(reply.get("result"))
                else:
                    last = (result.stderr or result.stdout)[-800:]
            raise RuntimeError(f"{step}: the claude CLI failed twice: {last}")


class ReplayModel:
    def __init__(self, folder):
        self.folder = Path(folder) / "recordings"
        self.cost = 0.0

    def __call__(self, step, model, system, prompt):
        path = self.folder / f"{step}.reply.txt"
        if not path.exists():
            raise RuntimeError(f"no recording for {step}: the replay took another path than the live run")
        return path.read_text(encoding="utf-8")

# --------------------------------------------------------------------------------------------------------------------
# The loop.
# --------------------------------------------------------------------------------------------------------------------

def changed_ids(old, new):
    a = {str(i.get("id")): i for i in old}
    return sorted(k for k, v in ((str(i.get("id")), i) for i in new) if a.get(k) != v)


class Loop:
    def __init__(self, model, rules, ctx, log=print):
        self.model, self.rules, self.ctx, self.log = model, rules, ctx, log

    def evaluate(self, name, n, target, items):
        model, system, prompt = evaluator_call(self.rules, items)
        reply = self.model(f"{name}_{n:02d}_evaluate", model, system, prompt)
        try:
            judged = parse_scores(reply, self.rules)
        except (ValueError, json.JSONDecodeError) as error:
            reply = self.model(f"{name}_{n:02d}_evaluate_retry", model, system,
                               prompt + f"\n\nYour previous reply could not be used ({error}). Score every rule, JSON only.")
            judged = parse_scores(reply, self.rules)
        return combine(self.rules, items, target["required"], judged, self.ctx)

    def run(self, name, target):
        rounds = []
        if target.get("seed"):
            items = json.loads((HERE / target["seed"]).read_text(encoding="utf-8"))["items"]
            source = "seed (hand-written control, not generated)"
        else:
            model, system, prompt = generator_call(target)
            items = parse_json(self.model(f"{name}_00_generate", model, system, prompt))["items"]
            source = "generator"
        card = self.evaluate(name, 0, target, items)
        rounds.append({"round": 0, "from": source, "items": items, "score": total(card), "card": card,
                       "decision": "accepted" if passes(card) else "refine"})
        best = (items, card, 0)
        self.log(f"  [{name}] round 0: {total(card)}/100" + ("  ACCEPTED" if passes(card) else ""))
        note = ""
        for n in range(1, MAX_ROUNDS + 1):
            if passes(best[1]):
                break
            model, system, prompt = refiner_call(target, self.rules, best[0], best[1], note)
            try:
                reply = parse_json(self.model(f"{name}_{n:02d}_refine", model, system, prompt))
                new_items, changes = reply["items"], reply.get("changes", [])
            except (ValueError, KeyError, json.JSONDecodeError) as error:
                note = f"Your last reply could not be read ({error}). Reply with the JSON only."
                rounds.append({"round": n, "from": "refiner", "decision": "unreadable reply, kept the best", "score": None})
                continue
            fixed_ids = set().union(*(set(e["items"]) for e in flagged(best[1]))) if flagged(best[1]) else set()
            touched = changed_ids(best[0], new_items)
            unflagged = [i for i in touched if i not in fixed_ids and not any(not e["items"] for e in flagged(best[1]))]
            old_ids = sorted(str(i.get("id")) for i in best[0])
            if sorted(str(i.get("id")) for i in new_items) != old_ids and check_format(best[0], target["required"])["score"] == 10:
                note = "Your last version dropped or renamed entries; it was rejected. Keep every id."
                rounds.append({"round": n, "from": "refiner", "items": new_items, "changes": changes, "score": None,
                               "decision": "rejected: ids changed, kept the best"})
                self.log(f"  [{name}] round {n}: rejected (ids changed)")
                continue
            card = self.evaluate(name, n, target, new_items)
            entry = {"round": n, "from": "refiner", "items": new_items, "changes": changes, "score": total(card),
                     "card": card, "touched": touched, "unflagged_edits": unflagged}
            if total(card) < total(best[1]):
                before = {e["id"]: e["score"] for e in best[1]}
                worse = [f"{e['id']} {before.get(e['id'])}->{e['score']}" for e in card
                         if e["score"] is not None and before.get(e["id"]) is not None and e["score"] < before[e["id"]]]
                note = (f"Your last version scored {total(card)}, lower than the best ({total(best[1])}), and was dropped. "
                        f"Rules it made worse: {', '.join(worse) or 'none listed'}. Start again from this best version.")
                entry["decision"] = f"regression ({total(card)} < {total(best[1])}): dropped, kept round {best[2]}"
                self.log(f"  [{name}] round {n}: {total(card)}/100  regression, kept round {best[2]}")
            else:
                best, note = (new_items, card, n), ""
                entry["decision"] = "accepted" if passes(card) else "refine"
                self.log(f"  [{name}] round {n}: {total(card)}/100" + ("  ACCEPTED" if passes(card) else ""))
            rounds.append(entry)
        status = "ACCEPTED" if passes(best[1]) else "BEST_EFFORT"
        return {"target": name, "title": target["title"], "status": status, "best_round": best[2],
                "final_score": total(best[1]), "final": best[0], "final_card": best[1], "rounds": rounds}

# --------------------------------------------------------------------------------------------------------------------
# Writing the results.
# --------------------------------------------------------------------------------------------------------------------

def render_items(items):
    out = []
    for it in items:
        head = it.get("name") or it.get("type") or it.get("id")
        out.append(f"### {head}  (`{it.get('id')}`)")
        for key, value in it.items():
            if key not in ("id", "name", "type"):
                out.append(f"- **{key}**: {value}")
        out.append("")
    return "\n".join(out)


def render_card(card):
    rows = ["| Rule | Kind | W | Score | Reason |", "| --- | --- | --- | --- | --- |"]
    for e in card:
        score = "N/A" if e["score"] is None else str(e["score"])
        rows.append(f"| {e['id']} | {e['kind']} | {e['weight']} | {score} | {e['reason'].replace('|', '/').replace(chr(10), ' ')} |")
    return "\n".join(rows)


def write_results(results, folder):
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    for r in results:
        (folder / f"{r['target']}.json").write_text(json.dumps({"items": r["final"]}, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
        text = [f"# {r['title']}", "", f"Status: **{r['status']}**, {r['final_score']}/100 (round {r['best_round']}).", "",
                render_items(r["final"]), "## Final scorecard", "", render_card(r["final_card"]), ""]
        (folder / f"{r['target']}.md").write_text("\n".join(text), encoding="utf-8")
    lines = ["# Scorecards, round by round", ""]
    for r in results:
        lines += [f"## {r['title']} (`{r['target']}`): {r['status']}, {r['final_score']}/100", "",
                  "| Round | From | Score | Rules below 9 | Decision |", "| --- | --- | --- | --- | --- |"]
        for rd in r["rounds"]:
            low = ", ".join(f"{e['id']} {e['score']}" for e in flagged(rd["card"])) if rd.get("card") else "-"
            lines.append(f"| {rd['round']} | {rd['from']} | {rd['score'] if rd['score'] is not None else '-'} | {low or 'none'} | {rd['decision']} |")
        lines.append("")
        for rd in r["rounds"]:
            if not rd.get("card"):
                continue
            lines += [f"### Round {rd['round']}: {rd['score']}/100", "", render_card(rd["card"]), ""]
            if rd.get("changes"):
                lines += ["Refiner's changes:", ""] + [f"- `{c.get('item')}` ({c.get('rule')}): {c.get('what')}" for c in rd["changes"]] + [""]
            if rd.get("unflagged_edits"):
                lines += [f"Entries changed that no flag named: {', '.join(rd['unflagged_edits'])}", ""]
    (folder / "scorecards.md").write_text("\n".join(lines), encoding="utf-8")


def rebuild_outputs():
    """outputs/ = the latest run of each target (a run can redo one target: --only)."""
    latest = {}
    for folder in sorted(p for p in RUNS.iterdir() if (p / "journal.json").exists()):
        for r in json.loads((folder / "journal.json").read_text(encoding="utf-8"))["results"]:
            latest[r["target"]] = dict(r, title=f"{r['title']} (run {folder.name})")
    if OUTPUTS.exists():
        shutil.rmtree(OUTPUTS)
    write_results([latest[name] for name in TARGETS if name in latest], OUTPUTS)


def refresh_sources():
    for rel in SOURCE_FILES:
        src = REPO / rel
        if src.exists():
            dst = SOURCES / rel
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(src.read_bytes())


def run_loop(model, folder, names=None, log=print):
    rules = load_guide()
    ctx = make_context()
    loop = Loop(model, rules, ctx, log)
    results = []
    for name, target in TARGETS.items():
        if names and name not in names:
            continue
        log(f"{name}: {target['title']}")
        results.append(loop.run(name, target))
    return rules, results


def live(names):
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    folder = RUNS / stamp
    refresh_sources()
    (folder / "inputs").mkdir(parents=True, exist_ok=True)
    (folder / "inputs" / "style-guide.md").write_bytes(GUIDE.read_bytes())
    shutil.copytree(SOURCES, folder / "sources")          # what this run read, for its replay
    model = LiveModel(folder)
    started = datetime.datetime.now().isoformat(timespec="seconds")
    rules, results = run_loop(model, folder, names)
    journal = {"agent_version": VERSION, "started": started, "ended": datetime.datetime.now().isoformat(timespec="seconds"),
               "rules": len(rules), "threshold": THRESHOLD, "floor": FLOOR, "max_rounds": MAX_ROUNDS,
               "cost_usd": round(model.cost, 4), "results": results}
    (folder / "journal.json").write_text(json.dumps(journal, ensure_ascii=False, indent=1), encoding="utf-8")
    write_results(results, folder / "final")
    rebuild_outputs()
    for r in results:
        print(f"{r['target']}: {r['status']} {r['final_score']}/100 after {len(r['rounds']) - 1} refinement round(s)")
    print(f"run {stamp}, cost ${model.cost:.2f}")


def replay(run):
    folder = RUNS / run if run else sorted(p for p in RUNS.iterdir() if p.is_dir())[-1]
    journal = json.loads((folder / "journal.json").read_text(encoding="utf-8"))
    names = [r["target"] for r in journal["results"]]
    _version[0] = journal.get("agent_version", 1)
    global GUIDE, SOURCES                                 # the guide and the documents as that run read them
    GUIDE, SOURCES = folder / "inputs" / "style-guide.md", folder / "sources"
    print(f"replaying run {folder.name} with the agent as it was then (version {_version[0]})")
    rules, results = run_loop(ReplayModel(folder), folder, names)
    with tempfile.TemporaryDirectory() as tmp:
        write_results(results, tmp)
        same_all = True
        for r, rec in zip(results, journal["results"]):
            same = r["status"] == rec["status"] and r["final_score"] == rec["final_score"] and \
                   [x.get("score") for x in r["rounds"]] == [x.get("score") for x in rec["rounds"]]
            print(f"{r['target']}: {r['status']} {r['final_score']}/100 (live run: {rec['status']} {rec['final_score']}/100), "
                  f"same scores every round: {'yes' if same else 'NO'}")
            same_all &= same
        for path in sorted(Path(tmp).iterdir()):
            recorded = folder / "final" / path.name
            ok = recorded.exists() and recorded.read_text(encoding="utf-8") == path.read_text(encoding="utf-8")
            print(f"  {path.name}: {'identical to the live run' if ok else 'DIFFERENT from the live run'}")
            same_all &= ok
    print("REPLAY OK" if same_all else "REPLAY DIFFERS")
    return 0 if same_all else 1


def check_file(path):
    items = json.loads(Path(path).read_text(encoding="utf-8"))["items"]
    ctx = make_context()
    for rule in load_guide():
        if rule["id"] in AUTO_CHECKS:
            v = AUTO_CHECKS[rule["id"]](items, ctx)
            print(f"{rule['id']}: {'N/A' if v['score'] is None else v['score']}  {v['reason']}")

# --------------------------------------------------------------------------------------------------------------------
# Self-test: the rule checks, the scoring and the loop, with a scripted model. No login, no key.
# --------------------------------------------------------------------------------------------------------------------

def self_test():
    results = []

    def check(name, condition):
        results.append((name, bool(condition)))
        print(f"  {'ok ' if condition else 'FAIL'} {name}")

    rules = load_guide()
    ctx = make_context()
    print("style guide and sources")
    check("the style guide has 51 rules", len(rules) == 51)
    check("every rule cites at least one file:line", all(citations(r["sources"]) for r in rules))
    check("every [auto] rule has a check", all(r["id"] in AUTO_CHECKS for r in rules if r["kind"] in ("auto", "both")))
    check("every cited line exists in sources/", all("not copied" not in cited_text(r) or "UE5 Project" in r["sources"] for r in rules))
    check("':35' cites the same file as the citation before it",
          citations("`AD/canon.md:26`, `:35`") == [("Agentic Documentation/canon.md", 26, 26), ("Agentic Documentation/canon.md", 35, 35)])
    check("PAL-01 cites canon.md:72, the 'verdâtre' line", "verdâtre" in cited_text(next(r for r in rules if r["id"] == "PAL-01")))
    check("the 200 mob names are loaded", len(ctx["names"]) == 200)

    print("auto rules")
    it = lambda **kw: [dict(id="x", **kw)]
    check("PAL-12: #3FE0D0 passes, #00FF00 fails", check_hex(it(text="arm #3FE0D0"), ctx)["score"] == 10
          and check_hex(it(text="arm #00FF00"), ctx)["score"] == 5)
    check("PAL-12: #E0B44A (only in tool scripts) fails", check_hex(it(text="gold #E0B44A"), ctx)["score"] < 10)
    check("CHR-10: Albrecht passes, Bob fails", check_names(it(example_name="Albrecht", text="A Guard."), ctx)["score"] == 10
          and check_names(it(example_name="Bob", text="A Guard."), ctx)["score"] < 10)
    check("CHR-10: an invented proper noun is caught", "Vorthak" in check_names(it(text="He serves the dread lord Vorthak."), ctx)["reason"])
    check("CHR-10: a possessive of a game word is not an invention ('Tank's', 'Nova's')",
          check_names(it(text="the Tank's shield and the Raw Nova's runes"), ctx)["score"] == 10)
    check("CHR-10: the Refiner gets the 200 names when CHR-10 is flagged",
          "Albrecht" in refiner_call({"agent": ".claude/agents/game-director.md", "task": "t", "required": ["x"]}, rules,
                                     it(example_name="Bob"), [{"id": "CHR-10", "kind": "auto", "weight": 2, "score": 0,
                                                               "reason": "r", "items": ["x"]}], "")[2])
    check("SPL-12: a tooltip's own spell counts ('15 s' in Power of Below's tooltip)",
          check_numbers([{"id": "pob", "name": "Power of Below", "text": "For 15 s, Unholy Impale is instant."}], ctx)["score"] == 10)
    check("NAM-03: 'swirling spectral energy' (art-direction.md:50) passes, '20 energy' fails",
          check_resources(it(text="swirling spectral energy"), ctx)["score"] == 10 and check_resources(it(text="costs 20 energy"), ctx)["score"] < 10)
    check("the Evaluator gets canon.md for the decided facts", "Reap base buff" in evaluator_call(rules, it(text="x"))[2])
    check("SET-01: Celardor fails, Cel'ardor passes", check_celardor(it(text="in Celardor"), ctx)["score"] == 0
          and check_celardor(it(text="in Cel'ardor"), ctx)["score"] == 10)
    check("SET-05: a shop fails, a gold mask passes", check_no_currency(it(text="buy it at the shop"), ctx)["score"] < 10
          and check_no_currency(it(text="his golden mask and gold trims"), ctx)["score"] == 10)
    check("SPL-01: Death Nova scores 0", check_spell_names(it(text="cast Death Nova"), ctx)["score"] == 0)
    check("SPL-01: 'Death Bolt' is misspelled", check_spell_names(it(text="a Death Bolt flies"), ctx)["score"] < 10)
    check("SPL-12: Deathbolt 1.75 s fails, 1.5 s passes", check_numbers(it(text="Deathbolt: 1.75 s cast."), ctx)["score"] < 10
          and check_numbers(it(text="Deathbolt: 1.5 s cast, gives 1 Soul."), ctx)["score"] == 10)
    check("SPL-12: Swap 30 m and 15 s pass", check_numbers(it(text="Swap: range 30 m, cooldown 15 s."), ctx)["score"] == 10)
    check("NAM-01: 'a level 3 Asset' fails", check_rank_level(it(text="a level 3 Asset soldier"), ctx)["score"] < 10)
    check("NAM-01: 'a level 3 Guard' fails", check_rank_level(it(text="A level 3 Guard is worth raising."), ctx)["score"] < 10)
    check("NAM-01: 'player level 2' passes", check_rank_level(it(text="from player level 2 you can raise an Ace"), ctx)["score"] == 10)
    check("NAM-03: mana fails", check_resources(it(text="costs 20 mana"), ctx)["score"] < 10)
    check("TON-03: 3 anchors pass, 1 fails", check_specificity(it(text="Raise spends Spirit on a Shadow corpse."), ctx)["score"] == 10
          and check_specificity(it(text="A dark spell of death."), ctx)["score"] == 0)

    print("scoring")
    card = [{"id": "A", "weight": 3, "score": 10}, {"id": "B", "weight": 1, "score": 6}, {"id": "C", "weight": 2, "score": None}]
    check("weighted score: (3x10 + 1x6) / 4 x 10 = 90, N/A ignored", total(card) == 90.0)
    check("a rule below 7 blocks even at 90", not passes(card))

    print("loop (scripted model)")

    class Scripted:
        def __init__(self, replies):
            self.replies, self.calls, self.prompts = list(replies), [], []

        def __call__(self, step, model, system, prompt):
            self.calls.append(step)
            self.prompts.append(prompt)
            return self.replies.pop(0)

    judged_ids = [r["id"] for r in rules if r["kind"] in ("judged", "both")]

    def scores(value, low=()):
        return "```json\n" + json.dumps({"scores": [{"id": i, "score": (3 if i in low else value), "reason": "r",
                                                     "items": ["deathbolt"] if i in low else []} for i in judged_ids]}) + "\n```"

    good = {"id": "deathbolt", "name": "Deathbolt", "cast": "1.5 s cast",
            "text": "The cyan arm hurls a bolt; Deathbolt gives 1 Soul to spend on Unholy Impale."}
    bad = dict(good, text="The green arm hurls a Death Bolt of mana.")
    target = {"title": "t", "agent": ".claude/agents/ui-designer.md", "required": ["deathbolt"], "task": "t", "format": "f", "ranges": []}
    js = lambda items, **extra: "```json\n" + json.dumps({"items": items, **extra}) + "\n```"
    quiet = lambda m: None

    m = Scripted([js([good]), scores(10)])
    r = Loop(m, rules, ctx, quiet).run("t", target)
    check("a clean draft is accepted at round 0, no refiner call", r["status"] == "ACCEPTED" and r["best_round"] == 0
          and m.calls == ["t_00_generate", "t_00_evaluate"])

    m = Scripted([js([bad]), scores(10, low=["PAL-01"]), js([good], changes=[{"item": "deathbolt", "rule": "PAL-01", "what": "cyan"}]), scores(10)])
    r = Loop(m, rules, ctx, quiet).run("t", target)
    check("a bad draft is refined, re-scored, then accepted", r["status"] == "ACCEPTED" and r["best_round"] == 1
          and r["rounds"][0]["score"] < r["rounds"][1]["score"])
    check("the Refiner gets the flagged rule, its reason and its cited lines",
          m.calls[2] == "t_01_refine" and "PAL-01 — score 3/10" in m.prompts[2] and "verdâtre" in m.prompts[2])

    m = Scripted([js([bad]), scores(10, low=["PAL-01"]), js([dict(bad, text="nothing")]), scores(2), js([good]), scores(10)])
    r = Loop(m, rules, ctx, quiet).run("t", target)
    check("a worse refinement is dropped and the loop goes on from the best", "regression" in r["rounds"][1]["decision"]
          and r["status"] == "ACCEPTED" and r["best_round"] == 2)

    m = Scripted([js([bad]), scores(10, low=["PAL-01"])] + [js([bad]), scores(10, low=["PAL-01"])] * MAX_ROUNDS)
    r = Loop(m, rules, ctx, quiet).run("t", target)
    check(f"never good enough: BEST_EFFORT after {MAX_ROUNDS} rounds, no question to anyone",
          r["status"] == "BEST_EFFORT" and len(r["rounds"]) == MAX_ROUNDS + 1)

    m = Scripted([js([good]), scores(10, low=["PAL-01"]), js([]), js([good]), scores(10)])
    r = Loop(m, rules, ctx, quiet).run("t", target)
    check("a refinement that drops entries is rejected without scoring it", "rejected" in r["rounds"][1]["decision"]
          and r["status"] == "ACCEPTED")

    m = Scripted([js([good]), "not json", scores(10)])
    r = Loop(m, rules, ctx, quiet).run("t", target)
    check("an unreadable Evaluator reply is asked again once", r["status"] == "ACCEPTED" and "t_00_evaluate_retry" in m.calls)

    seed = json.loads((HERE / "inputs" / "seed_generic.json").read_text(encoding="utf-8"))["items"]
    auto = {k: f(seed, ctx)["score"] for k, f in AUTO_CHECKS.items()}
    check("the seed control breaks at least 5 auto rules", sum(1 for v in auto.values() if v is not None and v < 10) >= 5)

    passed = sum(1 for _, ok in results if ok)
    print(f"{passed}/{len(results)} self-tests passed")
    return 0 if passed == len(results) else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--live", action="store_true")
    group.add_argument("--replay", nargs="?", const="", metavar="RUN")
    group.add_argument("--self-test", action="store_true")
    group.add_argument("--check", metavar="FILE")
    parser.add_argument("--only", help="comma-separated targets (with --live)")
    args = parser.parse_args()
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    if args.self_test:
        sys.exit(self_test())
    if args.check:
        check_file(args.check)
    elif args.replay is not None:
        sys.exit(replay(args.replay))
    else:
        live(args.only.split(",") if args.only else None)


if __name__ == "__main__":
    main()
