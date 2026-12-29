#!/usr/bin/env python3
"""Prints the extensions in a directory, each after the ones it depends on."""
import graphlib, pathlib, plistlib, sys

paths, graph = {}, {}
for path in sorted(pathlib.Path(sys.argv[1]).glob("*.kext")):
    info = plistlib.loads((path / "Contents/Info.plist").read_bytes())
    paths[info["CFBundleIdentifier"]] = path
    graph[info["CFBundleIdentifier"]] = info.get("OSBundleLibraries", {})
for name in graphlib.TopologicalSorter(graph).static_order():
    if name in paths:
        print(paths[name])
