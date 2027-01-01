"""Render the seamless accretion disk used by the Orbit menu."""
import numpy as np
from PIL import Image
y,x=np.mgrid[-142:142,-244:244].astype(float)
u,v=x*.976-y*.218,x*.218+y*.976
r=np.hypot(u,v)
a=np.arctan2(v,u)
z=v-15*np.exp(-(u/99)**2)
d=np.hypot(u,z*6)
b=np.arctan2(z*6,u)
def glow(t,w):return np.exp(-(t/w)**2)
def streaks(angle,rad,t):
    p=angle+rad*.028+.09*np.sin(4*angle-t+rad*.04)
    return .63+.15*np.sin(5*p-3*t)+.11*np.sin(9*p+rad*.14-4*t)+.09*np.cos(24*p+rad*.53-7*t)+.06*np.cos(rad*2+8*p-5*t)
frames=[]
for t in np.arange(64)*np.pi/32:
    ring=streaks(a,r,t)
    disk=streaks(b,d,t)
    light=(.23*glow(r-74,38)+.95*glow(r-68,12)+1.7*glow(r-65,2))*ring*(r>63)
    light+=.26*glow(r-63,2)+.11*glow(r-63,5)
    light+=(.82*glow(z,12)+1.45*glow(z,2.7)+.24*glow(z,26))*disk*glow(u,160)*(1+.24*np.cos(b))
    light+=.75*glow(z,1)*glow(u,170)
    light*=np.clip((244-abs(x))/36,0,1)*np.clip((142-abs(y))/24,0,1)
    rgb=np.stack([8+180*light**1.1,6+118*light**1.5,20+375*light**.82],axis=2)
    frames.append(Image.fromarray(np.clip(rgb,0,255).astype('uint8')))
frames[0].save('media/portal-orbit.gif',save_all=True,append_images=frames[1:],duration=40,loop=0,optimize=False)
