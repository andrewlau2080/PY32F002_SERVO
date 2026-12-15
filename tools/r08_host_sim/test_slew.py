#!/usr/bin/env python3
"""Exercise production LCDM duty slew through its output-guard helper."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = r"""
#include <assert.h>
#include <stdint.h>
#include "lcdm_output_guard.h"

int main(void)
{
  LcdmOutputGuardState state = {0, 0U, 0U};
  int16_t applied = 0;
  LcdmOutputGuardResult result;

  result = LcdmOutputGuard_Apply(&state, 0U, 500, 0, 8U, 180U,
                                 80U, 0U, &applied);
  assert(result == LCDM_OUTPUT_GUARD_READY && applied == 0);
  result = LcdmOutputGuard_Apply(&state, 1U, 500, 0, 8U, 180U,
                                 80U, 1U, &applied);
  assert(result == LCDM_OUTPUT_GUARD_READY && applied == 80);
  result = LcdmOutputGuard_Apply(&state, 5U, 500, 0, 8U, 180U,
                                 80U, 4U, &applied);
  assert(result == LCDM_OUTPUT_GUARD_READY && applied == 320);

  result = LcdmOutputGuard_Apply(&state, 6U, 50, 200, 8U, 180U,
                                 80U, 0U, &applied);
  assert(result == LCDM_OUTPUT_GUARD_READY && applied == 50);
  result = LcdmOutputGuard_Apply(&state, 7U, 0, 200, 8U, 180U,
                                 80U, 1U, &applied);
  assert(result == LCDM_OUTPUT_GUARD_READY && applied == 0);

  state = (LcdmOutputGuardState){1, 0U, 0U};
  result = LcdmOutputGuard_Apply(&state, 8U, -100, 200, 8U, 180U,
                                 80U, 1U, &applied);
  assert(result == LCDM_OUTPUT_GUARD_READY && applied == 120);
  state.output_dir = 0;
  result = LcdmOutputGuard_Apply(&state, 9U, -200, 0, 8U, 180U,
                                 80U, 1U, &applied);
  assert(result == LCDM_OUTPUT_GUARD_READY && applied == -80);
  return 0;
}
"""

with tempfile.TemporaryDirectory(prefix="servo_slew_") as directory:
    test = Path(directory) / "slew.c"
    binary = Path(directory) / "slew"
    test.write_text(source)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-I", str(root / "inc"), str(test), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("LCDM production output guard slew: 7 checks passed")
