"""Compone la música original de Hook or Crook en SourceArt/Audio/Music (WAV estéreo, 48 kHz, 16 bits).

Menu:  re menor, 66 pulsos por minuto. Guitarra grave con trémolo, silbido, armónica, coro y campana.
Match: mi menor, 96 pulsos por minuto. Galope de guitarra apagada y contrabajo, sin melodía que canse.

Todo es síntesis propia, sin muestras de terceros. Cada pista se pinta en un lienzo circular: lo que sobra al final
(colas de cuerda, reverberación) cae sobre el principio, y por eso el bucle no tiene costura.
Uso:  python Scripts/generate_music.py [Menu] [Match]      (necesita numpy)
Después: UnrealEditor-Cmd.exe unreal.uproject -run=pythonscript -script=Scripts/import_music.py
"""
from pathlib import Path
from functools import lru_cache
import sys
import wave
import numpy as np

SR = 48000
OUT = Path(__file__).resolve().parents[1] / 'SourceArt' / 'Audio' / 'Music'
rng = np.random.default_rng(7)


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def T(d):
    return np.arange(int(d * SR)) / SR


def fade(x, a=.004, r=.03):
    n, m = max(1, int(a * SR)), max(1, int(r * SR))
    x = x.copy()
    x[:n] *= np.linspace(0, 1, n)
    x[-m:] *= np.linspace(1, 0, m)
    return x


def band(x, lo, hi, order=4):
    """Pasa banda por FFT. Es circular: sobre una pista entera respeta el bucle."""
    f = np.fft.rfftfreq(x.shape[-1], 1 / SR) + 1e-6
    g = 1 / np.sqrt(1 + (lo / f) ** order) / np.sqrt(1 + (f / hi) ** order)
    return np.fft.irfft(np.fft.rfft(x) * g, x.shape[-1])


class Track:
    """Lienzo circular con un canal seco y otro que va a la reverberación."""

    def __init__(self, bpm, bars):
        self.beat = 60 / bpm
        self.n = int(round(bars * 4 * self.beat * SR))
        self.dry = np.zeros((2, self.n))
        self.wet = np.zeros((2, self.n))

    def put(self, x, beat, gain=1.0, pan=0.0, send=.3, human=.0):
        at = int((beat * self.beat + rng.normal(0, human)) * SR)
        idx = (at + np.arange(len(x))) % self.n
        a = (pan + 1) * np.pi / 4
        for c, g in enumerate((np.cos(a), np.sin(a))):
            np.add.at(self.dry[c], idx, x * gain * g)
            np.add.at(self.wet[c], idx, x * gain * send * (.6 * g + .28))

    def master(self, rt=2.6, level=-19.0, low=-3.0, high=5.0):
        """Reverberación, ecualización (graves bajo 130 Hz, brillo sobre 1,8 kHz) y nivel."""
        out = self.dry.copy()
        t = T(rt * 1.4)
        for c in range(2):
            ir = band(rng.normal(0, 1, len(t)), 180, 4200) * np.exp(-6.9 * t / rt) * np.minimum(1, t / .012)
            ir = np.concatenate([np.zeros(int(.022 * SR)), ir / np.sqrt((ir ** 2).sum())])
            pad = np.zeros(self.n)
            pad[:len(ir)] = ir
            out[c] += np.fft.irfft(np.fft.rfft(self.wet[c]) * np.fft.rfft(pad), self.n)
            out[c] = band(out[c], 38, 13500)
            f = np.fft.rfftfreq(self.n, 1 / SR)
            shelf = low / (1 + (f / 130) ** 3) + high / (1 + (1800 / (f + 1e-6)) ** 2)
            out[c] = np.fft.irfft(np.fft.rfft(out[c]) * 10 ** (shelf / 20), self.n)
        out *= 10 ** (level / 20) / np.sqrt((out ** 2).mean())
        return np.tanh(out * 1.05) / 1.05  # redondea los picos sin recortar


# --- Instrumentos ---
@lru_cache(None)
def string(m, d, bright=1.0, pos=.13, sustain=1.0, mute=0.0):
    """Cuerda pulsada: armónicos algo desafinados, cada uno con su caída."""
    f, t = hz(m), T(d)
    x = np.zeros(len(t))
    for n in range(1, 34):
        fn = n * f * np.sqrt(1 + 9e-5 * n * n)
        if fn > 9000:
            break
        amp = np.sin(np.pi * n * pos) / n ** (1.55 - .5 * bright)
        decay = sustain * 2.4 * (110 / f) ** .35 / (1 + .16 * n + 7 * mute * (1 + .12 * n))
        x += amp * np.exp(-t / decay) * (np.sin(2 * np.pi * fn * t) + .35 * np.sin(2 * np.pi * fn * 1.0016 * t + n))
    k = int(.018 * SR)
    x[:k] += band(rng.normal(0, 1, k), 900, 5200) * np.linspace(1, 0, k) ** 2 * .10
    return fade(x / np.abs(x).max(), .0015, .08)


def twang(m, d, depth=.34):
    """Guitarra grave con trémolo de amplificador y un temblor de palanca al final."""
    t = T(d + 1.4)
    x = string(m, d + 1.4, 1.25, .09, 1.5)
    bend = 1 + .0035 * np.sin(2 * np.pi * 4.6 * t) * np.clip((t - .45) / .8, 0, 1)
    warp = np.clip(np.cumsum(bend), 0, len(x) - 1)
    x = np.interp(warp, np.arange(len(x)), x)
    return fade(np.tanh(x * 1.9) / 1.4 * (1 - depth * (.5 + .5 * np.sin(2 * np.pi * 5.3 * t))), .002, .3)


def phrase(notes, beat, glide=.045):
    """Curva de altura y volumen de una melodía ligada: [(duración, nota o None)]."""
    pitch, amp = [], []
    last = next(m for _, m in notes if m)
    for d, m in notes:
        n = int(d * beat * SR)
        if m:
            last = m
        t = np.arange(n) / SR
        D = n / SR
        a = np.minimum(1, t / .09) * (.82 + .18 * np.exp(-t / .5)) * np.clip((D - t) / .11, 0, 1) ** .6
        pitch.append(np.full(n, float(last)))
        amp.append(a if m else np.zeros(n))
    p = np.concatenate(pitch)
    k = int(glide * SR)
    p = np.convolve(np.pad(p, (k // 2, k - k // 2 - 1), mode='edge'), np.ones(k) / k, 'valid')
    note_t = np.concatenate([np.arange(len(x)) / SR for x in pitch])
    return p, np.concatenate(amp), note_t


def whistle(notes, beat):
    p, a, nt = phrase(notes, beat, .07)
    t = np.arange(len(p)) / SR
    vib = .22 * np.sin(2 * np.pi * 5.1 * t) * np.clip((nt - .3) / .5, 0, 1)
    f = 440 * 2 ** ((p + vib - 69) / 12)
    ph = 2 * np.pi * np.cumsum(f) / SR
    air = band(rng.normal(0, 1, len(p)), 1400, 5200) * .05
    return a * (np.sin(ph) + .05 * np.sin(2 * ph) + .015 * np.sin(3 * ph) + air * (.4 + .6 * np.exp(-nt / .08)))


def harmonica(notes, beat):
    p, a, nt = phrase(notes, beat, .03)
    t = np.arange(len(p)) / SR
    x = np.zeros(len(p))
    for cents, g in ((-5, 1), (6, .8)):
        vib = .10 * np.sin(2 * np.pi * 5.6 * t) * np.clip((nt - .25) / .4, 0, 1)
        ph = 2 * np.pi * np.cumsum(440 * 2 ** ((p + vib + cents / 100 - 69) / 12)) / SR
        for n, h in enumerate((1, .75, .62, .36, .30, .17, .12, .07), 1):
            x += g * h * np.sin(n * ph + n)
    hand = 1 - .28 * (.5 + .5 * np.sin(2 * np.pi * 5.6 * t)) * np.clip((nt - .25) / .4, 0, 1)
    return a * hand * x / 3.5


@lru_cache(None)
def choir(m, d, vowel='o'):
    """Voces lejanas: armónicos pesados por los formantes de la vocal."""
    t = T(d + .9)
    forms = {'o': ((380, 90, 1), (760, 110, .5), (2500, 250, .06)), 'a': ((680, 110, 1), (1080, 130, .6), (2600, 260, .12))}[vowel]
    x = np.zeros(len(t))
    for v in range(4):
        det = (-9, -3, 4, 10)[v] / 1200
        drift = .0025 * np.sin(2 * np.pi * (4.3 + .35 * v) * t + v * 1.7)
        ph = 2 * np.pi * np.cumsum(hz(m) * 2 ** det * (1 + drift)) / SR
        for n in range(1, 26):
            fn = n * hz(m)
            if fn > 3600:
                break
            g = sum(a / (1 + ((fn - c) / w) ** 2) for c, w, a in forms) + .03 / n
            x += g / n ** .35 * np.sin(n * ph + v * n)
    e = np.minimum(1, t / .7) ** 1.3 * np.clip((d + .9 - t) / .9, 0, 1) ** 1.3
    return x / np.abs(x).max() * e


def bell(m, d=7.0):
    t = T(d)
    x = sum(a * np.exp(-t / dc) * np.sin(2 * np.pi * hz(m) * r * t + i) for i, (r, a, dc) in enumerate(
        ((.5, .5, 3.4), (1, .8, 2.6), (1.19, .55, 1.9), (1.5, .3, 1.4), (2, .5, 1.1), (2.52, .2, .7), (3.01, .14, .5), (4.2, .09, .3))))
    return fade(x / np.abs(x).max(), .002, .5)


def bass(m, d):
    t = T(d)
    return fade(.75 * string(m, d, .25, .22, .75) + .5 * np.sin(2 * np.pi * hz(m) * t) * np.exp(-t / .55), .004, .08)


@lru_cache(None)
def hit(kind, v=0):
    if kind == 'boot':  # pisada en tablas
        t = T(.45)
        f = 46 + 60 * np.exp(-t / .028)
        return fade(np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / .13) + band(rng.normal(0, 1, len(t)), 120, 900) * np.exp(-t / .03) * .5)
    if kind == 'drum':  # bombo de marco, lejano
        t = T(1.2)
        f = 62 + 26 * np.exp(-t / .05)
        return fade(np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / .34) + band(rng.normal(0, 1, len(t)), 90, 500) * np.exp(-t / .06) * .35)
    if kind == 'brush':
        t = T(.24)
        return fade(band(rng.normal(0, 1, len(t)), 1300, 6500) * np.minimum(1, t / .012) * np.exp(-t / .06), .002)
    if kind == 'shaker':
        t = T(.12)
        return fade(band(rng.normal(0, 1, len(t)), 4500, 10500) * np.minimum(1, t / .02) * np.exp(-t / .026), .002)
    if kind == 'wood':
        t = T(.22)
        b = (760, 930)[v]
        return fade(sum(a * np.sin(2 * np.pi * b * r * t) * np.exp(-t / dc) for r, a, dc in ((1, 1, .035), (2.7, .4, .016), (4.9, .2, .009))), .001)
    if kind == 'rattle':  # cascabel
        t = T(1.7)
        n = band(rng.normal(0, 1, len(t)), 3800, 9500)
        return fade(n * (.5 + .5 * np.sin(2 * np.pi * 23 * t)) ** 3 * np.sin(np.pi * t / 1.7) ** 1.5, .02, .1)


# --- Armonía ---
QUAL = {'m': (0, 3, 7), 'M': (0, 4, 7), '7': (0, 4, 7)}


def tones(ch, lo):
    """Notas del acorde desde lo hacia arriba."""
    root, q = ch
    pcs = sorted((root + i) % 12 for i in QUAL[q])
    return [m for m in range(lo, lo + 30) if m % 12 in pcs]


def low(root, lo):
    return next(m for m in range(lo, lo + 12) if m % 12 == root)


def line(tr, play, notes, bar, **kw):
    b = bar * 4
    for d, m in notes:
        if m:
            tr.put(play(m, d * tr.beat), b, **kw)
        b += d


C, D, Eb, E, F, G, A, Bb, B = 0, 2, 3, 4, 5, 7, 9, 10, 11


def menu():
    tr = Track(66, 32)
    PA = [(D, 'm'), (D, 'm'), (Bb, 'M'), (A, 'M'), (D, 'm'), (F, 'M'), (G, 'm'), (A, 'M')]
    PB = [(D, 'm'), (C, 'M'), (Bb, 'M'), (A, 'M'), (G, 'm'), (D, 'm'), (Eb, 'M'), (A, 'M')]
    PC = [(D, 'm'), (Bb, 'M'), (F, 'M'), (C, 'M'), (G, 'm'), (Bb, 'M'), (A, 'M'), (A, 'M')]
    song = PA + PB + PC + PB
    riff = [(1.5, 50), (.5, 53), (2, 57), (1, 56), (1, 57), (2, 50), (1.5, 46), (.5, 50), (2, 53), (3, 52), (1, 49),
            (1.5, 50), (.5, 53), (1, 57), (1, 62), (2, 60), (1, 57), (1, 53), (1.5, 55), (.5, 58), (2, 62), (1, 61), (1, 57), (2, 52)]
    air = [(3, 74), (.5, 76), (.5, 77), (2, 79), (1, 77), (1, 76), (3, 77), (.5, 76), (.5, 74), (3, 73), (1, None),
           (2, 70), (1, 74), (1, 79), (2.5, 77), (.5, 76), (1, 74), (2, 75), (1, 79), (1, 75), (1, 73), (2.5, 69), (.5, None)]
    reed = [(2, 69), (2, 74), (3, 74), (1, 77), (2, 77), (1, 76), (1, 72), (3, 76), (1, 72), (2, 74), (1, 70), (1, 74),
            (2, 77), (2, 74), (2, 76), (1, 73), (1, 76), (3.5, 73), (.5, None)]
    for bar, ch in enumerate(song):
        sec, b = bar // 8, bar * 4
        r = low(ch[0], 33)
        # Contrabajo y arpegio de guitarra
        tr.put(bass(r, 2.6), b, .55, 0, .10, .004)
        tr.put(bass(r + (7 if bar % 2 else 12), 1.5), b + 2.5, .34, 0, .10, .004)
        t = tones(ch, 50)
        for i, k in enumerate((0, 1, 2, 3, 4, 3, 2, 1)):
            tr.put(string(t[k], 2.4, .75, .17, 1.0), b + i * .5, (.17 if sec == 0 else .22) * (1.15 if i % 4 == 0 else .9), -.35 + .05 * k, .32, .006)
        # Percusión: botas, escobilla y marco
        tr.put(hit('drum'), b, .46, 0, .28, .003)
        if sec:
            tr.put(hit('boot'), b + 2, .26, .05, .22, .004)
            tr.put(hit('brush'), b + 1, .055, .3, .4, .005)
            tr.put(hit('brush'), b + 3, .075, .3, .4, .005)
            for i in range(8):
                tr.put(hit('shaker'), b + i * .5, .022 if i % 2 else .013, .45, .2, .005)
        # Coro
        if sec >= 2 or (sec == 1 and bar % 8 >= 4):
            for m, pan in zip(tones(ch, 53)[:3], (-.5, .1, .55)):
                tr.put(choir(m, 4 * tr.beat, 'a' if sec == 3 else 'o'), b, .085 if sec < 3 else .115, pan, .55)
        if bar % 8 == 0:
            tr.put(bell(50 if sec % 2 == 0 else 57), b, .20, -.15, .7)
        if bar % 16 == 7:
            tr.put(hit('rattle'), b + 1.6, .05, .6, .4)
    line(tr, twang, riff, 0, gain=.42, pan=.12, send=.42, human=.004)
    tr.put(whistle([(d, m and m + 12) for d, m in air], tr.beat), 32, .085, .1, .62)
    tr.put(harmonica(reed, tr.beat), 64, .22, -.12, .45)
    line(tr, twang, [(4, low(ch[0], 45)) for ch in PC], 16, gain=.22, pan=.3, send=.45, human=.004)
    tr.put(whistle([(d, m and m + 12) for d, m in air], tr.beat), 96, .09, .1, .62)
    line(tr, twang, [(d, m and m - 12) for d, m in air], 24, gain=.24, pan=-.25, send=.45, human=.005)
    return tr.master(2.9, -20.5, -3.0, 5.0)


def match():
    tr = Track(96, 48)
    P1 = [(E, 'm'), (E, 'm'), (C, 'M'), (D, 'M'), (E, 'm'), (E, 'm'), (A, 'm'), (B, 'M')]
    P2 = [(E, 'm'), (C, 'M'), (G, 'M'), (D, 'M'), (A, 'm'), (E, 'm'), (F, 'M'), (B, 'M')]
    P3 = [(E, 'm')] * 4 + [(A, 'm'), (E, 'm'), (C, 'M'), (B, 'M')]
    song = P1 + P1 + P2 + P3 + P2 + P1
    motif = [(1.5, 52), (.5, 55), (2, 59), (4, None), (1.5, 48), (.5, 52), (2, 55), (3, 54), (1, None),
             (1.5, 52), (.5, 55), (1, 59), (1, 64), (4, 62), (2, 60), (2, 57), (3, 59), (1, None)]
    answer = [(4, None), (2, 64), (1, 67), (1, 64), (4, 62), (4, None), (2, 60), (1, 64), (1, 69), (4, 67), (2, 65), (2, 69), (3, 66), (1, None)]
    for bar, ch in enumerate(song):
        sec, b, calm = bar // 8, bar * 4, bar // 8 == 3
        r = low(ch[0], 28)
        t = tones(ch, 40)
        # Galope: corchea y dos semicorcheas, guitarra apagada
        if not calm:
            for q in range(4):
                for off, v in ((0, 1.0), (.5, .62), (.75, .78)):
                    k = t[0] if off == 0 else t[1 + (q + bar) % 2]
                    tr.put(string(k, .55, .8, .11, .8, .55), b + q + off, .33 * v * (1.12 if q % 2 == 0 else .95), -.45, .16, .004)
                    tr.put(string(k + 12 if off else k, .5, 1.0, .08, .7, .7), b + q + off + .012, .15 * v, .5, .2, .005)
            for off, m in ((0, r), (1.5, r), (2, r + 7), (3.5, r + 12 if bar % 2 else r + 7)):
                tr.put(bass(m, .62), b + off, .36 if off in (0, 2) else .24, 0, .08, .003)
            tr.put(hit('boot'), b, .26, 0, .16, .002)
            tr.put(hit('boot'), b + 2, .20, 0, .16, .002)
            if sec:
                for q in (1, 3):
                    tr.put(hit('brush'), b + q, .13, .22, .3, .003)
                for i in range(16):
                    tr.put(hit('shaker'), b + i * .25, (.05, .018, .032, .022)[i % 4], .42, .15, .003)
            if bar % 4 == 3:
                for off, v in ((3, 0), (3.25, 1), (3.5, 0)):
                    tr.put(hit('wood', v), b + off, .06, .5, .4, .002)
        else:
            # Respiro: bordón, campana lejana y el tic-tac de la madera
            tr.put(bass(r, 2.6), b, .46, 0, .14)
            tr.put(hit('drum'), b, .40, 0, .35)
            for q in range(4):
                tr.put(hit('wood', q % 2), b + q, .055, .45 if q % 2 else -.45, .5, .002)
            for i, k in enumerate((0, 2, 3, 2)):
                tr.put(string(t[k] + 12, 2.2, .7, .16), b + i, .15, -.3 + .2 * i, .45, .006)
            if bar % 4 == 0:
                tr.put(bell(52), b, .16, .2, .75)
            if bar % 8 == 6:
                tr.put(hit('rattle'), b + 1, .045, .6, .4)
        if sec in (2, 3, 4):
            for m, pan in zip(tones(ch, 52)[:3], (-.55, 0, .55)):
                tr.put(choir(m, 4 * tr.beat, 'o'), b, .11 if sec != 4 else .135, pan, .55)
    line(tr, twang, motif, 8, gain=.42, pan=.22, send=.38, human=.004)
    line(tr, twang, [(d, m and m - 0) for d, m in answer], 16, gain=.32, pan=.28, send=.42, human=.004)
    tr.put(whistle([(d, m and m + 12) for d, m in answer], tr.beat), 128, .10, .15, .75)
    line(tr, twang, motif, 40, gain=.38, pan=.22, send=.38, human=.004)
    return tr.master(2.0, -20.5, -4.5, 6.5)


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for name, make in (('Menu', menu), ('Match', match)):
        if len(sys.argv) > 1 and name not in sys.argv[1:]:
            continue
        rng = np.random.default_rng(7)
        x = make()
        rms, peak = 20 * np.log10(np.sqrt((x ** 2).mean())), 20 * np.log10(np.abs(x).max())
        with wave.open(str(OUT / f'M_{name}.wav'), 'wb') as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(SR)
            w.writeframes((np.clip(x.T, -1, 1) * 32767).astype('<i2').tobytes())
        jump, typical = np.abs(x[:, 0] - x[:, -1]).max(), np.abs(np.diff(x)).max()
        print(f'{name}: {x.shape[1] / SR:.1f} s  rms {rms:.1f} dB  pico {peak:.1f} dB  costura {jump:.4f} (salto máximo normal {typical:.4f})')
