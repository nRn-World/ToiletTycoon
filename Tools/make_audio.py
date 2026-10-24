"""Generates the game's original music loop and a few sound effects (our own work, no license needed),
and converts the chosen CC0 Kenney sounds from OGG to WAV for Unreal import."""
import os, subprocess, wave
import numpy as np

SR = 44100
OUT = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty/audio_out"
TP = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty"
os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(7)


def write(name, x, gain=0.9):
    x = np.clip(x / max(1e-9, np.max(np.abs(x))) * gain, -1, 1)
    data = (x * 32767).astype("<i2")
    if data.ndim == 1:
        data = np.stack([data, data], axis=1)
    with wave.open(os.path.join(OUT, name), "wb") as w:
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes(data.tobytes())


def lowpass(x, cutoff):
    a = 1 - np.exp(-2 * np.pi * cutoff / SR)
    y = np.zeros_like(x); s = 0.0
    for i in range(len(x)):
        s += a * (x[i] - s); y[i] = s
    return y


def midi(n):
    return 440.0 * 2 ** ((n - 69) / 12)


def epiano(freq, dur, vel=1.0):
    t = np.arange(int(SR * dur)) / SR
    env = np.exp(-t * 3.2) * (1 - np.exp(-t * 90))
    tone = np.sin(2 * np.pi * freq * t) + 0.35 * np.sin(2 * np.pi * freq * 2 * t) * np.exp(-t * 6) + 0.12 * np.sin(2 * np.pi * freq * 3 * t) * np.exp(-t * 9)
    return tone * env * vel


def bass(freq, dur):
    t = np.arange(int(SR * dur)) / SR
    env = np.minimum(1, t * 60) * np.exp(-t * 1.6)
    return np.sin(2 * np.pi * freq * t) * env


def pad(freqs, dur):
    t = np.arange(int(SR * dur)) / SR
    env = np.minimum(1, t * 1.2) * np.minimum(1, (dur - t) * 1.2)
    return sum(np.sin(2 * np.pi * f * t + i) for i, f in enumerate(freqs)) / len(freqs) * env


def music():
    bpm = 78
    beat = 60 / bpm
    bar = beat * 4
    chords = [  # Am7, Fmaj7, Cmaj7, G6 (root, then chord tones)
        (45, [57, 60, 64, 67]), (41, [53, 57, 60, 64]), (48, [55, 59, 64, 67]), (43, [55, 59, 62, 64]),
    ]
    total = bar * 2 * len(chords) * 2  # each chord lasts 2 bars, progression plays twice
    n = int(SR * (total + 3))
    mix = np.zeros(n)

    def put(sig, at):
        i = int(at * SR); mix[i:i + len(sig)] += sig[: max(0, n - i)]

    t0 = 0.0
    for rep in range(2):
        for root, tones in chords:
            for b in range(2):  # two bars per chord
                bs = t0 + b * bar
                put(bass(midi(root), beat * 1.9) * 0.9, bs)
                put(bass(midi(root), beat * 1.4) * 0.7, bs + beat * 2.5)
                put(pad([midi(x) for x in tones], bar) * 0.10, bs)
                pattern = [0, 1, 2, 3, 2, 1, 3, 2] if rep == 0 else [3, 2, 1, 0, 1, 2, 3, 1]
                for k, idx in enumerate(pattern):
                    put(epiano(midi(tones[idx]), beat * 1.6, 0.55 + 0.15 * (k % 2)), bs + k * beat * 0.5)
                for q in range(4):
                    if q % 2 == 0:  # kick
                        tk = np.arange(int(SR * 0.25)) / SR
                        put(np.sin(2 * np.pi * (110 * np.exp(-tk * 18) + 40) * tk) * np.exp(-tk * 11) * 0.9, bs + q * beat)
                    th = np.arange(int(SR * 0.05)) / SR  # hat on the off-beats
                    put(rng.standard_normal(len(th)) * np.exp(-th * 90) * 0.10, bs + q * beat + beat * 0.5)
                    if q % 2 == 1:  # soft snare
                        ts = np.arange(int(SR * 0.18)) / SR
                        put(rng.standard_normal(len(ts)) * np.exp(-ts * 22) * 0.28, bs + q * beat)
            t0 += bar * 2
    mix = lowpass(mix, 5200)
    loop_len = int(SR * total)
    tail = mix[loop_len:loop_len + int(SR * 3)]
    loop = mix[:loop_len].copy()
    loop[: len(tail)] += tail  # wrap the tail over the start so the loop is seamless
    write("music_lofi.wav", loop, 0.7)


def sfx():
    t = np.arange(int(SR * 2.2)) / SR  # toilet flush: swirling noise that sweeps down, then a gurgle
    noise = rng.standard_normal(len(t))
    sweep = lowpass(noise, 3500)
    env = np.minimum(1, t * 8) * np.exp(-np.maximum(0, t - 0.9) * 2.4)
    gur = np.sin(2 * np.pi * (180 + 60 * np.sin(2 * np.pi * 7 * t)) * t) * np.exp(-np.maximum(0, t - 1.0) * 3) * (t > 1.0)
    write("sfx_flush.wav", sweep * env + 0.18 * gur * np.max(np.abs(sweep)), 0.8)

    t = np.arange(int(SR * 0.45)) / SR  # coin
    coin = (np.sin(2 * np.pi * 988 * t) * (t < 0.08) + np.sin(2 * np.pi * 1319 * t) * (t >= 0.08)) * np.exp(-t * 7)
    write("sfx_coin.wav", coin, 0.7)

    t = np.arange(int(SR * 0.6)) / SR  # scrub: rhythmic noise bursts
    scrub = lowpass(rng.standard_normal(len(t)), 2600) * (0.5 + 0.5 * np.sin(2 * np.pi * 9 * t)) * np.minimum(1, (0.6 - t) * 12)
    write("sfx_scrub.wav", scrub, 0.6)

    t = np.arange(int(SR * 0.9)) / SR  # day-end chime
    ch = sum(np.sin(2 * np.pi * f * t) for f in (784, 988, 1175)) * np.exp(-t * 4)
    write("sfx_daychime.wav", ch, 0.6)


KENNEY = {
    "sfx_click": "audio_ui/Audio/click_002.ogg",
    "sfx_confirm": "audio_ui/Audio/confirmation_001.ogg",
    "sfx_error": "audio_ui/Audio/error_004.ogg",
    "sfx_door": "audio_ui/Audio/open_002.ogg",
    "sfx_thud": "audio_impact/Audio/impactSoft_medium_000.ogg",
    "sfx_step": "audio_impact/Audio/footstep_concrete_000.ogg",
}

if __name__ == "__main__":
    music(); sfx()
    for name, rel in KENNEY.items():
        src = os.path.join(TP, rel)
        if not os.path.exists(src):
            print("missing", src); continue
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", src, "-ar", str(SR), "-ac", "2",
                        os.path.join(OUT, name + ".wav")], check=True)
    print(sorted(os.listdir(OUT)))
