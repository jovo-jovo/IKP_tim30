"""Repeated connect/load/disconnect cycles on one server: handles, threads and memory must not grow.

Usage: python ciklusi.py <bin_dir> <server_dir> <out_dir> <cycles>
"""
import os
import subprocess
import sys
import time
import importlib.util

bin_dir, server_dir, out_dir = map(os.path.abspath, sys.argv[1:4])
cycles = int(sys.argv[4])
os.makedirs(out_dir, exist_ok=True)
here = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("press", os.path.join(here, "pritisni_taster.py"))
press = importlib.util.module_from_spec(spec)
spec.loader.exec_module(press)
exe = lambda n: os.path.join(bin_dir, n)
o = lambda n: open(os.path.join(out_dir, n), "w")

LOAD, IDLE = 5, 8
samples = IDLE + cycles * (LOAD + 4 + IDLE) + 4
counters = [r"\Process(Server)\Handle Count", r"\Process(Server)\Thread Count",
            r"\Process(Server)\Private Bytes"]
open(os.path.join(out_dir, "brojaci.txt"), "w").write("\n".join(counters) + "\n")

server = subprocess.Popen([exe("Server.exe")], cwd=server_dir, stdout=o("server.txt"),
                          stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NEW_CONSOLE)
time.sleep(1.0)
perf = subprocess.Popen(["typeperf", "-cf", os.path.join(out_dir, "brojaci.txt"), "-si", "1",
                         "-sc", str(samples), "-f", "CSV", "-o", os.path.join(out_dir, "ciklusi.csv"), "-y"],
                        stdout=o("typeperf.txt"), stderr=subprocess.STDOUT)
t0 = time.time()
marks = []
time.sleep(IDLE)
for c in range(cycles):
    marks.append("%6.1f s  ciklus %d pocinje" % (time.time() - t0, c + 1))
    ops = [subprocess.Popen([exe("Operater.exe"), "127.0.0.1", str(LOAD + 2)], stdout=o("c%d_op%02d.txt" % (c, i)),
                            stderr=subprocess.STDOUT) for i in range(10)]
    time.sleep(0.5)
    rtu = subprocess.Popen([exe("RtuSimulator.exe"), "50", "10000", str(LOAD), "20",
                            os.path.join(server_dir, "tacke.txt")], stdout=o("c%d_rtu.txt" % c), stderr=subprocess.STDOUT)
    rtu.wait(timeout=60)
    for p in ops:
        p.wait(timeout=60)
    marks.append("%6.1f s  ciklus %d gotov, svi klijenti odjavljeni" % (time.time() - t0, c + 1))
    time.sleep(IDLE)
perf.wait(timeout=samples + 60)
print("press q", press.press_q(server.pid))
print("server exit", server.wait(timeout=60))
open(os.path.join(out_dir, "faze.txt"), "w").write("\n".join(marks) + "\n")
print("\n".join(marks))
