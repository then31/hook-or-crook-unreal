from pathlib import Path
import math, random, wave, struct
root=Path(__file__).resolve().parents[1]

# Original procedural sound: filtered noise, descending bass and debris tail.
rate=48000
rng=random.Random(6318)
samples=[]
low=mid=phase=0.0
for i in range(int(rate*1.18)):
    t=i/rate
    n=rng.uniform(-1,1)
    low+=.017*(n-low)
    mid+=.24*(n-mid)
    phase+=2*math.pi*(38+62*math.exp(-t*15))/rate
    attack=1-math.exp(-t*180)
    tail=min(1,max(0,(1.18-t)/.15))**2
    boom=.60*math.sin(phase)*math.exp(-t*5.3)
    body=2.6*low*math.exp(-t*3.7)+.8*mid*math.exp(-t*10)
    crack=.20*(n-mid)*math.exp(-t*38)
    debris=.16*mid*math.exp(-t*3.5)*(max(0,math.sin(t*131))**8)
    samples.append((boom+body+crack+debris)*attack*tail)
mean=sum(samples)/len(samples)
samples=[s-mean for s in samples]
peak=max(abs(s) for s in samples)
pcm=[round(s/peak*.78*32767*min(1,i/96,(len(samples)-1-i)/480)) for i,s in enumerate(samples)]
wav=root/'SourceArt/Audio/ExplosionReveal.wav'
wav.parent.mkdir(parents=True,exist_ok=True)
with wave.open(str(wav),'wb') as f:
    f.setnchannels(1);f.setsampwidth(2);f.setframerate(rate)
    f.writeframes(struct.pack('<'+'h'*len(pcm),*pcm))
assert max(abs(x) for x in pcm)<32767 and pcm[0]==pcm[-1]==0
print(f'WAV verified: {len(pcm)/rate:.2f}s, peak {max(abs(x) for x in pcm)/32767:.3f}, 48kHz mono')


