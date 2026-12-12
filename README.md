# Stillwater

**[中文制作手记｜湖底藏着一台相机：用 C++ 算出 Stillwater 的八秒钟](docs/making-of.zh-CN.md)**

从第 96 帧拆开看：258 万个三角形怎样变成一座湖畔木屋，倒影为何能看见码头底面，以及烟囱里的烟为什么在第 0 帧就已经飘起来了。附渲染中间图、数学推导和三个动手实验。

![Stillwater — eight-second silent preview of the CPU render](docs/lake.webp)

Eight seconds beside a mountain lake. 192 frames at 24 fps, 1080 × 1080,
with a stereo soundtrack. The composition and camera move are inspired by
the right side of [this comparison](https://x.com/JamesMalsawm/status/2122910168098730290).
Neither the comparison nor the illustrations in `docs/` are inputs to the renderer.

## Rebuild

You need Python 3, a C++17 compiler, and an FFmpeg build with libx264 on PATH.
The optional stereo synthesis uses NumPy and SciPy. From the project directory:

```powershell
# Windows, if you don't already have a C++ compiler:
python -m pip install --target tools ziglang==0.13.0
python -m pip install numpy scipy
python render.py
```

On macOS or Linux use `c++` or set `CXX` to the path of Clang++ or G++.
`render.py` prefers the project-local Zig compiler when present. No GPU,
network, models, textures, video, audio samples or other art assets are
needed to render once the tools are installed.

```powershell
python render.py --still 130             # still-130.png
python render.py --skip-build --silent   # reuse the executable, omit audio
python render.py --skip-build --size 1080 --still 0
```

The default video command writes `Stillwater.mp4` and replaces any prior
render of that name. Internally the renderer writes a stream of binary PPM
frames to stdout. For example, `lake.exe 2592 48 1` emits one frame at
the two-second mark. The arguments are width, first frame, and count.
`render.py` handles the binary pipe so it works even on Windows PowerShell.
Use the same compiler and CPU flags for the closest repeatability; floating
point and random-expression evaluation order may vary between toolchains.

## How the shot works

- `geometry.h` — vector math, seeded noise, triangle, beam and lathe primitives.
- `shore.h` — analytic bank height, stone rings, grass blades, leaves, trunks,
  branching and pine needle clusters.
- `buildings.h` — individual logs, shingles, windows, stones, boards, fasteners,
  sagging ropes, and the animated canoe's outer hull, liner, ribs and seats.
- `distance.h` — far-field height-map rasterization, mountain lighting, cloud
  noise and layers of distant forest. This angular backdrop is computed
  afresh at startup and shared between the main view and the reflections.
- `render.h` — software depth rasterization, shadow mapping, local occlusion
  and material shading. This is a stylized lighting approximation, not a
  full path tracer.
- `lake.cpp` — the moving camera, reflected view, traveling lake ripples,
  smoke, atmospheric light and tone curve. The water uses a distorted
  planar reflection, not a fluid simulation.
- `ambience.py` — filtered noise, modulated chirps and damped water resonances.
- `render.py` — compiler invocation, supersampling, rescaling and encoding.
