#!/usr/bin/env python3
"""tools/gdb_verify.py — Minimal single-connection RSP client for Dolphin GDB stub.

Dolphin's GDB stub pauses at __start and accepts only 1 client per boot.
This script connects once, reads registers (PC, LR), sets a hardware/software
breakpoint on `main` (or a specified symbol), continues, verifies the stop,
and resolves PC/LR against the ELF using powerpc-eabi-addr2line / nm.
"""

from __future__ import annotations

import argparse
import os
import shutil
import socket
import struct
import subprocess
import sys
import time
from pathlib import Path


def rsp_checksum(payload: bytes) -> bytes:
    return f"{sum(payload) & 0xFF:02x}".encode("ascii")


def rsp_encode(payload: str) -> bytes:
    raw = payload.encode("ascii")
    return b"$" + raw + b"#" + rsp_checksum(raw)


class RspClient:
    def __init__(self, host: str, port: int, timeout: float = 10.0) -> None:
        self.sock = socket.create_connection((host, port), timeout=timeout)
        self.sock.settimeout(timeout)
        self.buf = bytearray()

    def close(self) -> None:
        try:
            self.sock.close()
        except OSError:
            pass

    def _recv_more(self) -> None:
        chunk = self.sock.recv(4096)
        if not chunk:
            raise ConnectionError("Dolphin GDB stub closed the connection")
        self.buf.extend(chunk)

    def send_packet(self, payload: str) -> str:
        self.sock.sendall(rsp_encode(payload))
        return self.read_packet()

    def read_packet(self) -> str:
        while True:
            while not self.buf:
                self._recv_more()
            ch = self.buf[0:1]
            if ch in (b"+", b"-"):
                del self.buf[0:1]
                continue
            if ch == b"$":
                while True:
                    end = self.buf.find(b"#")
                    if end != -1 and len(self.buf) >= end + 3:
                        body = bytes(self.buf[1:end])
                        del self.buf[: end + 3]
                        self.sock.sendall(b"+")
                        return body.decode("ascii", errors="replace")
                    self._recv_more()
            else:
                del self.buf[0:1]

    def read_reg(self, reg_num: int) -> int:
        resp = self.send_packet(f"p{reg_num:x}")
        if not resp or resp.startswith("E"):
            raise ValueError(f"Failed to read register {reg_num} (0x{reg_num:x}): {resp!r}")
        raw = bytes.fromhex(resp)
        if len(raw) < 4:
            raise ValueError(f"Unexpected size for register {reg_num}: {len(raw)} bytes ({resp!r})")
        return struct.unpack_from(">I", raw, 0)[0]

    def read_ppc_regs(self) -> tuple[int, int]:
        """Return (PC, LR) from Dolphin's PowerPC GDB stub.

        Some Dolphin versions return only GPR0..GPR31 (128 bytes) for 'g' and
        expose PC (reg 64 / 0x40) and LR (reg 67 / 0x43) via 'p<hex>'.
        """
        resp = self.send_packet("g")
        raw = bytes.fromhex(resp)
        pc_off = 32 * 4 + 32 * 8  # 384
        lr_off = pc_off + 3 * 4   # 396
        if len(raw) >= lr_off + 4:
            pc = struct.unpack_from(">I", raw, pc_off)[0]
            lr = struct.unpack_from(">I", raw, lr_off)[0]
            return pc, lr
        pc = self.read_reg(0x40)
        lr = self.read_reg(0x43)
        return pc, lr


def find_tool(name: str) -> str:
    found = shutil.which(name)
    if found:
        return found
    for candidate in (
        Path(r"C:\devkitPro\devkitPPC\bin") / f"{name}.exe",
        Path("/opt/devkitpro/devkitPPC/bin") / name,
    ):
        if candidate.exists():
            return str(candidate)
    raise FileNotFoundError(f"Tool not found: {name}")


def load_symbols(elf: Path, nm_bin: str) -> dict[str, int]:
    out = subprocess.check_output([nm_bin, "-n", str(elf)], text=True)
    syms: dict[str, int] = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 3:
            try:
                addr = int(parts[0], 16)
            except ValueError:
                continue
            syms[parts[2]] = addr
    return syms


def addr2line(addr: int, elf: Path, a2l_bin: str) -> str:
    out = subprocess.check_output(
        [a2l_bin, "-e", str(elf), "-f", "-C", f"0x{addr:08x}"], text=True
    ).strip()
    return " @ ".join(line.strip() for line in out.splitlines() if line.strip())


def connect_with_retry(host: str, port: int, retries: int, delay: float) -> RspClient:
    last_err: Exception | None = None
    for _ in range(retries):
        try:
            return RspClient(host, port, timeout=10.0)
        except OSError as exc:
            last_err = exc
            time.sleep(delay)
    raise ConnectionError(f"Failed to connect to {host}:{port}: {last_err}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Verify Dolphin GDB stub and symbol resolution")
    parser.add_argument("--elf", type=Path, default=Path("build/fnv_wii.elf"))
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=2159)
    parser.add_argument("--symbol", default="fnv_wii_m0_heartbeat",
                        help="Target symbol to break on and verify")
    parser.add_argument("--retries", type=int, default=30)
    args = parser.parse_args()

    if not args.elf.exists():
        print(f"ERROR: ELF not found: {args.elf}", file=sys.stderr)
        return 1

    nm_bin = find_tool("powerpc-eabi-nm")
    a2l_bin = find_tool("powerpc-eabi-addr2line")
    syms = load_symbols(args.elf, nm_bin)
    if args.symbol not in syms:
        print(f"ERROR: symbol '{args.symbol}' not found in {args.elf}", file=sys.stderr)
        return 1
    target_addr = syms[args.symbol]
    print(f"[gdb_verify] symbol {args.symbol} = 0x{target_addr:08x} ({addr2line(target_addr, args.elf, a2l_bin)})")

    client = connect_with_retry(args.host, args.port, args.retries, 0.25)
    try:
        stop = client.send_packet("?")
        pc, lr = client.read_ppc_regs()
        print(f"[gdb_verify] initial stop={stop} PC=0x{pc:08x} ({addr2line(pc, args.elf, a2l_bin)}) LR=0x{lr:08x}")

        bp_resp = client.send_packet(f"Z0,{target_addr:x},4")
        print(f"[gdb_verify] set BP Z0,{target_addr:x},4 -> {bp_resp!r}")

        cont_stop = client.send_packet("c")
        pc2, lr2 = client.read_ppc_regs()
        print(f"[gdb_verify] hit stop={cont_stop} PC=0x{pc2:08x} ({addr2line(pc2, args.elf, a2l_bin)}) LR=0x{lr2:08x} ({addr2line(lr2, args.elf, a2l_bin)})")

        if pc2 != target_addr:
            print(f"WARNING: expected PC=0x{target_addr:08x}, got 0x{pc2:08x}", file=sys.stderr)
            return 2

        client.send_packet(f"z0,{target_addr:x},4")
        client.send_packet("D")
        print("[gdb_verify] GDB_VERIFY_OK")
        return 0
    finally:
        client.close()


if __name__ == "__main__":
    raise SystemExit(main())
