from pathlib import Path
import numpy as np,csv
t=np.arange(19924)
v=np.ones(len(t))
for row in csv.DictReader(open('data/hits.csv')):
 j=int(row['frame60']); b=float(row['beat0'])
 if 1266<=j<7329:
  if row['kind']=='K':amp,width=(.64,12) if b%4==0 else (.42,10)
  else:amp,width=.26,10.5
 elif 8087<=j<18546:
  amp,width=(.44,12) if b%4==0 else (.32,11) if b%1 else (.14,10)
  if 9755<=j<10967 and b%1:continue
  if 11422<=j<12180:amp*=.84
  if row['kind']=='S':amp*=.63
  if j>15000:amp*=.9
 else:continue
 v+=amp*np.exp(-.5*((t-j+.5)/width)**2)
p=np.cumsum(v)
Path('src/rhythm.hpp').write_text('static const double clock14[]={' + ','.join(f'{y:.6f}' for y in p)+'};\n')
