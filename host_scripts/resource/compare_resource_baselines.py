#!/usr/bin/env python3

import json
import sys

if len(sys.argv) != 3:
    print("Usage:")
    print("compare_resource_baselines.py old.json new.json")
    sys.exit(1)

old = json.load(open(sys.argv[1]))
new = json.load(open(sys.argv[2]))

def diff(field):
    return new[field] - old[field]

print("=" * 60)
print("SDIO RESOURCE COMPARISON")
print("=" * 60)

print(f"Flash (.text)      : {old['flash_text_bytes']} -> {new['flash_text_bytes']} ({diff('flash_text_bytes'):+})")
print(f"Data               : {old['data_bytes']} -> {new['data_bytes']} ({diff('data_bytes'):+})")
print(f"BSS                : {old['bss_bytes']} -> {new['bss_bytes']} ({diff('bss_bytes'):+})")
print(f"Static RAM         : {old['static_ram_bytes']} -> {new['static_ram_bytes']} ({diff('static_ram_bytes'):+})")
print(f"Remaining SRAM     : {old['static_ram_free_bytes']} -> {new['static_ram_free_bytes']} ({diff('static_ram_free_bytes'):+})")

print()
print(f"Status : {old['resource_status']} -> {new['resource_status']}")
