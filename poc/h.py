#!/usr/bin/env python3
"""Run a bottleShip harness command and return parsed JSON (strips the journal banner)."""
import subprocess, sys, json, os

def run(*args, timeout=180, cwd="/root/bfh-work/bottleship"):
    env = {**os.environ, "DISPLAY": ":99", "BS_CDP_PORT": os.environ.get("BS_CDP_PORT", "9333")}
    p = subprocess.run(["bun", "tools/harness.ts", *args], cwd=cwd, env=env,
                       capture_output=True, text=True, timeout=timeout)
    txt = p.stdout
    lines = [ln for ln in txt.splitlines(True) if not ln.startswith("[harness]")]
    txt = "".join(lines)
    i = min([j for j in (txt.find("{"), txt.find("[")) if j >= 0], default=-1)
    if i < 0:
        return {"__raw": txt[-3000:], "__err": p.stderr[-1500:]}
    try:
        return json.loads(txt[i:])
    except Exception as e:
        return {"__raw": txt[i:i+3000], "__parse_error": str(e)}

if __name__ == "__main__":
    r = run(*sys.argv[1:])
    print(json.dumps(r, indent=1)[:20000])
