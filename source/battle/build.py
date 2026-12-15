"""Compile selected battle routines into a separate local copy of the pinned release."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
BASE = "beed179f2dee8f883c5726dc33405d2b3465d1cae2707cd1734ba73c19a75d23"
# Uncompressed overlays 129 and 130 in this exact SHA-256, contiguous on disk and in RAM.
WRAPPER = 0x021E5900
FILE_START = 0x07E09904
# Offset, available bytes, required Thumb exports (including the mode bit).
SLOTS = {
    "touch_display": (0x074, 0x1C, {"hg_touch_display": 1}),
    "main": (0x0C0, 0x60, {"hg_engine_main": 1}),
    "sound_capacity_guard": (0x1A4, 0x18, {"hg_sound_capacity_base": 1}),
    "battle_adapter": (0x200, 0x1BC, {"HeartGold_PrepareBattle": 1, "HeartGold_CommitBattle": 405}),
    "particle_allocate": (0x3BC, 0x44, {"HeartGold_ParticleAllocate": 1}),
    "services": (0x400, 0x180, {
        "HeartGold_SubBattleMoney": 1, "HeartGold_LoadEngineOverlay": 41,
        "HeartGold_UnloadEngineOverlay": 81, "HeartGold_BattleMessageLoader": 105,
        "HeartGold_ReforgedDefaultOption": 165, "HeartGold_SoundHeapLevel": 169,
        "HeartGold_CreateFileFromMemory": 177, "HeartGold_GetBattery": 341}),
    "ai_heap": (0x9E8, 0x24, {"hg_create_logic_heap": 1}),
    "partner_net_heap": (0xA20, 0x24, {"hg_partner_net_heap": 1}),
    "sound": (0xB00, 0xDC, {"HeartGold_BattleSoundHeap": 1,
                           "HeartGold_LoadBattleSoundState": 117, "HeartGold_DeleteBattleHeap": 161}),
    "particle_read": (0xE90, 0x58, {"HeartGold_ParticleRead": 1}),
    "heap_debug_guard": (0xFC4, 0x0E, {"hg_heap_debug_byte": 1}),
    "battle_rng": (0x02210688 - WRAPPER, 104, {"HeartGold_SeedBattleRandom": 1}),
}


def compile_text(source, temporary, defines=()):
    obj = temporary / (source.stem + ".o")
    subprocess.run([os.getenv("CLANG", "clang"), "-target", "arm-none-eabi", "-march=armv5te", "-mthumb",
                    "-Os", "-ffreestanding", "-fno-builtin", "-fno-jump-tables",
                    "-fno-unwind-tables", "-fno-asynchronous-unwind-tables",
                    "-Wall", "-Wextra", "-Werror", *defines,
                    "-c", str(source), "-o", str(obj)], check=True)
    info = json.loads(subprocess.check_output([
        os.getenv("LLVM_READOBJ", "llvm-readobj"), "--elf-output-style=JSON", "--sections",
        "--symbols", "--relocations", str(obj)]))[0]
    sections = {s["Section"]["Index"]: s["Section"] for s in info["Sections"]}
    text = next(s for s in sections.values() if s["Name"]["Name"] == ".text")
    for section in sections.values():
        if (section["Flags"]["Value"] & 2 and section["Size"]
                and section["Name"]["Name"] not in (".text", ".ARM.exidx")):
            raise ValueError(f"Unplaced allocated section in {source}: {section['Name']}")
    for rel in info["Relocations"]:
        if sections[rel["SectionIndex"]]["Info"] == text["Index"] and rel["Relocs"]:
            raise ValueError(f"Unresolved executable relocation in {source}")
    symbols = {s["Symbol"]["Name"]["Name"]: s["Symbol"]["Value"]
               for s in info["Symbols"]
               if s["Symbol"]["Section"]["Name"] == ".text"
               and s["Symbol"]["Binding"]["Name"] == "Global"}
    raw = obj.read_bytes()
    return raw[text["Offset"]:text["Offset"] + text["Size"]], symbols


def compile_slot(name, folder, trace):
    source, = ROOT.glob(f"heartgold_{name}.[cS]")
    defines = []
    if name in ("ai_heap", "battle_adapter"):
        defines = ["-DHG_ALLOW_" + flag + "=1" for flag in
                   ("TWO_OPPONENTS", "FACTORY", "LEAGUE", "PARTNERS")]
    if trace and name == "main":
        defines.append("-DTRACE_RETURN")
    code, symbols = compile_text(source, folder, defines)
    offset, size, required = SLOTS[name]
    if not code or len(code) > size or symbols != required:
        raise ValueError(f"{name} needs {len(code)}/{size} bytes, exports {symbols}, expected {required}")
    return FILE_START + offset, code.ljust(size, b"\0")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--only", choices=SLOTS, action="append", help="repeat to select multiple routines")
    parser.add_argument("--trace-return", action="store_true", help="mark callback returns with phase 5")
    parser.add_argument("--out", type=Path, help="new experimental .nds, omit to check for exact match")
    args = parser.parse_args()
    names = args.only or list(SLOTS)
    if args.trace_return and ("main" not in names or not args.out):
        parser.error("--trace-return requires main and --out")
    if args.out and args.out.suffix.lower() != ".nds":
        parser.error("use an .nds output filename")
    with args.rom.open("rb") as stream:
        rom = bytearray(stream.read())
    if hashlib.sha256(rom).hexdigest() != BASE:
        parser.error(f"expected unmodified alpha6-hardware-prestatus SHA-256 {BASE}")
    changed = False
    with tempfile.TemporaryDirectory() as folder:
        for name in dict.fromkeys(names):
            start, code = compile_slot(name, Path(folder), args.trace_return)
            differs = rom[start:start+len(code)] != code
            print(f"{name:22} 0x{WRAPPER + start - FILE_START:08X} {'changed' if differs else 'identical'}")
            changed |= differs
            rom[start:start+len(code)] = code
    if changed and not args.out:
        parser.error("check failed, source or compiler differs from release")
    if args.out:
        with args.out.open("xb") as stream:
            stream.write(rom)
    print("SHA-256", hashlib.sha256(rom).hexdigest())


if __name__ == "__main__":
    main()
