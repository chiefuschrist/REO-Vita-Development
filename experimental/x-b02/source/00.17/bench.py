"""Summarize a private Vita log locally. Times use each counter's own sample clock."""
import argparse
import hashlib
import json
import re
from pathlib import Path


def summarize(path, start, end):
    streams = {}
    session = []
    replay = []
    active_since = None
    for line in path.read_text(errors="replace").splitlines():
        stamp = re.match(r"\[\+(\d+) us\] (.*)", line)
        if not stamp:
            continue
        t = int(stamp[1]) / 1e6
        s = stamp[2]
        if s.startswith(("XB17 config", "XB17 clocks", "XB17 thread role", "XB17 battery")):
            session.append([t, s])
        if s.startswith(("XB17 private workload", "XB16 replay")):
            replay.append([t, s])
        active = re.search(r"scenario (?:calls/)?task/active/admitted=\d+/(\d+)/(\d+)", s)
        if not active:
            active = re.search(r"activeGameplayUpdates619bb0=(\d+) admittedSimulationSteps619d30=(\d+)", s)
        if active and int(active[1]) and active_since is None:
            active_since = t
        if t < (start if start is not None else active_since if active_since is not None else float("inf")) or t > end:
            continue

        def sample(key, value):
            streams.setdefault(key, []).append((t, int(value)))

        if active:
            sample("admitted", active[2])
            sample("active_updates", active[1])
        present = re.search(r"\bnewPresents=(\d+)", s)
        if present:
            sample("new_presents", present[1])
        if s.startswith("XB15 resident batches/"):
            for pattern, names in [
                (r"scenes/readbacks=(\d+)/(\d+)/(\d+)/(\d+)", ("batches", "triangles", "scenes", "readbacks")),
                (r"seed/submit/wait/resolveUs=(\d+)/(\d+)/(\d+)/(\d+)", ("seed_us", "submit_us", "wait_us", "resolve_us")),
            ]:
                match = re.search(pattern, s)
                if match:
                    for name, count in zip(names, match.groups()):
                        sample(name, count)
        if s.startswith("threadCPU-us "):
            parts = s.split()
            for role, value in zip(parts[1].split("/"), parts[2:]):
                if int(value) >= 0:
                    sample("cpu_us_" + role, value)
        if s.startswith("XB17 GS producerBlocked="):
            for key, value in re.findall(r"(\w+Us)=(\d+)", s):
                sample(key, value)

    result = {}
    for key, series in streams.items():
        first, last = series[0], series[-1]
        if last[0] <= first[0] or last[1] < first[1]:
            continue
        delta = last[1] - first[1]
        result[key] = dict(start_s=first[0], end_s=last[0], delta=delta,
                           per_s=round(delta / (last[0] - first[0]), 5))
    return dict(log=str(path), first_sample_with_active_update_s=active_since, intervals=result,
                configuration=session, replay=replay)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--start", type=float, help="elapsed seconds, defaults to first reported active update")
    parser.add_argument("--end", type=float, default=float("inf"))
    parser.add_argument("--capture", type=Path, help="optional private capture to fingerprint locally")
    args = parser.parse_args()
    if args.start is not None and args.end <= args.start:
        parser.error("--end must exceed --start")
    report = summarize(args.log, args.start, args.end)
    if args.capture:
        report["capture_sha256"] = hashlib.sha256(args.capture.read_bytes()).hexdigest()
    print(json.dumps(report, indent=2))
