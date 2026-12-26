#!/usr/bin/env python3
"""Send commands to the test init over USB serial. Usage: echo dmesg | tsh.py [timeout]
Commands: echo, cat F, ls D, put F TEXT, dmesg, r ADDR, w ADDR VALUE, run PROG, reboot"""
import glob,os,sys,termios,time,select
def port():
    for d in glob.glob("/sys/bus/usb/devices/*/serial"):
        if open(d).read().strip()=="S5280TEST":
            for t in glob.glob(os.path.dirname(d)+"/*:*/tty/ttyACM*"): return "/dev/"+os.path.basename(t)
p=port()
if not p: sys.exit("test system not on USB")
if len(sys.argv)>1 and sys.argv[1]=="port": print(p); sys.exit()
end=time.time()+float(sys.argv[1] if len(sys.argv)>1 else 15); fd=None
while fd is None:
    try: fd=os.open(p,os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
    except OSError:
        if time.time()>end: raise
        time.sleep(.3)
t=termios.tcgetattr(fd); t[0]=t[1]=t[3]=0; t[2]=termios.CS8|termios.CREAD|termios.CLOCAL; termios.tcsetattr(fd,termios.TCSANOW,t)
m="END%d"%os.getpid(); os.write(fd,b"\n"); time.sleep(.3); termios.tcflush(fd,termios.TCIFLUSH)
for l in ("echo B%s\n"%m+sys.stdin.read()+"\necho E%s\n"%m).splitlines(True):
    d=l.encode()
    while d:
        select.select([],[fd],[],5); d=d[os.write(fd,d):]
o=b""
while time.time()<end and b"E"+m.encode() not in o:
    if select.select([fd],[],[],.3)[0]:
        try: o+=os.read(fd,65536)
        except BlockingIOError: pass
        except OSError: break
s=o.decode(errors="replace"); print(s.split("B"+m,1)[-1].split("E"+m)[0].strip()); sys.exit(0 if "E"+m in s else 3)
