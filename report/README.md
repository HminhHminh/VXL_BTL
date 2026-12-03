# Course project report

`CO3009_2453256_2453191_2452743_Report.pdf` is the submitted report.

## Rebuild the PDF
The report is HTML printed to PDF by Microsoft Edge (headless). From WSL:

```bash
cd report
uv run --with pymupdf python render.py   # runs build.py twice, fills TOC page numbers
```

- `cover.html` cover + contents, `body_a.html` sections 1-5, `body_b.html` sections 6-8.
- `diagrams.py` draws the FSM diagrams (SVG); `build.py` pulls code listings from `../VXL_BTL/Core`
  and the commit hash on the cover from `git rev-parse HEAD`.
- `render.py` expects Edge at `C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe`.

## Host tests (`tests/`)
Real module sources compiled with gcc against a mocked `main.h`; `*.log` are the outputs shown in Section 7.2.

```bash
cd report/tests
cp ../../VXL_BTL/Core/Src/{software_timer,button,traffic_light,global,fsm_automatic,fsm_manual,fsm_tuning}.c .
cp ../../VXL_BTL/Core/Inc/{software_timer,button,traffic_light,global,fsm_automatic,fsm_manual,fsm_tuning,lcd,dht20,scheduler}.h .
M="software_timer.c button.c traffic_light.c global.c"; F="$M fsm_automatic.c fsm_manual.c fsm_tuning.c"
gcc -Wall -I. test.c $M -o t && ./t
gcc -Wall -I. fsm_test.c $F -o ft && ./ft
gcc -Wall -I. mode_test.c $F -o mt && ./mt
gcc -Wall -I. tune_test.c $F -o tt && ./tt
```
