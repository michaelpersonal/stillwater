"""Build and render Stillwater. Run from any working directory."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess as sp
import sys

here = Path(__file__).resolve().parent
os.chdir(here)
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--still", type=int, metavar="FRAME", help="Render only this frame (0 to 191)")
parser.add_argument("--skip-build", action="store_true", help="Use existing lake binary")
parser.add_argument("--silent", action="store_true", help="Omit synthesized soundtrack")
parser.add_argument("--size", type=int, default=2592, help="Internal resolution before downsampling")
args = parser.parse_args()
if args.still is not None and not 0 <= args.still < 192:
    parser.error("--still must be between 0 and 191")

binary = here / ("lake.exe" if os.name == "nt" else "lake")
if not args.skip_build:
    zig = here / "tools" / "ziglang" / ("zig.exe" if os.name == "nt" else "zig")
    compiler = [str(zig), "c++"] if zig.exists() else [os.environ.get("CXX", "c++")]
    sp.run(compiler + ["-O3", "-std=c++17", "-ffast-math", "-march=native",
                       "-pthread", "lake.cpp", "-o", str(binary)], check=True)
if not shutil.which("ffmpeg"):
    raise SystemExit("Install FFmpeg with libx264 and add it to PATH.")
video = args.still is None
ff = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "image2pipe",
      "-framerate", "24", "-vcodec", "ppm", "-i", "pipe:0"]
if video and not args.silent:
    sp.run([sys.executable, "ambience.py"], check=True)
    ff += ["-i", "lake.wav", "-c:a", "aac", "-b:a", "192k"]
ff += ["-vf", "scale=1080:1080:flags=lanczos"]
if video:
    ff += ["-c:v", "libx264", "-threads", "4", "-preset", "slow", "-crf", "14",
           "-pix_fmt", "yuv420p", "-movflags", "+faststart", "-metadata",
           "title=Stillwater | Procedural CPU render", "Stillwater.mp4"]
else:
    ff += ["-frames:v", "1", f"still-{args.still:03d}.png"]
with sp.Popen([str(binary), str(args.size), str(args.still or 0), "192" if video else "1"],
              stdout=sp.PIPE) as render:
    sp.run(ff, stdin=render.stdout, check=True)
    if render.wait():
        raise SystemExit(f"Renderer failed ({render.returncode})")
