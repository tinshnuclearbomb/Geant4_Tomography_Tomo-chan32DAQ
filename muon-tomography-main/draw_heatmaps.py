"""
Vẽ heatmap hit position từ file Tomo_chan.root
  - pos_in  : TOP layer, 4x4 bins, pixel 13 mm
  - pos_out : BOT layer, 6x6 bins, pixel 25 mm
"""

import sys
import numpy as np
import matplotlib.pyplot as plt
import uproot

def draw_heatmap(ax, counts, xedges, yedges, title, unit="mm", cmap="viridis"):
    mesh = ax.pcolormesh(xedges, yedges, counts.T, cmap=cmap)
    plt.colorbar(mesh, ax=ax, label="Counts")

    # Số đếm trong từng ô
    for ix in range(len(xedges) - 1):
        for iy in range(len(yedges) - 1):
            val = int(counts[ix, iy])
            xc = (xedges[ix] + xedges[ix + 1]) / 2
            yc = (yedges[iy] + yedges[iy + 1]) / 2
            ax.text(xc, yc, str(val), ha="center", va="center",
                    fontsize=11, color="white", fontweight="bold")

    ax.set_title(title, fontsize=13)
    ax.set_xlabel(f"X position ({unit})", fontsize=11)
    ax.set_ylabel(f"Y position ({unit})", fontsize=11)

    # Ép tick đúng mốc biên bin
    ax.set_xticks(xedges)
    ax.set_yticks(yedges)
    ax.tick_params(axis="both", labelsize=10)

    # Ô vuông
    ax.set_aspect("equal")

    return mesh


def main():
    fname = sys.argv[1] if len(sys.argv) > 1 else "Tomo_chan.root"
    print(f"Reading {fname} ...")

    f = uproot.open(fname)

    # Đọc histogram từ ROOT
    h_in  = f["pos_in"]
    h_out = f["pos_out"]

    counts_in = h_in.values()
    counts_out = h_out.values()

    # Always use requested display scales in mm for plotting:
    # TOP edges: 0, 13, 26, 39, 52
    # BOT edges: 0, 25, 50, 75, 100, 125, 150
    xedges_in = np.arange(0.0, (counts_in.shape[0] + 1) * 13.0, 13.0)
    yedges_in = np.arange(0.0, (counts_in.shape[1] + 1) * 13.0, 13.0)
    xedges_out = np.arange(0.0, (counts_out.shape[0] + 1) * 25.0, 25.0)
    yedges_out = np.arange(0.0, (counts_out.shape[1] + 1) * 25.0, 25.0)

    print(f"pos_in  : shape={counts_in.shape}, Xedges={xedges_in}, Yedges={yedges_in}")
    print(f"pos_out : shape={counts_out.shape}, Xedges={xedges_out}, Yedges={yedges_out}")

    fig, axes = plt.subplots(1, 2, figsize=(14, 6))

    draw_heatmap(
        axes[0], counts_in, xedges_in, yedges_in,
        title="Hit position BEFORE target (TOP layer)\n4×4 pixels, 13 mm/pixel",
        unit="mm", cmap="viridis"
    )

    draw_heatmap(
        axes[1], counts_out, xedges_out, yedges_out,
        title="Hit position AFTER target (BOT layer)\n6×6 pixels, 25 mm/pixel",
        unit="mm", cmap="viridis"
    )

    plt.tight_layout()

    out = fname.replace(".root", "_heatmap.png")
    plt.savefig(out, dpi=150)
    print(f"Saved: {out}")
    plt.show()


if __name__ == "__main__":
    main()
