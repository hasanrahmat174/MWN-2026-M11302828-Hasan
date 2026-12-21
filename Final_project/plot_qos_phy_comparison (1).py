#!/usr/bin/env python3
"""Plot IEEE 802.11e QoS metrics with PHY-rate comparison curves.

Expected CSV filename pattern:
  qos_source_rate_<load>Kbps_phy_<PHY>Mbps_run_<run>_pkt_<size>B.csv

The script produces three plots for EACH traffic category. Each plot compares
PHY data rates 6, 12, 24, and 54 Mbps. Runs are averaged when multiple runs
are available.

Examples:
  python3 plot_qos_phy_comparison.py --runs 1 2
  python3 plot_qos_phy_comparison.py --runs 1 2 --fixed-packet-size 512 --jitter-load 1000
"""
import argparse
import csv
import glob
import os
import sys
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

PHY_RATES = [6, 12, 24, 54]
TRAFFIC_ORDER = ["Voice", "Video", "Data", "Background"]
LABELS = {
    "Voice": "STA 1 - Voice (AC_VO)",
    "Video": "STA 2 - Video (AC_VI)",
    "Data": "STA 3 - Best Effort (AC_BE)",
    "Background": "STA 4 - Background (AC_BK)",
}

def parse_args():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--phy-rates", nargs="+", type=int, default=PHY_RATES,
                   choices=PHY_RATES, help="PHY rates to compare")
    p.add_argument("--runs", nargs="+", type=int, default=[1, 2],
                   help="Random run numbers to average")
    p.add_argument("--fixed-packet-size", type=int, default=512,
                   help="Packet size for delay/load and loss/load plots")
    p.add_argument("--jitter-load", type=int, default=1000,
                   help="Fixed offered load per STA for jitter/packet-size plot")
    p.add_argument("--input-dir", default=".")
    p.add_argument("--output-dir", default=".")
    return p.parse_args()

def read_data(args):
    pattern = os.path.join(
        args.input_dir,
        "qos_source_rate_*Kbps_phy_*Mbps_run_*_pkt_*B.csv"
    )
    required = {
        "experiment", "phy_rate_mbps", "source_rate_kbps",
        "packet_size_bytes", "run", "traffic",
        "mean_delay_ms", "mean_jitter_ms", "packet_loss_percent"
    }
    data = []
    for filename in glob.glob(pattern):
        try:
            with open(filename, newline="", encoding="utf-8") as f:
                reader = csv.DictReader(f)
                if not required.issubset(reader.fieldnames or []):
                    print(f"WARNING: Missing required columns: {filename}")
                    continue
                for row in reader:
                    if row["experiment"].strip() != "source":
                        continue
                    traffic = row["traffic"].strip()
                    if traffic not in TRAFFIC_ORDER:
                        continue
                    phy = int(float(row["phy_rate_mbps"]))
                    run = int(float(row["run"]))
                    if phy not in args.phy_rates or run not in args.runs:
                        continue
                    loss = float(row["packet_loss_percent"])
                    if not 0.0 <= loss <= 100.0:
                        print(f"WARNING: Invalid packet loss {loss} in {filename}; row skipped.")
                        continue
                    data.append({
                        "phy": phy,
                        "run": run,
                        "traffic": traffic,
                        "load": float(row["source_rate_kbps"]),
                        "size": int(float(row["packet_size_bytes"])),
                        "delay": float(row["mean_delay_ms"]),
                        "jitter": float(row["mean_jitter_ms"]),
                        "loss": loss,
                    })
        except (OSError, ValueError, KeyError) as exc:
            print(f"WARNING: Could not read {filename}: {exc}")
    return data

def average_by_phy(rows, x_field, y_field, filters):
    # Each point is averaged over all selected random runs for a given PHY rate.
    accum = defaultdict(lambda: [0.0, 0])
    for row in rows:
        if any(row[k] != v for k, v in filters.items()):
            continue
        key = (row["phy"], row[x_field])
        accum[key][0] += row[y_field]
        accum[key][1] += 1
    result = defaultdict(list)
    for (phy, x), (total, count) in accum.items():
        if count:
            result[phy].append((x, total / count))
    for points in result.values():
        points.sort(key=lambda pair: pair[0])
    return result

def make_plot(data, traffic, metric_title, x_label, y_label, filename, output_dir):
    fig, ax = plt.subplots(figsize=(10, 6))
    plotted = False
    for phy in PHY_RATES:
        points = data.get(phy, [])
        if not points:
            continue
        x, y = zip(*points)
        ax.plot(x, y, marker="o", linewidth=2, markersize=5,
                label=f"PHY {phy} Mbps")
        plotted = True
    if not plotted:
        plt.close(fig)
        print(f"WARNING: No matching data for {traffic} - {metric_title}")
        return
    ax.set_title(f"{metric_title} - {LABELS[traffic]}")
    ax.set_xlabel(x_label)
    ax.set_ylabel(y_label)
    ax.grid(True, linestyle="--", alpha=0.5)
    ax.legend(title="PHY Data Rate")
    fig.tight_layout()
    path = os.path.join(output_dir, filename)
    fig.savefig(path, dpi=300)
    plt.close(fig)
    print("Saved:", path)

def main():
    args = parse_args()
    os.makedirs(args.output_dir, exist_ok=True)
    rows = read_data(args)
    if not rows:
        print("ERROR: No matching source-experiment CSV files found.")
        print("Run the C++ simulation for every PHY rate, load, packet size, and run.")
        sys.exit(1)

    phy_tag = "-".join(str(p) for p in args.phy_rates)
    generated = 0

    for traffic in TRAFFIC_ORDER:
        traffic_rows = [r for r in rows if r["traffic"] == traffic]

        # 1) Offered Load vs Mean Delay, fixed packet size.
        delay = average_by_phy(
            traffic_rows, "load", "delay",
            {"size": args.fixed_packet_size}
        )
        before = generated
        make_plot(
            delay, traffic, "Offered Load vs Mean Delay",
            "Offered Load per STA (Kbps)", "Mean Delay (ms)",
            f"delay_vs_offered_load_{traffic}_PHY_{phy_tag}_pkt_{args.fixed_packet_size}B.png",
            args.output_dir
        )
        generated += int(any(delay.get(p) for p in args.phy_rates))

        # 2) Mean Jitter vs Packet Size, fixed offered load.
        jitter = average_by_phy(
            traffic_rows, "size", "jitter",
            {"load": args.jitter_load}
        )
        make_plot(
            jitter, traffic, "Mean Jitter vs Packet Size",
            "Packet Size (bytes)", "Mean Jitter (ms)",
            f"jitter_vs_packet_size_{traffic}_PHY_{phy_tag}_load_{args.jitter_load}Kbps.png",
            args.output_dir
        )
        generated += int(any(jitter.get(p) for p in args.phy_rates))

        # 3) Packet Loss vs Offered Load, fixed packet size.
        loss = average_by_phy(
            traffic_rows, "load", "loss",
            {"size": args.fixed_packet_size}
        )
        make_plot(
            loss, traffic, "Packet Loss vs Offered Load",
            "Offered Load per STA (Kbps)", "Packet Loss (%)",
            f"packet_loss_vs_offered_load_{traffic}_PHY_{phy_tag}_pkt_{args.fixed_packet_size}B.png",
            args.output_dir
        )
        generated += int(any(loss.get(p) for p in args.phy_rates))

    print(f"Read {len(rows)} CSV traffic rows.")
    print(f"Generated {generated} plot(s).")
    print("Each PHY curve averages the selected random runs.")
    print("Only measured values are plotted; no artificial smoothing is applied.")

if __name__ == "__main__":
    main()
