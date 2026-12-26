#!/usr/bin/env python3
"""Interactive shell on the phone over USB. Ctrl+] leaves; the phone keeps running."""
import os,select,subprocess,sys,termios,tty
here=os.path.dirname(os.path.abspath(__file__))
port=subprocess.run([sys.executable,here+"/tsh.py","port"],capture_output=True,text=True).stdout.strip()
if not port: sys.exit("Phone not found. Is it running the Linux image and plugged in?")
fd=os.open(port,os.O_RDWR|os.O_NOCTTY); tty.setraw(fd); old=termios.tcgetattr(0)
print("Connected. Press Ctrl+] to leave.")
try:
    tty.setraw(0); os.write(fd,b"\nstty sane; clear; . /etc/profile\n")
    while True:
        r,_,_=select.select([0,fd],[],[])
        if 0 in r:
            d=os.read(0,1024)
            if not d or b"\x1d" in d: break
            os.write(fd,d)
        if fd in r:
            d=os.read(fd,4096)
            if not d: break
            os.write(1,d)
except OSError: pass
finally:
    termios.tcsetattr(0,termios.TCSADRAIN,old); print("\nDisconnected.")
