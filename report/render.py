"""HTML -> PDF with Windows Edge headless (run from WSL), two passes to fill TOC page numbers.

Usage:  uv run --with pymupdf python render.py
"""
import json
import re
import subprocess
import sys
from pathlib import Path

import pymupdf

HERE = Path(__file__).resolve().parent
EDGE = "/mnt/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"
NAME = "CO3009_2453256_2453191_2452743_Report.pdf"
OUT = HERE / NAME


def win(p):
    return subprocess.run(["wslpath", "-w", str(p)], capture_output=True, text=True, check=True).stdout.strip()


def build_and_print():
    subprocess.run([sys.executable, str(HERE / "build.py")], check=True)
    if OUT.exists():
        OUT.unlink()
    uri = "file:///" + win(HERE / "report.html").replace("\\", "/")
    subprocess.run([EDGE, "--headless", "--disable-gpu", "--no-pdf-header-footer",
                    f"--user-data-dir={win(HERE / 'edge-profile')}",
                    f"--print-to-pdf={win(OUT)}", uri],
                   check=True, timeout=180, capture_output=True)


def find_pages():
    body = "\n".join((HERE / n).read_text(encoding="utf-8") for n in ("cover.html", "body_a.html", "body_b.html")
                     if (HERE / n).exists())
    heads = re.findall(r'<h([12])[^>]*id="([^"]+)"><span class="no">([^<]+)</span>(.+?)</h\1>', body)
    doc = pymupdf.open(OUT)
    pages, start = {}, 2  # skip cover and contents
    for _, hid, no, title in heads:
        title = re.sub(r"<[^>]+>", "", title).replace("&amp;", "&").replace("&nbsp;", " ")
        for p in range(start, doc.page_count):
            if doc[p].search_for(title[:40]):
                pages[hid] = p + 1
                start = p
                break
    return pages


build_and_print()
pages = find_pages()
(HERE / "pages.json").write_text(json.dumps(pages))
build_and_print()
pages2 = find_pages()
print("pdf:", OUT, "pages:", pymupdf.open(OUT).page_count, "toc stable:", pages == pages2)
