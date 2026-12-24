"""生成宝石消消乐使用的简单提示音（16 位 PCM WAV）。"""

import math
import struct
import wave
from pathlib import Path

RATE = 44100
ROOT = Path(__file__).resolve().parent.parent / "assets" / "sounds"


def bell(freq, duration, amp=0.35, decay=7.0):
    samples = []
    count = int(RATE * duration)
    for i in range(count):
        t = i / RATE
        attack = min(1.0, t / 0.006)
        release = max(0.0, min(1.0, (duration - t) / 0.05))
        envelope = attack * release * math.exp(-decay * t)
        tone = math.sin(2 * math.pi * freq * t)
        tone += 0.32 * math.sin(4 * math.pi * freq * t) * math.exp(-decay * 2 * t)
        tone += 0.12 * math.sin(6 * math.pi * freq * t) * math.exp(-decay * 3 * t)
        samples.append(amp * envelope * tone)
    return samples


def mix(events, duration, gain=0.85):
    total = int(RATE * duration)
    buffer = [0.0] * total
    for offset, samples in events:
        start = int(offset * RATE)
        for index, sample in enumerate(samples):
            pos = start + index
            if pos >= total:
                break
            buffer[pos] += sample

    peak = max(abs(sample) for sample in buffer) or 1.0
    if peak > gain:
        buffer = [sample * gain / peak for sample in buffer]
    return buffer


def write(name, samples):
    ROOT.mkdir(parents=True, exist_ok=True)
    path = ROOT / name
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        wav.writeframes(b"".join(
            struct.pack("<h", int(max(-1.0, min(1.0, sample)) * 32767))
            for sample in samples
        ))
    print(f"wrote {path}")


def arpeggio(notes, gap, note_duration, total_duration):
    events = []
    offset = 0.0
    for freq in notes:
        events.append((offset, bell(freq, note_duration, 0.30, 6.5)))
        offset += gap
    return mix(events, total_duration)


def main():
    swap = mix([(0.0, bell(1174.66, 0.075, 0.18, 28.0))], 0.10)
    write("swap.wav", swap)

    match = mix([
        (0.000, bell(523.25, 0.26, 0.38, 7.0)),
        (0.025, bell(659.25, 0.28, 0.32, 7.0)),
        (0.050, bell(783.99, 0.30, 0.30, 6.0)),
    ], 0.38)
    write("match.wav", match)

    write("combo2.wav", arpeggio([659.25, 783.99, 987.77, 1174.66],
                                 0.050, 0.26, 0.50))
    write("combo3.wav", arpeggio([783.99, 987.77, 1174.66, 1567.98],
                                 0.045, 0.28, 0.62))
    write("combo4.wav", arpeggio([880.00, 1046.50, 1318.51, 1760.00],
                                 0.040, 0.30, 0.74))
    write("combo5.wav", arpeggio([783.99, 1046.50, 1318.51, 1567.98, 2093.00],
                                 0.038, 0.34, 0.86))

    back = mix([
        (0.000, bell(392.00, 0.16, 0.28, 10.0)),
        (0.075, bell(329.63, 0.22, 0.26, 9.0)),
    ], 0.32)
    write("return.wav", back)

    win = mix([
        (0.000, bell(523.25, 0.32, 0.36, 5.0)),
        (0.085, bell(659.25, 0.32, 0.32, 5.0)),
        (0.170, bell(783.99, 0.36, 0.30, 4.5)),
        (0.255, bell(1046.50, 0.46, 0.34, 4.0)),
        (0.340, bell(1318.51, 0.50, 0.28, 3.5)),
    ], 0.90)
    write("win.wav", win)


if __name__ == "__main__":
    main()
