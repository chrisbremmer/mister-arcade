"""Package little-endian, word-aligned, freestanding RV32IM firmware."""
import struct
import sys
import zlib
from pathlib import Path


def package(payload):
    if not 4 <= len(payload) <= 48 * 1024 or len(payload) % 4:
        raise ValueError("program must be 1..12288 words")
    header = struct.pack("<4s6I", b"EVF1", 1, len(payload), 16384,
                         zlib.crc32(payload), 0, 0)
    return header + struct.pack("<I", zlib.crc32(header + payload)) + payload


if __name__ == "__main__":
    Path(sys.argv[2]).write_bytes(package(Path(sys.argv[1]).read_bytes()))
