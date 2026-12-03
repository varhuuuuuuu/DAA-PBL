# ALGO.NOIR — High-Content Pure C11 Edition (macOS)

## What's Inside
1. **`server.c` & `daa_data.h`** — Full multithreaded C11 HTTP server (`./algonoir`) serving all 10 high-content DAA Chapters, formal limit proofs, worked dry runs, complete runnable C programs, 11-question GATE Quiz Bank, Symbolic Master Theorem Solver, and Prof. Aarav AI Mentor.
2. **`daa_cli.c`** — Standalone terminal C DAA Lab (`./daa_cli`) with interactive menu-driven implementations of Master Theorem Solver, Merge Sort + Inversion Count, 0/1 Knapsack DP, Dijkstra's Shortest Path, and KMP String Matching.
3. **`templates/index.html`** — Monochrome web interface.
4. **`Makefile` & `run_mac.command`** — Builds both `./algonoir` and `./daa_cli`.

## How to Run (Important: Do NOT open `index.html` directly!)
Because `server.c` injects all 10 chapters and quiz data dynamically into `templates/index.html`, you must start the compiled C server first:

```bash
cd ~/Desktop/algomentor_c_v2
make
./algonoir
```
Then open **http://127.0.0.1:5008** in Safari or Chrome.
To run the standalone terminal C program for your teacher:
```bash
./daa_cli
```
