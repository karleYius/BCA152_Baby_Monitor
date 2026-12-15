"""Check a PlatformIO image without connecting to a board."""
from pathlib import Path
import struct
import argparse
import json

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("env", nargs="?", choices=["diagnostics","monitor"], default="diagnostics")
env = parser.parse_args().env
monitor = env == "monitor"
partitions = "monitor.csv" if monitor else "partitions.csv"
build = root / ".pio" / "build" / env
config = (root / ("sdkconfig."+env)).read_text(encoding="utf-8").splitlines()

project = json.loads((build / "project_description.json").read_text(encoding="utf-8"))
components = project["build_component_info"]
sources = {Path(f).resolve() for f in components["main"]["sources"] if f.endswith(".cpp")}
expected = {root / "main" / name for name in ("main.cpp", "AppMem.cpp")}
if monitor:
    expected.update(root / "main" / f"App{name}.cpp" for name in ("Audio", "ML", "Events", "Rmaker", "Web"))
if sources != expected:
    raise SystemExit(f"{env} unexpected or missing main sources: {sources ^ expected}")
for dependency, required in (("ei", monitor), ("ei_candidate", False),
                             ("espressif__esp_rainmaker", monitor)):
    if (dependency in components) != required:
        raise SystemExit(f"{env} incorrect component selection: {dependency}")
if monitor:
    graph = "tflite_learn_1191901_5"
    compiled = [Path(p).resolve() for p in components["ei"]["sources"] if p.endswith("_compiled.cpp")]
    if compiled != [root/"models/ei/tflite-model"/(graph+"_compiled.cpp")]:
        raise SystemExit(f"{env} incorrect EON graph selection: {compiled}")
    elf = (build / "firmware.elf").read_bytes()
    if (graph+"_invoke").encode() not in elf or b"tflite_learn_5_invoke" in elf:
        raise SystemExit("Unexpected model in monitor ELF")

for setting in (
    'CONFIG_IDF_TARGET="esp32s3"',
    'CONFIG_ESPTOOLPY_FLASHSIZE="4MB"',
    'CONFIG_ESPTOOLPY_FLASHMODE_DIO=y',
    'CONFIG_ESPTOOLPY_FLASHFREQ_40M=y',
    '# CONFIG_SPIRAM is not set',
    f'CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="{partitions}"',
):
    if setting not in config:
        raise SystemExit(f"Baseline setting missing: {setting}")

table = (build / "partitions.bin").read_bytes()
firmware = (build / "firmware.bin").read_bytes()
if not firmware or firmware[0] != 0xE9:
    raise SystemExit("Expected an ESP firmware image")

# ESP-IDF partition entries are 32 bytes. Stop at the checksum or padding.
end = 0x9000
factory_size = 0
factory_data = False
for pos in range(0, len(table), 32):
    magic, kind, subtype, offset, size = struct.unpack_from("<HBBII", table, pos)
    if magic != 0x50AA:
        break
    if offset < end or size == 0 or offset + size > 4 * 1024 * 1024:
        raise SystemExit(f"Invalid partition at {offset:#x}")
    end = offset + size
    if (kind, subtype) == (0, 0):
        factory_size = size
    if (kind, subtype) == (1, 2) and table[pos+12:pos+18] == b"fctry\0":
        factory_data = True

if len(firmware) > factory_size:
    raise SystemExit("Factory partition missing or too small")
if monitor:
    assert factory_data and "CONFIG_ESP_RMAKER_SELF_CLAIM=y" in config
    assert "CONFIG_ESP_RMAKER_ENABLE_CHALLENGE_RESPONSE=y" not in config
    assert b"cloud_user_assoc" in firmware
    assert "espressif__mdns" in components
    assert b"X-Monitor-Key" not in firmware and b"Key required" not in firmware
    for marker in (b"http://hush.local/", b"Hush Baby Monitor"):
        assert marker in firmware, marker
    for asset in ("index.html","style.css","app.js"):
        assert (root/"web"/asset).read_bytes() in firmware, asset
    for marker in (b"Baby crying detected", b"crying", b"noise", b"Capture unavailable"):
        assert marker in firmware, marker
print(f"{env} OK. Firmware occupies {len(firmware)} of {factory_size} bytes.")
