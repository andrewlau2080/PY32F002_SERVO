#!/usr/bin/env python3
"""Summarize R12 motion metrics from read_r01_symbols_swd.py JSONL traces.

This reports measurements only. It never assigns a product pass/fail result.
"""

import argparse
import json
from pathlib import Path
import sys


def load_trace(path):
    candidates = []
    for line_no, line in enumerate(Path(path).read_text().splitlines(), 1):
        if not line.strip():
            continue
        try:
            row = json.loads(line)
        except json.JSONDecodeError as exc:
            raise ValueError(f"{path}:{line_no}: invalid JSON: {exc}") from exc
        symbols = row.get("symbols", {})
        trace = symbols.get("g_lcdm_motion_phase_trace")
        if isinstance(trace, list) and trace:
            candidates.append((len(trace), row, trace))
        summary_trace = row.get("motion_trace")
        if isinstance(summary_trace, list) and summary_trace:
            candidates.append((len(summary_trace), row, summary_trace))
    if not candidates:
        raise ValueError("no non-empty g_lcdm_motion_phase_trace/motion_trace found")
    _, row, trace = max(candidates, key=lambda item: item[0])
    symbols = row.get("symbols", {})
    target = symbols.get("g_lcdm_motion_phase_target_adc")
    if target is None:
        target = row.get("motion_target_adc")
    if target is None:
        target = row.get("target_adc")
    if target is None:
        raise ValueError("trace row lacks g_lcdm_motion_phase_target_adc")
    points = []
    for item in trace:
        if not all(key in item for key in ("elapsed_ms", "feedback_adc", "velocity_q4")):
            raise ValueError("trace points must contain elapsed_ms, feedback_adc, velocity_q4")
        points.append({
            "t": int(item["elapsed_ms"]),
            "feedback": int(item["feedback_adc"]),
            "velocity_q4": int(item["velocity_q4"]),
            "duty": int(item.get("final_duty", item.get("final_duty_permille", 0))),
        })
    points.sort(key=lambda item: item["t"])
    if len(points) < 2:
        raise ValueError("at least two trace points are required")
    if any(points[i]["t"] <= points[i - 1]["t"] for i in range(1, len(points))):
        raise ValueError("elapsed_ms values must be strictly increasing")
    return int(target), points, symbols


def analyze(target, points, error_band, speed_band_q4, dwell_ms, max_gap_ms):
    start = points[0]["feedback"]
    direction = 1 if target > start else (-1 if target < start else 0)
    overshoot = max(
        max(0, (point["feedback"] - target) * direction)
        for point in points
    ) if direction else 0
    intervals = [points[i]["t"] - points[i - 1]["t"] for i in range(1, len(points))]

    settle_start = None
    settle_end = None
    run_start = None
    previous_t = None
    for point in points:
        in_band = (abs(point["feedback"] - target) <= error_band and
                   abs(point["velocity_q4"]) <= speed_band_q4)
        if (not in_band or
                (previous_t is not None and point["t"] - previous_t > max_gap_ms)):
            run_start = None
        if in_band and run_start is None:
            run_start = point["t"]
        if in_band and run_start is not None and point["t"] - run_start >= dwell_ms:
            settle_start = run_start
            settle_end = point["t"]
            break
        previous_t = point["t"]

    jitter = None
    jitter_points = 0
    if settle_end is not None:
        tail = [p for p in points if settle_start <= p["t"] <= settle_end]
        if len(tail) >= 2 and all(
                tail[i]["t"] - tail[i - 1]["t"] <= max_gap_ms
                for i in range(1, len(tail))):
            jitter = max(p["feedback"] for p in tail) - min(p["feedback"] for p in tail)
            jitter_points = len(tail)

    return {
        "samples": len(points),
        "start_feedback_adc": start,
        "target_adc": target,
        "end_feedback_adc": points[-1]["feedback"],
        "end_error_adc": points[-1]["feedback"] - target,
        "max_overshoot_adc": overshoot,
        "peak_abs_velocity_q4_per_ms": max(abs(p["velocity_q4"]) for p in points),
        "peak_abs_velocity_adc_per_ms": max(abs(p["velocity_q4"]) for p in points) / 16.0,
        "settle_time_ms": (settle_start - points[0]["t"]) if settle_start is not None else None,
        "settle_dwell_observed_ms": (settle_end - settle_start) if settle_start is not None else None,
        "static_jitter_peak_to_peak_adc": jitter,
        "static_jitter_samples": jitter_points,
        "sample_interval_ms_min_max": [min(intervals), max(intervals)],
        "settle_unavailable_reason": (None if settle_start is not None else
            f"no continuous in-band trace for {dwell_ms} ms with gaps <= {max_gap_ms} ms"),
        "jitter_unavailable_reason": (None if jitter is not None else
            "no sufficiently dense post-settle window"),
        "criteria": {
            "error_band_adc": error_band,
            "speed_band_q4_per_ms": speed_band_q4,
            "dwell_ms": dwell_ms,
            "max_gap_ms": max_gap_ms,
        },
        "pass_fail": "not_assessed",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("--error-band-adc", type=int, required=True)
    parser.add_argument("--speed-band-q4", type=int, required=True)
    parser.add_argument("--dwell-ms", type=int, required=True)
    parser.add_argument("--max-gap-ms", type=int, required=True)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if min(args.error_band_adc, args.speed_band_q4, args.dwell_ms, args.max_gap_ms) < 0:
        parser.error("criteria values must be non-negative")
    try:
        target, points, _ = load_trace(args.trace)
        result = analyze(target, points, args.error_band_adc, args.speed_band_q4,
                         args.dwell_ms, args.max_gap_ms)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    encoded = json.dumps(result, indent=2, sort_keys=True) + "\n"
    if args.output:
        args.output.write_text(encoded)
    else:
        print(encoded, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
