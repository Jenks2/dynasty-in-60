# Builds glyphs.bin (signed distance fields of text) for make_broll.c. usage: python3 glyphs.py OUT
import sys,numpy as np,cv2
from PIL import Image,ImageDraw,ImageFont
import glob
F=[f for f in glob.glob('/usr/share/fonts/**/Montserrat-Italic*.ttf',recursive=True)] or glob.glob('/usr/share/fonts/**/Poppins-Bold.ttf',recursive=True)
N=512;out=[]
for t in ['5','4','3','2','1','ROOKIE','D60']:
    S=N*2;f=ImageFont.truetype(F[0],400)
    try:f.set_variation_by_axes([900])
    except Exception:pass
    b=f.getbbox(t);k=S*.8/max(b[2]-b[0],b[3]-b[1]);f=ImageFont.truetype(F[0],int(400*k))
    try:f.set_variation_by_axes([900])
    except Exception:pass
    im=Image.new('L',(S,S));ImageDraw.Draw(im).text((S/2,S/2),t,font=f,anchor='mm',fill=255)
    a=np.array(im);b=cv2.boundingRect(a);a=np.roll(a,(S//2-(b[1]+b[3]//2),S//2-(b[0]+b[2]//2)),(0,1))>127
    d=cv2.distanceTransform((~a).astype(np.uint8),cv2.DIST_L2,5)-cv2.distanceTransform(a.astype(np.uint8),cv2.DIST_L2,5)
    out.append(cv2.resize(d,(N,N),interpolation=cv2.INTER_AREA).astype(np.float32)/(S/2))
np.stack(out).tofile(sys.argv[1])
