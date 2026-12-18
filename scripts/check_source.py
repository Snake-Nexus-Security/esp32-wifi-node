"""Verify the preserved source snapshot; do not execute any firmware."""
from configparser import ConfigParser
from hashlib import sha256
from pathlib import Path

root = Path(__file__).resolve().parents[1]
seen = set()
for line in (root / "SOURCE-SHA256SUMS").read_text(encoding="utf-8").splitlines():
    digest, name = line.split("  ", 1)
    rel = Path(name)
    if rel.is_absolute() or ".." in rel.parts or name in seen:
        raise SystemExit("Invalid manifest path")
    seen.add(name)
    p = root / rel
    if not p.is_file() or p.is_symlink() or sha256(p.read_bytes()).hexdigest() != digest:
        raise SystemExit(f"FAIL: {name}")
for project, board, framework in (("esp32", "esp32dev", "espidf"), ("arduino-uno", "uno", "arduino")):
    cfg = ConfigParser(interpolation=None)
    cfg.read(root / project / "platformio.ini", encoding="utf-8")
    sections = [cfg[s] for s in cfg.sections() if s.startswith("env:")]
    if not any(s.get("board") == board and s.get("framework") == framework for s in sections):
        raise SystemExit(f"FAIL: {project} project metadata")
for name in ("esp32/include/wifi_config.h", "esp32/include/admin_config.h", "esp32/certs/server.key", "esp32/certs/server.crt"):
    if (root / name).exists():
        print(f"NOTICE: private local input exists: {name}. Do not commit it.")
print(f"PASS: {len(seen)} supplied/reconstructed source files verified; both project configurations parsed.")
print("No firmware built, executed or flashed.")
