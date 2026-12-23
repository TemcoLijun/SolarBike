"""Compare measured HIN/LIN with V62 TIM3 commands at the 40 tick cap."""
import csv
from pathlib import Path
root=Path(__file__).resolve().parents[3]/'captures'/'V61_four_logic'
def channel(n):
    with (root/f'ch{n}'/'waveform.csv').open() as f:
        return [float(r['voltage_v'])>1.6 for r in csv.DictReader(f)]
def pair(h,l):
    a,b=channel(h),channel(l)
    i=next(i for i in range(1,len(a)) if a[i] and not a[i-1])
    return a[i:i+352],b[i:i+352]
orig=pair(1,4)
old=pair(3,2)
new=([i*2%665<595 for i in range(352)],[i*2%665>=395 for i in range(352)])
s=['<svg xmlns="http://www.w3.org/2000/svg" width="1040" height="540" viewBox="0 0 1040 540"><rect width="1040" height="540" fill="#102033"/><g font-family="Microsoft YaHei, sans-serif" fill="#ecf4ff">']
def label(x,y,t,size=16):
    s.append(f'<text x="{x}" y="{y}" font-size="{size}">{t}</text>')
label(30,40,'U8 HIN / U9 LIN     输入上升沿对齐',24)
label(650,40,'橙色区间为两路同时高电平')
for t in range(18):
    x=160+t*48
    label(x-5,80,str(t),13)
    s.append(f'<path d="M{x} 90V480" stroke="#31465a"/>')
label(995,80,'µs')
for j,(name,(h,l)) in enumerate([('原版实测',orig),('V61 实测',old),('V62 指令模型',new)]):
    y=100+134*j
    label(12,y+50,name)
    for i,(a,b) in enumerate(zip(h,l)):
        if a and b:
            s.append(f'<rect x="{160+i*2.4}" y="{y}" width="2.5" height="100" fill="#844831"/>')
    for line,c,t in [(h,'#5fe6ce','HIN'),(l,'#ffcc61','LIN')]:
        label(116,y+27,t,14)
        path=f'M160 {y+35}'
        for i,v in enumerate(line):
            path+=f'V{y+(5 if v else 35)}H{160+(i+1)*2.4:.1f}'
        s.append(f'<path d="{path}" fill="none" stroke="{c}" stroke-width="2"/>')
        y+=55
label(30,517,'实测按 1.6V 判定高低，采样间隔 50ns。V62 为最大重叠指令的离线模拟，未上板。')
(root/'compare62.svg').write_text(''.join(s)+'</g></svg>',encoding='utf8')
