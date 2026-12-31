"""Use the same collision bytes in both builds of the C controller."""
from pathlib import Path

room = Path("build/room")
bits = (room / "solid.hex").read_text(encoding="ascii").split()
if len(bits) != 1200 or set(bits) - {"0", "1"}:
    raise ValueError("invalid room collision data")
header = "static const uint8_t solid[1200] = {\n" + ",\n".join(
    ",".join(bits[i:i + 40]) for i in range(0, 1200, 40)) + "\n};\n"
(room / "solid.h").write_text(header, encoding="ascii")
