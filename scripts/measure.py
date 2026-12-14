"""在原曲中定位底鼓、军鼓与转场。按 FFmpeg 解码时间轴，0 秒是第一枚有效音频样本。
在项目根目录运行 python3 scripts/measure.py song.mp3 即可重建各表。
"""
import csv
import sys
from pathlib import Path
import subprocess
import numpy as np
from scipy import signal

D=Path('data')
F=44100
AUDIO=Path(sys.argv[1])

def band(a,lo,hi):
    return signal.sosfiltfilt(signal.butter(3,(lo,hi),fs=F,btype='bandpass',output='sos'),a).astype('f')

def collect(a):
    # 模板选自原曲首次清晰出现的军鼓与底鼓，模板在波形开始进入时截取。
    x=band(a,800,11700)
    start=round(21.735*F)
    tpl=x[start:start+round(.076*F)]
    m=signal.oaconvolve(x,tpl[::-1],mode='valid')/np.dot(tpl,tpl)
    idx=signal.find_peaks(m,height=.38,distance=.066*F)[0]
    times=idx/F
    b=np.round((times-.892)*(95/60)*8)/8
    dt,zero=np.polyfit(b,times,1)
    assert abs(times-zero-b*dt).max()<.0001
    ev=[(t,'S',int(j*8),m[k]) for k,t,j in zip(idx,times,b)]
    # 高频攻击段避开合成器持续低音干扰。每 1/32 音符独立验证，不根据拍号假定有底鼓。
    del x,m,tpl
    x=band(a,3400,12100)
    start=round(21.103*F)
    tpl=x[start:start+round(.072*F)]
    tpl=tpl/np.dot(tpl,tpl)
    phase=start/F-dt*32
    for n in range(round((len(a)/F-zero)*8/dt)):
        k=round((phase+n*dt/8)*F)
        crop=x[k-3:k+len(tpl)+3]
        if len(crop)!=len(tpl)+6: break
        c=signal.correlate(crop,tpl,mode='valid')
        if c.max()>.65:
            ev.append(((k+c.argmax()-3)/F,'K',n,c.max()))
    return zero,dt,sorted(ev)

def tc(t):
    return (f'{t:.6f}',round(24*t),round(25*t),round(30*t),round(60*t))

def write(file,header,rows):
    with (D/file).open('w',newline='',encoding='utf8') as f:
        o=csv.writer(f)
        o.writerow(['time_sec','frame24','frame25','frame30','frame60',*header])
        o.writerows(rows)

def main():
    a=np.frombuffer(subprocess.check_output(['ffmpeg','-v','error','-i',str(AUDIO),'-map','0:a','-ac','1','-ar',str(F),'-f','f32le','-']),dtype='<f4')
    z,dt,ev=collect(a)
    print('音频时长',len(a)/F,'首拍',z,'周期',dt,'速度',60/dt)
    print('底鼓与军鼓',sum(e[1]=='K' for e in ev),sum(e[1]=='S' for e in ev))
    assert len(ev)==606
    write('hits.csv',['kind','beat0','bar0','in_bar0','template_gain'],
          [(*tc(t),ty,n/8,n//32,(n%32)/8,f'{float(v):.4f}') for t,ty,n,v in ev])
    write('grid.csv',['beat0','bar0','in_bar0','phrase0'],
          [(*tc(z+n*dt),n,n//4,n%4,n//16) for n in range(int((len(a)/F-z)/dt)+1)])
    cues=[
      (0,'背景声浮现'),(16,'和声叠入'),(32,'第一脚底鼓'),(33,'第一记军鼓'),(48,'碎拍加入'),
      (64,'合成器主句'),(80,'主句应答'),(96,'军鼓抽离，仅余底鼓和合成器'),(112,'碎拍恢复，军鼓仍未回归'),
      (128,'军鼓回归，和声铺开'),(144,'次句'),(160,'前段主句变奏'),(176,'变奏应答'),(191,'本段最后一记军鼓'),
      (192,'鼓组停，电子琶音留下'),(208,'碎鼓与低音弦响起'),(224,'底鼓军鼓回归，切分增多'),
      (240,'切分反复'),(256,'密集滚奏，每四小节有 63 次主鼓击打'),(272,'滚奏重复'),
      (288,'一脚底鼓落下，随后空两小节'),(296,'低音合成器与底鼓'),(304,'主鼓律动回归'),
      (320,'电子琶音插入'),(336,'前奏变奏'),(351.75,'低语前最后一记军鼓'),(352,'鼓组完全撤出'),
      (367,'微弱铃音上行'),(368,'日出第一线，高潮第一记底鼓，前一帧仍暗'),
      (369,'军鼓打开光芒'),(369.75,'底鼓副重音'),(370.5,'底鼓副重音'),(371,'军鼓'),(372,'下一小节首拍'),
      (376,'两小节收束'),(384,'第二个四小节'),(400,'八小节大句重复'),(416,'主句应答'),
      (432,'再叠加旋律，展开全景'),(448,'次句'),(464,'重复并增强'),(480,'最后四小节'),
      (495,'最后一记强军鼓'),(495.75,'末尾较弱短军鼓'),(496,'鼓组收尽，仅留持续和声'),
      (511,'片尾琶音渐入'),(512,'第一个明确音符，四音一组以 0.3158 秒间隔循环衰减')]
    write('cues.csv',['beat0','cue'],[(*tc(z+dt*n),n,name) for n,name in cues])
    write('bell.csv',['note_index','pitch_approx_hz'],
          [(*tc(z+dt*(512+i/8)),i,[378,451,565,759][i%4]) for i in range(88)])
    print('每列帧号均从 0 起算，K 表示底鼓，S 表示军鼓。拍网格仅作参考，实际触发以 hits.csv 为准。')
if __name__=='__main__':main()
