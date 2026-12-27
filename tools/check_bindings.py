#!/usr/bin/env python3
"""Fails when a function or an event of falcon_api.h is missing from the C++ wrapper, the Java API or falcon.wit."""

import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADER = ROOT / "native/include/falcon/falcon_api.h"

# C functions whose Wasm counterpart has another name, or none
WIT_NAMES = {
    "itemDestroy": "[resource-drop]item",
    "serverExecuteCommand": "execute-command",
    "runAsync": None,  # a plugin instance is not thread safe
}


def read(path):
    return path.read_text(encoding="utf-8")


def kebab(name):
    return re.sub(r"(?<=[a-z0-9])([A-Z])", r"-\1", name).lower()


def main():
    header = read(HEADER)
    table = re.search(r"typedef struct FalconServerApi \{(.*?)\} FalconServerApi;", header, re.S).group(1)
    functions = re.findall(r"\(\*(\w+)\)\s*\(", table)
    events = re.findall(r"^#define (FALCON_EVENT_\w+) (\d+)u", header, re.M)
    version = ".".join(re.search(r"#define FALCON_API_VERSION_%s (\d+)" % part, header).group(1)
                       for part in ("MAJOR", "MINOR", "PATCH"))

    cpp = "\n".join(read(path) for path in sorted((ROOT / "native/include/falcon").glob("*.hpp")))
    java = "\n".join(read(path) for path in sorted((ROOT / "java/src/main/java").rglob("*.java")))
    wit = read(ROOT / "wasm/falcon.wit")
    wasm_header = read(ROOT / "wasm/c/falcon_wasm.h")
    wit_functions = set(re.findall(r"^\s*([a-z][a-z0-9-]*): func\(", wit, re.M))
    wit_functions.update("[resource-drop]" + name for name in re.findall(r"^\s*resource ([a-z-]+);", wit, re.M))

    errors = []
    for function in functions:
        # a call, or the function passed on, such as a list getter
        call = re.compile(r"(?:api\(\)|->|\.)%s\b" % function)
        if not call.search(cpp):
            errors.append("C++ wrapper does not call %s" % function)
        if not call.search(java):
            errors.append("Java API does not call %s" % function)
        wit_name = WIT_NAMES.get(function, kebab(function))
        if wit_name is not None and wit_name not in wit_functions:
            errors.append("falcon.wit has no %s for %s" % (wit_name, function))

    for name, value in events:
        if not re.search(r"\b%s\b" % name, cpp):
            errors.append("C++ wrapper has no event class for %s" % name)
        if not re.search(r"FalconAbi\.%s\b" % name[len("FALCON_"):], java):
            errors.append("Java API has no event class for %s" % name)
        if not re.search(r"^#define %s %su$" % (name, value), wasm_header, re.M):
            errors.append("falcon_wasm.h does not define %s as %s" % (name, value))

    if "package falcon:plugin@%s;" % version not in wit:
        errors.append("falcon.wit is not package falcon:plugin@%s" % version)

    manifest = json.loads(read(ROOT / "examples/native/HelloPlugin/plugin.json"))
    if manifest.get("api-version") != version:
        errors.append("The native HelloPlugin example must declare API %s" % version)

    for error in errors:
        print(error)
    print("%d functions and %d events checked, %d problems" % (len(functions), len(events), len(errors)))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
