#!/usr/bin/env python3
"""Optional SDL offscreen integration (requires a built native client).

Usage: python3 engine/tests/benchmark_integration.py path/to/project-aincrad
Add --gpu to also verify the current offscreen GLES path (Mesa or hardware).
"""
import argparse
import os
from pathlib import Path
import re
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("client", type=Path)
parser.add_argument("--gpu", action="store_true")
args = parser.parse_args()
client = args.client.resolve(strict=True)
env = dict(os.environ, SDL_VIDEODRIVER="offscreen", MESA_SHADER_CACHE_DISABLE="true")

def run(*flags, status=0):
    result = subprocess.run([str(client), *flags], env=env, capture_output=True,
                            text=True, timeout=240)
    assert result.returncode == status, (flags, result.returncode, result.stdout, result.stderr)
    return result.stdout

for bad in [
    ("--benchmark", "0"),
    ("--benchmark", "3601"),
    ("--benchmark", "60", "--benchmark-warmup", "1"),
    ("--benchmark", "60", "--benchmark-size", "640x999999"),
    ("--benchmark", "60", "--benchmark-cap", "abc"),
    ("--benchmark", "60", "--smoke"),
    ("--benchmark", "60", "--screenshot", "unused.bmp"),
    ("--benchmark-size", "640x420"),
    ("--benchmark-high-quality",),
    ("--benchmark-gpu-passes",),
    ("--benchmark", "60", "--benchmark-gpu-pass", "unknown"),
    ("--benchmark", "60", "--benchmark-gpu-pass", "sky", "--benchmark-gpu-passes"),
    ("--benchmark", "60", "--benchmark-gpu-passes", "--benchmark-no-gpu-timer"),
    ("--gpu", "--benchmark", "60", "--benchmark-high-quality", "--scale", "100"),
    ("--software", "--benchmark", "60", "--benchmark-high-quality", "--scale", "70"),
    ("--gpu", "--benchmark", "60", "--benchmark-fixed-lod", "--scale", "70"),
]:
    run(*bad, status=2)

common = ("--benchmark", "60", "--benchmark-warmup", "30",
          "--benchmark-size", "640x420", "--scale", "70",
          "--benchmark-no-vsync")
def verify(output, frames=60):
    assert "Benchmark complete" in output, output
    assert "requested window=640x420; output=640x420 scene=448x294; preset=70%" in output, output
    match = re.search(r"Full loop cadence[^\n]*n=(\d+) mean=([0-9.]+) p50=([0-9.]+) p95=([0-9.]+) p99=([0-9.]+)", output)
    assert match and int(match[1]) == frames, output
    mean, p50, p95, p99 = map(float, match.groups()[1:])
    assert mean > 0 and p99 >= p95 >= p50 > 0, output
    for label in ("Simulation CPU", "Draw CPU submission", "Mesh CPU", "Present call CPU"):
        assert re.search(re.escape(label) + r"[^\n]*n=" + str(frames), output), output
    final = re.search(r"Route final state: (.*)", output)
    assert final, output
    return p50, final[1]

capped = run("--software", *common, "--benchmark-cap", "30", "--benchmark-touch")
p50, state = verify(capped)
assert p50 >= 30, capped  # actual cap delay must be included (millisecond rounding)
assert "GPU elapsed query unavailable: SDL fallback" in capped, capped
uncapped = run("--software", *common, "--benchmark-cap", "0")
assert verify(uncapped)[1] == state  # UI choice and cap do not affect the route
pass_fallback = run("--software", *common, "--benchmark-cap", "0", "--benchmark-gpu-passes")
assert verify(pass_fallback)[1] == state and "GPU pass timing unavailable: SDL fallback" in pass_fallback
if args.gpu:
    gl = run("--gpu", *common, "--benchmark-cap", "0")
    assert verify(gl)[1] == state, gl
    assert ("GPU query coverage=" in gl or "GPU elapsed query unavailable:" in gl), gl
    disabled = run("--gpu", *common, "--benchmark-cap", "0", "--benchmark-no-gpu-timer")
    assert verify(disabled)[1] == state, disabled
    assert "GPU elapsed query unavailable: disabled" in disabled, disabled
    passes = run("--gpu", *common, "--benchmark-cap", "0", "--benchmark-gpu-passes")
    assert verify(passes)[1] == state
    assert re.search(r"Submitted count digest=(\d+)", passes)[1] == re.search(r"Submitted count digest=(\d+)", gl)[1]
    if "GPU pass timing unavailable:" not in passes:
        count = int(re.search(r"GPU query coverage=(\d+)/60", passes)[1])
        assert 0 < count <= 60
        stages = re.findall(r"^GPU pass (?!queries)[^\n]*n=(\d+) mean=", passes, re.M)
        assert len(stages) == 12 and all(int(n) == count for n in stages), passes
        assert "GPU elapsed pass sum" in passes and "GPU elapsed query, render commands only" not in passes
    selected = run("--gpu", *common, "--benchmark-cap", "0", "--benchmark-gpu-pass", "sky", "--sky-first")
    assert verify(selected)[1] == state
    if "GPU pass timing unavailable:" not in selected:
        count = int(re.search(r"GPU query coverage=(\d+)/60", selected)[1])
        assert 0 < count <= 60 and re.search(r"GPU selected pass sky: n=" + str(count) + r" mean=", selected)
        assert "GPU elapsed pass sum" not in selected
    # The same route and geometry with full-vs-partial static shadow
    # copies must agree on submitted counts. If GLES3 cache is available,
    # the warmed default copies fewer texels; unsupported cache restores
    # no pixels. Do not assert a timing speedup on arbitrary hardware.
    full_shadow = run("--gpu", *common, "--benchmark-cap", "0", "--full-static-shadow-copy")
    assert verify(full_shadow)[1] == state
    assert re.search(r"Submitted count digest=(\d+)", full_shadow)[1] == re.search(r"Submitted count digest=(\d+)", gl)[1]
    def shadow_copy(output, requested):
        m = re.search(r"Static shadow partial restore requested=(\d+); partial/empty restores=(\d+)/(\d+); restored color\+depth texels=(\d+)", output)
        assert m and int(m[1]) == requested, output
        p, e, texels = map(int, m.groups()[1:])
        counts = re.search(r"static bakes/copies/full draws=(\d+)/(\d+)/(\d+)", output)
        assert counts, output
        copies = int(counts[2])
        if not requested:
            assert p == e == 0 and texels == copies * 512 * 512, output
        else:
            assert p <= copies and texels <= copies * 512 * 512, output
            if copies:
                assert p > 0 and texels < copies * 512 * 512, output
        return copies, texels
    partial_counts = shadow_copy(gl, 1)
    full_counts = shadow_copy(full_shadow, 0)
    if full_counts[0]:
        assert partial_counts[0] == full_counts[0] and partial_counts[1] < full_counts[1]
    def verify_depth(output, requested, scaled, frames=60):
        m = re.search(r"Scaled depth discard requested=(\d+); API=(GLES3 core|EXT|unavailable); measured calls=(\d+)", output)
        assert m and int(m[1]) == requested, output
        assert int(m[3]) == (frames if requested and scaled and m[2] != "unavailable" else 0), output
        return m[2]
    verify_depth(gl, 0, True)
    verify_depth(disabled, 0, True)
    retained = run("--gpu", *common, "--benchmark-cap", "0", "--discard-scene-depth")
    assert verify(retained)[1] == state
    verify_depth(retained, 1, True)
    direct = run("--gpu", "--benchmark", "60", "--benchmark-warmup", "30",
                 "--benchmark-size", "640x420", "--scale", "100",
                 "--benchmark-no-vsync", "--benchmark-cap", "0", "--discard-scene-depth")
    assert "scale applied=0" in direct
    verify_depth(direct, 1, False)
    controlled = ("--gpu", "--benchmark", "60", "--benchmark-warmup", "30",
                  "--benchmark-size", "640x420", "--benchmark-cap", "0",
                  "--benchmark-no-vsync", "--benchmark-high-quality")
    fixed70 = run(*controlled, "--scale", "70", "--benchmark-fixed-lod")
    fixed85 = run(*controlled, "--scale", "85", "--benchmark-fixed-lod")
    adaptive70 = run(*controlled, "--scale", "70")
    for out, dims, lod, fixed in [(fixed70, "448x294", 420, 1),
                                    (fixed85, "544x357", 420, 1),
                                    (adaptive70, "448x294", 294, 0)]:
        assert f"scene={dims}" in out and "scale applied=1" in out, out
        assert re.search(rf"Detail tier=high; LOD reference height={lod}; actor LOD=[^;\n]+; fixed LOD={fixed}(?:\n|$)", out), out
        assert "actual tier=2" in out and "Benchmark complete" in out, out
        assert re.search(r"Route final state: (.*)", out)[1] == state, out
    for out in (fixed70,fixed85,adaptive70):
        verify_depth(out, 0, True)
    digest = lambda out: re.search(r"Submitted count digest=(\d+)", out)[1]
    assert digest(fixed70) == digest(fixed85), (fixed70, fixed85)
print("Benchmark CLI, fixed preset/route, cap cadence and fallback integration passed")
