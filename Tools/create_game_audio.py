"""Original, deterministic electronic/mechanical game effects. No sampled or licensed recordings."""
import math,random,wave,array,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/"ArtSource"/"Audio";OUT.mkdir(parents=True,exist_ok=True)
RATE=24000;TAU=math.tau
# Oscillator phases integrate the frequency sweep, while one-pole filtered noise provides mechanical texture.
def sweep(t,f0,f1,d):return math.sin(TAU*(f0*t+(f1-f0)*t*t/(2*d)))
def exp(t,d):return math.exp(-t/d)
def gate(t,start,dur):
    u=t-start
    return 0 if u<0 or u>=dur else min(1,u/.008,(dur-u)/.025)
def click(t,start,dur=.035,f=950):
    u=t-start
    return 0 if u<0 or u>=dur else math.sin(TAU*f*u)*exp(u,.008)*gate(t,start,dur)
specs={
 "Pulse":(.24,lambda t,n,l:.68*sweep(t,1450,90,.24)*exp(t,.055)+.35*n*exp(t,.038)+.19*math.sin(TAU*95*t)*exp(t,.08)),
 "Impact":(.25,lambda t,n,l:.40*n*exp(t,.028)+.28*sweep(t,530,165,.25)*exp(t,.05)+.22*math.sin(TAU*1450*t)*exp(t,.035)),
 "Capture":(.48,lambda t,n,l:.40*sweep(t,270,1080,.48)*gate(t,0,.34)+.21*sweep(t,640,350,.48)*gate(t,.09,.30)+.16*n*exp(t,.055)+.28*click(t,.34,.08,800)),
 "Denied":(.24,lambda t,n,l:(.36*math.sin(TAU*180*t)+.15*math.sin(TAU*280*t)+.12*l)*(gate(t,0,.085)+gate(t,.125,.085))),
 "Door":(.98,lambda t,n,l:.32*sweep(t,82,124,.98)*gate(t,.025,.86)+.24*l*gate(t,.04,.86)+.12*math.sin(TAU*290*t)*gate(t,.08,.78)+.28*click(t,0)+.27*click(t,.88,.09,330)),
 "FieldOff":(.43,lambda t,n,l:.44*sweep(t,930,75,.43)*exp(t,.13)+.32*l*exp(t,.09)+.20*click(t,0)),
 "FieldOn":(.46,lambda t,n,l:.44*sweep(t,75,650,.46)*gate(t,0,.37)+.17*n*gate(t,.1,.28)*exp(t,.20)+.20*click(t,.37,.07,760)),
 "Energy":(.33,lambda t,n,l:.33*sweep(t,380,1700,.33)*gate(t,0,.27)+.22*sweep(t,720,1250,.33)*exp(t,.14)+.12*click(t,.27,.05,1200)),
 "Relay":(.29,lambda t,n,l:.32*click(t,0,.06,420)+.41*sweep(t,300,690,.29)*gate(t,.06,.20)+.18*l*exp(t,.08)),
 "Damage":(.29,lambda t,n,l:.55*sweep(t,180,55,.29)*exp(t,.075)+.32*l*exp(t,.055)+.19*n*exp(t,.023)),
 "Complete":(.58,lambda t,n,l:.40*sweep(t,240,720,.58)*gate(t,0,.43)+.23*sweep(t,530,340,.58)*gate(t,.14,.28)+.21*click(t,.48,.08,1000)),
 "Destroy":(.50,lambda t,n,l:.40*n*exp(t,.058)+.33*l*exp(t,.13)+.28*sweep(t,490,50,.50)*exp(t,.16)+.18*click(t,.12,.07,260))
}
stats={}
for index,(name,(duration,fn)) in enumerate(specs.items()):
    rng=random.Random(241225+index);low=0;data=[]
    count=round(duration*RATE)
    for i in range(count):
        t=i/RATE;n=rng.uniform(-1,1);low=.88*low+.12*n
        fade=min(1,t/.006,(duration-t)/.035)
        data.append(fn(t,n,low)*max(0,fade))
    peak=max(abs(x) for x in data);norm=.72/max(peak,.001)
    pcm=array.array("h",(int(max(-.99,min(.99,x*norm))*32767) for x in data))
    path=OUT/("SFX_"+name+".wav")
    with wave.open(str(path),"wb") as f:
        f.setnchannels(1);f.setsampwidth(2);f.setframerate(RATE);f.writeframes(pcm.tobytes())
    with wave.open(str(path),"rb") as f:assert f.getnchannels()==1 and f.getframerate()==RATE and f.getnframes()==count
    rms=math.sqrt(sum(x*x for x in pcm)/len(pcm))/32768
    assert .01<rms<.45 and max(abs(x) for x in pcm)<25000
    stats[name]={"seconds":duration,"peak":round(max(abs(x) for x in pcm)/32768,3),"rms":round(rms,3)}
print("DEFECT_AUDIO_WAV_VERIFIED",json.dumps(stats))
