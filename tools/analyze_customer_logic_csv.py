#!/usr/bin/env python3
"""Summarize exported Saleae digital CSV transitions without assuming pin mapping."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import re
import statistics
from pathlib import Path

CHANNEL_RE = re.compile(r"\b(?:Channel\s*|Ch\s*)([2367])\b", re.IGNORECASE)


def analyze(path: Path, cluster_gap_us: float, min_burst_ms: float) -> dict:
    source = path.read_bytes()
    with path.open(newline="", encoding="utf-8-sig", errors="replace") as stream:
        reader = csv.DictReader(stream)
        if not reader.fieldnames:
            raise ValueError(f"{path}: missing CSV header")
        fields = {name.strip(): name for name in reader.fieldnames}
        time_name = next((actual for name, actual in fields.items()
                          if re.fullmatch(r"time\s*\[s\]", name, re.IGNORECASE)), None)
        if time_name is None:
            raise ValueError(f"{path}: expected Time[s] column")
        channel_names = {}
        for name, actual in fields.items():
            match = CHANNEL_RE.search(name)
            if match:
                channel_names[int(match.group(1))] = actual
        if set(channel_names) != {2, 3, 6, 7}:
            raise ValueError(f"{path}: expected Channel 2/3/6/7, found {sorted(channel_names)}")

        transitions = {channel: [] for channel in channel_names}
        first_time = last_time = None
        rows = 0
        previous = {channel: None for channel in channel_names}
        for row in reader:
            try:
                timestamp = float(row[time_name])
            except (TypeError, ValueError):
                continue
            first_time = timestamp if first_time is None else first_time
            last_time = timestamp
            rows += 1
            for channel, name in channel_names.items():
                value_text = (row.get(name) or "").strip().lower()
                if value_text not in ("0", "1"):
                    continue
                value = int(value_text)
                if value != previous[channel]:
                    transitions[channel].append((timestamp, value))
                    previous[channel] = value

    if rows == 0 or first_time is None or last_time is None:
        raise ValueError(f"{path}: no timestamped digital rows")

    bursts_by_channel = {}
    for channel, events in transitions.items():
        clusters = []
        current = []
        for event in events:
            if current and (event[0] - current[-1][0]) * 1e6 > cluster_gap_us:
                if (current[-1][0] - current[0][0]) * 1000 >= min_burst_ms:
                    clusters.append(current)
                current = []
            current.append(event)
        if current and (current[-1][0] - current[0][0]) * 1000 >= min_burst_ms:
            clusters.append(current)

        summaries = []
        for cluster in clusters:
            high_us = []
            low_us = []
            rising_edges = []
            for (t0, v0), (t1, _v1) in zip(cluster, cluster[1:]):
                duration = (t1 - t0) * 1e6
                (high_us if v0 == 1 else low_us).append(duration)
                if v0 == 0:
                    rising_edges.append(t0)
            periods_us = [(b - a) * 1e6 for a, b in zip(rising_edges, rising_edges[1:])]
            median_high = statistics.median(high_us) if high_us else None
            median_low = statistics.median(low_us) if low_us else None
            median_period = statistics.median(periods_us) if periods_us else None
            summaries.append({
                "start_s": round(cluster[0][0], 9),
                "end_s": round(cluster[-1][0], 9),
                "duration_ms": round((cluster[-1][0] - cluster[0][0]) * 1000, 3),
                "transition_count": len(cluster) - 1,
                "median_period_us": round(median_period, 3) if median_period is not None else None,
                "median_high_us": round(median_high, 3) if median_high is not None else None,
                "median_low_us": round(median_low, 3) if median_low is not None else None,
                "median_high_fraction_pct": round(100 * median_high / median_period, 2)
                if median_high is not None and median_period else None,
            })
        bursts_by_channel[str(channel)] = {
            "transition_count": max(0, len(events) - 1),
            "initial_level": events[0][1] if events else None,
            "final_level": events[-1][1] if events else None,
            "qualifying_burst_count": len(summaries),
            "bursts": summaries,
        }

    return {
        "file": str(path),
        "bytes": len(source),
        "sha256": hashlib.sha256(source).hexdigest(),
        "rows": rows,
        "capture_span_s": round(last_time - first_time, 9),
        "channel_mapping_assumed": False,
        "burst_rule": {
            "maximum_transition_gap_us": cluster_gap_us,
            "minimum_burst_duration_ms": min_burst_ms,
            "interpretation": "descriptive segmentation only; does not identify drive/brake/coast polarity",
        },
        "channels": bursts_by_channel,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", nargs="+", type=Path)
    parser.add_argument("--cluster-gap-us", type=float, default=150.0)
    parser.add_argument("--min-burst-ms", type=float, default=4.0)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.cluster_gap_us <= 0 or args.min_burst_ms <= 0:
        parser.error("burst thresholds must be positive")
    report = {
        "analysis": "Saleae Logic 1 digital CSV transition and burst summary",
        "files": [analyze(path, args.cluster_gap_us, args.min_burst_ms) for path in args.csv],
        "limitations": [
            "channel-to-bridge mapping and active polarity are unknown",
            "digital exports contain no analog current, motor voltage, or angle feedback",
            "burst segmentation is descriptive and does not assign customer control phases",
        ],
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({
        "output": str(args.output),
        "files": [{
            "name": item["file"],
            "rows": item["rows"],
            "capture_span_s": item["capture_span_s"],
            "transition_counts": {ch: data["transition_count"] for ch, data in item["channels"].items()},
            "burst_counts": {ch: data["qualifying_burst_count"] for ch, data in item["channels"].items()},
        } for item in report["files"]],
    }, indent=2))


if __name__ == "__main__":
    main()
