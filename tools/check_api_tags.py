"""Verify the documented Git tag and preserve the function table of every earlier patch."""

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
    major, minor, patch = version(current)
    prefix = f"V{major}.{minor}."
    expected = prefix + str(patch)
    if re.findall(r"^\s*GIT_TAG\s+(\S+)", read(ROOT / "README.md"), re.M) != [expected]:
        sys.exit(f"Document the current API tag {expected} in the CMake example")
    tags = set(git("tag", "--list", prefix + "*").splitlines())
    table = fields(current)
    for n in range(patch + 1):
        tag = prefix + str(n)
        if n == patch and tag not in tags:
            break  # A release commit can reach CI before its tag.
        if tag not in tags:
            sys.exit(f"Missing {tag}. Fetch tags with git fetch --tags")
        header = git("show", f"refs/tags/{tag}:{HEADER.relative_to(ROOT).as_posix()}")
        if version(header) != (major, minor, n):
            sys.exit(f"{tag} names the wrong API version")
        previous = fields(header)
        if table[:len(previous)] != previous or (n == patch and previous != table):
            sys.exit(f"FalconServerApi differs from {tag}. Append new entries in a new patch version.")
        print(f"{tag}: {len(previous)} table fields preserved")


if __name__ == "__main__":
    main()
