#!/usr/bin/env python3
"""Summarize semantic-function metadata and native CFG build inventory.

The output contains counts, not a whole-game decompilation percentage. Native
instruction counts are summed across mode-specific CFG variants and can count
the same ROM addresses more than once.
"""

from __future__ import annotations

import argparse
import collections
import json
import re
import tomllib
from pathlib import Path
from typing import Any


DEFAULT_FUNCTIONS = Path(
    "projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/metadata/functions.toml"
)
DEFAULT_MANIFEST = Path("build/audit-linux-clean-gl/lufia2-gen/program_manifest.json")


def inventory(
    functions_path: Path,
    manifest_path: Path,
    decomp_coverage_path: Path | None = None,
    generated_dir: Path | None = None,
) -> dict[str, Any]:
    with functions_path.open("rb") as stream:
        function_doc = tomllib.load(stream)
    functions = function_doc.get("function", [])
    addresses = [row.get("address") for row in functions]
    if any(not isinstance(address, str) for address in addresses):
        raise ValueError("every [[function]] entry must have a string address")
    if len(addresses) != len(set(addresses)):
        raise ValueError("function metadata contains duplicate addresses")
    metadata_by_address = {
        row["address"].replace(":", "").upper(): row
        for row in functions
    }
    normalized_metadata_addresses = set(metadata_by_address)
    source_root = functions_path.parent.parent
    source_group_counts: collections.Counter[str] = collections.Counter()
    source_paths: set[str] = set()
    missing_source_paths: set[str] = set()
    entries_without_source = 0
    for row in functions:
        source = row.get("source")
        if not isinstance(source, str) or not source:
            entries_without_source += 1
            continue
        source_paths.add(source)
        parts = Path(source).parts
        group = parts[1] if len(parts) > 2 and parts[0] == "src" else "<other>"
        source_group_counts[group] += 1
        if not (source_root / source).is_file():
            missing_source_paths.add(source)

    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    nodes = manifest.get("nodes")
    roots = manifest.get("roots")
    if not isinstance(nodes, dict) or not isinstance(roots, list):
        raise ValueError("program manifest must contain node mapping and root list")

    dispositions: collections.Counter[str] = collections.Counter()
    instructions: collections.Counter[str] = collections.Counter()
    lle_reason_variants: collections.Counter[str] = collections.Counter()
    lle_reason_entries: dict[str, set[str]] = collections.defaultdict(set)
    total_instructions = 0
    for key, node in nodes.items():
        if not isinstance(node, dict):
            raise ValueError(f"manifest node {key!r} is not an object")
        disposition = node.get("disposition")
        count = node.get("instruction_count")
        if not isinstance(disposition, str) or not isinstance(count, int) or count < 0:
            raise ValueError(f"manifest node {key!r} has invalid disposition/count")
        dispositions[disposition] += 1
        instructions[disposition] += count
        total_instructions += count
        if disposition == "lle_only":
            reasons = node.get("reasons", [])
            families = {
                "structural_poison": any(r == "structural_poison" for r in reasons),
                "BRK site": any(isinstance(r, str) and r.startswith("brk_at_") for r in reasons),
                "truncated_call_continuation": any(
                    r == "truncated_call_continuation" for r in reasons
                ),
                "unproven_callee_exit": any(r == "unproven_callee_exit" for r in reasons),
                "unproven direct-call edge": any(
                    isinstance(r, str) and r.startswith("unproven_call_at_") for r in reasons
                ),
                "suppressed indirect-call edge": any(
                    r == "has_lle_suppressed_call_edge" for r in reasons
                ),
            }
            entry_address = key.split(":", 1)[0]
            for family, present in families.items():
                if present:
                    lle_reason_variants[family] += 1
                    lle_reason_entries[family].add(entry_address)

    root_contexts: set[tuple[int, int, int]] = set()
    for root in roots:
        if not isinstance(root, dict):
            raise ValueError("root entries must be objects")
        pc24, m, x = root.get("pc24"), root.get("m"), root.get("x")
        if (not isinstance(pc24, int) or not 0 <= pc24 <= 0xFFFFFF or
                m not in (0, 1) or x not in (0, 1)):
            raise ValueError("root entry has invalid PC or M/X width")
        context = (pc24, m, x)
        if context in root_contexts:
            raise ValueError("manifest contains duplicate root contexts")
        root_contexts.add(context)

    lle_entry_addresses = {
        key.split(":", 1)[0].upper()
        for key, node in nodes.items()
        if node.get("disposition") == "lle_only"
    }
    matched_lle_addresses = lle_entry_addresses & normalized_metadata_addresses
    if decomp_coverage_path is None:
        candidate = manifest_path.parent.parent / "generated" / "decomp_coverage.json"
        decomp_coverage_path = candidate if candidate.is_file() else None
    if generated_dir is None:
        generated_dir = manifest_path.parent
    generated_source_paths = sorted(generated_dir.glob("bank*_v2.c"))
    bindings_by_address: dict[str, dict[str, Any]] = {}
    generated_bindings: set[str] = set()
    if decomp_coverage_path is not None:
        decomp_coverage = json.loads(decomp_coverage_path.read_text(encoding="utf-8"))
        coverage_functions = decomp_coverage.get("functions")
        if not isinstance(coverage_functions, list):
            raise ValueError("decomp coverage must contain a functions list")
        for row in coverage_functions:
            if not isinstance(row, dict) or not isinstance(row.get("address"), str):
                raise ValueError("decomp coverage function has invalid address")
            address = row["address"].replace(":", "").upper()
            if address in bindings_by_address:
                raise ValueError(f"decomp coverage contains duplicate address {address}")
            bindings_by_address[address] = row
        for source_path in generated_source_paths:
            text = source_path.read_text(encoding="utf-8", errors="replace")
            generated_bindings.update(re.findall(
                r"\b(Lufia2DecompBridge_[A-Za-z0-9_]+)\(cpu\);", text
            ))

    lle_only_nodes = []
    for key, node in sorted(nodes.items()):
        if node.get("disposition") != "lle_only":
            continue
        address = key.split(":", 1)[0].upper()
        metadata = metadata_by_address.get(address)
        reasons = node.get("reasons", [])
        if not isinstance(reasons, list) or any(not isinstance(reason, str) for reason in reasons):
            raise ValueError(f"manifest node {key!r} has invalid LLE reason list")
        binding_row = bindings_by_address.get(address)
        binding = binding_row.get("binding") if binding_row else None
        binding_found = binding in generated_bindings if isinstance(binding, str) else None
        lle_only_nodes.append({
            "cfg_variant": key,
            "instruction_count": node["instruction_count"],
            "function_name": metadata.get("name") if metadata else None,
            "source": metadata.get("source") if metadata else None,
            "binding": binding,
            "binding_selection": binding_row.get("selection") if binding_row else None,
            "binding_status": binding_row.get("status") if binding_row else None,
            "generated_binding_source_present": binding_found,
            "reasons": reasons,
        })

    lle_bound_addresses = {
        address for address in lle_entry_addresses
        if isinstance(bindings_by_address.get(address, {}).get("binding"), str)
        and bindings_by_address[address].get("selection") == "selected"
        and bindings_by_address[address].get("status") == "verified"
    }
    lle_generated_binding_addresses = {
        address for address in lle_bound_addresses
        if bindings_by_address[address]["binding"] in generated_bindings
    }
    lle_missing_generated_bindings = sorted(lle_bound_addresses - lle_generated_binding_addresses)

    return {
        "function_metadata": {
            "path": str(functions_path),
            "entry_count": len(functions),
            "unique_address_count": len(set(addresses)),
            "status_counts": dict(sorted(collections.Counter(
                row.get("status", "<missing>") for row in functions
            ).items())),
            "source_group_entry_counts": dict(sorted(source_group_counts.items())),
            "distinct_source_file_count": len(source_paths),
            "entries_without_source_path": entries_without_source,
            "missing_source_file_paths": sorted(missing_source_paths),
        },
        "native_program_manifest": {
            "path": str(manifest_path),
            "format_version": manifest.get("format_version"),
            "cfg_variant_count": len(nodes),
            "disposition_counts": dict(sorted(dispositions.items())),
            "instruction_count_sum_by_variant": dict(sorted(instructions.items())),
            "instruction_count_sum_all_variants": total_instructions,
            "root_context_count": len(roots),
            "lle_only_unique_entry_address_count": len({
                key.split(":", 1)[0] for key, node in nodes.items()
                if node.get("disposition") == "lle_only"
            }),
            "lle_entry_address_metadata_match_count": len(matched_lle_addresses),
            "lle_entry_addresses_without_function_metadata": sorted(
                lle_entry_addresses - normalized_metadata_addresses
            ),
            "lle_only_nodes": lle_only_nodes,
            "lle_bridge_source_audit": {
                "available": decomp_coverage_path is not None and bool(generated_source_paths),
                "decomp_coverage_path": str(decomp_coverage_path) if decomp_coverage_path else None,
                "generated_source_file_count": len(generated_source_paths),
                "generated_dir": str(generated_dir) if generated_source_paths else None,
                "lle_unique_addresses_with_selected_verified_binding_count": len(lle_bound_addresses),
                "generated_bridge_source_present_count": len(lle_generated_binding_addresses),
                "missing_generated_bridge_addresses": lle_missing_generated_bindings,
            },
            "lle_reason_variant_counts": dict(sorted(lle_reason_variants.items())),
            "lle_reason_unique_entry_counts": {
                family: len(entries) for family, entries in sorted(lle_reason_entries.items())
            },
            "lle_reason_families_overlap": True,
        },
        "interpretation": [
            "Function metadata entries and native CFG variants are different inventories.",
            "Neither count is a whole-game decompilation percentage or runtime hit rate.",
            "Instruction counts sum mode-specific variants and may overlap ROM addresses.",
            "AOT eligibility describes generated native code coverage, not semantic C reconstruction.",
            "LLE reason counts overlap; one mode-specific node can have several reasons.",
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--functions", type=Path, default=DEFAULT_FUNCTIONS)
    parser.add_argument("--manifest", type=Path, default=DEFAULT_MANIFEST)
    parser.add_argument("--decomp-coverage", type=Path,
                        help="generated decomp_coverage.json (defaults to sibling build output)")
    parser.add_argument("--generated-dir", type=Path,
                        help="directory containing bank*_v2.c (defaults to manifest directory)")
    args = parser.parse_args()
    try:
        result = inventory(args.functions, args.manifest,
                           args.decomp_coverage, args.generated_dir)
    except (OSError, ValueError, json.JSONDecodeError, tomllib.TOMLDecodeError) as exc:
        parser.error(str(exc))
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
