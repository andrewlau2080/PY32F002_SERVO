#!/usr/bin/env python3
"""Host regression for the LCDM one-frame-per-observed-tick scheduler gate."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
FILES = (
    "inc/board_time.h",
    "inc/lcdm_runtime_scheduler.h",
    "src/app_entry.c",
    "src/board.c",
    "tools/read_r01_symbols_swd.py",
    "tools/r04_host_sim/test_runtime_scheduler.c",
    "tools/r04_host_sim/run_runtime_scheduler_tests.py",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    binary = args.output / "test_runtime_scheduler"
    cmd = ["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
           "-I", str(ROOT / "inc"),
           str(ROOT / "tools/r04_host_sim/test_runtime_scheduler.c"),
           "-o", str(binary)]
    build = subprocess.run(cmd, capture_output=True, text=True)
    (args.output / "compile.log").write_text(build.stdout + build.stderr)
    if build.returncode:
        raise SystemExit("Scheduler harness failed to compile")
    result = subprocess.run([str(binary.resolve())], capture_output=True, text=True)
    (args.output / "results.txt").write_text(result.stdout + result.stderr)
    report = {
        "files_sha256": {
            name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest()
            for name in FILES
        },
        "pass_count": result.stdout.count("PASS:"),
        "fail_count": result.stdout.count("FAIL:"),
        "exit_code": result.returncode,
        "scope": "Pure SysTick snapshot conversion and scheduler elapsed-time gate; no UI, timer register, UART, or motor hardware.",
    }
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print("Scheduler checks:", report["pass_count"], "passed,",
          report["fail_count"], "failed")
    if result.returncode:
        raise SystemExit("Scheduler checks failed")


if __name__ == "__main__":
    main()
