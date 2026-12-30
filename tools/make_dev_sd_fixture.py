"""Create a blank FAT16 development SD image with a synthetic header fixture.

Authored by Codex, 2026-12-30. Never overwrites an existing image.
"""
import argparse
import struct
import zlib


def create_image(path):
    sectors, fat_sectors, cluster_sectors = 131072, 128, 4
    boot = bytearray(512)
    boot[:3] = b"\xeb\x3c\x90"
    boot[3:11] = b"PALTEST "
    struct.pack_into("<HBHBHHBHHHII", boot, 11, 512, cluster_sectors, 1, 2,
                     512, 0, 0xF8, fat_sectors, 32, 64, 0, sectors)
    boot[36] = 0x80
    boot[38] = 0x29
    struct.pack_into("<I", boot, 39, 0x50414C31)
    boot[43:54] = b"PALTEST    "
    boot[54:62] = b"FAT16   "
    boot[510:512] = b"\x55\xaa"
    fat = bytearray(fat_sectors * 512)
    struct.pack_into("<HHHHH", fat, 0, 0xFFF8, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF)
    struct.pack_into("<H", fat, 10, 0xFFFF)
    struct.pack_into("<H", fat, 12, 0xFFFF)
    root_sector = 1 + 2 * fat_sectors
    data_sector = root_sector + 32

    def entry(name, attr, cluster, size):
        e = bytearray(32)
        e[:11] = name
        e[11] = attr
        struct.pack_into("<H", e, 26, cluster)
        struct.pack_into("<I", e, 28, size)
        return e

    header = bytearray(76)
    header[:4] = b"TES4"
    header[24:28] = b"GRUP"
    struct.pack_into("<I", header, 28, 52)
    header[48:52] = b"STAT"
    struct.pack_into("<II", header, 52, 4, 0)
    struct.pack_into("<I", header, 60, 7)
    header[72:76] = bytes.fromhex("11223344")
    type_names = [b"NiNode", b"NiTriShape", b"NiTriShapeData", b"NiTriStrips", b"NiTriStripsData",
                  b"BSShaderPPLightingProperty", b"BSShaderTextureSet",
                  b"BSShaderPPLightingProperty", b"BSShaderTextureSet"]
    def av(translation):
        return (struct.pack("<IIIHH", 0xFFFFFFFF, 0, 0xFFFFFFFF, 0, 0) +
                struct.pack("<3f9ffII", *translation, 1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0xFFFFFFFF))
    node = av((0.1, 0, 0)) + struct.pack("<IIII", 2, 1, 3, 0)
    shape = av((0, 0, 0)) + struct.pack("<iiIiBii", 2, -1, 0, -1, 0, 5, -1)
    mesh = (struct.pack("<IHBBB", 0, 3, 0, 0, 1) +
            struct.pack("<9f", -0.8, 0, -0.6, 0.8, 0, -0.6, 0, 0, 0.8) +
            struct.pack("<HB4fB", 1, 0, 0, 0, 0, 1, 1) +
            struct.pack("<12f", 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1) +
            struct.pack("<6f", 0, 0, 1, 0, 0.5, 1) +
            struct.pack("<HiHI B3HH", 0, -1, 1, 3, 1, 0, 1, 2, 0))
    strip_shape = av((0.3, -0.1, 0)) + struct.pack("<iiIiBii", 4, -1, 0, -1, 0, 7, -1)
    strip_mesh = mesh[:-struct.calcsize("<HiHI B3HH")] + struct.pack("<HiHHHB3H", 0, -1, 1, 1, 3, 1, 0, 1, 2)
    shader = struct.pack("<I4I", 6, 0, 0, 0, 0)
    texture_set = struct.pack("<II", 1, len(b"meshes/test.dds")) + b"meshes/test.dds"
    shader5 = struct.pack("<I4I", 8, 0, 0, 0, 0)
    texture_set5 = struct.pack("<II", 1, len(b"meshes/test5.dds")) + b"meshes/test5.dds"
    blocks = [node, shape, mesh, strip_shape, strip_mesh, shader, texture_set, shader5, texture_set5]
    nif = (b"Gamebryo File Format, Version 20.2.0.7\n" +
           struct.pack("<IBIII", 0x14020007, 1, 11, len(blocks), 34) + b"\x01\0" * 3 +
           struct.pack("<H", len(type_names)) +
           b"".join(struct.pack("<I", len(name)) + name for name in type_names) +
           struct.pack("<" + "H" * len(blocks) + "I" * len(blocks),
                       *range(len(blocks)), *(len(block) for block in blocks)) +
           struct.pack("<III", 0, 0, 0) + b"".join(blocks) + struct.pack("<II", 1, 0))
    # Synthetic BSA with one compressed scene and one stored member.
    folder = b"meshes\0"
    names = b"scene.nif\0raw.bin\0test.dds\0test5.dds\0"
    dds = bytearray(128)
    dds[:4] = b"DDS "
    struct.pack_into("<I", dds, 4, 124)
    struct.pack_into("<II", dds, 12, 8, 8)
    struct.pack_into("<I", dds, 76, 32)
    dds[84:88] = b"DXT1"
    dds += struct.pack("<HHI", 0xf800, 0x07e0, 0) * 4
    dds5 = bytearray(dds[:128])
    dds5[84:88] = b"DXT5"
    dds5 += (bytes([255, 0]) + bytes(6) + struct.pack("<HHI", 0x07e0, 0xf800, 0)) * 4
    payloads = [struct.pack("<I", len(nif)) + zlib.compress(nif), b"PAL fixture", bytes(dds), bytes(dds5)]
    folder_offset = 36 + 16
    data_offset = folder_offset + 1 + len(folder) + len(payloads) * 16 + len(names)
    bsa = struct.pack("<4s8I", b"BSA\0", 104, 36, 3, 1, len(payloads), len(folder), len(names), 0)
    bsa += struct.pack("<QII", 0, len(payloads), folder_offset + len(names))
    bsa += bytes([len(folder)]) + folder
    offset = data_offset
    for i, payload in enumerate(payloads):
        bsa += struct.pack("<QII", 0, len(payload) | (0x40000000 if i == 0 else 0), offset)
        offset += len(payload)
    bsa += names + b"".join(payloads)
    assert len(bsa) <= cluster_sectors * 512
    def sub(tag, data):
        return struct.pack("<4sH", tag, len(data)) + data
    def rec(tag, form, data):
        return struct.pack("<4sIIIIHH", tag, len(data), 0, form, 0, 0, 0) + data
    def group(label, kind, data):
        return struct.pack("<4sIIIHHI", b"GRUP", 24 + len(data), label, kind, 0, 0, 0) + data
    def reference(form, x):
        return rec(b"REFR", form, sub(b"NAME", struct.pack("<I", 7)) +
                   sub(b"DATA", struct.pack("<6f", x, 2, 3, 0, 0, 0)))
    world = (rec(b"TES4", 0, b"") +
             rec(b"STAT", 7, sub(b"MODL", b"scene.nif\0")) +
             group(42, 6, group(42, 9, reference(8, 1) + reference(9, 1.4))))
    with open(path, "xb") as f:
        f.truncate(sectors * 512)
        f.seek(0)
        f.write(boot)
        f.write(fat)
        f.write(fat)
        f.seek(root_sector * 512)
        f.write(entry(b"DATA       ", 0x10, 2, 0))
        f.seek(data_sector * 512)
        f.write(entry(b".          ", 0x10, 2, 0))
        f.write(entry(b"..         ", 0x10, 0, 0))
        f.write(entry(b"FIXTURE BIN", 0x20, 3, len(header)))
        f.write(entry(b"SCENE   BIN", 0x20, 4, len(nif)))
        f.write(entry(b"FIXTURE BSA", 0x20, 5, len(bsa)))
        f.write(entry(b"WORLD   BIN", 0x20, 6, len(world)))
        f.seek((data_sector + cluster_sectors) * 512)
        f.write(header)
        f.seek((data_sector + 2 * cluster_sectors) * 512)
        f.write(nif)
        f.seek((data_sector + 3 * cluster_sectors) * 512)
        f.write(bsa)
        f.seek((data_sector + 4 * cluster_sectors) * 512)
        f.write(world)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("image")
    create_image(parser.parse_args().image)
