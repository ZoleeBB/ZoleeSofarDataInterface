"""Generate verified-mesh previews (not an artist's concept). Python + numpy/Pillow."""
from pathlib import Path
import math,re
import numpy as np
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).parent
CACHE={}
def mesh(name):
    if name not in CACHE:
        xyz=re.findall(r"vertex\s+([-\d.eE+]+)\s+([-\d.eE+]+)\s+([-\d.eE+]+)",(ROOT/"meshes"/(name+".stl")).read_text())
        CACHE[name]=np.array(xyz,dtype=float).reshape(-1,3,3)
    return CACHE[name].copy()
def cuboid(lo,hi):
    lo=np.array(lo);hi=np.array(hi)
    v=np.array([[lo[0],lo[1],lo[2]],[hi[0],lo[1],lo[2]],[hi[0],hi[1],lo[2]],[lo[0],hi[1],lo[2]],[lo[0],lo[1],hi[2]],[hi[0],lo[1],hi[2]],[hi[0],hi[1],hi[2]],[lo[0],hi[1],hi[2]]])
    f=[[0,2,1],[0,3,2],[4,5,6],[4,6,7],[0,1,5],[0,5,4],[1,2,6],[1,6,5],[2,3,7],[2,7,6],[3,0,4],[3,4,7]]
    return v[np.array(f)]
def move(t,shift=(0,0,0),mode=None):
    if mode=="carrier":t=t*np.array([-1,1,-1])
    if mode=="neck":t=t[:,:,[0,2,1]]*np.array([1,1,-1])
    if mode=="collar":t=t[:,:,[0,2,1]]*np.array([1,-1,1])
    return t+np.array(shift)
dark=(66,76,85); base=(59,71,81); mid=(90,100,109); clear=(167,217,234); pcb=(53,137,107); metal=(174,183,187)
def encode(t,c):return(t,np.array(c))
def render(parts,eye,w,h,pad=30):
    eye=np.array(eye,dtype=float);eye/=np.linalg.norm(eye)
    # Keep +Y roughly upward in the view.
    right=np.cross([0,1,0],eye);right/=np.linalg.norm(right)
    up=np.cross(eye,right)
    basis=np.stack([right,up,eye],axis=1)
    ps=[(t@basis,c,t) for t,c in parts]
    xy=np.concatenate([q[:,:,:2].reshape(-1,2) for q,c,t in ps])
    lo=xy.min(axis=0);hi=xy.max(axis=0)
    scale=min((w-2*pad)/(hi[0]-lo[0]),(h-2*pad)/(hi[1]-lo[1]))
    ctr=(lo+hi)/2
    img=np.full((h,w,3),(242,245,247),dtype=np.uint8)
    zbuf=np.full((h,w),-1e9)
    light=np.array([-0.5,-0.65,1.3]);light/=np.linalg.norm(light)
    for q,c,t in ps:
        n=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
        lens=np.linalg.norm(n,axis=1)
        n=n/np.maximum(lens[:,None],1e-10)
        shade=.62+.38*np.maximum(n@light,0)
        shade+=.07*np.maximum(n@eye,0)
        ccs=np.clip(shade[:,None]*c,0,255).astype('uint8')
        q=q.copy()
        q[:,:,0]=(q[:,:,0]-ctr[0])*scale+w/2
        q[:,:,1]=-(q[:,:,1]-ctr[1])*scale+h/2
        for tri,col in zip(q,ccs):
            x0=max(0,int(np.floor(tri[:,0].min())));x1=min(w,int(np.ceil(tri[:,0].max()))+1)
            y0=max(0,int(np.floor(tri[:,1].min())));y1=min(h,int(np.ceil(tri[:,1].max()))+1)
            if x1<=x0 or y1<=y0:continue
            a,b,d=tri
            den=(b[1]-d[1])*(a[0]-d[0])+(d[0]-b[0])*(a[1]-d[1])
            if abs(den)<1e-10:continue
            yy,xx=np.ogrid[y0:y1,x0:x1];xx=xx+.5;yy=yy+.5
            l=((b[1]-d[1])*(xx-d[0])+(d[0]-b[0])*(yy-d[1]))/den
            m=((d[1]-a[1])*(xx-d[0])+(a[0]-d[0])*(yy-d[1]))/den
            k=1-l-m;z=l*a[2]+m*b[2]+k*d[2]
            zz=zbuf[y0:y1,x0:x1]; ii=img[y0:y1,x0:x1]
            mask=(l>=-1e-6)&(m>=-1e-6)&(k>=-1e-6)&(z>zz)
            zz[mask]=z[mask];ii[mask]=col
    return Image.fromarray(img)
def assemble(explode=0,with_boards=False):
    p=[encode(mesh("back"),base),encode(move(mesh("carrier"),(0,0,28.8+explode),mode="carrier"),mid),
       encode(move(mesh("face"),(0,0,28.8+explode*2)),dark),encode(move(mesh("lens"),(0,0,28.8+explode*2)),clear),encode(move(mesh("led_lens"),(0,0,28.8+explode*2)),clear),
       encode(move(mesh("neck"),(0,57.6,15),mode="neck"),mid),encode(move(mesh("collar"),(0,76.2,15),mode="collar"),dark),
       encode(cuboid([-6,67.5,12.8],[6,86.2,17.2]),metal)]
    if with_boards:
        p+= [encode(cuboid([-13.35,-41.7,4.4],[13.35,15.5,6]),pcb),
             encode(cuboid([-9.7,-48.5,6],[9.7,-41.7,7.3]),dark),
             encode(cuboid([-9.7,-41.7,6],[9.7,-19,9.1]),metal),
             encode(cuboid([1.85,-5.5,6],[6.85,-.5,7.7]),(230,216,148)),
             encode(cuboid([-12.35,15.5,4.4],[-1.35,39.5,11.2]),dark),
             encode(cuboid([-7.55,55.4,12.2],[7.55,70.2,13.7]),pcb)]
    return p
def draw():
    canvas=Image.new("RGB",(1500,1000),(242,245,247))
    d=ImageDraw.Draw(canvas)
    font="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"; bold="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    title=ImageFont.truetype(bold,28);sub=ImageFont.truetype(font,19);small=ImageFont.truetype(font,16)
    d.text((40,26),"ZOLEE SOFAR GATEWAY  /  M1",font=title,fill=(32,44,55))
    d.text((40,62),"50 × 124 × 30 mm • N16R8 • OLED + RGB • 4 × 4,5 × 20 mm",font=sub,fill=(75,88,98))
    # Three views, assembled, exploded and parts in actual printing positions.
    canvas.paste(render(assemble(),(.4,-.48,1),440,750,25),(12,115))
    # exploded camera side view makes plate separation visible
    canvas.paste(render(assemble(19,True),(.78,-.32,.56),520,750,26),(455,115))
    ps=[]
    for name,x,y,c in [("back",33,104,base),("carrier",91,104,mid),("face",149,104,dark),("lens",149,104,clear),("led_lens",149,104,clear),("neck",34,205,mid),("collar",84,205,dark)]:
        ps.append(encode(move(mesh(name),(x,y,0)),c))
    ps.append(encode(cuboid([0,0,-1.2],[256,256,-.8]),(212,222,228)))
    canvas.paste(render(ps,(.12,-.16,1),510,600,12),(990,160))
    d.text((55,885),"Összeszerelt ház",font=title,fill=(32,44,55))
    d.text((55,924),"10 mm-es USB-túlnyúlás a hollandin",font=small,fill=(75,88,98))
    d.text((490,885),"Robbantott CAD-nézet",font=title,fill=(32,44,55))
    d.text((490,924),"Hátlap • belső keret • sík előlap",font=small,fill=(75,88,98))
    d.text((1010,885),"P1S – egy tálca",font=title,fill=(32,44,55))
    d.text((1010,924),"5 objektum, 7 háló, 2 filament",font=small,fill=(75,88,98))
    canvas.save(ROOT/"preview.jpg",quality=92)
if __name__=="__main__":draw()
