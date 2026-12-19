"""End-to-end run: server + 50 RTUs + operators, then graceful server shutdown via console key 'q'.

Usage: python e2e.py <bin_dir> <server_dir> <out_dir> [rtu_count] [rate] [seconds] [quiet_ops]
"""
import ctypes
import os
import subprocess
import sys
import time
from ctypes import wintypes

bin_dir, server_dir, out_dir = map(os.path.abspath, sys.argv[1:4])
rtus = sys.argv[4] if len(sys.argv) > 4 else "50"
rate = sys.argv[5] if len(sys.argv) > 5 else "10000"
secs = int(sys.argv[6]) if len(sys.argv) > 6 else 5
quiet_ops = int(sys.argv[7]) if len(sys.argv) > 7 else 2
os.makedirs(out_dir, exist_ok=True)

k32 = ctypes.WinDLL("kernel32", use_last_error=True)


class KEY_EVENT_RECORD(ctypes.Structure):
    _fields_ = [("bKeyDown", wintypes.BOOL), ("wRepeatCount", wintypes.WORD),
                ("wVirtualKeyCode", wintypes.WORD), ("wVirtualScanCode", wintypes.WORD),
                ("uChar", wintypes.WCHAR), ("dwControlKeyState", wintypes.DWORD)]


class INPUT_RECORD(ctypes.Structure):
    _fields_ = [("EventType", wintypes.WORD), ("_pad", wintypes.WORD), ("Event", KEY_EVENT_RECORD)]


def press_q(pid):
    k32.FreeConsole()
    if not k32.AttachConsole(pid):
        raise OSError("AttachConsole failed %d" % ctypes.get_last_error())
    k32.CreateFileW.restype = wintypes.HANDLE
    h = k32.CreateFileW("CONIN$", 0xC0000000, 3, None, 3, 0, None)
    recs = (INPUT_RECORD * 2)()
    for i, down in enumerate((True, False)):
        recs[i].EventType = 1
        recs[i].Event.bKeyDown = down
        recs[i].Event.wRepeatCount = 1
        recs[i].Event.wVirtualKeyCode = 0x51
        recs[i].Event.uChar = "q"
    n = wintypes.DWORD()
    ok = k32.WriteConsoleInputW(wintypes.HANDLE(h), recs, 2, ctypes.byref(n))
    k32.CloseHandle(wintypes.HANDLE(h))
    k32.FreeConsole()
    return ok


def out(name):
    return open(os.path.join(out_dir, name), "w")


exe = lambda n: os.path.join(bin_dir, n)
server = subprocess.Popen([exe("Server.exe")], cwd=server_dir, stdout=out("server.txt"),
                          stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NEW_CONSOLE)
time.sleep(1.0)

ops = []
for i in range(quiet_ops):
    ops.append(subprocess.Popen([exe("Operater.exe"), "127.0.0.1", str(secs + 3)],
                                stdout=out("op%d.txt" % i), stderr=subprocess.STDOUT))
inter = subprocess.Popen([exe("Operater.exe")], stdin=subprocess.PIPE, stdout=out("op_inter.txt"),
                         stderr=subprocess.STDOUT, text=True)
time.sleep(0.5)

rtu = subprocess.Popen([exe("RtuSimulator.exe"), rtus, rate, str(secs), "20",
                        os.path.join(server_dir, "tacke.txt")], stdout=out("rtu.txt"), stderr=subprocess.STDOUT)

time.sleep(secs / 2)
inter.stdin.write("get\n"); inter.stdin.flush()
for a in (1, 2, 3, 4, 5):
    inter.stdin.write("ack %d\n" % a); inter.stdin.flush()
time.sleep(0.5)
inter.stdin.write("get\n"); inter.stdin.flush()

rtu.wait(timeout=secs + 30)
for p in ops:
    p.wait(timeout=60)
inter.stdin.write("kraj\n"); inter.stdin.flush()
inter.wait(timeout=30)

# server keeps running; a fresh operator must receive the current list
late = subprocess.Popen([exe("Operater.exe")], stdin=subprocess.PIPE, stdout=out("op_late.txt"),
                        stderr=subprocess.STDOUT, text=True)
time.sleep(1.0)
late_open = late  # left connected on purpose: server shutdown must close it
time.sleep(1.0)
print("press q ->", press_q(server.pid))
code = server.wait(timeout=30)
late.stdin.write("\n"); late.stdin.flush(); late.wait(timeout=30)
print("server exit", code, "late operator exit", late.returncode)
