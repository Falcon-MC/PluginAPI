#!/usr/bin/env python3
"""Check the public bindings and published versions against falcon_api.h."""

from collections import Counter
import json
import pathlib
import re
import sys
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADER = ROOT / "native/include/falcon/falcon_api.h"

# A plugin instance is not thread safe. Item destruction is a resource drop.
WIT_NAMES = {
    "itemDestroy": "[resource-drop]item",
    "serverExecuteCommand": "execute-command",
    "runAsync": None,
}

# These two events expose the attacking player in both wrappers.
EVENT_NAMES = {
    "ENTITY_HIT_ENTITY": "PlayerHitEntityEvent",
    "ENTITY_HIT_BLOCK": "PlayerHitBlockEvent",
}


def read(path):
    return path.read_text(encoding="utf-8")


def code(source):
    # Match literals together with comments so that e.g. "https://" is harmless.
    tokens = r'''//[^\n]*|/\*.*?\*/|""".*?"""|"(?:\\.|[^"\\])*"|(?:'(?:\\.|[^'\\])*')'''
    return re.sub(tokens, " ", source, flags=re.S)


def kebab(name):
    return re.sub(r"(?<=[a-z0-9])([A-Z])", r"-\1", name).lower()


def unique(label, values, errors):
    counts = Counter(values)
    for name, count in counts.items():
        if count > 1:
            errors.append(f"{label}: duplicate {name} ({count} occurrences)")
    return set(counts)


def compare(label, expected, actual, errors):
    for name in sorted(expected - actual):
        errors.append(f"{label}: missing {name}")
    for name in sorted(actual - expected):
        errors.append(f"{label}: unexpected {name}")


def check_versions(header, wit, errors):
    parts = []
    for part in ("MAJOR", "MINOR", "PATCH"):
        values = re.findall(rf"^[ \t]*#define\s+FALCON_API_VERSION_{part}\s+(\d+)\b", header, re.M)
        if len(values) != 1:
            errors.append(f"falcon_api.h: expected one API_VERSION_{part}, found {values}")
            return
        parts.extend(values)
    version = ".".join(parts)

    def verify(label, values):
        if values != [version]:
            errors.append(f"{label}: expected API {version}, found {values}")

    cmake = re.sub(r"#[^\n]*", "", read(ROOT / "CMakeLists.txt"))
    verify("CMakeLists.txt", re.findall(
        r'\bproject\s*\(\s*FalconPluginAPI\s+VERSION\s+"?([^"\s)]+)', cmake, re.I))
    verify("falcon.wit", re.findall(r"\bpackage\s+falcon:plugin@([^;\s]+)\s*;", wit))

    pom = ET.fromstring(read(ROOT / "java/pom.xml"))
    verify("java/pom.xml", [node.text for node in pom.findall("{*}version")])
    example = "examples/java/HelloPlugin/pom.xml"
    pom = ET.fromstring(read(ROOT / example))
    versions = [node.text for node in pom.findall("{*}properties/{*}falcon.api.version")]
    verify(example, versions)
    dependencies = [dep for dep in pom.findall("{*}dependencies/{*}dependency")
                    if dep.findtext("{*}artifactId") == "falcon-plugin-api"]
    refs = [node.text for dep in dependencies for node in dep.findall("{*}version")]
    if refs != ["${falcon.api.version}"]:
        verify(example + " dependency", refs)

    # Internal and Wasm examples have no required api-version field.
    for runtime in ("native", "java"):
        path = f"examples/{runtime}/HelloPlugin/plugin.json"
        verify(path, [json.loads(read(ROOT / path)).get("api-version")])


def api_calls(source, cpp=False):
    receiver = r"api\s*(?:\(\s*\))?\s*\."
    receiver += r"|(?:api|gApi)\s*->" if cpp else r"|nativeApi\s*\."
    calls = set(re.findall(rf"\b(?:{receiver})\s*(\w+)\s*\(", source))
    if cpp:
        # Server::list takes a count and a getter by pointer, not a call.
        calls.update(re.findall(
            r"\blist\s*\([^;{}]*?,\s*detail::api\s*\(\s*\)\s*\.\s*(\w+)\s*\)", source))
    return calls


def wit_imports(wit, errors):
    # Exports (plugin callbacks) must never fill a hole in the host API.
    worlds = re.findall(r"\bworld\s+falcon-plugin\s*\{([^}]*)\}", wit)
    if len(worlds) != 1:
        errors.append("falcon.wit: expected one falcon-plugin world")
        return set()
    imports = unique("WIT import", re.findall(r"\bimport\s+([\w-]+)\s*;", worlds[0]), errors)
    functions = []
    interfaces = re.split(r"\b(?:interface|world)\s+([\w-]+)\s*\{", wit)
    for name, body in zip(interfaces[1::2], interfaces[2::2]):
        if name in imports:
            functions.extend(re.findall(r"([a-z][a-z0-9-]*)\s*:\s*func\s*\(", body))
            # Levels are also handles, but have no explicit C destructor.
            functions.extend("[resource-drop]item" for _ in re.finditer(r"\bresource\s+item\s*;", body))
    return unique("WIT function", functions, errors)


def event_ids(label, source, errors):
    entries = re.findall(r"^[ \t]*#define[ \t]+FALCON_EVENT_(\w+)[ \t]+(\d+)[uU]?[ \t]*$", source, re.M)
    if not entries:
        errors.append(f"{label}: no event definitions")
    unique(label + " event", (name for name, _ in entries), errors)
    unique(label + " event ID", (int(value) for _, value in entries), errors)
    return dict(entries)


def check_events(events, wasm, cpp, java, errors):
    compare("falcon_wasm.h events", events.keys(), wasm.keys(), errors)
    for name, value in events.items():
        if name in wasm and wasm[name] != value:
            errors.append(f"falcon_wasm.h: FALCON_EVENT_{name} is {wasm[name]}, expected {value}")

    cpp_types = re.findall(
        r"\bclass\s+(\w+)[^;{}]*\{[^{}]*?\bTYPE\s*=\s*FALCON_EVENT_(\w+)\s*;", cpp)
    registrations = re.findall(
        r"\bregister\s*\(\s*(\w+)\.class\s*,\s*FalconAbi\.EVENT_(\w+)\s*,\s*(\w+)::new\s*\)", java)
    java_classes = set(re.findall(r"\bclass\s+(\w+)\b", java))
    for cls, name, factory in registrations:
        if cls != factory or cls not in java_classes:
            errors.append(f"Java event {name}: check class {cls} and constructor {factory}::new")

    wrappers = {}
    for label, pairs in (("C++", cpp_types), ("Java", [(c, n) for c, n, _ in registrations])):
        seen = unique(label + " event", (name for _, name in pairs), errors)
        unique(label + " event class", (cls for cls, _ in pairs), errors)
        compare(label + " events", events.keys(), seen, errors)
        wrappers[label] = {name: cls for cls, name in pairs}
        for cls, name in pairs:
            expected = EVENT_NAMES.get(name, name.replace("_", "") + "Event")
            if cls.lower() != expected.lower():
                errors.append(f"{label}: {cls} bound to FALCON_EVENT_{name}")
    for name in wrappers["C++"].keys() & wrappers["Java"].keys():
        if wrappers["C++"][name] != wrappers["Java"][name]:
            errors.append(f"C++ and Java disagree on the class for FALCON_EVENT_{name}")


def main():
    errors = []
    header = code(read(HEADER))
    tables = re.findall(r"typedef\s+struct\s+FalconServerApi\s*\{(.*?)\}\s*FalconServerApi\s*;", header, re.S)
    if len(tables) != 1:
        print("falcon_api.h: expected one FalconServerApi table")
        return 1
    functions = unique("FalconServerApi", re.findall(r"\(\s*\*\s*(\w+)\s*\)\s*\(", tables[0]), errors)
    if not functions:
        errors.append("FalconServerApi: no functions")

    cpp = "\n".join(code(read(path)) for path in sorted(HEADER.parent.glob("*.hpp")))
    java = "\n".join(code(read(path)) for path in sorted((ROOT / "java/src/main/java").rglob("*.java")))
    wit = code(read(ROOT / "wasm/falcon.wit"))
    check_versions(header, wit, errors)
    compare("C++ wrapper", functions, api_calls(cpp, cpp=True), errors)
    compare("Java API", functions, api_calls(java), errors)
    mapped = (WIT_NAMES.get(fn, kebab(fn)) for fn in functions)
    expected = unique("C to WIT mapping", (name for name in mapped if name is not None), errors)
    compare("falcon.wit", expected, wit_imports(wit, errors), errors)

    events = event_ids("falcon_api.h", header, errors)
    wasm = event_ids("falcon_wasm.h", code(read(ROOT / "wasm/c/falcon_wasm.h")), errors)
    check_events(events, wasm, cpp, java, errors)

    for error in errors:
        print(error)
    print(f"{len(functions)} functions and {len(events)} events checked, {len(errors)} problems")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
