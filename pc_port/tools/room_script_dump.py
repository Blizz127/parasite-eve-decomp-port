#!/usr/bin/env python3
"""Read-only: print the decoded field-VM modules of one room script from the
local disc (uses the project's pe_pst0_scan decoder). Usage: room_script_dump.py m0190i [DISC]"""
import os, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.research.pe_pst0_scan import (FORM1_USER_SIZE, RawMode2Image, decode_script, extract_script_from_package,
                                         find_entry, iso_entries, parse_field_table, PE_IMG, DISC1_EXE)
def main():
    name = sys.argv[1]; disc = Path(sys.argv[2] if len(sys.argv) > 2 else os.environ["DISC"])
    with RawMode2Image(disc) as image:
        entries = iso_entries(image)
        pe = find_entry(entries, PE_IMG); ex = find_entry(entries, DISC1_EXE)
        table = parse_field_table(image.read_form1_extent(ex[1], ex[2]))
        rec = [r for r in table if r["name"] == name][0]
        blob = image.read_form1_extent(pe[1] + rec["start"], (rec["end"] - rec["start"]) * FORM1_USER_SIZE)
        off, sb = extract_script_from_package(blob, rec["meta"])
        sc = decode_script(sb)
        print(name, "script blob", len(sb), "bytes, modules", len(sc["modules"]))
        for m in sc["modules"]:
            print(f"== module {m['index']} +{m['start']:04X}..{m['end']:04X}")
            for c in m["commands"]:
                print(f"  +{c['offset']:04X} op{c['opcode']:02X} modes={''.join(map(str,c['modes']))} args=" + ",".join(f"{a:X}" for a in c["args"]))
main()
