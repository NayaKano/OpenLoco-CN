"""Compare game strings and object format contracts. Requires Python 3 and PyYAML."""
from collections import Counter
from pathlib import Path
import re
import sys

import yaml

LANG = Path(__file__).resolve().parents[1] / "data" / "language"
issues = []


class CheckedLoader(yaml.BaseLoader):
    def construct_mapping(self, node, deep=False):
        result = super().construct_mapping(node, deep=deep)
        if len(result) != len(node.value):
            issues.append(f"duplicate key near {node.start_mark}")
        return result


def read(locale):
    document = yaml.load((LANG / (locale + ".yml")).read_text("utf-8"), Loader=CheckedLoader)
    if document["header"]["locale"] != locale:
        issues.append(f"{locale} has an incorrect locale header")
    return document


def tokens(value):
    return re.findall(r"\{[^}]+\}", value)


def check(label, value, expected, required=True):
    if tokens(value) != expected:
        issues.append(f"{label} needs {expected}, got {tokens(value)}")
    if required and not value.strip():
        issues.append(f"{label} is blank")
    if any(c in value for c in ("\ufffd", "\0", "???")):
        issues.append(f"{label} contains damaged text")
    # Railway, road and water use the game's own single-byte sprite codes.
    if any(ord(c) > 0xffff and c not in "🛤🛣🌊" for c in value):
        issues.append(f"{label} contains a non-BMP character")


def main():
    en = read("en-GB")["strings"]
    cn = read("zh-CN")
    zh, objects = cn["strings"], cn["objects"]
    for key in sorted(en.keys() ^ zh.keys()):
        issues.append(f"unpaired language key {key}")
    for key in en.keys() & zh.keys():
        check(key, zh[key], tokens(en[key]), bool(en[key].strip()))

    # Object slots are consumed by the original format argument stack.
    contracts = {
        1: [[]],
        2: [[], []],
        4: [[], [], ["{INT32}"], ["{INT32}"]],
        8: [[], ["{STRINGID 41024}"], ["{INT16}"], ["{STRINGID}"], ["{STRINGID}"],
            ["{STRINGID}"], ["{INT16}"], ["{INT16}"]],
    }
    counts = Counter()
    for name, values in objects.items():
        if not re.fullmatch("[A-Z0-9_]{1,8}", name) or len(values) not in contracts:
            issues.append(f"unexpected object {name} or slot count {len(values)}")
            continue
        counts[len(values)] += 1
        for index, (value, expected) in enumerate(zip(values, contracts[len(values)])):
            check(f"{name}[{index}]", value, expected)
    for i in range(45):
        name = f"STEX{i:03}"
        if len(objects.get(name, [])) != 2:
            issues.append(f"missing scenario title or description for {name}")
    for name in ("SIGC3", "SIGC4", "TRACKST", "PASS", "COAL", "EXLRC1"):
        if name not in objects:
            issues.append(f"missing object {name}")
    if len(objects) < 750 or counts[4] < 28 or counts[8] < 22:
        issues.append(f"object coverage regressed: {counts}")
    if issues:
        print("\n".join(issues), file=sys.stderr)
        return 1
    print(f"OK: {len(zh)} paired keys, {len(objects)} objects, {sum(map(len, objects.values()))} slots")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
