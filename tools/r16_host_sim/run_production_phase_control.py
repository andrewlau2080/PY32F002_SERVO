#!/usr/bin/env python3
"""Compile production servo_control.c with the opt-in phase controller."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
FILES = (
    "inc/lcdm_production_motion.h",
    "inc/lcdm_raw_velocity_guard.h",
    "inc/lcdm_motion_phase.h",
    "inc/servo_adc_rail_guard.h",
    "src/servo_control.c",
    "tools/r03_host_sim/test_velocity.c",
    "tools/r16_host_sim/run_production_phase_control.py",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    variants = {}
    all_results = []
    for standard, sanitize in (("c99", False), ("c11", False),
                               ("c99_ubsan", True), ("c11_ubsan", True)):
        binary = args.output / ("test_production_phase_control_" + standard)
        std = "c99" if standard.startswith("c99") else "c11"
        command = [
            "cc", "-std=" + std, "-Wall", "-Wextra", "-Wno-unused-variable", "-Werror",
            "-DSERVO_PRODUCTION_LCDM=1", "-DSERVO_ENABLE_LCDM_PRODUCTION_PHASE=1",
            "-DBOARD_TSSOP20_DEBUG_PINS=1",
            "-I", str(ROOT / "tools/r02_host_sim"), "-I", str(ROOT / "inc"),
            str(ROOT / "tools/r03_host_sim/test_velocity.c"),
            str(ROOT / "src/servo_control.c"),
        ]
        if sanitize:
            command.append("-fsanitize=undefined")
        command += ["-o", str(binary)]
        build = subprocess.run(command, capture_output=True, text=True)
        (args.output / (standard + "_compile.log")).write_text(
            build.stdout + build.stderr)
        if build.returncode:
            raise SystemExit("Production phase harness failed to compile: " + standard)
        result = subprocess.run([str(binary.resolve())], capture_output=True, text=True)
        (args.output / (standard + "_results.txt")).write_text(
            result.stdout + result.stderr)
        variants[standard] = {
            "exit_code": result.returncode,
            "passed": sum(line.startswith("PASS:") for line in result.stdout.splitlines()),
            "failed": sum(line.startswith("FAIL:") for line in result.stdout.splitlines()),
        }
        all_results.append(result.stdout + result.stderr)
        if result.returncode:
            raise SystemExit("Production feedback phase checks failed: " + standard)
    (args.output / "results.txt").write_text("\n".join(all_results))
    report = {
        "exit_code": 0,
        "passed": sum(v["passed"] for v in variants.values()),
        "failed": sum(v["failed"] for v in variants.values()),
        "variants": variants,
        "scope": "Production servo_control.c compiled with the opt-in phase path and injected feedback; no physical motor, bridge, or PWM capture.",
        "files_sha256": {
            name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest()
            for name in FILES
        },
    }
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))
    if result.returncode:
        raise SystemExit("Production feedback phase checks failed")


if __name__ == "__main__":
    main()
