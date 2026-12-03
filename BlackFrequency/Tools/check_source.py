#!/usr/bin/env python3
"""Static checks for BLACK FREQUENCY's Unreal C++ that can run without Unreal Engine.

This is NOT a compiler. It catches the convention and structure mistakes that most often
break an Unreal build or the project's architecture before anyone opens the editor:

  * reflected headers: `#pragma once`, `GENERATED_BODY()`, `<File>.generated.h` as last include
  * exported types carry BLACKFREQUENCY_API; class prefixes match their base kind
  * every project include resolves to a real file
  * every .cpp includes its own header first
  * Logic/ headers stay engine-independent (standard headers only)
  * UPROPERTY object pointers use TObjectPtr (GC safety)
  * UFUNCTION parameters do not shadow AActor members (UHT error)
  * folder layering rules from Documentation/PROJECT_ARCHITECTURE.md

Usage: python3 Tools/check_source.py   (exit code 0 = clean)
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
MODULE = PROJECT / "Source" / "BlackFrequency"
PUBLIC = MODULE / "Public"
PRIVATE = MODULE / "Private"
API = "BLACKFREQUENCY_API"

# Which folders each folder may include from (besides itself). See PROJECT_ARCHITECTURE.md.
LAYERS: dict[str, set[str]] = {
    "Logic": set(),
    "Core": {"Logic"},
    "Audio": {"Core", "Logic"},
    "SaveSystem": {"Core", "Logic"},
    "Inventory": {"Core", "Logic", "SaveSystem"},
    "Story": {"Core", "Logic", "Inventory", "SaveSystem"},
    "Interaction": {"Core", "Logic", "Inventory", "Audio", "SaveSystem"},
    "Radio": {"Core", "Logic", "Interaction", "Inventory", "Audio", "SaveSystem", "Story"},
    "EnemyAI": {"Core", "Logic", "Interaction", "Audio"},
    "HorrorDirector": {"Core", "Logic", "Story", "EnemyAI", "Radio", "Audio", "Interaction"},
    "Player": {"Core", "Logic", "Interaction", "Inventory", "Audio", "Radio", "SaveSystem", "Story"},
    "World": {"Core", "Logic", "Interaction", "Inventory", "Radio", "Audio"},
    "UI": {"Core", "Logic", "Player", "Interaction", "Inventory", "Radio", "Story", "SaveSystem"},
    "Tests": None,  # tests may include anything
}
# Composition roots wire the layers together and may include any folder.
COMPOSITION_ROOTS = {"Core/BFGameMode.h", "Core/BFGameMode.cpp"}
# Parameter names UHT rejects on actor/component UFUNCTIONs because they shadow members.
SHADOWED_NAMES = {"Instigator", "Owner", "World", "Tags", "Role"}

REFLECT_RE = re.compile(r"^\s*(UCLASS|USTRUCT|UENUM|UINTERFACE)\s*\(", re.M)
INCLUDE_RE = re.compile(r'^\s*#\s*include\s+([<"])([^">]+)[">]', re.M)
CLASS_DECL_RE = re.compile(r"^\s*(?:class|struct)\s+(\w+_API\s+)?([AUFIE]\w+)\s*(?:final\s*)?(?::|\{|$)", re.M)
UPROPERTY_PTR_RE = re.compile(r"UPROPERTY\([^)]*\)\s*\n\s*(?:const\s+)?([AU]\w+)\s*\*\s*\w+\s*[;=]")
UFUNCTION_RE = re.compile(r"UFUNCTION\([^)]*\)\s*\n\s*([^;{]+\))", re.M)


class Report:
    def __init__(self) -> None:
        self.errors: list[str] = []

    def error(self, path: Path, message: str) -> None:
        self.errors.append(f"{path.relative_to(PROJECT)}: {message}")


def folder_of(rel: str) -> str:
    return rel.split("/", 1)[0] if "/" in rel else ""


def rel_to_module(path: Path) -> str:
    for base in (PUBLIC, PRIVATE):
        try:
            return path.relative_to(base).as_posix()
        except ValueError:
            continue
    return path.name


def project_header(include: str) -> Path | None:
    candidate = PUBLIC / include
    return candidate if candidate.exists() else None


def is_project_include(include: str) -> bool:
    first = include.split("/", 1)[0]
    return first in LAYERS or include == "BlackFrequency.h" or include.startswith("BF")


def check_header(path: Path, text: str, report: Report) -> None:
    if "#pragma once" not in text:
        report.error(path, "missing #pragma once")

    rel = rel_to_module(path)
    reflected = REFLECT_RE.findall(text)
    includes = INCLUDE_RE.findall(text)
    generated = f"{path.stem}.generated.h"

    if reflected:
        if not includes or includes[-1][1] != generated:
            report.error(path, f'reflected types require "{generated}" as the LAST #include')
        needs_body = [kind for kind in reflected if kind != "UENUM"]
        if needs_body and text.count("GENERATED_BODY()") < len(needs_body):
            report.error(path, "every UCLASS/USTRUCT/UINTERFACE needs GENERATED_BODY()")
    elif any(inc == generated for _, inc in includes):
        report.error(path, f"includes {generated} but declares no reflected type")

    if folder_of(rel) == "Logic":
        for kind, inc in includes:
            if kind == '"' and not inc.startswith("Logic/"):
                report.error(path, f'Logic headers must stay engine-independent; found #include "{inc}"')
        if re.search(r"\b(CoreMinimal|UCLASS|UPROPERTY|FString|TArray|FVector)\b", text):
            report.error(path, "Logic headers must not use Unreal types or macros")

    # Exported types: everything reflected (except MinimalAPI interfaces' U-class) carries the API macro.
    for match in REFLECT_RE.finditer(text):
        kind = match.group(1)
        if kind == "UENUM":
            continue
        decl = CLASS_DECL_RE.search(text, match.end())
        if not decl:
            report.error(path, f"{kind} without a following class/struct declaration")
            continue
        has_api, name = decl.group(1), decl.group(2)
        macro_args = text[match.end(): text.find(")", match.end())]
        if kind == "UINTERFACE" and "MinimalAPI" in macro_args:
            continue
        if not has_api:
            report.error(path, f"{name} should be declared with {API}")

    for match in UPROPERTY_PTR_RE.finditer(text):
        report.error(path, f"UPROPERTY raw pointer to {match.group(1)}: use TObjectPtr<{match.group(1)}>")

    for match in UFUNCTION_RE.finditer(text):
        params = match.group(1)
        for name in SHADOWED_NAMES:
            if re.search(rf"[\s*&]{name}\s*[,)=]", params):
                report.error(path, f"UFUNCTION parameter '{name}' shadows an actor member (UHT error)")


def check_cpp(path: Path, text: str, report: Report) -> None:
    rel = rel_to_module(path)
    includes = [inc for kind, inc in INCLUDE_RE.findall(text) if kind == '"']
    if rel.startswith("Tests/"):
        return
    own = PUBLIC / Path(rel).with_suffix(".h")
    expected = Path(rel).with_suffix(".h").as_posix()
    if path.stem == "BlackFrequency":
        expected = "BlackFrequency.h"
        own = PUBLIC / expected
    if own.exists() and (not includes or includes[0] != expected):
        report.error(path, f'first #include must be its own header "{expected}"')


def check_includes(path: Path, text: str, report: Report) -> None:
    rel = rel_to_module(path)
    folder = folder_of(rel) if "/" in rel else ""
    allowed = LAYERS.get(folder) if folder else None
    for kind, inc in INCLUDE_RE.findall(text):
        if kind != '"' or inc.endswith(".generated.h"):
            continue
        if not is_project_include(inc):
            continue  # engine header: cannot be verified without Unreal
        if project_header(inc) is None:
            report.error(path, f'#include "{inc}" does not exist in Public/')
            continue
        target_folder = folder_of(inc)
        if not folder or not target_folder or target_folder == folder or rel in COMPOSITION_ROOTS:
            continue
        if allowed is None:
            continue
        if target_folder not in allowed:
            report.error(path, f"layering: {folder}/ may not include {target_folder}/ ({inc})")


def main() -> int:
    report = Report()
    files = sorted(list(MODULE.rglob("*.h")) + list(MODULE.rglob("*.cpp")))
    if not files:
        print("no source files found", file=sys.stderr)
        return 1

    for path in files:
        text = path.read_text(encoding="utf-8")
        if path.suffix == ".h":
            if not path.is_relative_to(PUBLIC):
                report.error(path, "headers belong in Public/ (single include root)")
            check_header(path, text, report)
        else:
            if not path.is_relative_to(PRIVATE):
                report.error(path, ".cpp files belong in Private/")
            check_cpp(path, text, report)
        check_includes(path, text, report)

    # Every Public header except Logic/ and pure-C++ UI models should have a matching .cpp or be header-only by design.
    for header in sorted(PUBLIC.rglob("*.h")):
        rel = header.relative_to(PUBLIC).with_suffix(".cpp")
        text = header.read_text(encoding="utf-8")
        has_out_of_line = re.search(r"^\s*(?:virtual\s+)?[\w:<>*& ]+\s+\w+\([^;{]*\)\s*(?:const\s*)?(?:override\s*)?;", text, re.M)
        if (REFLECT_RE.search(text) and "UCLASS" in text and has_out_of_line
                and not (PRIVATE / rel).exists() and "Interface" not in text):
            report.error(header, f"declares functions but Private/{rel.as_posix()} does not exist")

    for error in report.errors:
        print(f"ERROR {error}")
    print(f"\nchecked {len(files)} files: {len(report.errors)} error(s)")
    return 1 if report.errors else 0


if __name__ == "__main__":
    sys.exit(main())
