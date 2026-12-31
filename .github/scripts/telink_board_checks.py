#!/usr/bin/env python3
# Copyright (c) 2026 Telink Semiconductor
# SPDX-License-Identifier: Apache-2.0
"""Static checks for the Telink TL323x board decoupling.

Hardware-free gate, run from CI after checkout:

  python3 .github/scripts/telink_board_checks.py

Checks:
  1. Every TL323x board target has <target>_defconfig, <target>.dts, <target>.yaml.
  2. <target>.yaml identifier == "<board>/<soc>".
  3. Every *-common.dtsi belongs to the board directory that defines it.
  4. No CONFIG_BOARD_TL* references in soc/, drivers/, kernel/.
  5. Every SOC_RISCV_TELINK_TL323* part symbol selects both
     SOC_SERIES_RISCV_TELINK_TL323X and SOC_RISCV_TELINK_TL323X. The latter is
     the series-wide switch used by shared code; a part that forgets it silently
     disables that code on the part.
  6. In telink_tl323x/Kconfig.soc the `default "telink_tl3238x" if
     SOC_RISCV_TELINK_TL323X` line is the LAST SOC default. Kconfig takes the
     first matching default, so any part default placed below it loses and every
     board reports telink_tl3238x.
  7. CONFIG_SOC_RISCV_TELINK_TL323X=y may only be written by the tl323x legacy
     board's defconfig and never together with another TLX SoC symbol (the
     symbol lives outside the family choice, so Kconfig no longer blocks that).
  8. Every figure/image directive under boards/telink/ points at a file that
     exists next to the document (a copied path that silently lost an "x" makes
     the docs build fail).

Exit code 0 = pass, 1 = findings printed to stdout.
"""
import pathlib
import re
import subprocess
import sys

import yaml

ROOT = pathlib.Path(__file__).resolve().parents[2]
BOARDS = ROOT / "boards" / "telink"
TL323_PREFIX = "telink_tl323"
TL323_SERIES = "SOC_SERIES_RISCV_TELINK_TL323X"
TL323_LEGACY = "SOC_RISCV_TELINK_TL323X"
TL323_SERIES_KCONFIG = ROOT / "soc" / "telink" / "tlx" / "telink_tl323x" / "Kconfig.soc"
TL323_PART_PREFIX = "SOC_RISCV_TELINK_TL323"
TLX_SOC_KCONFIG = ROOT / "soc" / "telink" / "tlx" / "Kconfig.soc"

errors = []


def git_grep(pattern, *paths):
    cmd = ["git", "grep", "-n", pattern, "--", *paths]
    return subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True).stdout.strip()


def board_entries(yml):
    data = yaml.safe_load(yml.read_text())
    if "boards" in data:
        return data["boards"]
    if "board" in data:
        return [data["board"]]
    errors.append(f"{yml.relative_to(ROOT)}: neither 'board' nor 'boards' key")
    return []


board_dirs = {}
for yml in sorted(BOARDS.glob("*/board.yml")):
    entries = board_entries(yml)
    if not any(s["name"].startswith(TL323_PREFIX) for b in entries for s in b["socs"]):
        continue  # only the TL323x family is covered by this workflow
    board_dirs[yml.parent.name] = [b["name"] for b in entries]

    for b in entries:
        name = b["name"]
        socs = [s["name"] for s in b["socs"]]
        for soc in socs:
            target = name if len(socs) == 1 else f"{name}_{soc}"
            for suffix in ("_defconfig", ".dts", ".yaml"):
                f = yml.parent / f"{target}{suffix}"
                if not f.is_file():
                    errors.append(f"missing {f.relative_to(ROOT)}")
            yaml_path = yml.parent / f"{target}.yaml"
            if yaml_path.is_file():
                ident = yaml.safe_load(yaml_path.read_text()).get("identifier")
                expected = f"{name}/{soc}"
                if ident != expected:
                    errors.append(
                        f"{yaml_path.relative_to(ROOT)}: identifier {ident!r} != {expected!r}"
                    )

# A *-common.dtsi must be defined next to the board it belongs to, and included
# only from that directory (catches copy-paste of another board's common file).
prefix_owner = {}
for d, names in board_dirs.items():
    for n in names:
        prefix_owner[f"{n}-common.dtsi"] = d

for common in BOARDS.glob("*/*-common.dtsi"):
    if common.parent.name not in board_dirs:
        continue
    owner = prefix_owner.get(common.name)
    if owner is None:
        errors.append(f"{common.relative_to(ROOT)}: no board named {common.name.removesuffix('-common.dtsi')!r}")
    elif owner != common.parent.name:
        errors.append(f"{common.relative_to(ROOT)}: belongs to boards/telink/{owner}/")

for dts in BOARDS.glob("*/*.dts"):
    if dts.parent.name not in board_dirs:
        continue
    for line in dts.read_text().splitlines():
        if "#include" not in line or "-common.dtsi" not in line:
            continue
        include = line.split('"')[1] if '"' in line else ""
        if include.endswith("-common.dtsi") and include not in prefix_owner:
            errors.append(f"{dts.relative_to(ROOT)}: includes unknown {include}")

leak = git_grep("CONFIG_BOARD_TL", "soc", "drivers", "kernel")
if leak:
    errors.append("board symbols in shared layers (soc/, drivers/, kernel/):\n" + leak)

# Every TL323x part symbol must select the TL323X series symbol. Shared code is
# gated on the series, and scripts/west_commands/runners/cmd_tool.py derives the
# TC chip name from it: a part that forgets the select makes the runner fall
# through to "only Telink chips are supported!" and exit 0 without flashing.
def tl323x_series_select_findings(path):
    findings = []
    symbol = None
    selects = []
    start = 0

    def flush():
        if symbol is None or symbol == TL323_LEGACY:  # the switch itself is not a part
            return
        for required in (TL323_SERIES, TL323_LEGACY):
            if required not in selects:
                findings.append(
                    f"{path.relative_to(ROOT)}:{start}: {symbol} does not select {required}"
                )

    for n, line in enumerate(path.read_text().splitlines(), 1):
        token = line.strip().split()
        if token and token[0] == "config":
            flush()
            symbol = token[1] if len(token) > 1 and token[1].startswith(TL323_PART_PREFIX) else None
            selects = []
            start = n
        elif token and token[0] in ("endchoice", "if", "endif", "menu", "endmenu"):
            flush()
            symbol = None
            selects = []
        elif symbol and token and token[0] == "select":
            selects.append(token[1])
    flush()
    return findings


# Board docs must not point at images that do not exist: Sphinx reports a
# missing file as an error, and a figure path copied between boards is easy to
# get subtly wrong (img/tl3238_block_diagram.png vs img/tl3238x_block_diagram.png).
DOC_IMAGE_DIRECTIVE = re.compile(r"^\s*\.\.\s+(?:figure|image)::\s*(\S+)\s*$")


def doc_image_findings():
    findings = []
    for rst in sorted(BOARDS.rglob("*.rst")):
        for n, line in enumerate(rst.read_text(errors="replace").splitlines(), 1):
            match = DOC_IMAGE_DIRECTIVE.match(line)
            if match is None:
                continue
            target = match.group(1)
            if "://" in target or target.startswith("/"):
                continue
            if not (rst.parent / target).is_file():
                findings.append(f"{rst.relative_to(ROOT)}:{n}: image {target!r} does not exist")
    return findings


errors.extend(doc_image_findings())


def tl323x_legacy_default_order(path):
    """The legacy default must be the last SOC default (see docstring 6)."""
    findings = []
    in_soc = False
    legacy_line = None
    part_lines = []
    for n, line in enumerate(path.read_text().splitlines(), 1):
        token = line.strip()
        if token.startswith("config "):
            in_soc = token == "config SOC"
            continue
        if not in_soc or not token.startswith("default "):
            continue
        if token.endswith("if " + TL323_LEGACY):
            legacy_line = n
        elif re.search(r"if SOC_RISCV_TELINK_TL323\w+$", token):
            part_lines.append(n)
    rel = path.relative_to(ROOT)
    if legacy_line is None:
        findings.append(f"{rel}: config SOC has no `default ... if {TL323_LEGACY}`")
    elif part_lines and legacy_line < max(part_lines):
        findings.append(
            f"{rel}:{legacy_line}: the `if {TL323_LEGACY}` default must be the LAST one "
            f"(part defaults at lines {part_lines}); otherwise CONFIG_SOC is always telink_tl3238x"
        )
    return findings


def tl323x_legacy_defconfig_findings():
    """Only the legacy board may set the legacy symbol, and never mixed."""
    findings = []
    pattern = re.compile(r"CONFIG_%s=y" % TL323_LEGACY)
    mixed_pattern = re.compile(r"CONFIG_SOC_RISCV_TELINK_(?!TL323X\b)\w+=y")
    for base in ("boards", "samples", "tests"):
        for p in sorted((ROOT / base).rglob("*")):
            if not p.is_file():
                continue
            if not (p.name.endswith("_defconfig") or p.suffix == ".conf"):
                continue
            txt = p.read_text(errors="replace")
            if not pattern.search(txt):
                continue
            rel = p.relative_to(ROOT)
            if "tl323x" not in p.parts:
                findings.append(f"{rel}: sets CONFIG_{TL323_LEGACY}=y outside the tl323x legacy board")
            mixed = sorted(set(mixed_pattern.findall(txt)))
            if mixed:
                findings.append(
                    f"{rel}: CONFIG_{TL323_LEGACY} must not be combined with {', '.join(mixed)}"
                )
    return findings


errors.extend(tl323x_legacy_default_order(TL323_SERIES_KCONFIG))
errors.extend(tl323x_legacy_defconfig_findings())

if not TLX_SOC_KCONFIG.is_file():
    errors.append(f"missing {TLX_SOC_KCONFIG.relative_to(ROOT)}")
else:
    errors.extend(tl323x_series_select_findings(TLX_SOC_KCONFIG))

if errors:
    print("\n".join(errors))
    sys.exit(1)

print(f"OK: {len(board_dirs)} board dirs checked")
