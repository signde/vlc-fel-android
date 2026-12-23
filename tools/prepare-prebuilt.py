#!/usr/bin/env python3
"""Prepare the Gazelle APK from the pinned upstream PoC and a built FEL library.

Requires Java, apktool 3.0.3 and patch. Output is unsigned; zipalign and sign it
with your private release key. Source-build equivalents live under vlc/.
"""
import argparse, hashlib, struct, subprocess, tempfile, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--base',type=Path,required=True)
p.add_argument('--library',type=Path,required=True)
p.add_argument('--apktool',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
a=p.parse_args()
if hashlib.sha256(a.base.read_bytes()).hexdigest()!='9bf7578ab9be9a088474be0e030c3a4b42d1ecbc13a81401b5672e08f2224f7a':
 p.error('Unsupported upstream APK; use VLC FEL v0.2.10-poc armeabi-v7a')
lib=a.library.read_bytes()
if lib[:5]!=b'\x7fELF\x01' or b'dvfel_module_blob_start' in lib:p.error('Expected ARM32 FEL library without an embedded kernel module')
with tempfile.TemporaryDirectory() as temp:
 t=Path(temp);decoded=t/'decoded';rebuilt=t/'rebuilt.apk'
 subprocess.run(['java','-jar',str(a.apktool.resolve()),'d','-f','-p',str(t/'framework'),str(a.base.resolve()),'-o',str(decoded)],check=True)
 subprocess.run(['patch','-p0','--batch','-i',str(ROOT/'tools/prebuilt-gazelle-audio.patch')],cwd=decoded,check=True)
 subprocess.run(['java','-jar',str(a.apktool.resolve()),'b',str(decoded),'-p',str(t/'framework'),'-o',str(rebuilt)],check=True)
 with zipfile.ZipFile(rebuilt) as z:dex=z.read('classes6.dex')
 with zipfile.ZipFile(a.base) as z:(t/'libvlc.so').write_bytes(z.read('lib/armeabi-v7a/libvlc.so'))
 subprocess.run(['python3',str(ROOT/'tools/patch-prebuilt-http-close.py'),str(t/'libvlc.so'),str(t/'libvlc-fixed.so')],check=True)
 replacements={'classes6.dex':dex,'lib/armeabi-v7a/libdvfelplay.so':lib,'lib/armeabi-v7a/libvlc.so':(t/'libvlc-fixed.so').read_bytes()}
 with zipfile.ZipFile(a.base) as src,zipfile.ZipFile(a.output,'w') as dest:
  # The pinned binary manifest contains a single typed integer with the
  # upstream versionCode. Preserve the upstream resource IDs.
  manifest=src.read('AndroidManifest.xml')
  old_code=struct.pack('<HBBI',8,0,0x10,13070130)
  new_code=struct.pack('<HBBI',8,0,0x10,13070133)
  if manifest.count(old_code)!=1:
   p.error('Expected one upstream versionCode in the pinned manifest')
  # In the pinned binary XML, string index 8 maps to android:debuggable.
  resources=8+struct.unpack_from('<I',manifest,12)[0]
  if struct.unpack_from('<I',manifest,resources+8+4*8)[0]!=0x0101000f:
   p.error('Unexpected debuggable attribute mapping')
  debug=struct.pack('<IIHBBI',8,0xffffffff,8,0,0x12,0xffffffff)
  if manifest.count(debug)!=1:
   p.error('Expected one debuggable flag in the pinned manifest')
  manifest=manifest.replace(debug,debug[:-4]+bytes(4))
  replacements['AndroidManifest.xml']=manifest.replace(old_code,new_code)
  for item in src.infolist():
   if item.filename.startswith('META-INF/') and (item.filename.endswith(('.SF','.RSA','.DSA','.EC')) or item.filename=='META-INF/MANIFEST.MF'):continue
   dest.writestr(item,replacements.get(item.filename,src.read(item.filename)))
print(a.output)
