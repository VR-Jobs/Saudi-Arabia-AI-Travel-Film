"""Dune / Tide. An original 30-bar electronic miniature in D. 120 BPM."""
import wave
import numpy as np
from scipy import signal

def compose(shots,place,out):
    sr=48000
    rng=np.random.default_rng(1972)
    n=shots[-1]['end']*1600
    x=np.zeros((n,2))
    def put(at,y,p=.5):
        i=round(at*sr)
        if i<0: y=y[-i:];i=0
        if i>=n:return
        y=y[:n-i]
        x[i:i+len(y)]+=y[:,None]*np.sqrt([1-p,p])
    def ts(d):return np.arange(round(sr*d))/sr
    def tone(at,m,d,v,p=.5,kind='pluck'):
        t=ts(d)
        f=440*2**((m-69)/12)
        phase=2*np.pi*f*t
        if kind=='pluck':
            phase+=.25*(1-np.exp(-45*t))
            z=0
            for h in range(1,11):
                z+=np.sin(phase*h*(1+.000054*h*h)+.15*h)*(np.sin(.65*h)/h**1.12)*np.exp(-t*(3.8+h*1.18))
            z+=.058*rng.normal(size=len(t))*np.exp(-90*t)
            z*=1-np.exp(-t*1200)
        if kind=='flute':
            a=phase+.15*np.sin(t*33)-.85*(1-np.exp(-40*t))
            z=(np.sin(a)+.17*np.sin(2*a)+.09*np.sin(3*a)+.042*rng.normal(size=len(t)))*np.sin(np.pi*t/d)**.52
        if kind=='strings':
            z=sum((np.sin(phase*u+rng.uniform(0,6))+.22*np.sin(phase*2*u)) for u in (.996,1.001,1.004))*.39*np.sin(np.pi*t/d)**.81
        put(at,v*z*np.minimum(1,(d-t)*32),p)
    def beat(at,kind,v):
        t=ts(.66)
        r=rng.normal(size=len(t))
        if kind==0:
            a=2*np.pi*(73*t+2.35*(1-np.exp(-42*t)))
            z=(np.sin(a)+.26*np.sin(a*1.55))*np.exp(-10*t)+.14*r*np.exp(-95*t)
        elif kind==1:
            z=(np.sin(t*1790)+.44*np.sin(t*3100))*np.exp(-30*t)+r*.49*np.exp(-50*t)
        else:
            z=signal.lfilter([.5,-.5],[1],r)*np.exp(-31*t)
        put(at,v*z*(1-np.exp(-2200*t)),.48 if kind==0 else .68 if kind==1 else .28)
    def breeze(at,d,f,v):
        t=ts(d)
        z=signal.sosfilt(signal.butter(3,[f*.45,f*1.55],fs=sr,output='sos',btype='bandpass'),rng.normal(size=len(t)))
        put(at,z/(z.std()+.00001)*np.sin(t*np.pi/d)**1.7*v,.39)
    # Alternate short double-course answers with long reed-like phrases.
    notes=[[62,63,66,67,69,67,66],[70,69,67,66,67,63,62],[62,66,67,69,74,72,70],[69,67,66,63,62,57,62],
           [67,69,70,74,72,70,69],[70,69,67,63,66,67,69],[74,72,70,69,67,69,66],[67,66,63,62,57,63,62]]
    for bar in range(30):
        a=bar*2
        key=[38,38,43,38,46,43,39,38][bar%8] if bar<27 else 38
        for h,p in ((0,.51),(7,.26),(12,.77)):
            tone(a-.42,key+h,3.32,.113 if not h else .063,p,'strings')
        seq=notes[bar%8]
        if bar in (0,1,4,5,8,10,14,16,17,20,24,26):
            tone(a,seq[0]+12,.92,.074,.61,'flute')
            tone(a+.88,seq[3]+12,1.01,.062,.58,'flute')
        if bar<27:
            for j,dt in enumerate([0,.255,.50,.875,1.,1.5,1.754]):
                if (bar in (0,1,9,10,14,15,19) and j in (1,3,5,6)) or (bar%2 and j==3):continue
                for det,p in ((0,.35),(.047,.68)):
                    tone(a+dt+.08*det,seq[j]+det,1.5,(.22 if j in (0,4) else .15)*rng.uniform(.91,1.05),p)
            if bar not in (0,10,14,15,19):
                for j in range(8):
                    if j in (0,3,5):beat(a+j*.25,0 if j!=5 else 1,.246 if j==0 else .143)
                    if j in (2,6,7):beat(a+j*.25,1,.093 if j!=7 else .054)
                    beat(a+j*.25+.12,2,.048 if j%2 else .027)
    for at,m in [(54,69),(54.25,67),(54.5,66),(54.75,63),(55,62),(56.5,57),(57,50),(57.04,57),(57.09,62),(57.13,66),(57.17,69),(57.21,74)]:
        tone(at,m,2,.38)
    for at in [0,3,20,29,42,51,55,57]:
        beat(at,0,.28)
        breeze(at-.54,.84,1600,.008)
    tone(55,74,1.8,.082,.48,'flute')
    tone(56.85,62,3.22,.183,.5,'strings')
    for s in shots:
        if s['fx']=='wind':breeze(s['start']/30-.2,2.48,730,.023)
        if s['ink']:breeze(s['start']/30-.1,.45,4600,.013)
    cues(x,shots)
    for delay,g in [(0.063,.09),(.133,.08),(.264,.084),(.375,.124),(.505,.07),(.75,.05)]:
        n0=round(delay*sr)
        x[n0:]+=x[:-n0,::-1]*g
    x=np.tanh(x*1.45)
    x*=.9/abs(x).max()
    x[-26000:]*=np.linspace(1,0,26000)[:,None]
    x[:1200]*=np.linspace(0,1,1200)[:,None]
    with wave.open(str(out),'wb') as w:
        w.setparams((2,2,sr,0,'NONE','NONE'))
        w.writeframes(np.round(x*32767).astype('<i2').tobytes())

def cues(out,shots):
 """Huizhou cue design. Select by action, never by shot ordinal."""
 F=48000
 rng=np.random.default_rng(208)
 def add(at,v,pan):
  start=round(at*F)
  if start<0:v=v[-start:];start=0
  v=v[:len(out)-start]
  out[start:start+len(v)]+=v[:,None]*np.sqrt([1-pan,pan])
 def grain(at,dur,cut,vol,pan):
  t=np.arange(round(F*dur))/F
  noise=rng.normal(size=len(t))
  hz=np.fft.rfftfreq(len(t),1/F)
  u=np.fft.irfft(np.fft.rfft(noise)*np.exp(-.5*((hz-cut)/(.54*cut))**2),n=len(t))
  add(at,np.sin(np.pi*t/dur)**.82*u/u.std()*vol,pan)
 def click(at,f,volume,pan,ring):
  t=np.arange(round(F*ring))/F
  add(at,volume*(1-np.exp(-t*1800))*np.exp(-t*6/ring)*(np.sin(2*np.pi*f*t)+.36*np.sin(2*np.pi*f*1.61*t)+.17*np.sin(2*np.pi*f*2.84*t)),pan)
 for s in shots:
  at=s['start']/30
  dur=(s['end']-s['start'])/30
  cue=s.get('sound','none')
  if cue=='china':
   click(at+.01,1440,.056,.32,.42)
   click(at+.043,2225,.021,.68,.24)
  if cue in ('simmer','sizzle'):
   boiling=cue=='simmer'
   grain(at-.104,min(dur+.104,.96),1380 if boiling else 5200,.014 if boiling else .011,.62)
   for j in range(round((68 if boiling else 113)*min(1,dur))):
    t=rng.uniform(.015,min(.89,dur))
    f=rng.uniform(340,1480) if boiling else rng.uniform(2700,7200)
    click(at+t,f,.026*rng.random(),rng.uniform(.1,.9),rng.uniform(.016,.072))
  if cue=='tap':
   click(at,405,.048,.55,.11)
   click(at+.057,624,.038,.32,.08)
  if cue=='surf':
   grain(max(0,at-.185),min(1.55,dur+.3),600,.014,.47)
