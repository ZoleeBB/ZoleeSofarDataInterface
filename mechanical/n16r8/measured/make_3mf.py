"""Generate a Bambu multi-plate *geometry* project; no G-code, no firmware.
Requires OpenSCAD; Python standard library only. Validates closed oriented meshes.
"""
from pathlib import Path
import collections, json, math, re, subprocess, uuid, zipfile, xml.etree.ElementTree as ET
ROOT=Path(__file__).parent
C="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"
P="http://schemas.microsoft.com/3dmanufacturing/production/2015/06"
B="http://schemas.bambulab.com/package/2021"
ET.register_namespace("",C);ET.register_namespace("p",P)
Q=lambda n:f"{{{C}}}{n}"
U=lambda: str(uuid.uuid4())
IDENT="1 0 0 0 1 0 0 0 1 0 0 0"
# x,y coordinates on one 256x256 plate; front/window are one multipart object.
PARTS=[
 ([("back","Hatlap - ESP32 tartok",1)],33,104),
 ([("carrier","Belso keret - OLED tartok es LED arnyekolo",1)],91,104),
 ([("face","Elolap - gravirozas felfele",1),("lens","OLED ablak 1.2 mm",2),("led_lens","RGB ablak 1.2 mm",2)],149,104),
 ([("neck","USB nyak - PCB rogzitessel",1)],34,205),
 ([("collar","Hollandi 23.2 mm",1)],84,205)]
NAMES=["P1S - Gateway M1 - PETG / clear PETG"]
def xml(root): return ET.tostring(root, encoding="utf-8",xml_declaration=True)
def model():
 r=ET.Element(Q("model"),{"unit":"millimeter","requiredextensions":"p"})
 ET.SubElement(r,Q("metadata"),{"name":"Application"}).text="BambuStudio-02.09.02.65"
 ET.SubElement(r,Q("metadata"),{"name":"BambuStudio:3mfVersion"}).text="1"
 return r
def meta(parent,k,v):ET.SubElement(parent,"metadata",{"key":k,"value":str(v)})
def mesh(stl):
 # OpenSCAD default ASCII STL
 verts=[];idx={};faces=[]
 raw=re.findall(r"vertex\s+([-\d.eE+]+)\s+([-\d.eE+]+)\s+([-\d.eE+]+)",stl.read_text())
 assert len(raw)%3==0 and raw
 for i in range(0,len(raw),3):
  face=[]
  for x in raw[i:i+3]:
   p=tuple(round(float(a),6) for a in x)
   assert all(map(math.isfinite,p))
   if p not in idx:idx[p]=len(verts);verts.append(p)
   face.append(idx[p])
  assert len(set(face))==3,(stl,"degenerate triangle",face)
  faces.append(face)
 # Verify each undirected edge twice and opposite directions.
 edges=collections.Counter();directed=collections.Counter()
 for f in faces:
  for a,b in zip(f,f[1:]+f[:1]):edges[tuple(sorted((a,b)))]+=1;directed[a,b]+=1
 assert all(v==2 for v in edges.values()),(stl,"non-manifold",collections.Counter(edges.values()))
 assert all(directed[a,b]==directed[b,a] for a,b in edges),"inconsistent winding"
 # orient connectivity/volume
 adj=collections.defaultdict(set)
 for a,b in edges:adj[a].add(b);adj[b].add(a)
 todo={0};seen=set()
 while todo:
  a=todo.pop();seen.add(a);todo.update(adj[a]-seen)
 assert len(seen)==len(verts),(stl,"disconnected")
 lo=[min(p[i] for p in verts) for i in range(3)];hi=[max(p[i] for p in verts) for i in range(3)]
 vol=sum((a[0]*(b[1]*c[2]-b[2]*c[1])+a[1]*(b[2]*c[0]-b[0]*c[2])+a[2]*(b[0]*c[1]-b[1]*c[0]))/6 for a,b,c in ([verts[j] for j in f] for f in faces))
 assert vol>0
 print(stl.stem,len(verts),len(faces),"dimensions",[round(y-x,3) for x,y in zip(lo,hi)],"volume mm3",round(vol,1))
 return verts,faces,lo,hi
def transform(x,y,z):return f"1 0 0 0 1 0 0 0 1 {x:.6f} {y:.6f} {z:.6f}"
def build():
 target=ROOT/"Zolee_Sofar_Gateway_M1.3mf"
 main=model();ET.SubElement(main,Q("metadata"),{"name":"Title"}).text="Zolee Sofar Gateway - N16R8 measured enclosure M1"
 resources=ET.SubElement(main,Q("resources"));build=ET.SubElement(main,Q("build"),{f"{{{P}}}UUID":U()})
 settings=ET.Element("config");plates=[ET.SubElement(settings,"plate") for _ in NAMES]
 for i,p in enumerate(plates,1):
  meta(p,"plater_id",i);meta(p,"plater_name",NAMES[i-1]);meta(p,"locked","false");meta(p,"filament_map_mode","Auto For Flush")
 rels=ET.Element("Relationships",{"xmlns":"http://schemas.openxmlformats.org/package/2006/relationships"})
 with zipfile.ZipFile(target,"w",zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  occupied=[]
  for i,(members,x,y) in enumerate(PARTS,1):
   outer=100+i;obj=ET.SubElement(resources,Q("object"),{"id":str(outer),"type":"model",f"{{{P}}}UUID":U()});components=ET.SubElement(obj,Q("components"))
   o=ET.Element("object",{"id":str(outer)});settings.insert(i-1,o);meta(o,"name",members[0][1]);meta(o,"extruder",1)
   if members[0][0]=="face":
    for key,val in {"ironing_type":"topmost","ironing_spacing":"0.1","ironing_flow":"10%","ironing_speed":"20","top_shell_layers":"10","bottom_shell_layers":"10","sparse_infill_density":"100%","top_surface_pattern":"monotonic","bottom_surface_pattern":"monotonic"}.items():meta(o,key,val)
   allverts=[];total=0
   for j,(name,label,material) in enumerate(members,1):
    stl=ROOT/"meshes"/(name+".stl")
    if not stl.exists() or stl.stat().st_mtime<(ROOT/"enclosure.scad").stat().st_mtime:subprocess.run(["openscad","-o",str(stl),"-D",f'part="{name}"',str(ROOT/"enclosure.scad")],check=True)
    verts,faces,lo,hi=mesh(stl);allverts+=verts;total+=len(faces)
    inner=i*10+j;path=f"/3D/Objects/object_{inner}.model";child=model();rs=ET.SubElement(child,Q("resources"));ob=ET.SubElement(rs,Q("object"),{"id":str(inner),"type":"model",f"{{{P}}}UUID":U()})
    m=ET.SubElement(ob,Q("mesh"));vs=ET.SubElement(m,Q("vertices"));ts=ET.SubElement(m,Q("triangles"))
    for a,b,c in verts:ET.SubElement(vs,Q("vertex"),dict(x=str(a),y=str(b),z=str(c)))
    for a,b,c in faces:ET.SubElement(ts,Q("triangle"),dict(v1=str(a),v2=str(b),v3=str(c)))
    ET.SubElement(child,Q("build"));z.writestr(path[1:],xml(child))
    ET.SubElement(components,Q("component"),{f"{{{P}}}path":path,"objectid":str(inner),f"{{{P}}}UUID":U(),"transform":IDENT})
    ET.SubElement(rels,"Relationship",{"Target":path,"Id":f"rel-{inner}","Type":"http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"})
    p=ET.SubElement(o,"part",{"id":str(inner),"subtype":"normal_part","uuid":U()});meta(p,"name",label);meta(p,"extruder",material);meta(p,"matrix","1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1");ET.SubElement(p,"mesh_stat",{"face_count":str(len(faces)),"edges_fixed":"0","degenerate_facets":"0","facets_removed":"0","facets_reversed":"0","backwards_edges":"0"})
   ET.SubElement(o,"metadata",{"face_count":str(total)})
   lo=[min(p[k] for p in allverts) for k in range(3)];hi=[max(p[k] for p in allverts) for k in range(3)]
   x0=x-(lo[0]+hi[0])/2;y0=y-(lo[1]+hi[1])/2
   bounds=(lo[0]+x0,lo[1]+y0,hi[0]+x0,hi[1]+y0)
   assert min(bounds[:2])>0 and max(bounds[2:])<256
   for a,b,c,d in occupied:assert bounds[2]+3<a or c+3<bounds[0] or bounds[3]+3<b or d+3<bounds[1]
   occupied.append(bounds)
   ET.SubElement(build,Q("item"),{"objectid":str(outer),f"{{{P}}}UUID":U(),"transform":transform(x0,y0,-lo[2]),"printable":"1"})
   inst=ET.SubElement(plates[0],"model_instance");meta(inst,"object_id",outer);meta(inst,"instance_id",0);meta(inst,"identify_id",100+i)
  z.writestr("3D/3dmodel.model",xml(main));z.writestr("3D/_rels/3dmodel.model.rels",xml(rels));z.writestr("Metadata/model_settings.config",xml(settings))
  profile={"printer_model":"Bambu Lab P1S","printer_settings_id":"Bambu Lab P1S 0.2 nozzle","print_settings_id":"0.12mm Draft @BBL P1P 0.2 nozzle","filament_settings_id":["Generic PETG","Generic PETG"],"filament_type":["PETG","PETG"],"filament_colour":["#31363B","#E7F5FF"],"printable_area":["0x0","256x0","256x256","0x256"],"printable_height":"250","nozzle_diameter":["0.2"],"layer_height":"0.12","initial_layer_print_height":"0.12","wall_loops":"5","sparse_infill_density":"20%","top_shell_layers":"5","bottom_shell_layers":"5","enable_support":"0","ironing_type":"no ironing","ironing_spacing":"0.1","ironing_flow":"10%","ironing_speed":"20","enable_prime_tower":"1","prime_tower_width":"35","prime_tower_brim_width":"3"}

  z.writestr("Metadata/project_settings.config",json.dumps(profile,indent=2))
  z.writestr("[Content_Types].xml",'<?xml version="1.0"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/><Default Extension="config" ContentType="application/octet-stream"/></Types>')
  z.writestr("_rels/.rels",'<?xml version="1.0"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
 with zipfile.ZipFile(target) as z:
  assert z.testzip() is None
  for n in z.namelist():
   if n.endswith((".model",".rels",".xml")):ET.fromstring(z.read(n))
  p=ET.fromstring(z.read("Metadata/model_settings.config"));assert len(p.findall("plate"))==1
 print(target,target.stat().st_size,"bytes, 7 meshes / 5 objects / 1 plate")
if __name__=="__main__":
 (ROOT/"meshes").mkdir(exist_ok=True)
 build()
