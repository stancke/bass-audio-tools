#!/usr/bin/env python3
"""Prévia esquemática a partir das coordenadas e cores do firmware.
Valores ilustrativos, não medições do equipamento. Requer Pillow."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import math

ROOT = Path(__file__).resolve().parent.parent / "docs/previews"
ROOT.mkdir(parents=True, exist_ok=True)
BLACK="#000000"; WHITE="#ffffff"; NAVY="#000080"; GREEN="#00ff00"; YELLOW="#ffff00"; ORANGE="#ffa500"; CYAN="#00ffff"; GRAY="#666666"; RED="#ff0000"; DARK="#202020"
S=3
mono="/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
sans="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
def font(size, path=mono):
 return ImageFont.truetype(path, size*S)
def paint(title, right=""):
 im=Image.new("RGB",(240*S,135*S),BLACK)
 d=ImageDraw.Draw(im)
 def rect(x,y,w,h,fill=None,outline=None,width=1): d.rectangle((x*S,y*S,(x+w-1)*S,(y+h-1)*S),fill=fill,outline=outline,width=width*S)
 def text(x,y,t,size=8,color=WHITE,anchor=None): d.text((x*S,y*S),t,font=font(size),fill=color,anchor=anchor)
 def line(x,y,x2,y2,color=GRAY,w=1): d.line((x*S,y*S,x2*S,y2*S),fill=color,width=w*S)
 def circle(x,y,r,color=WHITE,outline=None): d.ellipse(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),fill=color,outline=outline,width=S)
 rect(0,0,240,12,NAVY);text(3,1,title);text(237,1,right,anchor="rt");text(3,125,"h: ajuda  Esc: voltar",8,YELLOW)
 return im,rect,text,line,circle,d
screens=[]
def save(key,label,im):
 im.save(ROOT/(key+".png"));screens.append((label,im))
im,r,t,l,c,d=paint("Bass Audio Tools","1/11")
t(120,24,"A",31,anchor="mt");l(90,66,150,66);c(120,66,2,GREEN);t(120,88,"Afinador",16,anchor="mt");t(120,108,"Afinacao em cents",8,anchor="mt");r(0,124,240,11,BLACK);t(3,125,", / navegar Enter abrir h ajuda",8,YELLOW);save("00-home","Menu principal",im)
def tuner(mode,note,freq,dev,num):
 im,r,t,l,c,d=paint("Afinador",mode+" A4=440")
 px,py,R=120,122,100
 def p(rad,ct):
  a=math.radians(270+ct*1.4)
  return px+rad*math.cos(a),py+rad*math.sin(a)
 d.arc(((px-R)*S,(py-R)*S,(px+R)*S,(py+R)*S),200,340,fill=GRAY,width=S)
 for tick in range(-50,51,5):
  a=p(R,tick); b=p(R-(16 if tick==0 else 10 if tick%10==0 else 5),tick);l(*a,*b,GREEN if tick==0 else GRAY)
 for v in [-50,-25,25,50]:
  x,y=p(76,v);t(x,y-3,f"{v:+}",8,anchor="mt")
 a=p(38,dev);b=p(97,dev);l(*a,*b,GREEN if abs(dev)<=3 else YELLOW,2)
 t(120,88,note,23,GREEN if abs(dev)<=3 else WHITE,anchor="mt")
 t(2,100,f"{dev:+} c",12);t(238,104,f"{freq:.1f} Hz",8,anchor="rt")
 if num:t(238,114,f"corda {num}",8,anchor="rt")
 save("01-"+mode.lower().replace(".",""),"Afinador · "+mode,im)
tuner("SOLTA","E1",41.2,0,4);tuner("HARM.12","E2",82.4,0,4);tuner("CROMATICO","D2",73.6,4,None)
im,r,t,l,c,d=paint("Afinador 4 cordas","A4=440")
for i,(n,v) in enumerate(zip("EADG",[-2,4,0,-7])):
 x=i*60+30;r(x-14,58,29,5,"#005000")
 for k in range(-50,51,10):
  y=60-int(k*.72);l(x-14 if k==0 else x-6,y,x+14 if k==0 else x+6,y,GREEN if k==0 else GRAY)
 y=60-int(v*.72);r(x-12,y-2,25,5,GREEN if abs(v)<=3 else YELLOW);t(x,102,n,16,anchor="mt");t(x,118,f"{v:+}",8,anchor="mt")
save("02-quatro","Afinação simultânea",im)
im,r,t,l,c,d=paint("Metronomo","4/4");t(99,20,"120",42,anchor="mt");t(173,44,"BPM",14)
for i in range(4):r(10+i*55,78,49,16,ORANGE if i==0 else None,ORANGE if i==0 else GREEN)
t(10,102,"Tocando - Enter: parar",8,GREEN);save("03-metronomo","Metrônomo",im)
im,r,t,l,c,d=paint("BPM","AUTO");t(4,24,"124",40);c(210,44,16,GREEN);t(4,84,"ritmo");r(50,84,143,7,GREEN);r(50,84,150,7,None,GRAY);save("04-bpm","Detector de BPM",im)
def neck(arpejo):
 title="Arpejos" if arpejo else "Escalas"
 im,r,t,l,c,d=paint(title,"0-12" if arpejo else "Casas 0-12")
 t(4,16,"Am7" if arpejo else "A Pentatonica menor",18 if arpejo else 14,ORANGE)
 if arpejo:t(85,20,"A C E G",8,GREEN)
 pitches={9,0,4,7} if arpejo else {9,0,2,4,7}
 top=47 if arpejo else 46;gap=20 if arpejo else 22
 for st,(note,base) in enumerate(zip("EADG",[28,33,38,43])):
  y=top+(3-st)*gap;l(10,y,239,y);t(1,y-3,note,8,YELLOW)
  for f in range(13):
   x=16 if f==0 else 24+(f-1)*18+9
   if (base+f)%12 in pitches:c(x,y,4,ORANGE if (base+f)%12==9 else GREEN)
 for f in range(1,13):l(24+f*18-1,top,24+f*18-1,top+gap*3,DARK)
 for f in [0,3,5,7,9,12]:t(16 if f==0 else 24+(f-1)*18+9,top+gap*3+8,str(f),8,anchor="mt")
 save("05-arpejos" if arpejo else "06-escalas",title+" · baixo EADG",im)
neck(True);neck(False)
im,r,t,l,c,d=paint("Gravador","14800 MB livres");t(4,18,"PRONTO",24);r(4,48,95,8,GREEN);r(4,48,232,8,None,WHITE);t(4,66,"baixo-01  0:34",14);t(4,86,"1 de 3 gravacoes");t(4,100,"Enter: gravar  espaco: tocar");save("07-gravador","Gravador WAV",im)
im,r,t,l,c,d=paint("Oitavas","E");t(4,16,"E na CASA 12",16,YELLOW);t(4,34,"Pressione na 12a casa");t(4,50,"E +4.2 c",24,YELLOW);t(4,78,"Agudo: carrinho para TRAS")
for j,(n,dev) in enumerate(zip("EADG",["+4","OK","-","-"])):
 t(j*60+30,90,n,15,YELLOW,anchor="mt");t(j*60+30,107,dev,14,GREEN if dev=="OK" else WHITE,anchor="mt")
save("08-oitavas","Regulagem de oitavas",im)
im,r,t,l,c,d=paint("Espectro","16 barras 30 dB picos")
for i,h in enumerate([15,13,12,10,12,8,10,7,6,6,5,6,5,4,3,2]):
 for j in range(16):r(1+i*15,110-(j+1)*6+1,13,5,(RED if j>=14 else YELLOW if j>=10 else GREEN) if j<h else DARK)
for x,lab in zip([8,53,98,143,188,233],["37","120","380","1k","4k","13k"]):t(x,113,lab,7,anchor="mt")
save("09-espectro","Espectro",im)
im,r,t,l,c,d=paint("Decibelimetro","Z FAST");t(2,18," 73.2",35);t(152,18,"dBZ",15);t(152,38,"sem cal.",8,ORANGE);t(196,18,"00:42");r(4,63,232,14,None,WHITE)
for k in range(18):r(5+k*12,64,10,12,GREEN if k<8 else YELLOW if k<13 else RED)
for i,lab in enumerate(["Leq 67.2","Max 79.1","Min 48.8"]):t(i*80+2,92,lab,8,YELLOW)
t(2,105,"Conversa",14,GREEN);save("10-decibel","Decibelímetro",im)
im,r,t,l,c,d=paint("Teste de mic","PGA 24 dB");t(0,16,"-27.2 dBFS",16);r(0,34,158,6,GREEN);r(0,34,240,6,None,GRAY);l(0,72,240,72);pts=[(x*S,(72-18*math.sin(x*math.pi*2/193))*S) for x in range(240)];d.line(pts,fill=CYAN,width=S);t(0,104," 41.2 Hz E1 +0",16,GREEN);save("11-mic","Teste do microfone",im)
# Gallery, two sheets, readable on phone. Values explicitly illustrative.
for page,start in enumerate(range(0,len(screens),7),1):
 group=screens[start:start+7];w=1120;panelw=520;panelh=293;pad=24;h=135+math.ceil(len(group)/2)*345
 out=Image.new("RGB",(w,h),"#111827");d=ImageDraw.Draw(out)
 f1=ImageFont.truetype(sans,32);f2=ImageFont.truetype(sans,18);f3=ImageFont.truetype(sans,19)
 d.text((24,20),"BASS AUDIO TOOLS",font=f1,fill="#f9fafb")
 d.text((24,65),f"Cardputer ADV · Tela 240 × 135 · Prévias ilustrativas {page}/2",font=f2,fill="#9ca3af")
 for i,(label,im) in enumerate(group):
  x=24+(i%2)*552;y=110+(i//2)*345
  d.text((x,y),label,font=f3,fill="#e5e7eb")
  out.paste(im.resize((panelw,panelh),Image.Resampling.NEAREST),(x,y+32))
 out.save(ROOT/f"galeria-{page}.png")
