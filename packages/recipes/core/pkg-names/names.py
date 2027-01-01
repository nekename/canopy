#!/usr/bin/env python3
"""Lists where pkg gets programs that Canopy has no package for, by the names that people know: Homebrew's and Debian's.

names.py <file>: prints <name>, <main name>, <source>, <package> and <description>, between tabs. The file has the
programs whose builds for macOS run on Canopy, as <name> <package>.
names.py --candidates <count>: prints <name>, <package> and <commands> for the builds for macOS of Homebrew's most popular
programs, for test-macos to try.
"""
import json
import lzma
import re
import subprocess
import sys
import time
import urllib.request

BREW = "https://formulae.brew.sh/api/"
CONDA = "https://conda.anaconda.org/conda-forge/"
DEBIAN = "https://deb.debian.org/debian/dists/trixie/main/binary-amd64/Packages.xz"
# What nobody installs by name, or what belongs to a Linux system itself
SECTIONS = {"debian-installer", "debug", "introspection", "kernel", "libdevel", "libs", "localization", "oldlibs"}


def get(url):
    with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "pkg-names"})) as response:
        return response.read()


formulae = {f["name"]: f for f in json.loads(get(BREW + "formula.json")) if not f["disabled"]}
commands = {}
for line in get(BREW + "internal/executables.txt").decode().splitlines():
    name, _, programs = line.partition(":")
    commands[name.split("(")[0]] = programs.split()
popular = [i["formula"] for i in json.loads(get(BREW + "analytics/install-on-request/365d.json"))["items"]]
popular = [name for name in popular if name in formulae]
# Names such as python, which are aliases of a version
current = {alias: f["name"] for f in formulae.values() for alias in f["aliases"] if "@" not in alias}


def candidates(count):
    builds = {}
    for system in "osx-64", "noarch":
        data = get(CONDA + system + "/repodata.json.zst")
        data = json.loads(subprocess.run(["zstd", "-dc"], input=data, stdout=subprocess.PIPE, check=True).stdout)
        for build in [*data["packages"].values(), *data["packages.conda"].values()]:
            if time.time() - build.get("timestamp", 0) / 1000 < 400 * 86400:
                builds.setdefault(build["name"], []).append(build)

    def start(version):
        numbers = [int(n) for n in re.findall(r"\d+", version)] + [0, 0]
        return numbers[:2] if numbers[0] == 0 else numbers[:1]

    for name in dict.fromkeys(name.split("@")[0] for name in popular[:count]):
        formula = name if name in formulae else current.get(name)
        if not formula:
            continue
        version = start(formulae[formula]["versions"]["stable"])
        for package in dict.fromkeys([name, *commands.get(formula, [])]):
            # Some names are those of other programs, which have other versions.
            if any(start(build["version"]) == version for build in builds.get(package, [])):
                print(name, package, *commands.get(formula, []))
                break


def main(tested):
    with open(tested) as file:
        macos = dict(line.split() for line in file if not line.startswith("#"))
    rows = {}

    def add(name, *row):
        rows.setdefault(name, (name, *row))

    def route(name, formula):
        files = formulae[formula]["bottle"].get("stable", {}).get("files", {})
        if name in macos:
            found = "macos", macos[name]
        elif "x86_64_linux" in files or "all" in files:
            found = "homebrew", formula
        else:
            # The name can still be that of a package of Canopy's.
            found = "-", "-"
        return name, *found, formulae[formula]["desc"] or ""

    for name in formulae:
        add(name, *route(name, name))
    for name, formula in current.items():
        add(name, *route(formula.split("@")[0], formula))
    for formula in formulae.values():
        for name in formula["aliases"] + formula["oldnames"]:
            add(name, *rows[formula["name"]][1:])
    for entry in lzma.decompress(get(DEBIAN)).decode().split("\n\n"):
        fields = dict(re.findall(r"^(Package|Section|Description): (.*)$", entry, re.M))
        if fields and fields["Section"] not in SECTIONS:
            name = fields["Package"]
            add(name, name, "debian", name, fields["Description"])
    add("firefox", *rows["firefox-esr"][1:])
    # Commands lead to the most popular program that has them.
    for name in popular:
        for command in commands.get(name, []):
            add(command, *rows[name][1:])
    for name in sorted(rows):
        print(*rows[name], sep="\t")


if sys.argv[1] == "--candidates":
    candidates(int(sys.argv[2]))
else:
    main(sys.argv[1])
