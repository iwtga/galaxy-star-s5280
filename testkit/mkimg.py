#!/usr/bin/env python3
"""Pack a kernel Image and a static init into a GT-S5280 recovery image. Usage: mkimg.py Image init out.img"""
import gzip,struct,sys
kernel,init,out=(sys.argv+[None]*4)[1:4]
if not out: sys.exit(__doc__)
cpio=bytearray(); ino=0
def add(name,mode,data=b"",major=0,minor=0):
    global ino; ino+=1; n=name.encode()+b"\0"
    cpio.extend(b"070701"+b"".join(b"%08X"%v for v in (ino,mode,0,0,1,0,len(data),0,0,major,minor,len(n),0))+n)
    cpio.extend(b"\0"*(-len(cpio)%4)); cpio.extend(data); cpio.extend(b"\0"*(-len(cpio)%4))
for d in ("dev","proc","sys","tmp"): add(d,0o40755)
add("dev/console",0o20600,b"",5,1); add("dev/null",0o20666,b"",1,3)
add("init",0o100755,open(init,"rb").read()); add("TRAILER!!!",0)
r=gzip.compress(bytes(cpio),9,mtime=0); k=open(kernel,"rb").read(); pad=lambda b:b+b"\0"*(-len(b)%2048)
# The bootloader ignores the command line stored here and passes its own.
h=struct.pack("<8s10I16s512s32s",b"ANDROID!",len(k),0x8000,len(r),0x1000000,0,0xF00000,0x100,2048,0,0,b"",b"",b"")
img=pad(h)+pad(k)+pad(r)
if len(img)>10485760: sys.exit("image does not fit the 10 MiB RECOVERY partition")
open(out,"wb").write(img); print(out,len(img),"bytes")
