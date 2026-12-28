"""Verify the documented Git tag and preserve the function table of every earlier version of this major one."""

import re
import subprocess
import sys

from check_bindings import HEADER, ROOT, code, read


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True)


def version(header):
    return tuple(int(re.search(rf"^#define FALCON_API_VERSION_{key} (\d+)$", header, re.M)[1])
                 for key in ("MAJOR", "MINOR", "PATCH"))


def fields(header):
    table = code(header).split("typedef struct FalconServerApi {", 1)[1].split("} FalconServerApi;", 1)[0]
    return [re.sub(r"\s+", "", field) for field in table.split(";") if field.strip()]


def main():
    current = read(HEADER)
    now = version(current)
    expected = "V" + ".".join(map(str, now))
    if re.findall(r"^\s*GIT_TAG\s+(\S+)", read(ROOT / "README.md"), re.M) != [expected]:
        sys.exit(f"Document the current API tag {expected} in the CMake example")
    tags = sorted((tuple(map(int, tag[1:].split("."))), tag) for tag in git("tag", "--list", f"V{now[0]}.*").splitlines())
    if not tags:
        sys.exit("No earlier version found. Fetch tags with git fetch --tags")
    table = fields(current)
    # The API carries the version of the Falcon release it ships with, and is tagged with it: until then it has no tag.
    for tagged, tag in tags:
        if tagged > now:
            sys.exit(f"{tag} is newer than this version")
        header = git("show", f"refs/tags/{tag}:{HEADER.relative_to(ROOT).as_posix()}")
        if version(header) != tagged:
            sys.exit(f"{tag} names the wrong API version")
        previous = fields(header)
        if table[:len(previous)] != previous or (tagged == now and previous != table):
            sys.exit(f"FalconServerApi differs from {tag}. Append new entries in a new version.")
        print(f"{tag}: {len(previous)} table fields preserved")


if __name__ == "__main__":
    main()
