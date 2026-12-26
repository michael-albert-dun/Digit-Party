import glob, subprocess, sys
files = sorted(glob.glob("results/ck_*.txt"))
if not files: print("no checkpoints yet"); raise SystemExit
n = sys.argv[1] if len(sys.argv) > 1 else "100000"
best = None
for f in files:
    out = subprocess.run(["bin/anti", "eval", f, n], capture_output=True, text=True).stdout.strip()
    print(out)
    try: sc = float(out.split("held-out score")[1].split()[0])
    except Exception: continue
    if best is None or sc < best[0]: best = (sc, f)
print()
subprocess.run(["bin/anti", "base", n])
if best:
    print(f"\nbest: {best[1]} (held-out {best[0]:.3f})\n")
    subprocess.run(["bin/anti", "show", best[1]])
