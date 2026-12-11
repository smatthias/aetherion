#!/usr/bin/env python3
"""Convert a supplied TerraFlux v2/v3 native runner result to AE_FIRE_V1.
No solver execution. Caller specifies the exact grid key and zero-based grid.
"""
import argparse
import json
from pathlib import Path
import sys

MAX_BYTES = 8 * 1024 * 1024


def require(condition, message):
    if not condition:
        raise ValueError(message)


def normalize(data, key, nx, ny, ignition):
    require(1 <= nx <= 512 and 1 <= ny <= 512, "invalid grid dimensions")
    require(isinstance(data, dict) and data.get("contract_version") in
            ("terraflux.compute/v2", "terraflux.compute/v3") and
            data.get("engine") == "cpp-native-v1" and data.get("deterministic") is True
            and data.get("grid_key") == key, "unexpected runner contract or grid key")

    def index(point):
        require(isinstance(point, (list, tuple)) and len(point) == 2 and
                all(type(v) is int for v in point), "invalid coordinate")
        x, y = point
        require(0 <= x < nx and 0 <= y < ny, "coordinate outside grid")
        return y * nx + x

    def indices(points):
        require(isinstance(points, list) and len(points) <= nx * ny, "invalid cell list")
        result = sorted(index(p) for p in points)
        require(len(set(result)) == len(result), "duplicate coordinates")
        return result

    first = index(ignition)
    frames = data.get("frames")
    require(isinstance(frames, list) and 1 <= len(frames) <= 720, "invalid frame count")
    previous = {first}
    rows = [f"AE_FIRE_V1 {nx} {ny} {first} {len(frames)}"]
    entries = 0
    for step, frame in enumerate(frames):
        require(isinstance(frame, dict) and type(frame.get("step")) is int and
                frame["step"] == step, "non-contiguous frame order")
        active, burned = indices(frame.get("active_cells")), indices(frame.get("burned_cells"))
        require(type(frame.get("active_count")) is int and type(frame.get("burned_count")) is int
                and frame["active_count"] == len(active) and frame["burned_count"] == len(burned),
                "invalid frame counts")
        current = set(burned)
        require(previous <= current and current - previous == set(active)
                and (active or step + 1 == len(frames)), "inconsistent cumulative burn state")
        entries += len(active) + len(burned)
        require(entries <= 2_000_000, "too many cell entries")
        rows.append(" ".join(map(str, [len(active), *active, len(burned), *burned])))
        previous = current
    metrics = data.get("metrics")
    require(isinstance(metrics, dict) and type(metrics.get("completed_steps")) is int and
            type(metrics.get("burned_cells")) is int and metrics["completed_steps"] == len(frames)
            and metrics["burned_cells"] == len(previous), "invalid final metrics")
    result = "\n".join(rows) + "\n"
    require(len(result) <= MAX_BYTES, "normalized result too large")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("--grid-key", required=True)
    parser.add_argument("--nx", type=int, required=True)
    parser.add_argument("--ny", type=int, required=True)
    parser.add_argument("--ignition", nargs=2, type=int, required=True)
    args = parser.parse_args()
    try:
        with args.input.open("rb") as stream:
            raw = stream.read(MAX_BYTES + 1)
        require(len(raw) <= MAX_BYTES, "input too large")
        def unique(pairs):
            result = {}
            for k, v in pairs:
                require(k not in result, "duplicate JSON key")
                result[k] = v
            return result
        result = normalize(json.loads(raw, object_pairs_hook=unique), args.grid_key,
                           args.nx, args.ny, args.ignition)
    except (OSError, ValueError, RecursionError) as error:
        print(f"fire import: {error}", file=sys.stderr)
        return 2
    sys.stdout.write(result)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
