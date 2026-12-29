"""Update the user-customized M3 3MF, preserving the other plates and parts.
Usage: python update_foil_3mf.py input.3mf output.3mf
Requires OpenSCAD, numpy, Pillow, lxml. Source: enclosure_foil.scad.
"""
import collections, json, math, re, sys, zipfile, subprocess, tempfile
from pathlib import Path
from lxml import etree as E
from copy import deepcopy
from io import BytesIO
import numpy as np
from PIL import Image, ImageDraw

C='http://schemas.microsoft.com/3dmanufacturing/core/2015/02'
P='http://schemas.microsoft.com/3dmanufacturing/production/2015/06'
q=lambda t:'{'+C+'}'+t
xml=lambda e:E.tostring(e,encoding='UTF-8',xml_declaration=True)
def meta(e,key):return e.find(f'metadata[@key="{key}"]')
def setmeta(e,k,v):
 m=meta(e,k)
 if m is None:m=E.SubElement(e,'metadata',key=k)
 m.set('value',str(v))

def stl(path):
 raw=re.findall(r'vertex\s+([-\d.eE]+)\s+([-\d.eE]+)\s+([-\d.eE]+)',path.read_text())
 vs=[]; fs=[]; idx={}
 assert raw and len(raw)%3==0
 for i in range(0,len(raw),3):
  f=[]
  for t in raw[i:i+3]:
   p=tuple(round(float(a),6) for a in t)
   if p not in idx:idx[p]=len(vs);vs.append(p)
   f.append(idx[p])
  assert len(set(f))==3
  fs.append(f)
 verify(vs,fs,path.stem)
 return np.array(vs),np.array(fs)
def verify(vs,fs,label):
 edges=collections.Counter();directed=collections.Counter()
 for f in fs:
  for a,b in zip(f,list(f[1:])+[f[0]]):
   edges[tuple(sorted((a,b)))]+=1;directed[a,b]+=1
 assert all(v==2 for v in edges.values()),(label,collections.Counter(edges.values()))
 assert all(directed[a,b]==directed[b,a] for a,b in edges)
 a=np.array(vs)[np.array(fs)]
 volume=np.einsum('ij,ij->i',a[:,0],np.cross(a[:,1],a[:,2])).sum()/6
 assert volume>0
 print(label,'faces',len(fs),'bounds',np.min(vs,0),np.max(vs,0),'volume',volume)
def setmesh(o,v,f):
 old=o.find(q('mesh'));o.remove(old);m=E.SubElement(o,q('mesh'))
 ve=E.SubElement(m,q('vertices'));tr=E.SubElement(m,q('triangles'))
 for a in v:E.SubElement(ve,q('vertex'),**dict(zip('xyz',(f'{x:.6f}' for x in a))))
 for a in f:E.SubElement(tr,q('triangle'),**dict(zip(('v1','v2','v3'),map(str,a))))
def getmesh(o):
 return (np.array([[float(v.get(k)) for k in 'xyz'] for v in o.iter(q('vertex'))]),
 np.array([[int(t.get(k)) for k in ('v1','v2','v3')] for t in o.iter(q('triangle'))]))
def render(meshes,size=512,inside=False,location=False):
 # Orthographic actual mesh preview, rendered using triangle depth sorting.
 W=H=size; scale=size/256 if location else size/145
 im=Image.new('RGBA',(W*2,H*2),(0,0,0,0));d=ImageDraw.Draw(im)
 faces=[]
 for v,f,col in meshes:
  # CAD z is outward. For interior plate preview mirror x as in Bambu.
  vv=v.copy()
  if inside:vv[:,0]*=-1;vv[:,2]*=-1
  if location:vv[:,:2]+=[119.025076-128,123.235113-128]
  xyz=vv[f]
  norm=np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0])
  for pts,n in zip(xyz,norm):
   if n[2]<=1e-10:continue
   depth=pts[:,2].mean();clr=col
   if inside:
    shade=.75+.25*abs(n[2])/np.linalg.norm(n)
    if col==(24,24,24):
     clr=tuple(round((28+(-depth+15)*5)*shade) for c in col)
    else:clr=tuple(round(c*shade) for c in col)
   faces.append((depth,[(W+2*scale*x,H-2*scale*y) for x,y,z in pts],clr))
 for _,poly,col in sorted(faces,key=lambda a:a[0]):d.polygon(poly,fill=(*col,255))
 im=im.resize((W,H),Image.Resampling.LANCZOS)
 b=BytesIO();im.save(b,format='PNG');return b.getvalue()
def main(inp,out):
 with zipfile.ZipFile(inp) as z: data={n:z.read(n) for n in z.namelist()}
 scad=Path(__file__).with_name('enclosure_foil.scad')
 if not scad.exists():scad=Path(__file__).with_name('enclosure.scad')
 with tempfile.TemporaryDirectory() as td:
  paths={k:Path(td)/(k+'.stl') for k in ('upper','upper_text')}
  for k,p in paths.items():
   subprocess.run(['openscad','-o',str(p),'-D',f'part="{k}"',str(scad)],check=True)
  vs,fs=stl(paths['upper']); vt,ft=stl(paths['upper_text'])
 assert np.allclose(vs.min(0),[-25,-62,0],atol=.00002) and np.allclose(vs.max(0),[25,62,15],atol=.00002)
 assert np.allclose([vt[:,2].min(),vt[:,2].max()],[14.5,15])
 root=E.fromstring(data['3D/3dmodel.model']);front=root.find('.//'+q('object')+'[@id="11"]')
 components=front.find(q('components'));comp=list(components)
 assert [c.get('objectid') for c in comp] in (['8','9','10','2','2','2','2'],['8','9','10'])
 # Main and white inlay centered exactly like original shell. LED geometry/transform untouched.
 comp[1].set('transform',comp[0].get('transform'))
 for c in comp[3:]:components.remove(c)
 front_file='3D/Objects/object_6.model';meshes=E.fromstring(data[front_file])
 o8=meshes.find('.//'+q('object')+'[@id="8"]');o9=meshes.find('.//'+q('object')+'[@id="9"]');o10=meshes.find('.//'+q('object')+'[@id="10"]')
 setmesh(o8,vs-[0,0,7.5],fs);setmesh(o9,vt-[0,0,7.5],ft)
 ledv,ledf=getmesh(o10);ledv+=np.array([4.34999996,-3,14.4])
 data[front_file]=xml(meshes)
 root.find(q('metadata')+'[@name="Title"]').text='Zolee Sofar Gateway M3 - foil window and white inlay'
 data['3D/3dmodel.model']=xml(root)
 cfg=E.fromstring(data['Metadata/model_settings.config']);obj=cfg.find('object[@id="11"]')
 setmeta(obj,'name','Előlap – fóliafészek, fehér felirat')
 ps=obj.findall('part');assert [p.get('id') for p in ps] in (['8','9','10','2','2','2','2'],['8','9','10'])
 for p in ps[3:]:obj.remove(p)
 # Rebuild text part from shell metadata, preserving part ID and UUID.
 for e in list(ps[1]):ps[1].remove(e)
 for e in ps[0]:
  if e.tag=='metadata':ps[1].append(deepcopy(e))
 setmeta(ps[1],'name','Zolee Sofar Gateway – fehér felirat');setmeta(ps[1],'extruder',2)
 setmeta(ps[1],'source_volume_id',1)
 setmeta(ps[1],'sparse_infill_density','100%')
 setmeta(ps[1],'wall_loops',1)
 setmeta(ps[2],'extruder',3);setmeta(ps[2],'name','RGB ablak – átlátszó PETG')
 def stats(p,n):
  m=p.find('mesh_stat')
  if m is None:m=E.SubElement(p,'mesh_stat',edges_fixed='0',degenerate_facets='0',facets_removed='0',facets_reversed='0',backwards_edges='0')
  m.set('face_count',str(n))
 stats(ps[0],len(fs));stats(ps[1],len(ft));obj.find('metadata[@face_count]').set('face_count',str(len(fs)+len(ft)+len(ledf)))
 setmeta(ps[0],'name','Felső héj – fóliafészek és megerősített fülek')
 # Preserve 0.24 process for other objects; use fine detail only on front.
 setmeta(obj,'layer_height','0.16')
 for pl in cfg.findall('plate'):
  setmeta(pl,'filament_maps','1 1 1');setmeta(pl,'filament_volume_maps','0 0 0')
 for a in cfg.findall('assemble/assemble_item[@object_id="11"]'):
  vid=a.get('volume_id')
  if vid is not None and int(vid)>=3:a.getparent().remove(a)
  elif vid=='1':
   a.set('transform',cfg.find('assemble/assemble_item[@object_id="11"][@volume_id="0"]').get('transform'))
 # White inlay has the same local origin as the shell; LED unchanged.
 data['Metadata/model_settings.config']=xml(cfg)
 p=json.loads(data['Metadata/project_settings.config'])
 if len(p['filament_colour'])==2:
  # Per-filament options; do not extend printer axes/process speed variant arrays.
  other_prefix=('activate_air_','additional_cooling_','additional_fan_','chamber_temperatures','close_','complete_print_','cool_plate_','default_filament_colour','during_print_','effect_plate_','eng_plate_','enable_pressure_','fan_','first_x_layer_','full_fan_','hot_plate_','hotend_','no_slow_down_','nozzle_flush_','nozzle_temperature','optional_cooling_','optional_fan_','overhang_fan_','overhang_threshold_','pre_start_fan_','pressure_advance','reduce_fan_','required_nozzle_HRC','slow_down_','supertack_plate_','temperature_vitrification','textured_plate_','top_solid_infill_flow_ratio')
  for k,v in list(p.items()):
   if isinstance(v,list) and len(v)==2 and (k.startswith('filament_') or k.startswith(other_prefix)):
    p[k]=v+[v[1]]
  p['filament_colour'][2]='#D8F4F7';p['filament_multi_colour'][2]='#D8F4F7';p['filament_self_index'][2]='3'
  p['filament_max_volumetric_speed'][2]='3'
  p['filament_map']=['1','1','1'];p['filament_volume_map']=['0','0','0']
  p['extruder_ams_count'].append(p['extruder_ams_count'][1])
  for i,entry in enumerate(p['filament_dev_value_count']):
   name,cnt=entry.split(':');counts=list(map(int,cnt.split(',')))
   if len(p[name])==sum(counts):p[name]+=p[name][-counts[-1]:]
   p['filament_dev_value_count'][i]=name+':'+cnt+','+str(counts[-1])
  p['flush_volumes_matrix']=['0','632','650','180','0','350','180','250','0']
  p['flush_volumes_vector']+=p['flush_volumes_vector'][-4:]
  p['different_settings_to_system'].append('')
 data['Metadata/project_settings.config']=json.dumps(p,ensure_ascii=False,indent=2).encode()
 # Stale sliced bounding box metadata and preview images for front only.
 preview=[(vs,fs,(24,24,24)),(vt,ft,(250,250,250)),(ledv,ledf,(190,222,228))]
 for n,size in [('plate_1',512),('plate_1_small',128),('plate_no_light_1',512),('top_1',512),('pick_1',512)]:
  data['Metadata/'+n+'.png']=render(preview,size,inside=(n in ('top_1','pick_1')),location=True)
 # Plate JSON is advisory, set new palette and clear estimated print time.
 pl=json.loads(data['Metadata/plate_1.json']);pl['filament_colors']=[];pl['filament_ids']=[];pl['first_layer_time']=0
 data['Metadata/plate_1.json']=json.dumps(pl,separators=(',',':')).encode()
 with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for n,b in data.items():z.writestr(n,b)
 with zipfile.ZipFile(out) as z,zipfile.ZipFile(inp) as old:
  assert z.testzip() is None
  for n in ('3D/Objects/object_1.model','3D/Objects/object_3.model','3D/Objects/object_4.model'):
   assert z.read(n)==old.read(n)
  oldr=E.fromstring(old.read('3D/3dmodel.model'))
  for oid in ['3','5','7']:
   assert E.tostring(root.find('.//'+q('object')+f'[@id="{oid}"]'))==E.tostring(oldr.find('.//'+q('object')+f'[@id="{oid}"]'))
  assert E.tostring(root.find(q('build')))==E.tostring(oldr.find(q('build')))
  assert E.tostring(o10)==E.tostring(E.fromstring(old.read(front_file)).find('.//'+q('object')+'[@id="10"]'))
 print('Saved',out,Path(out).stat().st_size)
 Path(out).with_suffix('.front.png').write_bytes(render(preview,700))
 Path(out).with_suffix('.inside.png').write_bytes(render(preview,700,inside=True))
if __name__=='__main__':main(*sys.argv[1:])
