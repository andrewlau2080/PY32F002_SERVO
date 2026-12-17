#!/usr/bin/env python3
"""Compile and exercise the standalone model-save qualification policy."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
FILES = (
    "inc/servo_model_save_guard.h",
    "inc/servo_model_store.h",
    "tools/r14_host_sim/test_model_save_guard.c",
    "tools/r14_host_sim/run_model_save_guard.py",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    variants = {}
    all_results = []
    for variant, standard, sanitize in (("c99", "c99", False),
                                         ("c11", "c11", False),
                                         ("c99_ubsan", "c99", True),
                                         ("c11_ubsan", "c11", True)):
        with tempfile.TemporaryDirectory(prefix="model_save_guard_") as temp_dir:
            binary = Path(temp_dir) / ("test_model_save_guard_" + variant)
            command = ["cc", "-std=" + standard, "-Wall", "-Wextra", "-Werror",
                       "-I", str(ROOT / "inc"),
                       str(ROOT / "tools/r14_host_sim/test_model_save_guard.c"),
                       "-o", str(binary)]
            if sanitize:
                command.append("-fsanitize=undefined")
            build = subprocess.run(command, capture_output=True, text=True)
            (args.output / (variant + "_compile.log")).write_text(
                build.stdout + build.stderr)
            if build.returncode:
                raise SystemExit("Model-save guard compile failed: " + variant)
            result = subprocess.run([str(binary.resolve())], capture_output=True, text=True)
        text = result.stdout + result.stderr
        (args.output / (variant + "_results.txt")).write_text(text)
        passed = sum(line.startswith("PASS:") for line in result.stdout.splitlines())
        failed = sum(line.startswith("FAIL:") for line in result.stdout.splitlines())
        variants[variant] = {"exit_code": result.returncode,
                             "passed": passed, "failed": failed}
        all_results.append(text)
        if result.returncode:
            raise SystemExit("Model-save guard checks failed: " + variant)
    report = {
        "exit_code": 0,
        "passed": sum(item["passed"] for item in variants.values()),
        "failed": sum(item["failed"] for item in variants.values()),
        "variants": variants,
        "scope": "Standalone policy-header host regression. It is not yet wired to a production model builder or Servo_ModelStore_Save(), and does not validate real Flash timing or power loss.",
        "files_sha256": {
            name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest()
            for name in FILES
        },
    }
    (args.output / "all_results.txt").write_text("\n".join(all_results))
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print("Model-save guard checks:", report["passed"], "passed,",
          report["failed"], "failed")


if __name__ == "__main__":
    main()
