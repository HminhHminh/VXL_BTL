"""Assemble the CO3009 course-project report (HTML), later printed to PDF by render.py.

Body files (written in this order):
  cover.html   - cover page + contents (Claude)
  body_a.html  - sections 1-5 (agy2)
  body_b.html  - sections 6-8 (agy)
diagrams.py    - SVG helpers for the FSM diagrams (agy)

Inside the body files, {{ python expression }} is evaluated with the helpers below.
"""
import html
import json
import re
import runpy
from pathlib import Path

HERE = Path(__file__).parent
REPO = HERE.parent / "VXL_BTL" / "Core"
COMMIT = __import__("subprocess").run(["git", "-C", str(REPO), "rev-parse", "--short=10", "HEAD"],
                                      capture_output=True, text=True, check=True).stdout.strip()


def src(name):
    """Lines of a firmware file, e.g. src('Src/scheduler.c')."""
    return (REPO / name).read_text(encoding="utf-8").splitlines()


# ---------- simple C syntax highlighting ----------
KW = (r"\b(void|static|volatile|uint8_t|uint16_t|uint32_t|int16_t|int32_t|unsigned|char|const|"
      r"typedef|struct|enum|switch|case|default|if|else|while|for|do|return|break|"
      r"#include|#define|#if|#else|#error|#endif|#ifndef)\b")


def hl(code):
    out = []
    for line in code.split("\n"):
        esc = html.escape(line)
        m = re.search(r"(//.*|/\*.*)$", esc)
        com = ""
        if m:
            com = f'<span class="c">{m.group(1)}</span>'
            esc = esc[:m.start()]
        esc = re.sub(r"(&quot;.*?&quot;)", r'<span class="s">\1</span>', esc)
        esc = re.sub(KW, r'<span class="k">\1</span>', esc)
        esc = re.sub(r"\b(0x[0-9A-Fa-f]+U?|\d+U?)\b", r'<span class="n">\1</span>', esc)
        out.append(esc + com)
    return "\n".join(out)


LISTING_NO = [0]
def listing(lines, start, end, caption):
    """Listing of lines[start..end] (1-based, inclusive)."""
    LISTING_NO[0] += 1
    body = "\n".join(lines[start - 1:end])
    nums = "\n".join(str(i) for i in range(start, end + 1))
    return (f'<figure class="lst"><div class="code"><pre class="ln">{nums}</pre><pre>{hl(body)}</pre></div>'
            f'<figcaption>Listing {LISTING_NO[0]}: {caption}</figcaption></figure>')


FIG_NO = [0]
def fig(inner, caption, cls=""):
    FIG_NO[0] += 1
    return f'<figure class="fig {cls}">{inner}<figcaption>Figure {FIG_NO[0]}: {caption}</figcaption></figure>'


TAB_NO = [0]
def table(head, rows, caption, cls=""):
    TAB_NO[0] += 1
    th = "".join(f"<th>{h}</th>" for h in head)
    tr = "".join("<tr>" + "".join(f"<td>{c}</td>" for c in r) + "</tr>" for r in rows)
    return (f'<figure class="tab {cls}"><table><thead><tr>{th}</tr></thead><tbody>{tr}</tbody></table>'
            f'<figcaption>Table {TAB_NO[0]}: {caption}</figcaption></figure>')


def term(text):
    return f'<pre class="term">{html.escape(text)}</pre>'


def testlog(name):
    """Real output of a host test, e.g. testlog('ft') -> tests/ft.log."""
    return term((HERE / "tests" / f"{name}.log").read_text(encoding="utf-8").rstrip())


def find(lines, pat, start=1):
    for i, l in enumerate(lines[start - 1:], start):
        if re.search(pat, l):
            return i
    raise ValueError(pat)


def func_range(lines, sig):
    """(start, end) of the function whose header matches regex sig."""
    s = find(lines, sig)
    depth, seen = 0, False
    for i in range(s - 1, len(lines)):
        depth += lines[i].count("{") - lines[i].count("}")
        if "{" in lines[i]:
            seen = True
        if seen and depth == 0:
            return s, i + 1
    raise ValueError(sig)


# diagram helpers written by agy (optional until it exists)
D = runpy.run_path(str(HERE / "diagrams.py")) if (HERE / "diagrams.py").exists() else {}

parts = [(HERE / n).read_text(encoding="utf-8") for n in ("cover.html", "body_a.html", "body_b.html")
         if (HERE / n).exists()]
body = "\n".join(parts)

PAGES = json.loads((HERE / "pages.json").read_text()) if (HERE / "pages.json").exists() else {}
HEADS = re.findall(r'<h([12])[^>]*id="([^"]+)"><span class="no">([^<]+)</span>(.+?)</h\1>', body)


def toc():
    rows = []
    for lvl, hid, no, title in HEADS:
        rows.append(f'<div class="row l{lvl}"><span class="no">{no}</span><span>{title}</span>'
                    f'<span class="dots"></span><span>{PAGES.get(hid, "")}</span></div>')
    return "\n".join(rows)


def sub(m):
    return str(eval(m.group(1)))  # body files are our own content, not external data


body = re.sub(r"\{\{(.+?)\}\}", sub, body, flags=re.S)
css = (HERE / "style.css").read_text(encoding="utf-8")
page = (f'<!doctype html><html lang="en"><head><meta charset="utf-8"><title>CO3009 Course Project Report</title>'
        f'<style>{css}</style></head><body>{body}</body></html>')
(HERE / "report.html").write_text(page, encoding="utf-8")
print("ok", len(page), "headings", len(HEADS), "figures", FIG_NO[0], "tables", TAB_NO[0], "listings", LISTING_NO[0])
