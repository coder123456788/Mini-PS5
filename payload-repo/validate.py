#!/usr/bin/env python3
"""Validate payload-repo/payloads.json against the Payload Manager
custom-repository schema (itsPLK/ps5-payload-manager
CUSTOM_REPOSITORIES.md at f4f014e) and, when the ELF is present
beside the catalog, its SHA-256 checksum."""

import hashlib
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
CATALOG = HERE / "payloads.json"


def fail(message):
    print(f"validate: FAIL: {message}")
    sys.exit(1)


def main():
    try:
        catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot parse {CATALOG}: {exc}")

    if not isinstance(catalog, dict):
        fail("top level must be an object wrapper")
    if not isinstance(catalog.get("name"), str) or not catalog["name"]:
        fail("top-level 'name' must be a nonempty string")
    payloads = catalog.get("payloads")
    if not isinstance(payloads, list) or not payloads:
        fail("'payloads' must be a nonempty array")

    seen_ids = set()
    for item in payloads:
        if not isinstance(item, dict):
            fail("each payload must be an object")
        for field in ("name", "filename", "url"):
            if not isinstance(item.get(field), str) or not item[field]:
                fail(f"payload missing required string field {field!r}")
        if not item["url"].startswith(("http://", "https://")):
            fail(f"{item['name']}: url must be http(s)")
        if not item["filename"].endswith((".elf", ".bin")):
            fail(f"{item['name']}: filename must end in .elf or .bin")
        pid = item.get("id")
        if pid is not None:
            if not re.fullmatch(r"[a-z0-9._-]+", pid):
                fail(f"{item['name']}: id {pid!r} has invalid characters")
            if pid in seen_ids:
                fail(f"duplicate payload id {pid!r}")
            seen_ids.add(pid)
        checksum = item.get("checksum")
        if checksum:
            if not re.fullmatch(r"[0-9a-fA-F]{64}", checksum):
                fail(f"{item['name']}: checksum must be 64 hex characters")
            local = HERE / item["filename"]
            if local.exists():
                digest = hashlib.sha256(local.read_bytes()).hexdigest()
                if digest != checksum.lower():
                    fail(
                        f"{item['name']}: local {item['filename']} "
                        f"sha256 {digest} != catalog {checksum.lower()}"
                    )
                print(f"validate: {item['filename']} checksum matches")
            else:
                print(
                    f"validate: {item['filename']} not present locally; "
                    "checksum format only"
                )

    print(
        f"validate: OK: {catalog['name']!r} with "
        f"{len(payloads)} payload(s)"
    )


if __name__ == "__main__":
    main()
