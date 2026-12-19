import ctypes
from ctypes import wintypes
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


