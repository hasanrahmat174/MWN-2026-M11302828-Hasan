#!/usr/bin/env python3
"""Plot NS-3 IEEE 802.11e QoS source-rate results for multiple PHY rates.

Run from the ns-3 project root after copying this script there:
    python3 plot_qos_source_rate.py

By default, reads PHY rates 6/12/24/54 Mbps and random runs 1..10,
then averages measurements from available runs at each source rate.
"""

import argparse
import csv
import glob
import os
import re
import sys
from collections import defaultdict

import matplotlib.pyplot as plt

TRAFFIC_ORDER = ["Voice", "Video", "Data", "Background"]
LABELS = {
    "Voice": "STA 1 - Voice (AC_VO)",
    "Video": "STA 2 - Video (AC_VI)",
    "Data": "STA 3 - Data (AC_BE)",
    "Background": "STA 4 - Background (AC_BK)",
}
METRICS = [
    ("throughput_mbps", "Throughput", "Mbps", "throughput_vs_source_rate"),
    ("mean_delay_ms", "Mean Delay", "ms", "delay_vs_source_rate"),
    ("packet_loss_percent", "Packet Loss", "%", "packet_loss_vs_source_rate"),
]


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--phy-rates", nargs="+", type=int,
                        default=[6, 12, 24, 54], choices=[6, 12, 24, 54],
                        help="PHY rates to plot (default: 6 12 24 54)")
    parser.add_argument("--runs", nargs="+", type=int,
                        default=list(range(1, 11)),
                        help="Random run numbers to include (default: 1..10)")
    parser.add_argument("--input-dir", default=".",
                        help="Directory containing NS-3 CSV files")
    return parser.parse_args()


def main():
    args = parse_args()
    # key = (PHY rate, traffic class, source rate); value = [sum, count]
    aggregate = defaultdict(lambda: [0.0, 0])
    files_read = []
    required = {"phy_rate_mbps", "source_rate_kbps", "run", "traffic",
                "throughput_mbps", "mean_delay_ms", "packet_loss_percent"}

    for phy_rate in args.phy_rates:
        for run in args.runs:
            pattern = os.path.join(
                args.input_dir,
                f"qos_source_rate_*Kbps_phy_{phy_rate}Mbps_run_{run}.csv")
            for filename in glob.glob(pattern):
                try:
                    with open(filename, newline="", encoding="utf-8") as f:
                        reader = csv.DictReader(f)
                        if not required.issubset(reader.fieldnames or []):
                            print(f"WARNING: Missing required columns: {filename}")
                            continue
                        row_count = 0
                        for row in reader:
                            traffic = row["traffic"].strip()
                            if traffic not in TRAFFIC_ORDER:
                                continue
                            row_phy = int(float(row["phy_rate_mbps"]))
                            row_run = int(float(row["run"]))
                            if row_phy != phy_rate or row_run != run:
                                continue
                            source_rate = float(row["source_rate_kbps"])
                            for metric, _, _, _ in METRICS:
                                key = (phy_rate, traffic, source_rate, metric)
                                aggregate[key][0] += float(row[metric])
                                aggregate[key][1] += 1
                            row_count += 1
                        if row_count:
                            files_read.append(filename)
                except (OSError, ValueError, KeyError) as exc:
                    print(f"WARNING: Could not read {filename}: {exc}")

    if not aggregate:
        print("ERROR: No valid source-rate CSV data found.")
        print("Expected names like: qos_source_rate_1000Kbps_phy_6Mbps_run_1.csv")
        sys.exit(1)

    for phy_rate in args.phy_rates:
        phy_has_data = any(k[0] == phy_rate for k in aggregate)
        if not phy_has_data:
            print(f"WARNING: No data found for PHY Rate {phy_rate} Mbps; skipped.")
            continue
        for metric, title, unit, filename_prefix in METRICS:
            fig, ax = plt.subplots(figsize=(11, 6.5))
            plotted = False
            for traffic in TRAFFIC_ORDER:
                points = []
                keys = [k for k in aggregate
                        if k[0] == phy_rate and k[1] == traffic and k[3] == metric]
                for key in keys:
                    _, _, source_rate, _ = key
                    total, count = aggregate[key]
                    if count:
                        points.append((source_rate, total / count))
                points.sort(key=lambda item: item[0])
                if points:
                    x, y = zip(*points)
                    ax.plot(x, y, marker="o", linewidth=2, markersize=5,
                            label=LABELS[traffic])
                    plotted = True
            if not plotted:
                plt.close(fig)
                continue
            ax.set_title(f"{title} versus Source Rate (IEEE 802.11e EDCA, PHY {phy_rate} Mbps)")
            ax.set_xlabel("Source Rate per STA (Kbps)")
            ax.set_ylabel(f"{title} ({unit})")
            ax.grid(True, linestyle="--", alpha=0.55)
            ax.legend()
            fig.tight_layout()
            output = f"{filename_prefix}_phy_{phy_rate}Mbps.png"
            fig.savefig(output, dpi=300)
            plt.close(fig)
            print(f"Saved: {output}")

    print(f"\nRead {len(set(files_read))} CSV file(s).")
    print("PHY rates with data:", ", ".join(
        str(rate) for rate in args.phy_rates
        if any(k[0] == rate for k in aggregate)))
    print("Each plotted point is the arithmetic mean across available runs.")
    print("The script plots measured simulation results; it does not smooth or force QoS separation.")


if __name__ == "__main__":
    main()
