import numpy as np, subprocess as sp,time,csv
from pathlib import Path
n=19923
d=np.zeros(n)
m=np.zeros(n)
p=np.zeros(n)
cuts=[]
out=Path('review')
for lo,hi in np.loadtxt('parts/ranges',dtype=int):
 file=Path(f'parts/shot{lo}.mp4')
 deadline=time.time()+9000
 while not file.with_suffix('.ok').exists():
  if time.time()>deadline: raise TimeoutError(file)
  time.sleep(5)
 a=sp.check_output(['ffmpeg','-nostdin','-v','error','-xerror','-i',str(file),'-vf','scale=160:90:flags=area,format=gray','-f','rawvideo','-'])
 a=np.frombuffer(a,dtype=np.uint8).reshape(hi-lo,90,160)
 if lo:d[lo]=np.abs(a[0].astype('i')-last).mean()
 last=a[-1].copy()
 d[lo+1:hi]=np.abs(np.diff(a.astype(np.int16),axis=0)).mean((1,2))
 m[lo:hi]=a.mean((1,2));p[lo:hi]=a.max((1,2))
 print(lo,hi,round(m[lo:hi].mean(),1),round(d[lo:hi].max(),2),flush=True)
print('black outside fades',np.where((m<.25)&(np.arange(n)>188)&(np.arange(n)<19550))[0][:20])
print('identical outside fades',np.where((d==0)&(np.arange(n)>188)&(np.arange(n)<19550))[0][:30])
print('largest frame changes',np.argsort(-d)[:28])
print('first light',p[13995:14006], 'last light', p[19425:19490:4])
rows=list(csv.DictReader(open('data/hits.csv')))
for category in ['K','S']:
 offsets=[];gain=[]
 for r in rows:
  i=int(r['frame60'])
  if r['kind']!=category or i>7300 or i<1278:continue
  w=d[i-9:i+10]
  offsets.append(np.argmax(w)-9)
  gain.append((w[8:11].mean()+.001)/(.001+np.mean(w[[0,1,2,-3,-2,-1]])))
 print(category,len(gain),'median ratio',round(np.median(gain),3),'median abs offset',np.median(np.abs(offsets)), 'near',sum(np.abs(offsets)<=3))
print('syncopation', [(i,np.argmax(d[i-5:i+6])-5) for i in [11573,11640,11668,11791]])
np.savetxt('review/lum.csv',np.stack([np.arange(n),m,p,d],axis=1),delimiter=',',fmt=['%d','%.4f','%.0f','%.4f'],header='frame,mean,peak,delta')
