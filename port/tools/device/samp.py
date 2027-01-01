#!/usr/bin/env python3
"""samp.py: name the functions in samp_N.bin (port/devtest/samp, SELECT + Triangle on the PSP).

usage: samp.py LOG SAMP_BIN [--run N] [--elf build/link/re4.elf] [--top 40] [--game] [--tags]
LOG = the log.txt of that session: its "samp: run N ... ref glue_samp_poll ADDR thread UID" line gives the image base
and the game thread. --game: only the game thread's samples. The ELF must be the build that ran."""
import argparse, collections, os, re, struct, subprocess

R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../..")
ap = argparse.ArgumentParser()
ap.add_argument("log")
ap.add_argument("bin")
ap.add_argument("--run", type=int)
ap.add_argument("--elf", default=os.path.join(R, "build/link/re4.elf"))
ap.add_argument("--top", type=int, default=40)
ap.add_argument("--game", action="store_true")
ap.add_argument("--tags", action="store_true")
a = ap.parse_args()
run = a.run or int(re.search(r"samp_(\d+)", a.bin).group(1))
m = None
for l in open(a.log, errors="replace"):
    k = re.match(r"samp: run (\d+) room (\w+) .*ref glue_samp_poll (0x)?([0-9a-fA-F]+) thread ([0-9a-fA-F]+)", l)
    if k and int(k.group(1)) == run:
        m = k
ref, thread = int(m.group(4), 16), int(m.group(5), 16) & 0xFFFFFF
nm = subprocess.run(["psp-nm", a.elf], capture_output=True, text=True).stdout
sym = int(re.search(r"^([0-9a-f]+) \w glue_samp_poll$", nm, re.M).group(1), 16)
base = ref - sym
d = open(a.bin, "rb").read()
pairs = [struct.unpack_from("<II", d, i) for i in range(0, len(d) - 7, 8)]
pairs = [(p, t & 0xFFFFFF, t >> 24) for p, t in pairs]
thr = collections.Counter(t for _, t, _ in pairs)
print("run %d room %s base %08x: %d samples; threads: %s" % (run, m.group(2), base, len(pairs), ", ".join(
    "%06x%s %.1f%%" % (t, " (game)" if t == thread else "", 100.0 * c / len(pairs)) for t, c in thr.most_common(6))))
if a.game:
    pairs = [p for p in pairs if p[1] == thread]
if a.tags:
    tg = collections.Counter(t for _, _, t in pairs)
    print("by phase tag: " + ", ".join("%d: %.1f%%" % (k, 100.0 * c / len(pairs)) for k, c in sorted(tg.items())))
pcs = [p for p, _, _ in pairs]
size = os.path.getsize(a.elf)
inside = sorted(set(p for p in pcs if base <= p < base + 0x1000000))
out = subprocess.run(["psp-addr2line", "-f", "-C", "-e", a.elf] + ["0x%x" % (p - base) for p in inside],
                     capture_output=True, text=True).stdout.splitlines()
name = {p: out[i * 2] for i, p in enumerate(inside)}
fn = collections.Counter(name.get(p, "<outside the game %02x......>" % (p >> 24)) for p in pcs)
for f, c in fn.most_common(a.top):
    print("%5.1f%% %6d  %s" % (100.0 * c / max(1, len(pcs)), c, f[:110]))
