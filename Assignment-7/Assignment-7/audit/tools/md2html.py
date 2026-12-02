"""Turns the audit's Markdown into a printable HTML page (standard library only), for Chrome's print-to-PDF.
Handles what the audit uses: headings, paragraphs, bullet and numbered lists, tables, code blocks, rules,
**bold**, *italic*, `code` and links.
usage: python -I md2html.py <in.md> <out.html>
then:  chrome --headless --print-to-pdf=<out.pdf> --no-pdf-header-footer <out.html>"""
import html
import re
import sys

CSS = """
@page { size: A4; margin: 18mm 16mm; }
body { font-family: Georgia, 'Times New Roman', serif; font-size: 10.5pt; line-height: 1.5; color: #1b1b1b; }
h1 { font-size: 22pt; color: #6b5420; border-bottom: 2px solid #c9a24a; padding-bottom: 6px; }
h2 { font-size: 16pt; color: #6b5420; margin-top: 26px; page-break-after: avoid; border-bottom: 1px solid #ddd; }
h3 { font-size: 12.5pt; margin-top: 18px; page-break-after: avoid; }
h2.chapter { page-break-before: always; }
table { border-collapse: collapse; width: 100%; margin: 10px 0; font-size: 9pt; page-break-inside: auto; }
th, td { border: 1px solid #c8c8c8; padding: 4px 6px; vertical-align: top; }
th { background: #f1ead8; }
tr { page-break-inside: avoid; }
code { font-family: Consolas, monospace; font-size: 8.8pt; background: #f4f4f4; padding: 0 2px; }
pre { background: #f6f6f6; border: 1px solid #ddd; padding: 8px; font-size: 7.8pt; line-height: 1.3; white-space: pre; overflow: hidden; }
pre code { background: none; padding: 0; }
hr { border: none; border-top: 1px solid #ccc; margin: 18px 0; }
a { color: #6b5420; }
"""


def inline(text):
    parts = re.split(r"(`[^`]+`)", text)
    out = []
    for part in parts:
        if part.startswith("`") and part.endswith("`") and len(part) > 1:
            out.append("<code>" + html.escape(part[1:-1]) + "</code>")
            continue
        s = html.escape(part)
        s = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", r'<a href="\2">\1</a>', s)
        s = re.sub(r"(https?://[^\s<)]+)", lambda m: m.group(1) if 'href="' in s[max(0, m.start() - 6):m.start()] else '<a href="%s">%s</a>' % (m.group(1), m.group(1)), s)
        s = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", s)
        s = re.sub(r"(?<![*\w])\*([^*\n]+)\*(?![*\w])", r"<em>\1</em>", s)
        out.append(s)
    return "".join(out)


def convert(md):
    lines = md.split("\n")
    out = []
    i = 0
    chapter_seen = False
    while i < len(lines):
        line = lines[i]
        if line.startswith("```"):
            block = []
            i += 1
            while i < len(lines) and not lines[i].startswith("```"):
                block.append(html.escape(lines[i]))
                i += 1
            out.append("<pre><code>" + "\n".join(block) + "</code></pre>")
            i += 1
            continue
        m = re.match(r"^(#{1,4}) (.*)$", line)
        if m:
            level = len(m.group(1))
            cls = ""
            if level == 2:
                cls = ' class="chapter"' if chapter_seen else ""
                chapter_seen = True
            out.append("<h%d%s>%s</h%d>" % (level, cls, inline(m.group(2)), level))
            i += 1
            continue
        if line.strip() == "---":
            out.append("<hr>")
            i += 1
            continue
        if line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append(lines[i])
                i += 1
            cells = [[c.strip() for c in r.strip().strip("|").split("|")] for r in rows]
            body = [r for r in cells[1:] if not all(re.match(r"^:?-+:?$", c) for c in r)]
            t = ["<table><thead><tr>" + "".join("<th>%s</th>" % inline(c) for c in cells[0]) + "</tr></thead><tbody>"]
            for r in body:
                t.append("<tr>" + "".join("<td>%s</td>" % inline(c) for c in r) + "</tr>")
            t.append("</tbody></table>")
            out.append("".join(t))
            continue
        if re.match(r"^\s*(- |\d+\. )", line):
            ordered = bool(re.match(r"^\s*\d+\. ", line))
            items = []
            while i < len(lines) and (re.match(r"^\s*(- |\d+\. )", lines[i]) or (lines[i].startswith("  ") and lines[i].strip())):
                if re.match(r"^\s*(- |\d+\. )", lines[i]):
                    items.append(re.sub(r"^\s*(- |\d+\. )", "", lines[i]))
                else:
                    items[-1] += " " + lines[i].strip()
                i += 1
            tag = "ol" if ordered else "ul"
            out.append("<%s>%s</%s>" % (tag, "".join("<li>%s</li>" % inline(x) for x in items), tag))
            continue
        if not line.strip():
            i += 1
            continue
        para = [line]
        i += 1
        while i < len(lines) and lines[i].strip() and not re.match(r"^(#|\||```|---|\s*(- |\d+\. ))", lines[i]):
            para.append(lines[i])
            i += 1
        out.append("<p>%s</p>" % inline(" ".join(p.strip() for p in para)))
    return out


def main():
    src, dst = sys.argv[1], sys.argv[2]
    md = open(src, encoding="utf-8").read()
    title = re.search(r"^# (.*)$", md, re.M)
    doc = "<!doctype html><html><head><meta charset='utf-8'><title>%s</title><style>%s</style></head><body>%s</body></html>" % (
        html.escape(title.group(1) if title else "Audit"), CSS, "\n".join(convert(md)))
    open(dst, "w", encoding="utf-8").write(doc)
    print("written", dst)


if __name__ == "__main__":
    main()
