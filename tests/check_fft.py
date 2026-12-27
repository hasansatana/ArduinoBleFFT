"""Run the linked mathCalc::analyze on an emulated Cortex-M4."""
import cmath
import math
import struct
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_MCLASS, UC_MODE_THUMB
from unicorn.arm_const import (
    UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1,
    UC_ARM_REG_SP, UC_CPU_ARM_CORTEX_M4,
)


def check(target):
    cpu = Uc(UC_ARCH_ARM, UC_MODE_MCLASS | UC_MODE_THUMB)
    cpu.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M4)
    cpu.mem_map(0, 0x100000)
    cpu.mem_map(0x20000000, 0x40000)
    with Path(".pio/build", target, "firmware.elf").open("rb") as stream:
        elf = ELFFile(stream)
        for segment in elf.iter_segments():
            if segment["p_type"] == "PT_LOAD" and segment["p_filesz"]:
                cpu.mem_write(segment["p_vaddr"], segment.data())
        entry, = (s["st_value"] for s in elf.get_section_by_name(".symtab").iter_symbols()
                  if s.name.startswith("_ZN8mathCalc7analyzeE"))

    # Two reference arguments in R0/R1, return via a sentinel address in flash.
    source, output, stop = 0x20030000, 0x20031000, 0xffff0
    cases = {
        "silence": [0] * 100,
        "negative DC": [-1] * 100,
        "Nyquist": [-1, 1] * 50,
        "impulse": [1] + [0] * 99,
        "5 Hz": [math.sin(math.pi * i / 10) for i in range(100)],
    }
    for name, samples in cases.items():
        raw = struct.pack("<100f", *samples)
        cpu.mem_write(source, raw)
        cpu.mem_write(output, b"\xff" * 264)
        cpu.reg_write(UC_ARM_REG_SP, 0x20040000)
        cpu.reg_write(UC_ARM_REG_R0, source)
        cpu.reg_write(UC_ARM_REG_R1, output)
        cpu.reg_write(UC_ARM_REG_LR, stop | 1)
        cpu.emu_start(entry | 1, stop, count=2000000)
        assert cpu.reg_read(UC_ARM_REG_PC) == stop
        assert cpu.reg_read(UC_ARM_REG_R0) == 1
        assert cpu.mem_read(source, len(raw)) == raw
        *bins, energy = struct.unpack("<66f", cpu.mem_read(output, 264))
        for k, actual in enumerate(bins):
            expected = abs(sum(x * cmath.exp(-2j * math.pi * k * i / 128)
                               for i, x in enumerate(samples)))
            assert abs(actual - expected) < 0.0001, (name, k, actual, expected)
        assert abs(energy - sum(x*x for x in samples)/100) < 1e-6, name
        print(target, name, "OK", energy)


if __name__ == "__main__":
    for environment in sys.argv[1:] or ["nano33ble", "sine"]:
        check(environment)
