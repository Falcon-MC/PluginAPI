#!/usr/bin/env python3
"""Check the Wasm C constants and WIT enum ordinals against falcon_api.h."""

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
NATIVE = ROOT / "native/include/falcon/falcon_api.h"
WASM = ROOT / "wasm/c/falcon_wasm.h"
WIT = ROOT / "wasm/falcon.wit"

# wit-bindgen gives these enums FALCON_PLUGIN_* names. Their values are
# determined by declaration order, even when the C helper is up to date.
ENUM_PREFIXES = {
    "log-level": "FALCON_LOG_",
    "priority": "FALCON_PRIORITY_",
    "permission-default": "FALCON_PERMISSION_DEFAULT_",
    "command-permission": "FALCON_PERMISSION_",
    "armor-slot": "FALCON_ARMOR_",
    "message-part-kind": "FALCON_MESSAGE_PART_",
}


def read(path):
    return re.sub(r"/\*.*?\*/|//[^\n]*", " ", path.read_text(encoding="utf-8"), flags=re.S)


def constants(path, errors):
    values = {}
    for line in read(path).splitlines():
        match = re.match(r"\s*#\s*define\s+(FALCON_\w+)\b(.*)", line)
        if not match:
            continue
        name, value = match.groups()
        # Native version and feature probes, export attributes and entry point.
        if path == NATIVE and (name.startswith("FALCON_API_") or
                               name in ("FALCON_EXPORT", "FALCON_PLUGIN_ENTRY_NAME")):
            continue
        if path == WASM and name == "FALCON_WASM_H":
            continue
        if name in values:
            errors.append(f"{path.name} defines {name} more than once")
        values[name] = value.strip()
    if not values:
        errors.append(f"{path.name} has no constants")
    return values


def check_values(expected, actual, source, errors):
    for name, value in expected.items():
        if name not in actual:
            errors.append(f"{source} is missing {name} ({value})")
        elif actual[name] != value:
            errors.append(f"{source} has {name} = {actual[name]}, expected {value}")
    for name in sorted(actual.keys() - expected.keys()):
        errors.append(f"{source} has unexpected {name}")


def wit_enums(errors):
    enums = {}
    for kind, body in re.findall(r"\benum\s+([\w-]+)\s*\{([^}]*)\}", read(WIT)):
        if kind not in ENUM_PREFIXES:
            continue
        for index, case in enumerate(re.findall(r"[\w-]+", body)):
            if kind == "permission-default":
                case = {"deny": "false", "allow": "true"}.get(case, case)
            name = ENUM_PREFIXES[kind] + case.upper().replace("-", "_")
            if name in enums:
                errors.append(f"{WIT.name} maps multiple enum cases to {name}")
            enums[name] = f"{index}u"
    return enums


def main():
    errors = []
    native = constants(NATIVE, errors)
    wasm = constants(WASM, errors)
    check_values(native, wasm, WASM.name, errors)

    enums = wit_enums(errors)
    prefixes = tuple(ENUM_PREFIXES.values())
    expected = {name: value for name, value in native.items() if name.startswith(prefixes)}
    check_values(expected, enums, WIT.name, errors)

    for error in errors:
        print(error)
    print(f"{len(native)} constants and {len(enums)} WIT enum cases checked, {len(errors)} problems")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
