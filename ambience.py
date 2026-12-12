"""Synthesize eight seconds of lakeshore ambience. No samples or network."""
import numpy as np
from scipy import signal
from scipy.io import wavfile

rate = 48000
rng = np.random.default_rng(746)
t = np.arange(8 * rate) / rate
out = np.zeros((len(t), 2))


def noise(lo, hi):
    sos = signal.butter(3, [lo, hi], btype="bandpass", fs=rate, output="sos")
    n = signal.sosfilt(sos, rng.normal(size=len(t)))
    return n / n.std()


def place(start, samples, pan):
    i = round(start * rate)
    n = min(len(samples), len(out) - i)
    if n > 0:
        out[i : i+n] += samples[:n, None] * np.sqrt([1 - pan, pan])


wind = noise(100, 425)
for channel in range(2):
    swell = .7 + .21 * np.sin(1.6*t + channel) + .13 * np.sin(3.6*t)
    out[:, channel] += (.009 * wind + .008 * noise(165, 670)
                        + .003 * noise(900, 4700)) * swell
    for i in range(6):
        delay = rng.uniform(.1, 1.6) + 1.25 * i
        wash = np.exp(-((t - delay) / rng.uniform(.16, .43)) ** 2)
        out[:, channel] += wash * (.009 * noise(390, 1350) + .004 * noise(2000, 5600))
        for _ in range(38):
            u = np.arange(6000) / rate
            pitch = rng.uniform(390, 2150)
            bubbles = np.sin(2*np.pi * pitch * u * (1 + u * 1.23))
            env = (1-np.exp(-u*1300))*np.exp(-u*rng.uniform(44, 110))
            place(abs(delay + rng.normal(0, .18)), bubbles * env * rng.uniform(.002, .026), rng.uniform(.1, .95))

# A quiet pair of distant, reflected whistles.
for start, hz, duration, bend in [(1.17, 2230, .33, 620), (1.58, 2760, .16, -480),
                                  (5.16, 1840, .43, 580), (5.68, 2430, .26, -490)]:
    u = np.arange(int(rate * duration)) / rate
    a = u / duration
    f = hz + bend * np.sin(3.7*a-.68) + 48 * np.sin(a*32)
    bird = np.sin(2*np.pi*np.cumsum(f)/rate) * np.sin(np.pi*a)**2
    for j in range(12):
        place(start + .038*j, bird * .012 * .73**j, .22 if j == 0 else rng.random())

out *= np.minimum(1, np.minimum(t, 8-t) / .23)[:, None]
wavfile.write("lake.wav", rate, np.int16(np.clip(out * 2.1, -.99, .99) * 32767))
