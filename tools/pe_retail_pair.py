#!/usr/bin/env python3
"""Pair retail (PCSX-Redux oracle) frames with native-port gate frames by
(token, story) and time-since-state-entry, and measure pixel difference.

Retail side : <retail>/oracle.log (lines `shot <vsync> <name> token=.. story=..`),
              <retail>/replay-log.txt (`[RETAIL] change frame=.. token=.. story=..`),
              <retail>/frame_NNNNNN.png (320x224 or 320x240 field image).
Native side : <native>/shots/fNNNNNN.ppm (PE_ROUTE_SHOT_RANGE, keyed on the
              ROUTE frame counter g_frame, 320x240) and <native>/route.log
              (`[ROUTE] change frame=F token=.. story=..`). (pNNNNNN.ppm gate
              shots are keyed on PRESENTS, which run ahead of g_frame during
              held movies, and are NOT valid here.)

Method: native frame is cropped to the 224-line field window (rows
--native-y..+224, default 8) so both are 320x224; metrics are mean absolute
difference over RGB (0..255) and the share of pixels whose max channel
difference exceeds 16.  Side-by-side + |diff|x4 PNGs are written to --out/pairs.
Nothing here is committed except the table: frames are retail/disc-derived.

usage: pe_retail_pair.py --retail DIR --native DIR --out DIR [--native-y 8]
"""
import argparse, hashlib, os, re, sys
from PIL import Image
import numpy as np


def sha(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()


def build_timeline(changes, battles):
    """changes: [(frame, token, story)], battles: [(frame, bool)] -> sorted
    [(frame, token, story, in_battle, visit)]. A row is appended only when the exact
    (token, story, in_battle) state changes (native logs a BATTLE_EDGE at every ATB mode
    flip; those must not restart the state age). `visit` counts earlier entries of the
    same state, so the pre-fight and post-fight visits of one room/story are not pooled."""
    ev = sorted([(f, 0, (t, st)) for f, t, st in changes] + [(f, 1, b) for f, b in battles], key=lambda e: (e[0], e[1]))
    tl, tok, story, btl, last, seen = [], None, None, False, None, {}
    for f, kind, v in ev:
        if kind == 0:
            tok, story = v
        else:
            btl = v
        if tok is None:
            continue
        key = (tok, story, btl)
        if key != last:
            tl.append((f, tok, story, btl, seen.get(key, 0)))
            seen[key] = seen.get(key, 0) + 1
            last = key
    return tl


def state_at(tl, f):
    best = None
    for e in tl:
        if e[0] <= f:
            best = e
    return best


def parse_retail(rdir):
    ch, bt = [], []
    for line in open(os.path.join(rdir, "replay-log.txt"), errors="replace"):
        m = re.search(r"\[RETAIL\] change frame=(\d+) token=([0-9A-F]{8}) story=([0-9A-F]{2})", line)
        if m:
            ch.append((int(m[1]), m[2], m[3]))
        m = re.search(r"\[RETAIL\] battle (start|end) frame=(\d+)", line)
        if m:
            bt.append((int(m[2]), m[1] == "start"))
    shots = []
    for line in open(os.path.join(rdir, "oracle.log")):
        m = re.match(r"shot (\d+) (\S+) token=([0-9A-F]{8}) story=([0-9A-F]{2}) mode=(\d+) d1a0=([0-9A-F]{8})", line)
        if m:
            shots.append(dict(frame=int(m[1]), name=m[2], token=m[3], story=m[4]))
    return build_timeline(ch, bt), shots


def parse_native(ndir):
    ch, bt = [], []
    for line in open(os.path.join(ndir, "route.log"), errors="replace"):
        m = re.search(r"\[ROUTE\] change frame=(\d+) token=([0-9A-Fa-f]{8}) story=0*([0-9A-Fa-f]{1,8})", line)
        if m:
            ch.append((int(m[1]), m[2].upper(), "%02X" % int(m[3], 16)))
        m = re.search(r"BATTLE_EDGE (\d+) token=\S+ d1a0&802=(\w+)", line)
        if m:
            bt.append((int(m[1]), int(m[2], 16) != 0))
    shots = {}
    for fn in os.listdir(os.path.join(ndir, "shots")):
        m = re.match(r"[pf](\d+)\.ppm$", fn)
        if m:
            shots[int(m[1])] = os.path.join(ndir, "shots", fn)
    return build_timeline(ch, bt), shots


def load_ppm(path):
    return np.asarray(Image.open(path).convert("RGB"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--retail", required=True)
    ap.add_argument("--native", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--native-y", type=int, default=8)
    ap.add_argument("--min-dt", type=int, default=0)
    a = ap.parse_args()
    os.makedirs(os.path.join(a.out, "pairs"), exist_ok=True)
    rtl, rshots = parse_retail(a.retail)
    ntl, nshots = parse_native(a.native)
    rows = []
    for s in rshots:
        e = state_at(rtl, s["frame"])
        if e is None:
            continue
        rdt = s["frame"] - e[0]
        key = (e[1], e[2], e[3], e[4])
        cands = []
        for nf, p in nshots.items():
            ne = state_at(ntl, nf)
            if ne and (ne[1], ne[2], ne[3], ne[4]) == key:
                cands.append((abs((nf - ne[0]) - rdt), nf, nf - ne[0], p))
        rp = os.path.join(a.retail, "frame_%06d.png" % s["frame"])
        if not os.path.exists(rp):
            continue
        row = dict(retail_frame=s["frame"], name=s["name"] + ("+BATTLE" if e[3] else "") + ("#%d" % e[4] if e[4] else ""), token=s["token"], story=s["story"], r_dt=rdt,
                   r_sha=sha(rp), best="", n_frame="", n_dt="", n_sha="", mad="", pct16="", result="NO NATIVE FRAME IN SAME TOKEN/STORY")
        if cands:
            cands.sort()
            _, nf, ndt, np_ = cands[0]
            r = np.asarray(Image.open(rp).convert("RGB")).astype(int)
            # best-of: smallest >16 share over ALL native frames of this token/story
            # (same scene content at a different moment of a scripted sequence)
            bestp, bestf = 101.0, None
            for _, cf, _, cp in cands:
                cn = load_ppm(cp).astype(int)[a.native_y:a.native_y + r.shape[0], :r.shape[1]]
                if cn.shape == r.shape:
                    cpct = (np.abs(r - cn).max(axis=2) > 16).mean() * 100
                    if cpct < bestp:
                        bestp, bestf = cpct, cf
            row["best"] = "%.1f@f%d" % (bestp, bestf) if bestf else ""
            n = load_ppm(np_).astype(int)
            n = n[a.native_y:a.native_y + r.shape[0], :r.shape[1]]
            if n.shape != r.shape:
                row["result"] = "SIZE MISMATCH %s vs %s" % (r.shape, n.shape)
            else:
                d = np.abs(r - n)
                mad = d.mean()
                pct = (d.max(axis=2) > 16).mean() * 100
                row.update(n_frame=nf, n_dt=ndt, n_sha=sha(np_), mad="%.2f" % mad, pct16="%.1f" % pct)
                if r.mean() < 2.0 or n.mean() < 2.0:
                    row["result"] = "UNINFORMATIVE (%s frame black)" % ("retail" if r.mean() < 2.0 else "native")
                elif r.mean() > 240 or n.mean() > 240:
                    row["result"] = "UNINFORMATIVE (%s frame white fade)" % ("retail" if r.mean() > 240 else "native")
                else:
                    row["result"] = "SAME" if pct < 1.0 else ("NEAR (%.1f%% px >16)" % pct if pct < 10 else "DIFFERENT (%.1f%% px >16)" % pct)
                side = np.concatenate([r, n, np.clip(d * 4, 0, 255)], axis=1).astype(np.uint8)
                Image.fromarray(side).save(os.path.join(a.out, "pairs", "r%06d_n%06d_%s.png" % (s["frame"], nf, s["name"])))
        rows.append(row)
    cols = ["retail_frame", "name", "token", "story", "r_dt", "n_frame", "n_dt", "mad", "pct16", "best", "result", "r_sha", "n_sha"]
    with open(os.path.join(a.out, "pairs.tsv"), "w") as f:
        f.write("\t".join(cols) + "\n")
        for r in rows:
            f.write("\t".join(str(r[c]) for c in cols) + "\n")
    print("pairs=%d paired=%d" % (len(rows), sum(1 for r in rows if r["mad"] != "")))


if __name__ == "__main__":
    main()
