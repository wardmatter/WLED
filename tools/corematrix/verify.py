"""Check the C61 images and stage only the public firmware files."""
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import sys

build = Path(sys.argv[1])
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
tool = next((Path.home() / ".platformio/packages").glob("toolchain-riscv32-esp*/bin/riscv32-esp-elf-objdump"))
disassembly = subprocess.check_output([tool, "-d", build / "firmware.elf"], text=True)
if re.search(r"\t(?:c\.)?f(?:lw|sw|ld|sd|mv\.|add\.|sub\.|mul\.|div\.|sqrt\.|cvt\.|madd\.|max\.|min\.)", disassembly):
    raise SystemExit("Hardware floating-point instructions found on C61")
app = (build / "firmware.bin").read_bytes()
factory = (build / "firmware.factory.bin").read_bytes()
for image in (app, factory):
    assert image[0] == 0xE9 and image[3] >> 4 == 4
    assert struct.unpack_from("<H", image, 12)[0] == 20
assert factory[65536:] == app and len(app) <= 0x300000
for offset, name in [(0, "bootloader.bin"), (0x8000, "partitions.bin")]:
    data = (build / name).read_bytes()
    assert factory[offset:offset+len(data)] == data
assert b"CoreMatrix 16x16" in app and b"AudioReactive" in app
hashes = []
for name, data in [("CoreMatrix.factory.bin", factory), ("CoreMatrix.ota.bin", app)]:
    (out / name).write_bytes(data)
    hashes.append(hashlib.sha256(data).hexdigest() + "  " + name)
(out / "SHA256SUMS").write_text("\n".join(hashes) + "\n")
print(*hashes, sep="\n")
