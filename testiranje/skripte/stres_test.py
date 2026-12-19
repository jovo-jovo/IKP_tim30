"""Stress test with perfmon counters (typeperf).

Phases: server idle -> 10 operators connect -> 50 RTUs send for <secs> -> all clients leave -> idle.
Usage: python stress.py <bin_dir> <server_dir> <out_dir> <secs> <rate> <rtus> <operators>
"""
import os
import subprocess
import sys
import time
import importlib.util

bin_dir, server_dir, out_dir = map(os.path.abspath, sys.argv[1:4])
secs, rate, rtus, ops_n = int(sys.argv[4]), sys.argv[5], sys.argv[6], int(sys.argv[7])
os.makedirs(out_dir, exist_ok=True)
here = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("press", os.path.join(here, "pritisni_taster.py"))
press = importlib.util.module_from_spec(spec)
spec.loader.exec_module(press)

exe = lambda n: os.path.join(bin_dir, n)
o = lambda n: open(os.path.join(out_dir, n), "w")

IDLE_BEFORE, IDLE_AFTER = 5, 10
samples = IDLE_BEFORE + 2 + secs + 8 + IDLE_AFTER
counters = [
    r"\Process(Server)\% Processor Time",
    r"\Process(Server)\Private Bytes",
    r"\Process(Server)\Working Set",
    r"\Process(Server)\Handle Count",
    r"\Process(Server)\Thread Count",
    r"\System\Context Switches/sec",
    r"\TCPv4\Segments/sec",
    r"\Processor(_Total)\% Processor Time",
]
open(os.path.join(out_dir, "brojaci.txt"), "w").write("\n".join(counters) + "\n")

server = subprocess.Popen([exe("Server.exe")], cwd=server_dir, stdout=o("server.txt"),
                          stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NEW_CONSOLE)
time.sleep(1.0)
perf = subprocess.Popen(["typeperf", "-cf", os.path.join(out_dir, "brojaci.txt"), "-si", "1",
                         "-sc", str(samples), "-f", "CSV", "-o", os.path.join(out_dir, "perfmon.csv"), "-y"],
                        stdout=o("typeperf.txt"), stderr=subprocess.STDOUT)
t0 = time.time()
marks = []
def mark(name):
    marks.append("%6.1f s  %s" % (time.time() - t0, name))

time.sleep(IDLE_BEFORE)
mark("operateri se povezuju")
ops = [subprocess.Popen([exe("Operater.exe"), "127.0.0.1", str(secs + 6)], stdout=o("op%02d.txt" % i),
                        stderr=subprocess.STDOUT) for i in range(ops_n)]
time.sleep(2)
mark("RTU-ovi pocinju slanje")
rtu = subprocess.Popen([exe("RtuSimulator.exe"), rtus, rate, str(secs), "20",
                        os.path.join(server_dir, "tacke.txt")], stdout=o("rtu.txt"), stderr=subprocess.STDOUT)
rtu.wait(timeout=secs + 60)
mark("RTU-ovi zavrsili")
for p in ops:
    p.wait(timeout=120)
mark("operateri odjavljeni")
perf.wait(timeout=samples + 60)
mark("kraj merenja")
print("press q", press.press_q(server.pid))
print("server exit", server.wait(timeout=60))
open(os.path.join(out_dir, "faze.txt"), "w").write("\n".join(marks) + "\n")
print("\n".join(marks))
