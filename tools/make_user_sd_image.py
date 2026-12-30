#!/usr/bin/env python3
"""Create a temporary FAT16 SD image containing the player's ESM and mesh BSA.

The output is local test data for Dolphin's virtual SD card and must live under
build/wii/ (ignored by Git). It is never an asset conversion or install tool.
"""
from __future__ import annotations

import argparse
import os
import struct
from pathlib import Path

SECTOR = 512
CLUSTER_SECTORS = 64
CLUSTER_BYTES = SECTOR * CLUSTER_SECTORS
RESERVED = 1
FAT_COUNT = 2
ROOT_ENTRIES = 512
FAT_SECTORS = 256
ROOT_SECTORS = ROOT_ENTRIES * 32 // SECTOR
DATA_START = RESERVED + FAT_COUNT * FAT_SECTORS + ROOT_SECTORS
CLUSTERS = 65524
TOTAL_SECTORS = DATA_START + CLUSTERS * CLUSTER_SECTORS


def short_checksum(name: bytes) -> int:
    value = 0
    for byte in name:
        value = (((value & 1) << 7) | (value >> 1)) + byte
        value &= 0xFF
    return value


def short_entry(name: bytes, attributes: int, cluster: int, size: int) -> bytes:
    entry = bytearray(32)
    entry[:11] = name
    entry[11] = attributes
    struct.pack_into("<H", entry, 26, cluster & 0xFFFF)
    struct.pack_into("<I", entry, 28, size)
    return bytes(entry)


def long_name_entries(name: str, short_name: bytes) -> list[bytes]:
    units = [ord(ch) for ch in name]
    chunks = [units[i : i + 13] for i in range(0, len(units), 13)]
    slots = (1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30)
    result = []
    checksum = short_checksum(short_name)
    for sequence in range(len(chunks), 0, -1):
        values = list(chunks[sequence - 1])
        if len(values) < 13:
            values.append(0)
        values.extend([0xFFFF] * (13 - len(values)))
        entry = bytearray(32)
        entry[0] = sequence | (0x40 if sequence == len(chunks) else 0)
        entry[11] = 0x0F
        entry[13] = checksum
        for offset, value in zip(slots, values):
            struct.pack_into("<H", entry, offset, value)
        result.append(bytes(entry))
    return result


def create_image(output: Path, files: list[tuple[str, bytes, Path]]) -> None:
    sizes = [path.stat().st_size for _, _, path in files]
    cluster_need = sum((size + CLUSTER_BYTES - 1) // CLUSTER_BYTES for size in sizes)
    if cluster_need + 1 > CLUSTERS:
        raise ValueError("selected files do not fit in the 2 GiB FAT16 image")
    if output.exists():
        raise FileExistsError(f"refusing to overwrite existing image: {output}")

    total_bytes = TOTAL_SECTORS * SECTOR
    boot = bytearray(SECTOR)
    boot[:3] = b"\xeb\x3c\x90"
    boot[3:11] = b"FNVTEST "
    struct.pack_into(
        "<HBHBHHBHHHII",
        boot,
        11,
        SECTOR,
        CLUSTER_SECTORS,
        RESERVED,
        FAT_COUNT,
        ROOT_ENTRIES,
        0,
        0xF8,
        FAT_SECTORS,
        63,
        255,
        0,
        0,
    )
    struct.pack_into("<I", boot, 32, TOTAL_SECTORS)
    boot[36] = 0x80
    boot[38] = 0x29
    struct.pack_into("<I", boot, 39, 0x46564E31)
    boot[43:54] = b"FNVREALDATA "
    boot[54:62] = b"FAT16   "
    boot[510:512] = b"\x55\xaa"

    fat = bytearray(FAT_SECTORS * SECTOR)
    struct.pack_into("<HHH", fat, 0, 0xFFF8, 0xFFFF, 0xFFFF)
    chains: list[list[int]] = []
    next_cluster = 3
    for size in sizes:
        count = (size + CLUSTER_BYTES - 1) // CLUSTER_BYTES
        chain = list(range(next_cluster, next_cluster + count))
        for index, cluster in enumerate(chain):
            following = chain[index + 1] if index + 1 < count else 0xFFFF
            struct.pack_into("<H", fat, cluster * 2, following)
        chains.append(chain)
        next_cluster += count

    root = bytearray(ROOT_SECTORS * SECTOR)
    root[:32] = short_entry(b"DATA       ", 0x10, 2, 0)
    directory = bytearray(CLUSTER_BYTES)
    directory[:32] = short_entry(b".          ", 0x10, 2, 0)
    directory[32:64] = short_entry(b"..         ", 0x10, 0, 0)
    offset = 64
    for (long_name, short_name, _), size, chain in zip(files, sizes, chains):
        for entry in long_name_entries(long_name, short_name):
            directory[offset : offset + 32] = entry
            offset += 32
        directory[offset : offset + 32] = short_entry(short_name, 0x20, chain[0], size)
        offset += 32
    if offset + 32 > len(directory):
        raise ValueError("FAT16 Data directory overflow")

    def cluster_sector(cluster: int) -> int:
        return DATA_START + (cluster - 2) * CLUSTER_SECTORS

    with output.open("xb") as image:
        image.truncate(total_bytes)
        image.seek(0)
        image.write(boot)
        image.seek(RESERVED * SECTOR)
        image.write(fat)
        image.seek((RESERVED + FAT_SECTORS) * SECTOR)
        image.write(fat)
        image.seek((RESERVED + FAT_COUNT * FAT_SECTORS) * SECTOR)
        image.write(root)
        image.seek(cluster_sector(2) * SECTOR)
        image.write(directory)
        for (_, _, source), chain in zip(files, chains):
            with source.open("rb") as original:
                for cluster in chain:
                    chunk = original.read(CLUSTER_BYTES)
                    if not chunk:
                        break
                    image.seek(cluster_sector(cluster) * SECTOR)
                    image.write(chunk)

    copied = sum(sizes)
    print(f"FAT16 user image ready: {total_bytes} bytes; copied {copied} bytes")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True, help="player's Fallout New Vegas Data folder")
    parser.add_argument("--output", type=Path, required=True, help="new ignored image under build/wii/")
    args = parser.parse_args()
    files = [
        ("FalloutNV.esm", b"FALLOU~1ESM", args.data / "FalloutNV.esm"),
        ("Fallout - Meshes.bsa", b"FALLOU~1BSA", args.data / "Fallout - Meshes.bsa"),
    ]
    for name, _, path in files:
        if not path.is_file():
            raise FileNotFoundError(f"required user file not found: {path}")
    if "build\\wii" not in str(args.output).lower().replace("/", "\\"):
        raise ValueError("output must be placed under build/wii so Git ignores the image")
    create_image(args.output, files)


if __name__ == "__main__":
    main()
