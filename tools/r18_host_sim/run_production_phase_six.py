#!/usr/bin/env python3
"""Run six R18 command segments through production servo_control.c with the opt-in phase path."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
FILES = (
    "tools/servo_control_host_sim.c",
    "src/servo_control.c",
    "src/servo_adaptive.c",
    "inc/lcdm_production_motion.h",
    "inc/lcdm_motion_phase.h",
    "inc/lcdm_brake_predictor.h",
    "inc/servo_adc_rail_guard.h",
    "tools/r18_host_sim/run_production_phase_six.py",
)
MOVES = ((1000, 1500), (1500, 2000), (2000, 1500),
         (1500, 1000), (1000, 2000), (2000, 1000))


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    csv_path = args.output / "production_phase_six.csv"
    with tempfile.TemporaryDirectory(prefix="servo_phase_six_") as temp_dir:
        binary = Path(temp_dir) / "servo_control_production_phase_six"
        compile_command = [
            "cc", "-std=c11", "-Wall", "-Wextra", "-Wno-unused-variable", "-Werror",
            "-DSERVO_PRODUCTION_LCDM=1", "-DSERVO_ENABLE_LCDM_PRODUCTION_PHASE=1",
            "-DBOARD_TSSOP20_DEBUG_PINS=0", "-I", str(ROOT / "tools/host_sim"),
            "-I", str(ROOT / "inc"), str(ROOT / "tools/servo_control_host_sim.c"),
            str(ROOT / "src/servo_control.c"), str(ROOT / "src/servo_adaptive.c"),
            "-o", str(binary),
        ]
        build = subprocess.run(compile_command, capture_output=True, text=True)
        (args.output / "compile.log").write_text(build.stdout + build.stderr)
        if build.returncode:
            raise SystemExit("Production six-segment phase simulation compile failed")
        run = subprocess.run([str(binary), str(csv_path)], capture_output=True, text=True)
    (args.output / "run.log").write_text(run.stdout + run.stderr)
    if run.returncode:
        raise SystemExit("Production six-segment phase simulation failed")

    with csv_path.open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    segments = []
    for index, (start, end) in enumerate(MOVES):
        segment_rows = [row for row in rows if int(row["segment"]) == index]
        if not segment_rows:
            raise SystemExit("Missing simulated segment " + str(index))
        final = segment_rows[-1]
        final_error = int(final["error_adc"])
        final_state = int(final["state"])
        peak_duty = max(abs(int(row["duty"])) for row in segment_rows)
        passed = final_state == 1 and abs(final_error) <= 10 and peak_duty <= 300
        segments.append({
            "segment": index,
            "command_us": [start, end],
            "rows": len(segment_rows),
            "final_state": final_state,
            "final_error_adc": final_error,
            "peak_abs_duty_permille": peak_duty,
            "passed": passed,
        })
    passed_count = sum(segment["passed"] for segment in segments)
    report = {
        "exit_code": 0 if passed_count == len(MOVES) else 1,
        "segments_passed": passed_count,
        "segments_total": len(MOVES),
        "segments": segments,
        "scope": "Production servo_control.c with the opt-in feedback phase path and the existing deterministic first-order host plant; no hardware, motor, bridge waveform, PWM capture, or real friction/backlash validation.",
        "files_sha256": {name: sha256(ROOT / name) for name in FILES},
        "csv_sha256": sha256(csv_path),
    }
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print("Production phase six-segment simulation:", passed_count, "/", len(MOVES))
    for segment in segments:
        print("segment", segment["segment"],
              "final_error_adc", segment["final_error_adc"],
              "peak_duty", segment["peak_abs_duty_permille"],
              "state", segment["final_state"])
    if passed_count != len(MOVES):
        raise SystemExit("Production phase six-segment acceptance failed")


if __name__ == "__main__":
    main()
