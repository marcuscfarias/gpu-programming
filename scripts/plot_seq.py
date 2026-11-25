#!/usr/bin/env python3
# Gera results/seq.png a partir das linhas impl=seq de results/bfs.csv: mediana do tempo do BFS por
# número de vértices, com o intervalo mínimo-máximo das repetições.
# Fica fora do pipeline principal (run_seq.sh), que não depende de Python.
# Uso: python3 scripts/plot_seq.py [results/bfs.csv] [results/seq.png]
import csv
import sys

import matplotlib

matplotlib.use("Agg")  # sem janela: funciona no WSL e no Colab
import matplotlib.pyplot as plt

SERIES_COLOR = "#2a78d6"
TEXT_PRIMARY = "#0b0b0b"
TEXT_SECONDARY = "#52514e"
GRID_COLOR = "#e4e3df"
SURFACE = "#fcfcfb"


def latest_run_per_size(path):
    """Uma linha por n: a mais recente, para que reexecuções não dupliquem pontos."""
    with open(path, newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["impl"] == "seq" and r["valid"] == "1"]
    if not rows:
        sys.exit(f"plot_seq: no valid seq rows in {path}")
    latest = {}
    for r in sorted(rows, key=lambda r: r["timestamp"]):
        latest[int(r["n"])] = r
    return [latest[n] for n in sorted(latest)]


def plot(rows, out_path):
    n_millions = [int(r["n"]) / 1e6 for r in rows]
    median = [float(r["median_ms"]) for r in rows]
    low = [m - float(r["min_ms"]) for m, r in zip(median, rows)]
    high = [float(r["max_ms"]) - m for m, r in zip(median, rows)]

    fig, ax = plt.subplots(figsize=(7, 4.2), facecolor=SURFACE)
    ax.set_facecolor(SURFACE)
    ax.errorbar(n_millions, median, yerr=[low, high], color=SERIES_COLOR, linewidth=2,
                marker="o", markersize=8, markeredgecolor=SURFACE, markeredgewidth=2,
                ecolor=SERIES_COLOR, elinewidth=1.5, capsize=4)
    for x, y in zip(n_millions, median):
        ax.annotate(f"{y:.0f} ms", (x, y), xytext=(8, -4), textcoords="offset points",
                    color=TEXT_PRIMARY, fontsize=9)

    ax.set_title("BFS sequencial: mediana do tempo (barras: mín–máx)", loc="left",
                 color=TEXT_PRIMARY, fontsize=11)
    ax.set_xlabel("vértices (milhões)", color=TEXT_SECONDARY)
    ax.set_ylabel("tempo (ms)", color=TEXT_SECONDARY)
    ax.set_xticks(n_millions)
    ax.set_ylim(bottom=0)
    ax.grid(axis="y", color=GRID_COLOR, linewidth=0.8)
    ax.tick_params(colors=TEXT_SECONDARY)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(GRID_COLOR)

    fig.tight_layout()
    fig.savefig(out_path, dpi=150)
    print(f"plot_seq: wrote {out_path} ({len(rows)} sizes)")


if __name__ == "__main__":
    csv_path = sys.argv[1] if len(sys.argv) > 1 else "results/bfs.csv"
    png_path = sys.argv[2] if len(sys.argv) > 2 else "results/seq.png"
    plot(latest_run_per_size(csv_path), png_path)
