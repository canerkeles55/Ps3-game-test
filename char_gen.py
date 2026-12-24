# 3. karakteri (Grenadier, Erroratten, CC-BY-4.0) kol/bacak parcalarina boler -> hands.h
import numpy as np
from PIL import Image
d=np.load('char.npz');tx=np.array(Image.open('tex.png').convert('RGB'))
J={'UA':((.56,3.3,-.02),(.82,2.82,-.04)),'FA':((.82,2.82,-.04),(1.18,2.32,0)),'HA':((1.18,2.32,0),(1.36,1.93,.05)),
   'TH':((.28,2.15,0),(.45,1.2,0)),'SH':((.45,1.2,0),(.6,0,0))}
def basis(a,b):
  d_=(b-a)/np.linalg.norm(b-a);s=np.cross([0,0,1.],d_);s/=np.linalg.norm(s);return d_,s,np.cross(d_,s)
J.update(TO=((0,2.15,0),(0,3.5,0)),HE=((0,3.5,0),(0,4.24,0)))
out={k:[] for k in J}
for t,u in zip(d['P'],d['U']):
  c=t.mean(0);uv=u.mean(0)%1;col=tx[int(uv[1]*1023),int(uv[0]*1023)].astype(int);x=abs(c[0])
  red=col[0]-col[1]>25 and col[0]<170
  if c[1]>1.85 and c[1]<3.5 and x>.55+max(0,c[1]-3)*.1 and not red and (c[1]>2.55 or x>.85):
    k='HA' if x>1.13 and c[1]<2.37 else 'FA' if c[1]<2.82 else 'UA'
  elif c[1]<2.15 and x<.95: k='SH' if c[1]<1.2 else 'TH'
  elif c[1]>=3.5: k='HE'
  else: k='TO'
  if c[0]<0 and k not in('TO','HE'): continue
  a,b=map(np.array,J[k]);D,S,F=basis(a,b);L=np.linalg.norm(b-a);v=[]
  for p in t: r=p-a;v+=[r@D/L,r@S,r@F]
  out[k].append((v,col[0]<<16|col[1]<<8|col[2]))
with open('hands.h','w') as f:
  f.write('/* Grenadier by Erroratten, CC-BY-4.0 (sketchfab.com/erroratten) */\ntypedef struct{float p[9];unsigned c;}Limb;\n')
  for k,v in out.items():
    print(k,len(v))
    f.write('static const Limb L_%s[]={'%k+','.join('{{%s},0x%06x}'%(','.join('%.3ff'%x for x in p),c) for p,c in v)+'};\n')
