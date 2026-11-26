#!/usr/bin/env python3
# Gera results/bfs.png a partir de results/bfs.csv: mediana do tempo do BFS por
# número de vértices, uma linha por versão (seq, cuda), com o intervalo
# mínimo-máximo das repetições e o speedup da GPU sobre a CPU.
# Fica fora do pipeline principal (run_seq.sh, run_cuda.sh), que não depende de Python.
# Uso: python3 scripts/plot_bfs.py [results/bfs.csv] [results/bfs.png]
import csv
import sys

import matplotlib

matplotlib.use("Agg")  # sem janela: funciona no WSL e no Colab
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter

# Ordem fixa das versões: a cor segue a versão, nunca a posição na tabela.
SERIES = {
    "seq": {"label": "sequencial (CPU)", "color": "#257de0", "marker": "o"},
    "cuda": {"label": "CUDA, abordagem A (GPU)", "color": "#f47230", "marker": "s"},
}
# Grafos de depuração (5, 7 vértices...) ficariam espremidos no zero do eixo.
MIN_VERTICES = 1_000_000
TEXT_PRIMARY = "#0b0b0b"
TEXT_SECONDARY = "#52514e"
GRID_COLOR = "#e4e3df"
SURFACE = "#fcfcfb"


def latest_runs(path):
    """{impl: [linha por n]}: a linha válida mais recente de cada (impl, n)."""
    with open(path, newline="") as f:
        rows = [r for r in csv.DictReader(f)
                if r["impl"] in SERIES and r["valid"] == "1" and int(r["n"]) >= MIN_VERTICES]
    if not rows:
        sys.exit(f"plot_bfs: no valid rows with n >= {MIN_VERTICES} in {path}")
    latest = {}
    for r in sorted(rows, key=lambda r: r["timestamp"]):
        latest[(r["impl"], int(r["n"]))] = r
    by_impl = {}
    for (impl, n) in sorted(latest):
        by_impl.setdefault(impl, []).append(latest[(impl, n)])
    return by_impl


def plot(by_impl, out_path):
    fig, ax = plt.subplots(figsize=(7.5, 4.6), facecolor=SURFACE)
    ax.set_facecolor(SURFACE)
    for impl, style in SERIES.items():
        rows = by_impl.get(impl, [])
        if not rows:
            continue
        x = [int(r["n"]) / 1e6 for r in rows]
        median = [float(r["median_ms"]) for r in rows]
        low = [m - float(r["min_ms"]) for m, r in zip(median, rows)]
        high = [float(r["max_ms"]) - m for m, r in zip(median, rows)]
        ax.errorbar(x, median, yerr=[low, high], color=style["color"], linewidth=2,
                    marker=style["marker"], markersize=8, markeredgecolor=SURFACE,
                    markeredgewidth=2, ecolor=style["color"], elinewidth=1.5, capsize=4,
                    label=style["label"])
        for xi, yi in zip(x, median):
            ax.annotate(f"{yi:,.0f} ms".replace(",", "."), (xi, yi), xytext=(9, -4),
                        textcoords="offset points", color=TEXT_PRIMARY, fontsize=9)

    # speedup = seq / cuda no mesmo n, escrito abaixo do ponto da GPU
    seq = {int(r["n"]): float(r["median_ms"]) for r in by_impl.get("seq", [])}
    for r in by_impl.get("cuda", []):
        n, cuda_ms = int(r["n"]), float(r["median_ms"])
        if n in seq:
            ax.annotate(f"{seq[n] / cuda_ms:.0f}× mais rápido", (n / 1e6, cuda_ms),
                        xytext=(9, -16), textcoords="offset points",
                        color=TEXT_SECONDARY, fontsize=8.5)

    sizes = sorted({int(r["n"]) / 1e6 for rows in by_impl.values() for r in rows})
    ax.set_title("BFS: mediana do tempo por versão (barras: mín–máx)", loc="left",
                 color=TEXT_PRIMARY, fontsize=11)
    ax.set_xlabel("vértices (milhões)", color=TEXT_SECONDARY)
    ax.set_ylabel("tempo (ms, escala log)", color=TEXT_SECONDARY)
    ax.set_yscale("log")  # CPU e GPU diferem em ~50×: numa escala linear a GPU some
    lowest = min(float(r["median_ms"]) for rows in by_impl.values() for r in rows)
    ax.set_ylim(bottom=lowest / 2.5)  # espaço para o rótulo de speedup do ponto mais baixo
    # 10, 100, 1.000 em vez de 10¹, 10², 10³; ponto como separador de milhar
    ax.yaxis.set_major_formatter(FuncFormatter(lambda v, _: f"{v:,.0f}".replace(",", ".")))
    ax.set_xticks(sizes)
    ax.set_xlim(0, max(sizes) * 1.18)
    ax.grid(axis="y", which="major", color=GRID_COLOR, linewidth=0.8)
    ax.tick_params(colors=TEXT_SECONDARY)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(GRID_COLOR)
    legend = ax.legend(loc="upper left", frameon=False, fontsize=9)
    for text in legend.get_texts():
        text.set_color(TEXT_PRIMARY)

    fig.tight_layout()
    fig.savefig(out_path, dpi=150)
    counts = ", ".join(f"{impl}: {len(rows)}" for impl, rows in by_impl.items())
    print(f"plot_bfs: wrote {out_path} ({counts} sizes)")


if __name__ == "__main__":
    csv_path = sys.argv[1] if len(sys.argv) > 1 else "results/bfs.csv"
    png_path = sys.argv[2] if len(sys.argv) > 2 else "results/bfs.png"
    plot(latest_runs(csv_path), png_path)
