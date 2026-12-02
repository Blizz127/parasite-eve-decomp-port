#!/usr/bin/env python3
"""Event-matched retail/native frame comparison (sibling of pe_retail_pair.py, which pairs by
time-since-state-entry and is therefore misleading inside long scripted scenes).

Input: a TSV (--pairs) with columns  label <TAB> retail_png <TAB> native_ppm <TAB> note
chosen by looking at both frames, i.e. the SAME scene event (e.g. 'Aya at the desk before the first
NPC contact'), not the same clock. For each row: sha256 of both files, mean absolute difference over
RGB (0..255) on the 320x224 field window (native cropped rows 8..231), % of pixels whose max channel
differs by more than 16, and the class SAME (<1%) / NEAR (<10%) / DIFFERENT. Side-by-side + |diff|x4
sheets go to --out (frame-derived, keep out of git).

usage: pe_retail_pair_events.py --pairs pairs_events.tsv --out DIR [--native-y 8]
"""
import argparse, csv, hashlib, os, sys
from PIL import Image
import numpy as np


def sha(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pairs", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--native-y", type=int, default=8)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    print("label\tretail_sha256\tnative_sha256\tmad\tpct16\tresult\tnote")
    for row in csv.reader(open(a.pairs), delimiter="\t"):
        if not row or row[0].startswith("#"):
            continue
        label, rp, npth = row[0], row[1], row[2]
        note = row[3] if len(row) > 3 else ""
        r = np.asarray(Image.open(rp).convert("RGB"), dtype=np.int16)
        n = np.asarray(Image.open(npth).convert("RGB"), dtype=np.int16)[a.native_y:a.native_y + r.shape[0], :r.shape[1]]
        d = np.abs(r - n)
        mad = float(d.mean())
        pct = float((d.max(axis=2) > 16).mean() * 100)
        res = "SAME" if pct < 1 else "NEAR" if pct < 10 else "DIFFERENT"
        print(f"{label}\t{sha(rp)}\t{sha(npth)}\t{mad:.2f}\t{pct:.1f}\t{res}\t{note}")
        sheet = np.concatenate([r, n, np.clip(d * 4, 0, 255)], axis=1).astype(np.uint8)
        Image.fromarray(sheet).save(os.path.join(a.out, label.replace("/", "_").replace(" ", "_") + ".png"))


if __name__ == "__main__":
    main()
