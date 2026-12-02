"""Token usage and API-equivalent cost of the Claude Code sessions of one project.
Reads the session transcripts Claude Code keeps (~/.claude/projects/<project>/**/*.jsonl), counts each API
response once (message id + request id), and prices it at the public API rates (USD per million tokens).
usage: python -I usage.py <transcripts dir>
Cache writes are priced at 2x input (1-hour cache, what Claude Code uses) and, as a lower bound, 1.25x (5-min)."""
import json, glob, os, sys, collections

PRICES = {  # input, output, cache read  (USD / M tokens, Anthropic API, cached 2026-11-03)
    "claude-opus-5-5": (4.00, 20.00, 0.20),
    "claude-sonnet-5-5": (2.00, 10.00, 0.10),
    "claude-haiku-5-5": (0.10, 0.50, 0.01),
}

root = os.path.expanduser(sys.argv[1])
tot = collections.defaultdict(collections.Counter)
days = collections.defaultdict(collections.Counter)
seen = set()
files = glob.glob(os.path.join(root, "**", "*.jsonl"), recursive=True)
for f in files:
    role = "subagent" if "subagents" in f else "main"
    for line in open(f, encoding="utf-8", errors="ignore"):
        try:
            d = json.loads(line)
        except ValueError:
            continue
        m = d.get("message") if isinstance(d.get("message"), dict) else {}
        u = m.get("usage")
        if not u:
            continue
        key = (m.get("id"), d.get("requestId"))
        if m.get("id") and key in seen:
            continue
        seen.add(key)
        c = tot[(m.get("model", "?"), role)]
        c["calls"] += 1
        c["input"] += u.get("input_tokens", 0)
        c["output"] += u.get("output_tokens", 0)
        c["cache_write"] += u.get("cache_creation_input_tokens", 0)
        c["cache_read"] += u.get("cache_read_input_tokens", 0)
        day = d.get("timestamp", "")[:10]
        if day:
            days[day]["calls"] += 1
            days[day]["output"] += u.get("output_tokens", 0)


def cost(model, c, write_mult):
    p = PRICES.get(model)
    if not p:
        return None
    i, o, r = p
    return (c["input"] * i + c["output"] * o + c["cache_write"] * i * write_mult + c["cache_read"] * r) / 1e6


print("transcript files:", len(files))
print("| model | role | calls | input | output | cache write | cache read | USD (1h cache) | USD (5-min cache) |")
print("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
grand = [0.0, 0.0]
for (model, role), c in sorted(tot.items()):
    a, b = cost(model, c, 2.0), cost(model, c, 1.25)
    grand[0] += a or 0
    grand[1] += b or 0
    print("| %s | %s | %d | %d | %d | %d | %d | %.2f | %.2f |" % (model, role, c["calls"], c["input"], c["output"],
          c["cache_write"], c["cache_read"], a or 0, b or 0))
print("| total | | | | | | | %.2f | %.2f |" % tuple(grand))
print()
print("| day | API calls | output tokens |")
print("| --- | ---: | ---: |")
for k in sorted(days):
    print("| %s | %d | %d |" % (k, days[k]["calls"], days[k]["output"]))
