"""Prepare the local OTA directory. Serve only within the trusted LAN.
Key is 64 lowercase hex characters, same ASCII key configured on device.
Do not commit the key. Build number MUST match FW_BUILD in the image.
"""
import argparse, hashlib, hmac, os, re, pathlib, shutil, tempfile
p=argparse.ArgumentParser()
p.add_argument("firmware",type=pathlib.Path);p.add_argument("output",type=pathlib.Path);p.add_argument("--build",type=int,required=True)
a=p.parse_args()
key=os.environ.get("ZSDI_OTA_KEY","")
if not re.fullmatch(r"[a-f0-9]{64}",key):p.error("Set ZSDI_OTA_KEY to the configured key")
data=a.firmware.read_bytes()
if not 1<=a.build<=4294967295 or not 1024<=len(data)<=0x300000 or data[0]!=0xe9:p.error("bad build or image")
profiles=[p for p in ("xiao-esp32s3","n16r8") if f"ZSDI_HW_PROFILE={p};".encode() in data]
if len(profiles)!=1:p.error("image must contain exactly one known board profile")
if profiles[0]=="n16r8":a.output=a.output/"n16r8"
digest=hashlib.sha256(data).hexdigest()
payload=f"ZSDI1\n{a.build}\n{len(data)}\n{digest}\n".encode()
manifest=payload+hmac.new(key.encode(),payload,hashlib.sha256).hexdigest().encode()+b"\n"
a.output.mkdir(exist_ok=True,parents=True)
for name,content in [("firmware.bin",data),("manifest.txt",manifest)]:
 with tempfile.NamedTemporaryFile(dir=a.output,delete=False) as t:t.write(content);temp=t.name
 os.replace(temp,a.output/name)
print("Published",a.build,digest)
