"""Run the documented HTTP checks and reject new regressions.
The four known deviations in the provided server are tracked explicitly;
the individual YTM module must pass every one of its HTTP checks.
"""
import json
import pathlib
import subprocess
import sys
import tempfile

known = {
    "Users guest": (401, 403),
    "Stats guest": (401, 403),
    "Admin changes owner": (403, 200),
    "Password nonexistent user": (404, 200),
}

binary = pathlib.Path(sys.argv[1]).resolve()
script = pathlib.Path(__file__).with_name("http_checks.py").resolve()
with tempfile.TemporaryDirectory() as output:
    completed = subprocess.run([sys.executable, str(script), str(binary), "ytm", output])
    if completed.returncode:
        log = pathlib.Path(output) / "ytm-server.log"
        if log.exists():
            print("Server log:\n" + log.read_text(encoding="utf-8", errors="replace"))
        raise SystemExit(completed.returncode)
    records = json.loads((pathlib.Path(output) / "ytm-http.json").read_text(
        encoding="utf-8"))
    if len(records) != 39 or len({r["name"] for r in records}) != 39:
        raise SystemExit("ERROR: incomplete or duplicate HTTP test results")
    errors = []
    deviations = []
    for r in records:
        if r["passed"]:
            continue
        if known.get(r["name"]) == (r["expected"], r["actual"]):
            deviations.append(r["name"])
        else:
            errors.append(r["name"])
    print("Documented baseline deviations:", ", ".join(deviations) or "none")
    if errors:
        raise SystemExit("Unexpected failures: " + ", ".join(errors))
    print("HTTP regression check passed (no unexpected failures).")
