
import csv
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt


def generate_timeline(input_file, output_file):

    with open(input_file, newline="") as file:
        rows = list(csv.DictReader(file))

    if not rows:
        raise ValueError("Timeline is empty")

    cycles = [int(row["cycle"]) for row in rows]

    threads = [
        f'P{row["pid"]}-T{row["thread"]}'
        for row in rows
    ]

    unique_threads = list(dict.fromkeys(threads))

    fig, axes = plt.subplots(
        5, 1,
        figsize=(16, 12),
        sharex=True
    )

    # 1. CPU execution timeline.
    for index, thread in enumerate(unique_threads):

        active_cycles = [
            cycle
            for cycle, name in zip(cycles, threads)
            if name == thread
        ]

        axes[0].barh(
            [index] * len(active_cycles),
            [1] * len(active_cycles),
            left=[c - 0.5 for c in active_cycles],
            height=0.65,
            label=thread
        )

    axes[0].set_yticks(range(len(unique_threads)))
    axes[0].set_yticklabels(unique_threads)
    axes[0].set_title("CPU Execution per Thread")
    axes[0].set_ylabel("Thread")

    # 2. Virtual page access timeline.
    pages = [int(row["page"]) for row in rows]

    axes[1].scatter(cycles, pages, s=15)
    axes[1].set_title("Virtual Page Accesses")
    axes[1].set_ylabel("Page number")

    # 3. Page fault timeline.
    faults = [
        int(row["cycle"])
        for row in rows
        if row["page_fault"] == "1"
    ]

    axes[2].scatter(
        faults,
        [1] * len(faults),
        marker="x",
        label="Page fault"
    )

    axes[2].set_title("Page Fault Timeline")
    axes[2].set_yticks([1])
    axes[2].set_yticklabels(["Fault"])
    axes[2].set_ylim(0, 2)
    axes[2].legend(loc="upper right")

    # 4. TLB hits and misses.
    hits = [
        int(row["cycle"])
        for row in rows
        if row["tlb_hit"] == "1"
    ]

    misses = [
        int(row["cycle"])
        for row in rows
        if row["tlb_hit"] == "0"
    ]

    axes[3].scatter(
        hits,
        [1] * len(hits),
        label="TLB Hit"
    )

    axes[3].scatter(
        misses,
        [0] * len(misses),
        marker="x",
        label="TLB Miss"
    )

    axes[3].set_yticks([0, 1])
    axes[3].set_yticklabels(["Miss", "Hit"])
    axes[3].set_ylim(-0.5, 1.5)
    axes[3].set_title("TLB Hit and Miss Timeline")
    axes[3].legend(loc="upper right")

    # 5. Context and thread switches.
    context_switches = [
        int(row["cycle"])
        for row in rows
        if row["context_switch"] == "1"
    ]

    thread_switches = [
        int(row["cycle"])
        for row in rows
        if row["thread_switch"] == "1"
    ]

    axes[4].scatter(
        context_switches,
        [1] * len(context_switches),
        marker="s",
        label="Context switch"
    )

    axes[4].scatter(
        thread_switches,
        [0] * len(thread_switches),
        marker="o",
        label="Thread switch"
    )

    axes[4].set_yticks([0, 1])
    axes[4].set_yticklabels(["Thread", "Context"])
    axes[4].set_ylim(-0.5, 1.5)
    axes[4].set_title("Context and Thread Switches")
    axes[4].set_xlabel("CPU Cycle")
    axes[4].legend(loc="upper right")

    for ax in axes:
        ax.grid(True, alpha=0.2)
        ax.set_xlim(0.5, max(cycles) + 0.5)

    name = Path(input_file).stem.replace("_", " ")

    fig.suptitle(
        f"Virtual Memory and CPU Simulation: {name}",
        fontsize=16
    )

    fig.tight_layout(rect=[0, 0, 1, 0.96])

    Path(output_file).parent.mkdir(
        parents=True,
        exist_ok=True
    )

    fig.savefig(
        output_file,
        dpi=200,
        bbox_inches="tight"
    )

    plt.close(fig)

    print(f"Graph saved: {output_file}")


if __name__ == "__main__":

    if len(sys.argv) != 3:
        print("Usage: python3 plotter.py INPUT.csv OUTPUT.png")
        sys.exit(1)

    generate_timeline(sys.argv[1], sys.argv[2])
