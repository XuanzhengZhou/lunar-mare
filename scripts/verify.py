import subprocess as sp
from pathlib import Path
import numpy as np
import sys
for file in sys.argv[1:]:
 p=sp.Popen(['ffmpeg','-nostdin','-v','error','-xerror','-i',file,'-an','-vf','scale=160:90:flags=area,format=gray','-pix_fmt','gray','-f','rawvideo','-'],stdout=sp.PIPE)
 frames=np.frombuffer(p.stdout.read(),np.uint8).reshape(-1,90,160)
 assert p.wait()==0
 mean=frames.mean(axis=(1,2))
 d=np.array([np.abs(a.astype('i')-b).mean() for a,b in zip(frames[1:],frames)])
 print(file,len(frames),'identical pairs',np.where(d==0)[0][:20], 'largest cuts',np.argsort(-d)[:16]+1, 'dark',np.where(mean<.25)[0].size,flush=True)
 if len(frames)==19923:
  print('first light',frames[13996:14006,59:72,64:72].max((1,2)))
  print('black outside fades',np.where(mean[188:-373]<.25)[0].size)
