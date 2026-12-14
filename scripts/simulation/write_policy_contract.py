#!/usr/bin/env python3
"""Write simulation/policy/IO_descriptors.yaml and env.yaml from the description contract."""

from __future__ import annotations

import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "embedded" / "onboard"))

from artemis_onboard.contract import env_document, io_descriptor_document  # noqa: E402


def dump(path: Path, document: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    header = (
        "# Generated from mechanical/description/contract.yaml.\n"
        "# A finished training run replaces the model and must keep this order.\n"
    )
    path.write_text(header + yaml.safe_dump(document, sort_keys=False))


def write() -> None:
    policy = ROOT / "simulation" / "policy"
    dump(policy / "IO_descriptors.yaml", io_descriptor_document())
    dump(policy / "env.yaml", env_document())


if __name__ == "__main__":
    write()
    print(ROOT / "simulation" / "policy")
