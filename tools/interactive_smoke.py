"""Guarded interactive smoke test for the Release Win32 demo.

Run from the repo root after building Release on a desktop with at least
1920x1080 physical pixels: python tools/interactive_smoke.py

The demo window is temporarily placed topmost at the top-left of the primary
screen. Before every synthetic click the script verifies that the window under
the target screen point is the demo itself; before key events it verifies that
the demo is the foreground window. No input is sent if those checks fail.
Results are checked by reading the preset file the demo writes.
"""
import ctypes
import ctypes.wintypes as wt
import json
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "Release" / "aegis_demo.exe"
CONFIG_DIR = ROOT / ".superpowers" / "interactive-smoke-config"
if CONFIG_DIR.exists():
    shutil.rmtree(CONFIG_DIR)

user32 = ctypes.windll.user32
user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
WNDENUMPROC = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
HWND_TOPMOST = wt.HWND(-1)
SWP_NOSIZE = 0x0001
SWP_SHOWWINDOW = 0x0040
WM_CLOSE = 0x0010


def find_window(pid):
    found = []

    def callback(hwnd, lparam):
        proc_id = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(proc_id))
        if proc_id.value == pid and user32.IsWindowVisible(hwnd):
            buf = ctypes.create_unicode_buffer(256)
            user32.GetWindowTextW(hwnd, buf, 256)
            if "Aegis ImGui Template" in buf.value:
                found.append(hwnd)
        return True

    user32.EnumWindows(WNDENUMPROC(callback), 0)
    return found[0] if found else None


def client_geometry(hwnd):
    rect = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(rect))
    pt = wt.POINT(0, 0)
    user32.ClientToScreen(hwnd, ctypes.byref(pt))
    return (pt.x, pt.y, rect.right - rect.left, rect.bottom - rect.top)


def target_is_demo(hwnd, sx, sy):
    pt = wt.POINT(int(sx), int(sy))
    under = user32.WindowFromPoint(pt)
    return under == hwnd or bool(user32.IsChild(hwnd, under))


def click(origin, hwnd, x, y):
    sx, sy = int(origin[0] + x), int(origin[1] + y)
    if not target_is_demo(hwnd, sx, sy):
        print(f"SKIP click at client ({x},{y}): another window is on top at screen ({sx},{sy})")
        return False
    user32.SetCursorPos(sx, sy)
    time.sleep(0.08)
    user32.mouse_event(0x0001, 1, 0, 0, 0)
    time.sleep(0.03)
    user32.SetCursorPos(sx, sy)
    time.sleep(0.10)
    user32.mouse_event(0x0002, 0, 0, 0, 0)
    time.sleep(0.06)
    user32.mouse_event(0x0004, 0, 0, 0, 0)
    time.sleep(0.22)
    return True


def key(hwnd, vk):
    if user32.GetForegroundWindow() != hwnd:
        print("SKIP key: demo window is not foreground")
        return False
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.07)
    user32.keybd_event(vk, 0, 2, 0)
    time.sleep(0.28)
    return True


def read_config():
    path = CONFIG_DIR / "aegis-demo.json"
    if not path.exists():
        return None
    return json.loads(path.read_text(encoding="utf-8"))


def main():
    if not EXE.exists():
        print(f"FAIL: missing {EXE}; build Release first")
        return 1
    proc = subprocess.Popen(
        [str(EXE), "--size", "1280x1024", "--ui-scale", "1.0", "--config-dir", str(CONFIG_DIR)],
        cwd=str(ROOT),
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        hwnd = None
        for _ in range(40):
            time.sleep(0.15)
            hwnd = find_window(proc.pid)
            if hwnd:
                break
        if not hwnd:
            print("FAIL: window not found")
            return 1
        time.sleep(0.8)

        user32.SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW)
        user32.SetForegroundWindow(hwnd)
        time.sleep(0.4)

        outer = wt.RECT()
        user32.GetWindowRect(hwnd, ctypes.byref(outer))
        x, y, cw, ch = client_geometry(hwnd)
        extra_w = (outer.right - outer.left) - cw
        extra_h = (outer.bottom - outer.top) - ch
        screen_w = user32.GetSystemMetrics(0)
        screen_h = user32.GetSystemMetrics(1)
        print("client", (cw, ch), "extra", (extra_w, extra_h), "origin", (x, y), "screen", (screen_w, screen_h))
        if (cw, ch) != (1280, 1024) or (x + cw > screen_w) or (y + ch > screen_h):
            print("FAIL: unexpected client size or off-screen window")
            return 1

        origin = (x, y)
        if not click(origin, hwnd, 700, 333):  # neutral header area to focus the window
            print("FAIL: could not focus the demo window; aborting before sending input")
            return 1
        time.sleep(0.2)
        print("foreground:", user32.GetForegroundWindow() == hwnd)

        # 1) Edit state: toggle aimbot off, set FOV at track midpoint, switch to Misc and turn Stream Proof off.
        for px, py in [(700, 407), (736, 535), (400.5, 443.5), (736, 457), (400.5, 481.5), (692, 397)]:
            if not click(origin, hwnd, px, py):
                print("FAIL: click blocked at", (px, py))
                return 1
        time.sleep(0.4)
        saved = read_config()
        if saved is None:
            print("FAIL: Save Preset did not create the preset file")
            return 1
        csgo = saved["profiles"]["csgo"]
        print("saved:", {"aimbot": csgo["aimbot"], "fov": csgo["fov"], "smoothness": csgo["smoothness"],
                         "streamProof": csgo["streamProof"], "activeProfile": saved["activeProfile"],
                         "menuToggleKey": saved["menuToggleKey"]})
        if csgo["aimbot"] is not False or abs(csgo["fov"] - 15.5) > 0.01 or csgo["streamProof"] is not False:
            print("FAIL: saved preset does not reflect edited state")
            return 1

        # 2) Change state after saving, then Load Config and save again: restored values must come back.
        for px, py in [(400.5, 367.5), (700, 407), (400.5, 481.5), (574, 397), (692, 397)]:
            if not click(origin, hwnd, px, py):
                print("FAIL: click blocked at", (px, py))
                return 1
        time.sleep(0.4)
        reloaded = read_config()["profiles"]["csgo"]
        print("loaded+saved:", {"aimbot": reloaded["aimbot"], "fov": reloaded["fov"], "streamProof": reloaded["streamProof"]})
        if reloaded["aimbot"] is not False or abs(reloaded["fov"] - 15.5) > 0.01 or reloaded["streamProof"] is not False:
            print("FAIL: Load Config did not restore the saved edits")
            return 1

        # 3) Rebind INS -> F1, save, hide/show with F1, rebind back to Insert and save.
        for px, py in [(400.5, 367.5), (891.5, 327)]:
            if not click(origin, hwnd, px, py):
                return 1
        if not key(hwnd, 0x70):
            return 1
        for px, py in [(400.5, 481.5), (692, 397)]:
            if not click(origin, hwnd, px, py):
                return 1
        time.sleep(0.4)
        key_after_f1 = read_config()["menuToggleKey"]
        key(hwnd, 0x70)  # hide
        time.sleep(0.35)
        hidden_alive = proc.poll() is None
        key(hwnd, 0x70)  # show
        time.sleep(0.35)
        for px, py in [(400.5, 367.5), (891.5, 327)]:
            if not click(origin, hwnd, px, py):
                return 1
        if not key(hwnd, 0x2D):  # Insert
            return 1
        for px, py in [(400.5, 481.5), (692, 397)]:
            if not click(origin, hwnd, px, py):
                return 1
        time.sleep(0.4)
        key_after_ins = read_config()["menuToggleKey"]
        print("menuToggleKey after F1:", key_after_f1, "after Insert:", key_after_ins, "alive while hidden:", hidden_alive)
        if key_after_f1 != 112 or key_after_ins != 45 or not hidden_alive:
            print("FAIL: key capture or hide/show sequence failed")
            return 1

        # 4) Resize sweep.
        for width, height in [(640, 900), (640, 600), (440, 640), (360, 560), (1280, 1024)]:
            rect = wt.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(rect))
            user32.MoveWindow(hwnd, rect.left, rect.top, width + extra_w, height + extra_h, True)
            time.sleep(0.55)
            got = client_geometry(hwnd)[2:]
            print("resize", (width, height), "->", got, "alive", proc.poll() is None)
            if got != (width, height) or proc.poll() is not None:
                print("FAIL: resize sweep")
                return 1

        # 5) Minimize and restore.
        user32.ShowWindow(hwnd, 6)
        time.sleep(0.7)
        alive_min = proc.poll() is None
        user32.ShowWindow(hwnd, 9)
        time.sleep(0.8)
        got = client_geometry(hwnd)[2:]
        print("minimize alive:", alive_min, "restored client:", got)
        if not alive_min or proc.poll() is not None or got != (1280, 1024):
            print("FAIL: minimize/restore problem")
            return 1

        # 6) Click still works after the sweep: toggle Enable Aimbot back on and save.
        x, y, cw, ch = client_geometry(hwnd)
        origin = (x, y)
        for px, py in [(400.5, 367.5), (700, 407), (400.5, 481.5), (692, 397)]:
            if not click(origin, hwnd, px, py):
                print("FAIL: click blocked after sweep at", (px, py))
                return 1
        time.sleep(0.4)
        final_aimbot = read_config()["profiles"]["csgo"]["aimbot"]
        print("aimbot after post-sweep toggle:", final_aimbot)
        if final_aimbot is not True:
            print("FAIL: post-sweep interaction did not register")
            return 1

        # 7) Close gracefully.
        user32.PostMessageW(hwnd, WM_CLOSE, 0, 0)
        for _ in range(40):
            time.sleep(0.1)
            if proc.poll() is not None:
                break
        if proc.poll() is None:
            print("FAIL: process did not exit on WM_CLOSE")
            proc.kill()
            return 1
        print("exit code:", proc.returncode)
        if proc.returncode != 0:
            print("FAIL: non-zero exit code")
            return 1
        print("PASS interactive smoke")
        return 0
    finally:
        if proc.poll() is None:
            proc.kill()


if __name__ == "__main__":
    sys.exit(main())
