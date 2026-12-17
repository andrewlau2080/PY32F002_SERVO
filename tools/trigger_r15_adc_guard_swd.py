#!/usr/bin/env python3
"""Exercise the production ADC rail/stale guard through an SWD-only override.

Requires a production LCDM diagnostic ELF built with --force-coast and
--r15-adc-fault-injection. It writes only diagnostic control words in RAM;
the image itself compiles the H-bridge into permanent coast.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
import subprocess
import time
from unittest.mock import patch

INJECTION_KEY = 0x52313541
ADC_FAULT_STATE = 5


def read_symbols(elf: Path) -> dict[str, int]:
    names = {
        "g_r15_adc_injection_key", "g_r15_adc_injection_raw",
        "g_r15_adc_injection_age_ms", "s_status", "s_last_raw",
        "s_adc_raw_sample_ms", "s_duty", "s_state", "uwTick",
    }
    found: dict[str, int] = {}
    for line in subprocess.check_output(
            ["arm-none-eabi-nm", "-a", "-n", str(elf)], text=True).splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[-1] in names:
            found[parts[-1]] = int(parts[0], 16)
    missing = sorted(names - found.keys())
    if missing:
        raise SystemExit("Selected ELF lacks required SWD symbols: " + ", ".join(missing))
    return found


def u32(target, address: int) -> int:
    # pyOCD's read32 rejects unaligned SRAM symbols (e.g. the enum-sized
    # H-bridge state follows a 16-bit duty field). Byte reads are safe here.
    return int.from_bytes(bytes(target.read_memory_block8(address, 4)), "little")


def u8(target, address: int) -> int:
    return int(target.read8(address, now=True)) & 0xFF


def i16(target, address: int) -> int:
    value = int(target.read16(address, now=True)) & 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def write16(target, address: int, value: int) -> None:
    target.write_memory_block8(address, list(int(value).to_bytes(2, "little")))


def snapshot(target, addr: dict[str, int]) -> dict:
    sample_ms = u32(target, addr["s_adc_raw_sample_ms"])
    now_ms = u32(target, addr["uwTick"])
    return {
        "tick_ms": now_ms,
        "sample_ms": sample_ms,
        "sample_age_ms": (now_ms - sample_ms) & 0xFFFFFFFF,
        "raw_adc": int(target.read16(addr["s_last_raw"], now=True)),
        # This build uses -fshort-enums: ServoState and HBridgeState are bytes;
        # ServoStatus.motor_duty is at offset 10 (not 12).
        "state": u8(target, addr["s_status"]),
        "motor_duty": i16(target, addr["s_status"] + 10),
        "input_valid": bool(u8(target, addr["s_status"] + 12)),
        "bridge_duty": i16(target, addr["s_duty"]),
        "bridge_state": u8(target, addr["s_state"]),
    }


def wait_for(target, addr, predicate, timeout_s: float) -> dict:
    deadline = time.monotonic() + timeout_s
    last = snapshot(target, addr)
    while time.monotonic() < deadline:
        if predicate(last):
            return last
        time.sleep(0.01)
        last = snapshot(target, addr)
    return last


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--uid", required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--compat", default="/home/andrew/.local/share/servo_swd/dq110_pyocd_hid_compat.py")
    parser.add_argument("--pack", default="/home/andrew/ARTERY/DQ110_FW/1.2.8.pack")
    args = parser.parse_args()

    image = args.elf.read_bytes()
    manifest = json.loads(args.manifest.read_text())
    if not (manifest.get("force_coast") and manifest.get("r15_adc_fault_injection") and
            manifest.get("production_lcdm") and manifest.get("target") == "py32f002ax5"):
        parser.error("manifest must identify a TSSOP20 production LCDM force-coast R15 injection image")
    if b"P50 V10.6" not in image:
        parser.error("selected ELF lacks the project's P50 V10.6 LCDM version marker")
    if args.output.exists():
        parser.error("output exists; choose a new evidence path")
    addr = read_symbols(args.elf)

    os.environ["PYOCD_USB_BACKEND"] = "hidapiusb"
    with patch("runpy.run_module"):
        runpy.run_path(args.compat)
    from pyocd.core.helpers import ConnectHelper

    options = {
        "frequency": 500000, "connect_mode": "attach", "pack": args.pack,
        "resume_on_disconnect": False, "cache.enable_memory": False,
        "cache.enable_register": False, "cmsis_dap.prefer_v1": True,
        "cmsis_dap.limit_packets": True, "cmsis_dap.deferred_transfers": False,
    }
    session = ConnectHelper.session_with_chosen_probe(
        unique_id=args.uid, target_override="py32f002ax5", blocking=False,
        auto_open=False, options=options)
    if session is None:
        raise SystemExit("Selected DAPLink probe was not found")

    session.open()
    try:
        target = session.target
        state = str(target.get_state())
        if not state.endswith("RUNNING"):
            raise SystemExit("Refusing injection: core is not running: " + state)
        initial = snapshot(target, addr)
        if initial["bridge_duty"] != 0 or initial["motor_duty"] != 0:
            raise SystemExit("Refusing injection: precondition requires zero bridge and status duty")

        target.write32(addr["g_r15_adc_injection_key"], INJECTION_KEY)
        write16(target, addr["g_r15_adc_injection_raw"], 4095)
        target.write_memory_block8(addr["g_r15_adc_injection_age_ms"], [0])
        rail = wait_for(target, addr,
                        lambda x: x["state"] == ADC_FAULT_STATE and x["raw_adc"] >= 4091,
                        2.0)
        if rail["state"] != ADC_FAULT_STATE or rail["bridge_duty"] != 0:
            target.write32(addr["g_r15_adc_injection_key"], 0)
            raise SystemExit("High-rail injection did not produce ADC_FAULT/zero bridge: " +
                             json.dumps(rail, sort_keys=True))

        write16(target, addr["g_r15_adc_injection_raw"], 0)
        low_rail = wait_for(target, addr,
                            lambda x: x["state"] == ADC_FAULT_STATE and x["raw_adc"] <= 4,
                            2.0)
        if low_rail["state"] != ADC_FAULT_STATE or low_rail["bridge_duty"] != 0:
            raise SystemExit("Low-rail injection did not produce ADC_FAULT/zero bridge: " +
                             json.dumps(low_rail, sort_keys=True))

        write16(target, addr["g_r15_adc_injection_raw"], 2000)
        target.write_memory_block8(addr["g_r15_adc_injection_age_ms"], [5])
        stale = wait_for(target, addr,
                         lambda x: x["state"] == ADC_FAULT_STATE and
                         x["raw_adc"] == 2000 and x["sample_age_ms"] >= 5 and
                         x["bridge_duty"] == 0,
                         0.15)
        if stale["state"] != ADC_FAULT_STATE or stale["bridge_duty"] != 0:
            raise SystemExit("Stale-sample injection did not remain faulted/coasted")

        target.write_memory_block8(addr["g_r15_adc_injection_age_ms"], [0])
        recovered = wait_for(target, addr,
                             lambda x: x["state"] != ADC_FAULT_STATE,
                             1.0)
        if recovered["state"] == ADC_FAULT_STATE or recovered["bridge_duty"] != 0:
            raise SystemExit("Eight fresh healthy batches did not release fault in coast")

        target.write32(addr["g_r15_adc_injection_key"], 0)
        time.sleep(0.05)
        final = snapshot(target, addr)
        no_signal_samples = []
        for _ in range(16):
            no_signal_samples.append(snapshot(target, addr))
            time.sleep(0.02)
        no_signal_coast = all(
            (sample["state"] == 0) and (not sample["input_valid"]) and
            (sample["motor_duty"] == 0) and (sample["bridge_duty"] == 0)
            for sample in no_signal_samples)
        report = {
            "probe_uid": args.uid,
            "core_start": state,
            "core_end": str(target.get_state()),
            "elf_sha256": hashlib.sha256(image).hexdigest(),
            "manifest": str(args.manifest),
            "force_coast_build": True,
            "override_key_disabled_at_end": u32(target, addr["g_r15_adc_injection_key"]) == 0,
            "initial": initial,
            "high_rail_fault": rail,
            "low_rail_fault": low_rail,
            "stale_sample_fault": stale,
            "healthy_recovery": recovered,
            "final": final,
            "no_signal_coast_sample_count": len(no_signal_samples),
            "no_signal_coast": no_signal_coast,
            "no_signal_start": no_signal_samples[0],
            "no_signal_end": no_signal_samples[-1],
            "high_rail_pass": rail["state"] == ADC_FAULT_STATE and rail["bridge_duty"] == 0,
            "low_rail_pass": low_rail["state"] == ADC_FAULT_STATE and low_rail["bridge_duty"] == 0,
            "stale_pass": stale["state"] == ADC_FAULT_STATE and stale["bridge_duty"] == 0,
            "recovery_pass": recovered["state"] != ADC_FAULT_STATE and recovered["bridge_duty"] == 0,
            "no_signal_coast_pass": no_signal_coast,
            "motor_drive": False,
            "flash_written": False,
            "note": "SWD overrides sampled ADC in RAM; this exercises production guard and force-coast bridge path, not sensor wiring or analog electrical faults.",
        }
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(report, indent=2) + "\n")
        print(json.dumps(report, indent=2))
    finally:
        try:
            target.write32(addr["g_r15_adc_injection_key"], 0)
        except Exception:
            pass
        session.close()


if __name__ == "__main__":
    main()
