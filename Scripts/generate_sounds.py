"""Genera los efectos de sonido originales de Hook or Crook en SourceArt/Audio (WAV estéreo, 48 kHz, 16 bits).

Todo es síntesis propia (ruido filtrado, modos metálicos, cuerdas Karplus-Strong): no usa muestras de terceros.
Uso:  python Scripts/generate_sounds.py [nombre ...]      (necesita numpy; sin nombres genera todos)
Después: UnrealEditor-Cmd.exe unreal.uproject -run=pythonscript -script=Scripts/import_sounds.py
La mezcla (volumen de cada uno) está en Source/HookOrCrook/AudioUi.inl. S_ExplosionReveal tiene su propio script.
"""
from pathlib import Path
import sys
import wave
import zlib
import numpy as np

SR = 48000
OUT = Path(__file__).resolve().parents[1] / 'SourceArt' / 'Audio'
rng = np.random.default_rng(1)


# --- Piezas ---
def T(d):
    return np.arange(int(d * SR)) / SR


def noise(d):
    return rng.uniform(-1, 1, int(d * SR))


def band(x, lo, hi):
    """Pasa banda suave por FFT (bordes de una octava aprox.)."""
    n = len(x)
    f = np.fft.rfftfreq(n, 1 / SR) + 1e-6
    g = 1 / np.sqrt(1 + (lo / f) ** 6) / np.sqrt(1 + (f / hi) ** 6)
    return np.fft.irfft(np.fft.rfft(x) * g, n)


def env(d, attack, decay):
    t = T(d)
    return np.minimum(1, t / max(attack, 1e-5)) * np.exp(-np.maximum(0, t - attack) / decay)


def glide(d, f0, f1, curve=1.0):
    """Seno que va de f0 a f1 (exponencial)."""
    u = (T(d) / d) ** curve
    return np.sin(2 * np.pi * np.cumsum(f0 * (f1 / f0) ** u) / SR)


def sweep(d, f0, f1, q=2.0, curve=1.0):
    """Ruido por un filtro resonante que se mueve de f0 a f1: la base de los silbidos de aire."""
    x = noise(d)
    n = len(x)
    f = f0 * (f1 / f0) ** ((np.arange(n) / n) ** curve)
    k = 2 * np.sin(np.pi * np.minimum(f, SR / 7) / SR)
    low = b = 0.0
    out = np.empty(n)
    damp = 1 / q
    for i in range(n):
        low += k[i] * b
        b += k[i] * (x[i] - low - damp * b)
        out[i] = b
    return out / (np.abs(out).max() + 1e-9)


def modes(d, freqs, decays, amps=None):
    """Golpe de metal, cristal o madera: suma de resonancias que se apagan."""
    t = T(d)
    amps = amps or [1 / (1 + i * .5) for i in range(len(freqs))]
    return sum(a * np.sin(2 * np.pi * f * t + i) * np.exp(-t / dc) for i, (f, dc, a) in enumerate(zip(freqs, decays, amps)))


def pluck(f, d, bright=.6, damp=.996):
    """Cuerda de guitarra (Karplus-Strong), afinada: el lazo da un periodo de m − 0,5 muestras y el resto se remuestrea."""
    m = int(round(SR / f + .5))
    ratio = (m - .5) / (SR / f)
    n = int(d * SR)
    raw = int(n * ratio) + 2
    ring = band(noise(max(.05, (m + 2) / SR)), 40, 1200 + 9000 * bright)[:m]
    ring = list(ring / (np.abs(ring).max() + 1e-9))
    out = np.empty(raw)
    for i in range(raw):
        a, b = ring[i % m], ring[(i + 1) % m]
        out[i] = a
        ring[i % m] = damp * .5 * (a + b)
    return np.interp(np.arange(n) * ratio, np.arange(raw), out) * np.minimum(1, np.arange(n) / 40)


def mix(d, *parts):
    """parts: (segundo, volumen, señal)."""
    out = np.zeros(int(d * SR))
    for at, vol, x in parts:
        i = int(at * SR)
        m = min(len(x), len(out) - i)
        if m > 0:
            out[i:i + m] += vol * x[:m]
    return out


def room(x, size=.35, wet=.25, bright=5000):
    """Sala corta en estéreo: dos colas de ruido distintas que decaen."""
    out = []
    for _ in range(2):
        tail = band(noise(size * 3), 150, bright) * np.exp(-T(size * 3) / (size / 2.2))
        tail[:int(.006 * SR)] = 0
        tail /= np.sqrt((tail ** 2).sum()) + 1e-9
        n = len(x) + len(tail)
        w = np.fft.irfft(np.fft.rfft(x, n) * np.fft.rfft(tail, n), n)
        out.append(np.pad(x, (0, len(tail))) * (1 - wet * .4) + w * wet)
    return np.stack(out, 1)


def click(f=2600, d=.05):
    """Clic metálico corto (trinquete del revólver)."""
    return .8 * modes(d, [f, f * 1.52, f * 2.31, f * 3.1], [.012, .009, .006, .004]) + .9 * band(noise(d), 1500, 9000) * env(d, .0004, .004)


def knock(f=420, d=.12):
    """Golpe de madera."""
    return modes(d, [f, f * 1.71, f * 2.6], [.028, .016, .009]) + .5 * band(noise(d), 300, 3000) * env(d, .0005, .006)


def thump(f0=110, f1=42, d=.4, decay=.11):
    return glide(d, f0, f1, .5) * env(d, .002, decay)


def slap(d=.12, lo=500, hi=5000, decay=.014):
    return band(noise(d), lo, hi) * env(d, .0008, decay)


def swish(d, f0, f1, peak=.5, q=1.2):
    """Roce de carta en el aire: el volumen sube hasta 'peak' y baja."""
    u = T(d) / d
    e = np.where(u < peak, (u / peak) ** 2, np.maximum(0, (1 - u) / (1 - peak)) ** 1.6)
    return sweep(d, f0, f1, q) * e


def shot(d=.9, body=1.0, crack=1.0):
    """Disparo: chasquido, cuerpo grave y cola."""
    s = crack * band(noise(d), 900, 14000) * env(d, .0003, .018)
    s += .9 * band(noise(d), 120, 1800) * env(d, .001, .07)
    s += body * 1.1 * glide(d, 170, 45, .35) * env(d, .001, .10)
    s += .22 * band(noise(d), 100, 900) * env(d, .01, .28)
    return np.tanh(1.8 * s)


def bell(f, d=1.2, decay=.45):
    return modes(d, [f, f * 2.0, f * 2.76, f * 5.4], [decay, decay * .6, decay * .35, decay * .15], [1, .45, .3, .15])


def flicks(d, times, vols, lo=1800, hi=9000):
    return mix(d, *[(t, v, slap(.03, lo * rng.uniform(.8, 1.2), hi, .003)) for t, v in zip(times, vols)])


# --- Sonidos ---
def drum_spin():
    ts = [0, .03, .065, .11, .175, .27]  # el tambor frena en 0,35 s (SpinDrum)
    p = [(t, .5 + .06 * i, click(2300 + 130 * (i % 2))) for i, t in enumerate(ts)]
    return room(mix(.6, *p, (.35, 1.0, click(1500, .08)), (.35, .6, knock(300))), .18, .18)


def drum_reload():
    ts = .9 * np.linspace(0, 1, 20) ** 1.35
    p = [(t, .35 + .02 * i, click(2200 + 160 * (i % 3))) for i, t in enumerate(ts)]
    return room(mix(1.2, *p, (.93, 1.1, click(1300, .1)), (.93, .9, knock(240))), .2, .2)


def reveal_rise():
    d = .72
    u = T(d) / d
    return room(sweep(d, 260, 3600, 1.6) * u ** 1.7 * np.minimum(1, (1 - u) / .05) + .35 * glide(d, 70, 210) * u ** 2 * np.minimum(1, (1 - u) / .05), .2, .2)


def reveal_land():
    return room(mix(.7, (0, 1, thump(130, 40, .6, .15)), (0, .6, slap(.2, 300, 6000, .03)), (0, .12, bell(1180, .7, .2))), .5, .3)


def card_drop():
    return room(swish(.52, 2600, 420, .45), .15, .15)


def card_land():
    return room(mix(.25, (0, .9, slap(.12, 350, 4200, .013)), (0, .6, thump(160, 80, .12, .03))), .12, .15)


def bullet_00():
    return room(shot(1.0), .55, .28)


def bullet_01():
    zing = glide(.5, 5200, 900, .6) * env(.5, .001, .11)
    crunch = [(.10 + .028 * i + rng.uniform(0, .012), .5 * .8 ** i, slap(.04, 700, 4500, .005)) for i in range(7)]
    return room(mix(1.0, (0, .85, shot(.7, .6, 1.3)), (.01, .38, zing), *crunch), .45, .25)


def bullet_03():
    d = .75
    whine = np.sin(2 * np.pi * np.cumsum(2700 * (.32 ** (T(d) / d)) * (1 + .03 * np.sin(2 * np.pi * 26 * T(d)))) / SR)
    return room(mix(1.2, (0, .9, shot(.8)), (.13, .34, whine * env(d, .02, .24)), (.12, .5, slap(.06, 2500, 9000, .006))), .6, .3)


def bullet_04():
    d = 1.25
    t = T(d)
    rate = 24 + 26 * np.minimum(1, t / .5)
    gate = np.maximum(0, np.sin(2 * np.pi * np.cumsum(rate) / SR)) ** 3
    e = np.minimum(1, t / .12) * np.minimum(1, (d - t) / .45)
    hiss = band(noise(d), 3500, 10000) * np.minimum(1, t / .5) * np.minimum(1, (d - t) / .3)
    return room(band(noise(d), 4200, 11000) * gate * e + .16 * hiss, .15, .12)


def bullet_05():
    pings = [(rng.uniform(.02, .75) ** 1.2, rng.uniform(.15, .5), modes(.25, [f, f * 1.47, f * 2.09], [.05, .03, .02])) for f in rng.uniform(1900, 5200, 26)]
    cracks = [(t, .5, slap(.03, 2500, 12000, .003)) for t in rng.uniform(0, .5, 14)]
    wind = swish(1.2, 700, 2600, .4, 3)
    return room(mix(1.4, *pings, *cracks, (0, .4, wind)), .7, .35, 9000)


def bullet_06():
    notes = [392, 493.9, 587.3, 784, 987.8]
    return room(mix(1.7, *[(.085 * i, .7, pluck(f, 1.1, .7)) for i, f in enumerate(notes)], *[(.085 * i + .02, .16, bell(f * 2, .9, .3)) for i, f in enumerate(notes)]), .5, .25, 8000)


def bullet_07():
    d = .75
    u = T(d) / d
    e = np.exp(-((u - .38) / .17) ** 2)
    f = 1500 - 620 * np.tanh((u - .38) * 9)
    whiz = np.sin(2 * np.pi * np.cumsum(f) / SR)
    x = mix(1.0, (0, .8, sweep(d, 3400, 700, 2.5) * e), (0, .3, whiz * e), (.62, .16, knock(700)))
    s = room(x, .3, .2)
    pan = np.clip(np.arange(len(s)) / (d * SR), 0, 1)
    s[:, 0] *= np.sqrt(1 - .8 * pan)
    s[:, 1] *= np.sqrt(.2 + .8 * pan)
    return s


def bullet_08():
    riffle = flicks(.4, np.linspace(0, .33, 15), np.linspace(.3, .7, 15))
    chk = lambda f: mix(.15, (0, 1, click(f, .09)), (0, .6, knock(f / 6)), (.012, .5, slap(.08, 900, 6000, .02)))
    return room(mix(1.0, (0, .6, riffle), (.42, .9, chk(1500)), (.58, 1, chk(1150))), .2, .18)


def bullet_09():
    d = .95
    t = T(d)
    saw = 2 * ((t * 118 + .15 * np.sin(2 * np.pi * 9 * t)) % 1) - 1
    steps = np.repeat(rng.uniform(0, 1, int(d * 45) + 1), int(SR / 45) + 1)[:len(t)]
    gate = np.convolve((steps > .38).astype(float), np.ones(120) / 120, 'same')
    crack = band(noise(d), 2500, 13000) * np.repeat(rng.uniform(0, 1, int(d * 160) + 1) ** 4, int(SR / 160) + 1)[:len(t)]
    e = np.minimum(1, t / .003) * np.minimum(1, (d - t) / .35)
    return room(np.tanh(1.5 * (.55 * band(saw, 200, 6000) * gate + 1.1 * crack) * e) + .5 * mix(d, (0, 1, slap(.1, 800, 12000, .015))), .25, .18, 9000)


def wound():
    return room(mix(.5, (0, 1, thump(150, 48, .4, .1)), (0, .7, band(noise(.3), 150, 1400) * env(.3, .001, .035)), (.01, .25, glide(.25, 420, 190) * env(.25, .003, .07))), .2, .18)


def heal():
    return room(mix(1.2, (0, .6, bell(659.3, .9, .3)), (.11, .7, bell(987.8, 1.0, .35))), .5, .3, 8000)


def freeze():
    return room(mix(.8, *[(.045 * i, .5, modes(.3, [f, f * 1.51, f * 2.2], [.09, .05, .03])) for i, f in enumerate([4200, 3500, 2900, 2300])], (0, .4, slap(.05, 3000, 12000, .005))), .5, .3, 9000)


def poison():
    return room(mix(.8, *[(t, .7, glide(.09, f, f * 2.1) * np.sin(np.pi * T(.09) / .09)) for t, f in zip([0, .1, .17, .3, .38, .52], [210, 290, 240, 340, 260, 390])]), .25, .2)


def shield():
    return room(mix(.9, (0, 1, modes(.8, [523, 811, 1247, 1893, 2741], [.28, .2, .14, .09, .05])), (0, .7, slap(.05, 1500, 9000, .006)), (0, .5, thump(140, 70, .2, .05))), .35, .25)


def token():
    return room(mix(.6, (0, .6, modes(.4, [2217, 3322, 5200], [.12, .08, .04])), (.07, .8, modes(.5, [2960, 4430, 6900], [.16, .1, .05]))), .25, .2, 9000)


def eliminated():
    return room(mix(1.9, (0, 1, thump(105, 34, .9, .25)), (.03, .55, pluck(110, 1.6, .5)), (.25, .5, pluck(103.8, 1.5, .5)), (.5, .6, pluck(82.4, 1.4, .45)), (0, .3, slap(.3, 100, 900, .06))), .8, .35, 3500)


def strum(notes, d, gap=.022, bright=.65):
    return mix(d + .2, *[(gap * i, .5, pluck(f, d, bright, .9975)) for i, f in enumerate(notes)])


G, C, D, EM, AM = [98, 146.8, 196, 246.9, 293.7, 392], [130.8, 196, 261.6, 329.6, 392], [146.8, 220, 293.7, 370, 440], [82.4, 123.5, 164.8, 196, 246.9], [110, 164.8, 220, 261.6, 329.6]


def victory():
    return room(mix(3.4, (0, .8, strum(G, .5)), (.32, .8, strum(C, .5)), (.64, .85, strum(D, .6)), (1.0, 1, strum(G, 2.2, .03)), (1.0, .8, thump(120, 45, .5, .15)), (1.05, .16, bell(1568, 1.6, .6)), (0, .5, thump(110, 50, .3, .08)), (.64, .5, thump(110, 50, .3, .08))), .7, .28, 7000)


def defeat():
    return room(mix(3.0, (0, .8, strum(AM, .8, .03, .45)), (.6, .8, strum(EM, 2.2, .06, .4)), (.6, .9, thump(90, 36, .8, .25)), (1.4, .4, pluck(82.4, 1.4, .3))), .9, .35, 3500)


def turn_mine():
    return room(mix(1.1, (0, .7, pluck(293.7, .7, .8)), (.13, .9, pluck(440, .9, .8)), (.13, .22, bell(1760, .8, .3))), .35, .22, 8000)


def turn_other():
    return room(mix(.3, (0, 1, knock(330, .15))), .15, .15)


def defense_alert():
    return room(mix(1.0, (0, .9, thump(140, 55, .3, .08)), (.16, 1, thump(140, 50, .4, .11)), (0, .4, pluck(164.8, .3, .8)), (.16, .6, pluck(174.6, .8, .8)), (.16, .4, slap(.15, 500, 6000, .03))), .4, .25)


def aim_lock():
    return room(mix(.35, (0, .8, click(1900, .06)), (.07, 1, click(1250, .09)), (.07, .4, knock(260))), .15, .15)


def card_hover():
    return room(swish(.07, 2600, 3600, .35), .05, .05)


def card_select():
    return room(mix(.16, (0, .7, swish(.09, 1800, 3600, .5)), (.06, .7, slap(.06, 1400, 7000, .005))), .08, .1)


def card_play():
    return room(mix(.42, (0, .6, swish(.2, 1300, 3200, .75)), (.19, 1, slap(.12, 350, 5000, .014)), (.19, .7, thump(170, 75, .14, .035))), .15, .18)


def card_draw():
    return room(swish(.15, 1700, 3900, .35), .08, .1)


def card_discard():
    return room(mix(.3, (0, .7, swish(.17, 3000, 1200, .5)), (.15, .5, slap(.08, 500, 3800, .01))), .1, .12)


def shuffle():
    a = np.sort(rng.uniform(0, .34, 26))
    b = .42 + np.sort(rng.uniform(0, .3, 26))
    ts = np.concatenate([a, b])
    return room(mix(.95, (0, 1, flicks(.8, ts, rng.uniform(.35, .75, 52), 1500)), (.8, .8, slap(.12, 400, 4000, .015))), .12, .15)


def outlawed():
    k = lambda: mix(.25, (0, 1, knock(230, .22)), (0, .8, thump(150, 65, .2, .05)), (0, .4, slap(.05, 900, 5000, .006)))
    return room(mix(.8, (0, .8, k()), (.17, 1, k())), .4, .28)


def die_roll():
    ts = np.cumsum(np.concatenate([[0], np.linspace(.055, .135, 10)]))
    return room(mix(1.25, *[(t, .9 * .9 ** i, knock(rng.uniform(560, 900), .08)) for i, t in enumerate(ts)]), .15, .18)


def die_hit():
    return room(mix(.8, (0, .7, bell(1046.5, .5, .16)), (.09, .9, bell(1568, .7, .24))), .3, .25, 9000)


def die_miss():
    return room(mix(.5, (0, .8, knock(210, .16)), (.13, .9, knock(155, .2))), .2, .2)


def ui_hover():
    return room(modes(.04, [1900, 2900], [.008, .005]), .04, .05)


def ui_click():
    return room(mix(.14, (0, 1, knock(520, .09)), (0, .4, click(2400, .04))), .08, .1)


def ui_back():
    return room(mix(.16, (0, 1, knock(360, .1)), (0, .3, click(1700, .04))), .08, .1)


SOUNDS = [drum_spin, drum_reload, reveal_rise, reveal_land, card_drop, card_land,
          bullet_00, bullet_01, bullet_03, bullet_04, bullet_05, bullet_06, bullet_07, bullet_08, bullet_09,
          wound, heal, freeze, poison, shield, token, eliminated, victory, defeat,
          turn_mine, turn_other, defense_alert, aim_lock,
          card_hover, card_select, card_play, card_draw, card_discard, shuffle, outlawed,
          die_roll, die_hit, die_miss, ui_hover, ui_click, ui_back]


def asset_name(fn):
    return 'S_' + ''.join(p.capitalize() for p in fn.__name__.split('_'))


def finish(s):
    """Quita el desfase, recorta la cola inaudible, normaliza a −3 dB y asegura que empieza y acaba en cero."""
    s = s - s.mean(0)
    s = np.stack([band(s[:, c], 28, 17000) for c in range(2)], 1)
    peak = np.abs(s).max()
    loud = np.nonzero(np.abs(s).max(1) > peak * .0015)[0]
    s = s[:min(len(s), loud[-1] + int(.03 * SR))]
    n_in, n_out = 24, min(int(.03 * SR), len(s) // 4)
    s[:n_in] *= np.linspace(0, 1, n_in)[:, None]
    s[-n_out:] *= np.linspace(1, 0, n_out)[:, None]
    return s / np.abs(s).max() * .708


def main():
    global rng
    OUT.mkdir(parents=True, exist_ok=True)
    wanted = set(sys.argv[1:])
    print(f'{"sonido":20} {"dur":>5} {"rms dB":>7} {"centro Hz":>9} {"ataque ms":>9}')
    for fn in SOUNDS:
        if wanted and fn.__name__ not in wanted:
            continue
        rng = np.random.default_rng(zlib.crc32(fn.__name__.encode()))  # cada sonido sale siempre igual
        s = finish(fn())
        assert np.isfinite(s).all() and abs(s[0]).max() == 0 and abs(s[-1]).max() == 0, fn.__name__
        pcm = (s * 32767).round().astype('<i2')
        with wave.open(str(OUT / (asset_name(fn) + '.wav')), 'wb') as f:
            f.setnchannels(2)
            f.setsampwidth(2)
            f.setframerate(SR)
            f.writeframes(pcm.tobytes())
        m = s.mean(1)
        spec = np.abs(np.fft.rfft(m)) ** 2
        centre = (spec * np.fft.rfftfreq(len(m), 1 / SR)).sum() / spec.sum()
        print(f'{asset_name(fn):20} {len(s) / SR:5.2f} {20 * np.log10(np.sqrt((m ** 2).mean())):7.1f} {centre:9.0f} {np.abs(m).argmax() / SR * 1000:9.0f}')


if __name__ == '__main__':
    main()
