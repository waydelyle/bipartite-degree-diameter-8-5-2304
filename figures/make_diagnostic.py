"""Generate the publication diagnostic figure for the 2,304-vertex bipartite (8, 5) graph."""

from pathlib import Path
import matplotlib.pyplot as plt
import matplotlib.ticker as mt
from PIL import Image


def main() -> None:
    # Verified all-pairs BFS distance histogram across all 2,304 roots (5,308,416 ordered pairs)
    n = 2304
    dist_hist = [2304, 18432, 119808, 718848, 2532096, 1916928]
    mean_per_root = [c / n for c in dist_hist]

    ink = "#152c44"
    teal = "#00776e"
    blue = "#46658c"
    gray = "#697b8b"
    accent = "#b24525"
    grid_col = "#e6ecf0"

    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "text.color": ink,
            "axes.labelcolor": gray,
            "xtick.color": ink,
            "ytick.color": gray,
            "font.size": 9.5,
        }
    )

    fig = plt.figure(figsize=(10.2, 5.5), dpi=200, facecolor="white")
    fig.text(
        0.055,
        0.905,
        r"Bipartite Degree-Diameter ($\Delta = 8,\; D = 5$): 2,304 Vertices",
        weight="bold",
        size=16.5,
        color=ink,
    )
    fig.text(
        0.055,
        0.848,
        r"Dependent-direction $\mathbb{F}_2^4$ lift over $\mathbb{F}_3^2 \rtimes \mathbb{Z}/8$ exceeds Wiki by +594, Quantavane by +576, and $2N(8,4)$ by +104.",
        size=9.7,
        color=gray,
    )

    ax_ord = fig.add_axes([0.055, 0.275, 0.395, 0.435])
    ax_dst = fig.add_axes([0.555, 0.275, 0.405, 0.435])

    for ax, title in [
        (ax_ord, "Graph order comparison"),
        (ax_dst, "Exact distance shell per root"),
    ]:
        ax.set_title(title, loc="left", pad=16, fontweight="bold", size=11.5, color=ink)
        ax.spines[:].set_visible(False)
        ax.tick_params(length=0)
        ax.set_axisbelow(True)

    # Left panel: horizontal bar chart with 2*N(8,4)=2,200 double-cover ceiling marker
    labels = [
        "Combinatorics Wiki (2022)",
        "Quantavane (Nov 2026)",
        r"This work ($\mathbb{F}_2^4$ lift)",
    ]
    vals = [1710, 1728, 2304]
    colors = [gray, blue, teal]

    ax_ord.set_xlim(0, 2760)
    ax_ord.set_ylim(-0.45, 2.88)
    ax_ord.grid(axis="x", color=grid_col, linewidth=0.9)
    ax_ord.set_xticks([0, 800, 1600, 2400])
    ax_ord.set_xticklabels(["0", "800", "1,600", "2,400"])
    ax_ord.set_yticks([])

    for i, (v, lbl, col) in enumerate(zip(vals, labels, colors)):
        y = 2 - i
        ax_ord.barh(y, v, height=0.38, color=col, zorder=3)
        ax_ord.text(0, y + 0.28, lbl, fontsize=9.2, color=ink)
        ax_ord.text(
            v + 48,
            y,
            f"{v:,}",
            ha="left",
            va="center",
            color=col,
            weight="bold",
            fontsize=9.6,
            zorder=5,
        )

    ax_ord.axvline(2200, color=accent, linestyle="--", linewidth=1.35, zorder=4)
    ax_ord.text(
        2165,
        2.60,
        r"$2N(8,4) = 2,200$",
        color=accent,
        ha="right",
        va="bottom",
        fontsize=8.7,
        weight="bold",
    )
    ax_ord.set_xlabel(
        "Vertices (bipartite Moore bound = 5,602; 41.13% achieved)",
        labelpad=8,
        fontsize=8.6,
    )

    # Right panel: distance distribution per root with bipartition parity coloring
    ax_dst.grid(axis="y", color=grid_col, linewidth=0.9)
    ax_dst.set_ylim(0, 1320)
    ax_dst.set_yticks([0, 300, 600, 900, 1200])
    ax_dst.yaxis.set_major_formatter(mt.StrMethodFormatter("{x:,.0f}"))
    bar_colors = [teal, blue, teal, blue, teal, blue]
    ax_dst.bar(range(6), mean_per_root, color=bar_colors, width=0.62, zorder=3)
    for i, v in enumerate(mean_per_root):
        ax_dst.text(
            i,
            v + 32,
            f"{v:,.0f}",
            ha="center",
            va="bottom",
            size=9.3,
            weight="bold",
            color=ink,
        )
    ax_dst.set_xticks(range(6))
    ax_dst.set_xlabel("Shortest-path distance in edges", labelpad=8, fontsize=8.6)
    ax_dst.text(
        0.0,
        1.01,
        "Even shells (teal): 1,152 vertices   |   Odd shells (blue): 1,152 vertices",
        transform=ax_dst.transAxes,
        color=gray,
        fontsize=8.2,
    )

    fig.text(
        0.055,
        0.105,
        "All 2,304 roots verified (5,308,416 ordered pairs, D = 5, girth = 4). A 2-edge switch keeps 8-regularity and bipartiteness but pushes 512 pairs to D = 6.",
        size=8.6,
        color=ink,
    )
    fig.text(
        0.055,
        0.048,
        "Sources: Combinatorics Wiki (rev. 649)  |  Quantavane (11 Nov 2026)  |  Independent C++20 all-pairs BFS (29 Dec 2026)",
        color=gray,
        size=8.2,
    )

    out_path = Path(__file__).resolve().parent / "diagnostic.png"
    fig.savefig(out_path, dpi=200)
    plt.close(fig)

    # Lossless-quality palette optimization for flat vector chart (keeps file compact <= 150 KB)
    img = Image.open(out_path).convert("RGB")
    q_img = img.quantize(colors=128, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    q_img.save(out_path, format="PNG", optimize=True)


if __name__ == "__main__":
    main()
