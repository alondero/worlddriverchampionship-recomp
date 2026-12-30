"""The functions the player runs from source, by how they are compared with the ROM."""
import re
import tomllib

ENTRY = re.compile(r"X\((0x[0-9A-F]{8}), (\w+)\)")

# The recompiler cannot follow its computed jump. It has no effect to test.
UNTRANSLATABLE = {"wdc_invalidate_cache"}


def recovered(root):
    """Entry name -> address, from the list the player registers.

    Sources that tests/oracle/oracle.cpp verifies need no scenario here: like
    translated callees, they are recorded.
    """
    text = (root / "src" / "native_functions.h").read_text(encoding="utf-8")
    entries = {name: int(address, 0) for address, name in ENTRY.findall(text)}
    registry = tomllib.loads((root / "decompilation.toml").read_text(encoding="utf-8"))["replacement"]
    owned = {entry["symbol"]: entry["address"] for entry in registry}
    if not entries or any(owned.get(name) != address for name, address in entries.items()):
        raise SystemExit("Native entries must match the names and USA addresses in decompilation.toml")
    oracle = {entry["symbol"] for entry in registry if "wdc_rom_oracle" in entry["verification"]}
    return {name: address for name, address in entries.items() if name not in oracle}


def verified(root):
    """Names of translatable entries that tests/oracle/oracle.cpp finds equal to the ROM."""
    text = (root / "src" / "native_functions.h").read_text(encoding="utf-8")
    return {name for _, name in ENTRY.findall(text)} - recovered(root).keys() - UNTRANSLATABLE
