"""
DigiFrame PC Studio:
  - Win32 Monitor & Open Window enumeration + capture (DWM + PrintWindow + mss fallback)
  - Pixel-crisp 64x64 static PC Monitor renderer (zero horizontal scrolling)
  - Interactive Tkinter PC Studio (Live 64x64 preview, 6-row Layout Editor, Cast Picker)
"""

import copy
import ctypes
from ctypes import wintypes
from datetime import datetime
import threading
import time
from typing import Any

import mss
import psutil
from PIL import Image, ImageDraw, ImageTk

# ---------------- Compact 3x5 LED Bitmap Font (up to 16 chars per 64px row) ----------------
PIX_FONT_3X5: dict[str, tuple[int, ...]] = {
    " ": (0, 0, 0, 0, 0),
    "A": (2, 5, 7, 5, 5),
    "B": (6, 5, 6, 5, 6),
    "C": (3, 4, 4, 4, 3),
    "D": (6, 5, 5, 5, 6),
    "E": (7, 4, 6, 4, 7),
    "F": (7, 4, 6, 4, 4),
    "G": (3, 4, 5, 5, 3),
    "H": (5, 5, 7, 5, 5),
    "I": (7, 2, 2, 2, 7),
    "J": (1, 1, 1, 5, 2),
    "K": (5, 5, 6, 5, 5),
    "L": (4, 4, 4, 4, 7),
    "M": (5, 7, 5, 5, 5),
    "N": (5, 7, 7, 5, 5),
    "O": (2, 5, 5, 5, 2),
    "P": (6, 5, 6, 4, 4),
    "Q": (2, 5, 5, 6, 3),
    "R": (6, 5, 6, 5, 5),
    "S": (3, 4, 2, 1, 6),
    "T": (7, 2, 2, 2, 2),
    "U": (5, 5, 5, 5, 7),
    "V": (5, 5, 5, 2, 2),
    "W": (5, 5, 5, 7, 5),
    "X": (5, 5, 2, 5, 5),
    "Y": (5, 5, 2, 2, 2),
    "Z": (7, 1, 2, 4, 7),
    "0": (7, 5, 5, 5, 7),
    "1": (2, 6, 2, 2, 7),
    "2": (7, 1, 7, 4, 7),
    "3": (7, 1, 3, 1, 7),
    "4": (5, 5, 7, 1, 1),
    "5": (7, 4, 7, 1, 7),
    "6": (7, 4, 7, 5, 7),
    "7": (7, 1, 2, 2, 2),
    "8": (7, 5, 7, 5, 7),
    "9": (7, 5, 7, 1, 7),
    ":": (0, 2, 0, 2, 0),
    ".": (0, 0, 0, 0, 2),
    ",": (0, 0, 0, 2, 4),
    "-": (0, 0, 7, 0, 0),
    "+": (0, 2, 7, 2, 0),
    "/": (1, 1, 2, 4, 4),
    "%": (5, 1, 2, 4, 5),
    "!": (2, 2, 2, 0, 2),
    "?": (6, 1, 2, 0, 2),
    "^": (2, 5, 0, 0, 0),  # up / upload arrow
    "v": (0, 0, 0, 5, 2),  # down / download arrow
    "|": (2, 2, 2, 2, 2),
    "(": (1, 2, 2, 2, 1),
    ")": (4, 2, 2, 2, 4),
}

METRIC_CHOICES = [
    ("clock", "PC Clock"),
    ("cpu", "CPU %"),
    ("ram", "RAM Used"),
    ("net", "Net Down/Up"),
    ("disk", "Disk %"),
    ("bat", "Battery %"),
    ("status", "Call / Game Status"),
    ("track", "Now Playing"),
    ("header", "Header Label"),
]

STYLE_CHOICES = [
    ("split", "Label + Value"),
    ("bar", "Text + Bar"),
    ("text", "Compact Text"),
]

ALIGN_CHOICES = ["left", "center", "right"]

MEETING_PROCS = {
    "zoom.exe": "ZOOM CALL",
    "teams.exe": "TEAMS CALL",
    "ms-teams.exe": "TEAMS CALL",
    "webexmta.exe": "WEBEX CALL",
    "slack.exe": "SLACK HUDDLE",
    "discord.exe": "DISCORD",
}

GAME_PROCS = {
    "obs64.exe": "OBS LIVE",
    "valorant.exe": "VALORANT",
    "cs2.exe": "CS2 GAME",
    "eldenring.exe": "ELDEN RING",
    "cyberpunk2077.exe": "CYBERPUNK",
    "fortniteclient-win64-shipping.exe": "FORTNITE",
    "league of legends.exe": "LEAGUE",
    "steamwebhelper.exe": "STEAM",
}


def default_pc_layout() -> dict[str, Any]:
    return {
        "bg": "#04060d",
        "border": True,
        "border_col": "#243252",
        "slots": [
            {"enabled": True, "metric": "clock", "y": 3, "align": "center", "style": "text", "color": "#ffffff"},
            {"enabled": True, "metric": "cpu", "y": 12, "align": "left", "style": "bar", "color": "#38e4ff"},
            {"enabled": True, "metric": "ram", "y": 24, "align": "left", "style": "bar", "color": "#a878ff"},
            {"enabled": True, "metric": "net", "y": 36, "align": "left", "style": "split", "color": "#3ce66e"},
            {"enabled": True, "metric": "disk", "y": 45, "align": "left", "style": "split", "color": "#ffd65a"},
            {"enabled": True, "metric": "status", "y": 54, "align": "center", "style": "text", "color": "#ff5c8a"},
        ],
    }


LAYOUT_PRESETS: dict[str, dict[str, Any]] = {
    "Compact Stack": default_pc_layout(),
    "Hardware Bars": {
        "bg": "#03050a",
        "border": True,
        "border_col": "#1f344d",
        "slots": [
            {"enabled": True, "metric": "header", "y": 3, "align": "center", "style": "text", "color": "#64dcff"},
            {"enabled": True, "metric": "cpu", "y": 13, "align": "left", "style": "bar", "color": "#38e4ff"},
            {"enabled": True, "metric": "ram", "y": 26, "align": "left", "style": "bar", "color": "#ff6a95"},
            {"enabled": True, "metric": "disk", "y": 39, "align": "left", "style": "bar", "color": "#ffd65a"},
            {"enabled": True, "metric": "net", "y": 52, "align": "left", "style": "split", "color": "#3ce66e"},
            {"enabled": False, "metric": "bat", "y": 56, "align": "right", "style": "text", "color": "#ffffff"},
        ],
    },
    "Streamer & Now": {
        "bg": "#080412",
        "border": True,
        "border_col": "#48266b",
        "slots": [
            {"enabled": True, "metric": "status", "y": 4, "align": "center", "style": "text", "color": "#ff5c8a"},
            {"enabled": True, "metric": "clock", "y": 14, "align": "center", "style": "text", "color": "#ffffff"},
            {"enabled": True, "metric": "cpu", "y": 24, "align": "left", "style": "bar", "color": "#38e4ff"},
            {"enabled": True, "metric": "ram", "y": 36, "align": "left", "style": "bar", "color": "#a878ff"},
            {"enabled": True, "metric": "track", "y": 48, "align": "center", "style": "text", "color": "#3ce66e"},
            {"enabled": False, "metric": "bat", "y": 56, "align": "left", "style": "text", "color": "#ffd65a"},
        ],
    },
    "Minimal 4-Row": {
        "bg": "#000000",
        "border": False,
        "border_col": "#243252",
        "slots": [
            {"enabled": True, "metric": "clock", "y": 4, "align": "center", "style": "text", "color": "#ffffff"},
            {"enabled": True, "metric": "cpu", "y": 18, "align": "left", "style": "bar", "color": "#38e4ff"},
            {"enabled": True, "metric": "ram", "y": 34, "align": "left", "style": "bar", "color": "#a878ff"},
            {"enabled": True, "metric": "net", "y": 50, "align": "left", "style": "split", "color": "#3ce66e"},
            {"enabled": False, "metric": "disk", "y": 54, "align": "left", "style": "text", "color": "#ffd65a"},
            {"enabled": False, "metric": "status", "y": 54, "align": "center", "style": "text", "color": "#ff5c8a"},
        ],
    },
}


def hex_to_rgb(h: str, fallback: tuple[int, int, int] = (255, 255, 255)) -> tuple[int, int, int]:
    try:
        s = h.strip().lstrip("#")
        if len(s) == 6:
            return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16))
    except Exception:
        pass
    return fallback


def draw_pix_text(img: Image.Image, x: int, y: int, text: str, col: tuple[int, int, int]) -> None:
    s = text.upper()
    px = img.load()
    cx = x
    for ch in s:
        glyph = PIX_FONT_3X5.get(ch, PIX_FONT_3X5[" "])
        for row in range(5):
            bits = glyph[row]
            yy = y + row
            if not (0 <= yy < 64):
                continue
            for col_i in range(3):
                if bits & (1 << (2 - col_i)):
                    xx = cx + col_i
                    if 0 <= xx < 64:
                        px[xx, yy] = col
        cx += 4
        if cx >= 63:
            break


def pix_text_width(text: str) -> int:
    if not text:
        return 0
    return len(text) * 4 - 1


class PcStatsTracker:
    def __init__(self) -> None:
        psutil.cpu_percent(interval=None)
        self._last_net = psutil.net_io_counters()
        self._last_t = time.monotonic()
        self._cached_stats: dict[str, Any] = {}
        self._last_poll = 0.0

    def sample(self, now_playing: str = "") -> dict[str, Any]:
        now = time.monotonic()
        if self._cached_stats and (now - self._last_poll) < 0.7:
            self._cached_stats["track"] = now_playing
            return self._cached_stats
        self._last_poll = now

        cpu = int(round(psutil.cpu_percent(interval=None)))
        mem = psutil.virtual_memory()
        ram_gb = mem.used / (1024 ** 3)
        ram_pct = int(round(mem.percent))
        try:
            disk_pct = int(round(psutil.disk_usage("C:\\").percent))
        except Exception:
            disk_pct = 0

        cur_net = psutil.net_io_counters()
        dt = max(0.25, now - self._last_t)
        dl_kbps = max(0.0, (cur_net.bytes_recv - self._last_net.bytes_recv) / dt / 1024.0)
        ul_kbps = max(0.0, (cur_net.bytes_sent - self._last_net.bytes_sent) / dt / 1024.0)
        self._last_net = cur_net
        self._last_t = now

        batt = psutil.sensors_battery()
        bat_pct = int(round(batt.percent)) if batt else -1
        bat_plug = bool(batt.power_plugged) if batt else True

        status = "PC READY"
        try:
            procs = {(p.info.get("name") or "").lower() for p in psutil.process_iter(["name"])}
            found = False
            for exe, lbl in MEETING_PROCS.items():
                if exe in procs:
                    status = lbl
                    found = True
                    break
            if not found:
                for exe, lbl in GAME_PROCS.items():
                    if exe in procs:
                        status = lbl
                        break
        except Exception:
            pass

        self._cached_stats = {
            "cpu": cpu,
            "ram_gb": ram_gb,
            "ram_pct": ram_pct,
            "disk_pct": disk_pct,
            "dl_kbps": dl_kbps,
            "ul_kbps": ul_kbps,
            "bat_pct": bat_pct,
            "bat_plug": bat_plug,
            "status": status,
            "track": now_playing or "NO MEDIA",
            "clock": datetime.now().strftime("%I:%M%p").lstrip("0").replace("AM", "A").replace("PM", "P"),
        }
        return self._cached_stats


def _fmt_rate(kbps: float) -> str:
    if kbps >= 1024.0:
        return f"{kbps / 1024.0:.1f}M"
    if kbps >= 10.0:
        return f"{int(round(kbps))}K"
    return f"{kbps:.1f}K"


def render_pc_monitor_frame(stats: dict[str, Any], layout: dict[str, Any]) -> Image.Image:
    bg = hex_to_rgb(layout.get("bg", "#04060d"), (4, 6, 13))
    img = Image.new("RGB", (64, 64), bg)
    draw = ImageDraw.Draw(img)
    if layout.get("border", True):
        bcol = hex_to_rgb(layout.get("border_col", "#243252"), (36, 50, 82))
        draw.rectangle([0, 0, 63, 63], outline=bcol)

    for slot in layout.get("slots", []):
        if not slot.get("enabled", True):
            continue
        metric = slot.get("metric", "cpu")
        y = max(1, min(58, int(slot.get("y", 4))))
        align = slot.get("align", "left")
        style = slot.get("style", "text")
        col = hex_to_rgb(slot.get("color", "#ffffff"))

        label = ""
        val = ""
        pct: float | None = None

        if metric == "clock":
            label, val = "TIME", str(stats.get("clock", "--:--"))
        elif metric == "cpu":
            cpu = int(stats.get("cpu", 0))
            label, val, pct = "CPU", f"{cpu}%", cpu / 100.0
        elif metric == "ram":
            rp = int(stats.get("ram_pct", 0))
            rg = float(stats.get("ram_gb", 0.0))
            label, val, pct = "RAM", f"{rg:.1f}G", rp / 100.0
        elif metric == "disk":
            dp = int(stats.get("disk_pct", 0))
            label, val, pct = "SSD", f"{dp}%", dp / 100.0
        elif metric == "net":
            dl = _fmt_rate(float(stats.get("dl_kbps", 0.0)))
            ul = _fmt_rate(float(stats.get("ul_kbps", 0.0)))
            label, val = f"v{dl}", f"^{ul}"
        elif metric == "bat":
            bp = int(stats.get("bat_pct", -1))
            if bp >= 0:
                label, val, pct = "BAT", f"{bp}%{'+' if stats.get('bat_plug') else ''}", bp / 100.0
            else:
                label, val = "PWR", "AC LINE"
        elif metric == "status":
            label, val = "", str(stats.get("status", "PC READY"))[:15]
        elif metric == "track":
            t = str(stats.get("track", "NO MEDIA")).strip()
            label, val = "", (t[:15] if t else "NO MEDIA")
        elif metric == "header":
            label, val = "", "PC SYSTEM"

        if style == "split" and label and val:
            draw_pix_text(img, 3, y, label[:7], col)
            vw = pix_text_width(val[:8])
            draw_pix_text(img, max(3, 61 - vw), y, val[:8], col)
        elif style == "bar" and pct is not None:
            txt_l = label or metric.upper()
            draw_pix_text(img, 3, y, txt_l[:6], col)
            vw = pix_text_width(val[:6])
            draw_pix_text(img, max(3, 61 - vw), y, val[:6], col)
            bar_y = y + 7
            if 0 <= bar_y < 63:
                track_col = (max(14, col[0] // 5), max(14, col[1] // 5), max(14, col[2] // 5))
                draw.rectangle([3, bar_y, 60, bar_y + 1], fill=track_col)
                fill_w = max(1, min(57, int(round(57 * max(0.0, min(1.0, pct))))))
                draw.rectangle([3, bar_y, 3 + fill_w, bar_y + 1], fill=col)
        else:
            line = f"{label} {val}".strip() if (label and metric != "clock") else (val or label)
            line = line[:15]
            tw = pix_text_width(line)
            if align == "center":
                x = max(2, (64 - tw) // 2)
            elif align == "right":
                x = max(2, 61 - tw)
            else:
                x = 3
            draw_pix_text(img, x, y, line, col)

    return img


# ---------------- Win32 Monitor & Open Window Enumeration / Capture ----------------

user32 = ctypes.WinDLL("user32", use_last_error=True)
gdi32 = ctypes.WinDLL("gdi32", use_last_error=True)
dwmapi = ctypes.WinDLL("dwmapi", use_last_error=True)

WNDENUMPROC = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
user32.EnumWindows.argtypes = [WNDENUMPROC, wintypes.LPARAM]
user32.EnumWindows.restype = wintypes.BOOL
user32.IsWindow.argtypes = [wintypes.HWND]
user32.IsWindow.restype = wintypes.BOOL
user32.IsWindowVisible.argtypes = [wintypes.HWND]
user32.IsWindowVisible.restype = wintypes.BOOL
user32.IsIconic.argtypes = [wintypes.HWND]
user32.IsIconic.restype = wintypes.BOOL
user32.GetWindowLongW.argtypes = [wintypes.HWND, ctypes.c_int]
user32.GetWindowLongW.restype = wintypes.LONG
user32.GetWindowTextLengthW.argtypes = [wintypes.HWND]
user32.GetWindowTextLengthW.restype = ctypes.c_int
user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
user32.GetWindowTextW.restype = ctypes.c_int
user32.GetWindowRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
user32.GetWindowRect.restype = wintypes.BOOL
user32.GetWindowDC.argtypes = [wintypes.HWND]
user32.GetWindowDC.restype = wintypes.HDC
user32.ReleaseDC.argtypes = [wintypes.HWND, wintypes.HDC]
user32.ReleaseDC.restype = ctypes.c_int
user32.PrintWindow.argtypes = [wintypes.HWND, wintypes.HDC, wintypes.UINT]
user32.PrintWindow.restype = wintypes.BOOL

gdi32.CreateCompatibleDC.argtypes = [wintypes.HDC]
gdi32.CreateCompatibleDC.restype = wintypes.HDC
gdi32.CreateCompatibleBitmap.argtypes = [wintypes.HDC, ctypes.c_int, ctypes.c_int]
gdi32.CreateCompatibleBitmap.restype = wintypes.HBITMAP
gdi32.SelectObject.argtypes = [wintypes.HDC, wintypes.HGDIOBJ]
gdi32.SelectObject.restype = wintypes.HGDIOBJ
gdi32.DeleteObject.argtypes = [wintypes.HGDIOBJ]
gdi32.DeleteObject.restype = wintypes.BOOL
gdi32.DeleteDC.argtypes = [wintypes.HDC]
gdi32.DeleteDC.restype = wintypes.BOOL
gdi32.GetDIBits.argtypes = [wintypes.HDC, wintypes.HBITMAP, wintypes.UINT, wintypes.UINT, ctypes.c_void_p, ctypes.c_void_p, wintypes.UINT]
gdi32.GetDIBits.restype = ctypes.c_int

dwmapi.DwmGetWindowAttribute.argtypes = [wintypes.HWND, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD]
dwmapi.DwmGetWindowAttribute.restype = ctypes.c_long

GWL_EXSTYLE = -20
WS_EX_TOOLWINDOW = 0x00000080
DWMWA_EXTENDED_FRAME_BOUNDS = 9
PW_RENDERFULLCONTENT = 2
SRCCOPY = 0x00CC0020
BI_RGB = 0
DIB_RGB_COLORS = 0

SKIP_TITLES = {
    "",
    "program manager",
    "microsoft text input application",
    "windows input experience",
    "settings",
}


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [
        ("biSize", wintypes.DWORD),
        ("biWidth", wintypes.LONG),
        ("biHeight", wintypes.LONG),
        ("biPlanes", wintypes.WORD),
        ("biBitCount", wintypes.WORD),
        ("biCompression", wintypes.DWORD),
        ("biSizeImage", wintypes.DWORD),
        ("biXPelsPerMeter", wintypes.LONG),
        ("biYPelsPerMeter", wintypes.LONG),
        ("biClrUsed", wintypes.DWORD),
        ("biClrImportant", wintypes.DWORD),
    ]


def list_monitors() -> list[tuple[int, str]]:
    out: list[tuple[int, str]] = []
    try:
        with mss.mss() as sct:
            for idx, m in enumerate(sct.monitors):
                if idx == 0:
                    out.append((0, f"All Displays ({m['width']}×{m['height']})"))
                else:
                    out.append((idx, f"Display {idx} ({m['width']}×{m['height']})"))
    except Exception:
        out.append((1, "Primary Display"))
    return out


def list_open_windows() -> list[tuple[int, str]]:
    found: list[tuple[int, str]] = []

    def _cb(hwnd: int, _lp: int) -> bool:
        try:
            if not user32.IsWindowVisible(hwnd) or user32.IsIconic(hwnd):
                return True
            ex = user32.GetWindowLongW(hwnd, GWL_EXSTYLE)
            if ex & WS_EX_TOOLWINDOW:
                return True
            length = user32.GetWindowTextLengthW(hwnd)
            if length <= 0:
                return True
            buf = ctypes.create_unicode_buffer(length + 1)
            user32.GetWindowTextW(hwnd, buf, length + 1)
            title = buf.value.strip()
            if title.lower() in SKIP_TITLES or title.startswith("DigiFrame PC Studio"):
                return True
            rect = wintypes.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(rect))
            if (rect.right - rect.left) < 80 or (rect.bottom - rect.top) < 80:
                return True
            found.append((int(hwnd), title[:55]))
        except Exception:
            pass
        return True

    user32.EnumWindows(WNDENUMPROC(_cb), 0)
    found.sort(key=lambda item: item[1].lower())
    return found


def _capture_window_printwindow(hwnd: int) -> Image.Image | None:
    rect = wintypes.RECT()
    if dwmapi.DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, ctypes.byref(rect), ctypes.sizeof(rect)) != 0:
        if not user32.GetWindowRect(hwnd, ctypes.byref(rect)):
            return None
    w = rect.right - rect.left
    h = rect.bottom - rect.top
    if w < 16 or h < 16:
        return None

    hwnd_dc = user32.GetWindowDC(hwnd)
    if not hwnd_dc:
        return None
    mem_dc = gdi32.CreateCompatibleDC(hwnd_dc)
    bmp = gdi32.CreateCompatibleBitmap(hwnd_dc, w, h)
    old_obj = gdi32.SelectObject(mem_dc, bmp)
    try:
        ok = user32.PrintWindow(hwnd, mem_dc, PW_RENDERFULLCONTENT)
        if not ok:
            ok = user32.PrintWindow(hwnd, mem_dc, 0)
        if not ok:
            return None

        bmi = BITMAPINFOHEADER()
        bmi.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bmi.biWidth = w
        bmi.biHeight = -h  # top-down DIB
        bmi.biPlanes = 1
        bmi.biBitCount = 32
        bmi.biCompression = BI_RGB
        buf = (ctypes.c_ubyte * (w * h * 4))()
        lines = gdi32.GetDIBits(mem_dc, bmp, 0, h, buf, ctypes.byref(bmi), DIB_RGB_COLORS)
        if lines == 0:
            return None
        img = Image.frombuffer("RGBA", (w, h), bytes(buf), "raw", "BGRA", 0, 1).convert("RGB")
        # Quick black-frame check (some DX games return solid black under PrintWindow)
        if img.getextrema() == ((0, 0), (0, 0), (0, 0)):
            return None
        return img
    except Exception:
        return None
    finally:
        gdi32.SelectObject(mem_dc, old_obj)
        gdi32.DeleteObject(bmp)
        gdi32.DeleteDC(mem_dc)
        user32.ReleaseDC(hwnd, hwnd_dc)


def fit_image_to_64(img: Image.Image, fit_mode: str = "fit") -> Image.Image:
    w, h = img.size
    if w <= 0 or h <= 0:
        return Image.new("RGB", (64, 64), (0, 0, 0))
    if fit_mode == "stretch":
        return img.resize((64, 64), Image.Resampling.BILINEAR)
    if fit_mode == "crop":
        side = min(w, h)
        left = (w - side) // 2
        top = (h - side) // 2
        return img.crop((left, top, left + side, top + side)).resize((64, 64), Image.Resampling.BILINEAR)
    # Default: preserve aspect with black letterbox
    scale = min(64.0 / w, 64.0 / h)
    dw = max(1, min(64, int(round(w * scale))))
    dh = max(1, min(64, int(round(h * scale))))
    resized = img.resize((dw, dh), Image.Resampling.BILINEAR)
    out = Image.new("RGB", (64, 64), (0, 0, 0))
    out.paste(resized, ((64 - dw) // 2, (64 - dh) // 2))
    return out


def capture_cast_source(sct: mss.mss, cast_cfg: dict[str, Any]) -> Image.Image | None:
    src_type = cast_cfg.get("type", "monitor")
    fit_mode = cast_cfg.get("fit", "fit")

    if src_type == "window":
        hwnd = int(cast_cfg.get("win_hwnd", 0) or 0)
        if hwnd and user32.IsWindow(hwnd):
            img = _capture_window_printwindow(hwnd)
            if img is None:
                # Fallback to screen rect capture if PrintWindow returned black (e.g. OpenGL/DX game)
                rect = wintypes.RECT()
                if dwmapi.DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, ctypes.byref(rect), ctypes.sizeof(rect)) == 0:
                    w = max(0, rect.right - rect.left)
                    h = max(0, rect.bottom - rect.top)
                    if w > 16 and h > 16:
                        shot = sct.grab({"left": rect.left, "top": rect.top, "width": w, "height": h})
                        img = Image.frombytes("RGB", shot.size, shot.rgb)
            if img is not None:
                return fit_image_to_64(img, fit_mode)

    mon_idx = int(cast_cfg.get("mon_idx", 1) or 1)
    if mon_idx < 0 or mon_idx >= len(sct.monitors):
        mon_idx = 1 if len(sct.monitors) > 1 else 0
    shot = sct.grab(sct.monitors[mon_idx])
    img = Image.frombytes("RGB", shot.size, shot.rgb)
    return fit_image_to_64(img, fit_mode)


# ---------------- Interactive Tkinter PC Studio Window ----------------

_studio_lock = threading.Lock()
_studio_open = False


def open_pc_studio(tray_app: Any) -> None:
    global _studio_open
    with _studio_lock:
        if _studio_open:
            return
        _studio_open = True

    def _run() -> None:
        global _studio_open
        import tkinter as tk
        from tkinter import colorchooser, ttk

        try:
            root = tk.Tk()
            root.title("DigiFrame PC Studio — Layout Editor & Cast Source")
            root.configure(bg="#141420")
            root.geometry("820x590")
            root.minsize(780, 560)

            style = ttk.Style(root)
            try:
                style.theme_use("clam")
            except Exception:
                pass
            style.configure(".", background="#141420", foreground="#eeeeff", fieldbackground="#1e1e30")
            style.configure("TLabel", background="#141420", foreground="#dfe2f2")
            style.configure("Card.TLabelframe", background="#191928", foreground="#ffb3de", bordercolor="#32324c")
            style.configure("Card.TLabelframe.Label", background="#191928", foreground="#ffb3de", font=("Segoe UI", 10, "bold"))
            style.configure("TButton", background="#2b2b44", foreground="#ffffff", padding=5)
            style.configure("Accent.TButton", background="#ff477e", foreground="#ffffff", padding=6)
            style.configure("TCheckbutton", background="#191928", foreground="#e6e9f8")
            style.configure("TRadiobutton", background="#191928", foreground="#e6e9f8")
            style.configure("TCombobox", fieldbackground="#232338", foreground="#ffffff")

            layout = copy.deepcopy(tray_app.cfg.get("pc_layout") or default_pc_layout())
            cast_cfg = copy.deepcopy(tray_app.cfg.get("cast_source") or {"type": "monitor", "mon_idx": 1, "win_hwnd": 0, "win_title": "", "fit": "fit"})

            main_frame = ttk.Frame(root, padding=12)
            main_frame.pack(fill="both", expand=True)

            # Left Column: Live 64x64 LED Preview + PC Monitor Controls
            left_col = ttk.LabelFrame(main_frame, text="Live 64×64 PC Monitor Preview", style="Card.TLabelframe", padding=10)
            left_col.pack(side="left", fill="y", padx=(0, 10))

            preview_lbl = tk.Label(left_col, bg="#000000", bd=2, relief="solid")
            preview_lbl.pack(pady=(2, 8))
            preview_photo_ref: list[ImageTk.PhotoImage | None] = [None]

            pc_mon_var = tk.BooleanVar(value=bool(tray_app.cfg.get("pc_monitor")))
            border_var = tk.BooleanVar(value=bool(layout.get("border", True)))

            def commit_layout() -> None:
                layout["border"] = bool(border_var.get())
                tray_app.cfg["pc_layout"] = copy.deepcopy(layout)
                tray_app.save_cfg()
                refresh_preview()

            def on_toggle_pc_mon() -> None:
                want = bool(pc_mon_var.get())
                if want != bool(tray_app.cfg.get("pc_monitor")):
                    tray_app.toggle_cfg("pc_monitor", ("eq_enabled", "screen_cast"))

            tk.Checkbutton(
                left_col,
                text="Show PC Monitor Live on DigiFrame",
                variable=pc_mon_var,
                command=on_toggle_pc_mon,
                bg="#191928",
                fg="#3ce66e",
                selectcolor="#26263d",
                activebackground="#191928",
                activeforeground="#3ce66e",
                font=("Segoe UI", 9, "bold"),
            ).pack(anchor="w", pady=(0, 6))

            ttk.Checkbutton(left_col, text="Outer panel border", variable=border_var, command=commit_layout).pack(anchor="w")

            bg_row = tk.Frame(left_col, bg="#191928")
            bg_row.pack(fill="x", pady=6)
            tk.Label(bg_row, text="Background:", bg="#191928", fg="#cfd3e6").pack(side="left")
            bg_btn = tk.Button(bg_row, width=4, bg=layout.get("bg", "#04060d"), relief="flat")
            bg_btn.pack(side="left", padx=6)

            def pick_bg() -> None:
                _, hx = colorchooser.askcolor(color=layout.get("bg", "#04060d"), title="Panel Background", parent=root)
                if hx:
                    layout["bg"] = hx
                    bg_btn.configure(bg=hx)
                    commit_layout()

            bg_btn.configure(command=pick_bg)

            tk.Label(left_col, text="Quick Presets:", bg="#191928", fg="#ffb3de", font=("Segoe UI", 9, "bold")).pack(anchor="w", pady=(6, 4))
            preset_grid = tk.Frame(left_col, bg="#191928")
            preset_grid.pack(fill="x")

            slot_widgets: list[dict[str, Any]] = []

            def sync_widgets_from_layout() -> None:
                border_var.set(bool(layout.get("border", True)))
                bg_btn.configure(bg=layout.get("bg", "#04060d"))
                for idx, sw in enumerate(slot_widgets):
                    s = layout["slots"][idx]
                    sw["en"].set(bool(s.get("enabled", True)))
                    m_lbl = next((lbl for k, lbl in METRIC_CHOICES if k == s.get("metric")), "CPU %")
                    sw["metric"].set(m_lbl)
                    st_lbl = next((lbl for k, lbl in STYLE_CHOICES if k == s.get("style")), "Compact Text")
                    sw["style"].set(st_lbl)
                    sw["align"].set(s.get("align", "left"))
                    sw["y"].set(int(s.get("y", idx * 10 + 3)))
                    sw["col_btn"].configure(bg=s.get("color", "#ffffff"))

            for idx, p_name in enumerate(LAYOUT_PRESETS):
                def _apply_preset(name: str = p_name) -> None:
                    layout.clear()
                    layout.update(copy.deepcopy(LAYOUT_PRESETS[name]))
                    sync_widgets_from_layout()
                    commit_layout()

                b = ttk.Button(preset_grid, text=p_name, command=_apply_preset)
                b.grid(row=idx // 2, column=idx % 2, padx=2, pady=2, sticky="ew")
            preset_grid.columnconfigure(0, weight=1)
            preset_grid.columnconfigure(1, weight=1)

            # Right Column: Row Layout Editor + Screen/Window Cast Picker
            right_col = ttk.Frame(main_frame)
            right_col.pack(side="left", fill="both", expand=True)

            rows_card = ttk.LabelFrame(right_col, text="Monitor Rows & Positioning (0–58 px Y, No Scrolling)", style="Card.TLabelframe", padding=8)
            rows_card.pack(fill="x", pady=(0, 10))

            hdr = tk.Frame(rows_card, bg="#191928")
            hdr.pack(fill="x", pady=(0, 4))
            for txt, w_ch in [("On", 4), ("Metric", 16), ("Style", 14), ("Align", 8), ("Y px", 6), ("Color", 6)]:
                tk.Label(hdr, text=txt, width=w_ch, anchor="w", bg="#191928", fg="#9aa2bd", font=("Segoe UI", 8, "bold")).pack(side="left", padx=2)

            metric_labels = [lbl for _, lbl in METRIC_CHOICES]
            style_labels = [lbl for _, lbl in STYLE_CHOICES]

            for idx in range(len(layout["slots"])):
                s = layout["slots"][idx]
                row_f = tk.Frame(rows_card, bg="#191928")
                row_f.pack(fill="x", pady=2)

                en_v = tk.BooleanVar(value=bool(s.get("enabled", True)))
                m_v = tk.StringVar(value=next((l for k, l in METRIC_CHOICES if k == s.get("metric")), "CPU %"))
                st_v = tk.StringVar(value=next((l for k, l in STYLE_CHOICES if k == s.get("style")), "Compact Text"))
                al_v = tk.StringVar(value=s.get("align", "left"))
                y_v = tk.IntVar(value=int(s.get("y", idx * 10 + 3)))
                col_btn = tk.Button(row_f, width=3, bg=s.get("color", "#ffffff"), relief="flat")

                def make_updater(slot_i: int, e_var=en_v, mv=m_v, sv=st_v, av=al_v, yv=y_v):
                    def _upd(*_args) -> None:
                        sl = layout["slots"][slot_i]
                        sl["enabled"] = bool(e_var.get())
                        sl["metric"] = next((k for k, l in METRIC_CHOICES if l == mv.get()), "cpu")
                        sl["style"] = next((k for k, l in STYLE_CHOICES if l == sv.get()), "text")
                        sl["align"] = av.get()
                        try:
                            sl["y"] = max(1, min(58, int(yv.get())))
                        except Exception:
                            pass
                        commit_layout()
                    return _upd

                upd = make_updater(idx)
                tk.Checkbutton(row_f, variable=en_v, command=upd, bg="#191928", selectcolor="#26263d", activebackground="#191928").pack(side="left", padx=2)
                cb_m = ttk.Combobox(row_f, textvariable=m_v, values=metric_labels, state="readonly", width=14)
                cb_m.pack(side="left", padx=2)
                cb_m.bind("<<ComboboxSelected>>", upd)
                cb_s = ttk.Combobox(row_f, textvariable=st_v, values=style_labels, state="readonly", width=12)
                cb_s.pack(side="left", padx=2)
                cb_s.bind("<<ComboboxSelected>>", upd)
                cb_a = ttk.Combobox(row_f, textvariable=al_v, values=ALIGN_CHOICES, state="readonly", width=6)
                cb_a.pack(side="left", padx=2)
                cb_a.bind("<<ComboboxSelected>>", upd)
                sp_y = tk.Spinbox(row_f, from_=1, to=58, textvariable=y_v, command=upd, width=4, bg="#232338", fg="#ffffff", buttonbackground="#32324c", relief="flat")
                sp_y.pack(side="left", padx=3)
                sp_y.bind("<Return>", upd)

                def make_color_pick(slot_i: int, btn: tk.Button):
                    def _pick() -> None:
                        cur_c = layout["slots"][slot_i].get("color", "#ffffff")
                        _, hx = colorchooser.askcolor(color=cur_c, title=f"Row {slot_i + 1} Color", parent=root)
                        if hx:
                            layout["slots"][slot_i]["color"] = hx
                            btn.configure(bg=hx)
                            commit_layout()
                    return _pick

                col_btn.configure(command=make_color_pick(idx, col_btn))
                col_btn.pack(side="left", padx=4)
                slot_widgets.append({"en": en_v, "metric": m_v, "style": st_v, "align": al_v, "y": y_v, "col_btn": col_btn})

            # Screen & Window Cast Picker Card
            cast_card = ttk.LabelFrame(right_col, text="Screen & Window Cast Source (25 FPS UDP)", style="Card.TLabelframe", padding=10)
            cast_card.pack(fill="both", expand=True)

            cast_type_var = tk.StringVar(value=cast_cfg.get("type", "monitor"))
            fit_var = tk.StringVar(value=cast_cfg.get("fit", "fit"))
            cast_on_var = tk.BooleanVar(value=bool(tray_app.cfg.get("screen_cast")))

            monitors_list = list_monitors()
            mon_map = {lbl: idx for idx, lbl in monitors_list}
            cur_mon_lbl = next((lbl for idx, lbl in monitors_list if idx == cast_cfg.get("mon_idx", 1)), monitors_list[0][1])
            mon_var = tk.StringVar(value=cur_mon_lbl)

            windows_list = list_open_windows()
            win_map = {f"{title} [{hwnd}]": (hwnd, title) for hwnd, title in windows_list}
            win_labels = list(win_map.keys())
            cur_win_lbl = next((k for k, (h, _) in win_map.items() if h == cast_cfg.get("win_hwnd")), win_labels[0] if win_labels else "")
            win_var = tk.StringVar(value=cur_win_lbl)

            def save_cast_choice(*_args) -> None:
                cast_cfg["type"] = cast_type_var.get()
                cast_cfg["fit"] = fit_var.get()
                if mon_var.get() in mon_map:
                    cast_cfg["mon_idx"] = mon_map[mon_var.get()]
                if win_var.get() in win_map:
                    hwnd, title = win_map[win_var.get()]
                    cast_cfg["win_hwnd"] = hwnd
                    cast_cfg["win_title"] = title
                tray_app.cfg["cast_source"] = copy.deepcopy(cast_cfg)
                tray_app.save_cfg()

            src_row1 = tk.Frame(cast_card, bg="#191928")
            src_row1.pack(fill="x", pady=3)
            ttk.Radiobutton(src_row1, text="Screen / Monitor:", variable=cast_type_var, value="monitor", command=save_cast_choice).pack(side="left")
            cb_mon = ttk.Combobox(src_row1, textvariable=mon_var, values=[lbl for _, lbl in monitors_list], state="readonly", width=36)
            cb_mon.pack(side="left", padx=8, fill="x", expand=True)
            cb_mon.bind("<<ComboboxSelected>>", lambda _e: (cast_type_var.set("monitor"), save_cast_choice()))

            src_row2 = tk.Frame(cast_card, bg="#191928")
            src_row2.pack(fill="x", pady=3)
            ttk.Radiobutton(src_row2, text="Open Window:      ", variable=cast_type_var, value="window", command=save_cast_choice).pack(side="left")
            cb_win = ttk.Combobox(src_row2, textvariable=win_var, values=win_labels, state="readonly", width=30)
            cb_win.pack(side="left", padx=8, fill="x", expand=True)
            cb_win.bind("<<ComboboxSelected>>", lambda _e: (cast_type_var.set("window"), save_cast_choice()))

            def refresh_windows() -> None:
                nonlocal windows_list, win_map, win_labels
                windows_list = list_open_windows()
                win_map = {f"{title} [{hwnd}]": (hwnd, title) for hwnd, title in windows_list}
                win_labels = list(win_map.keys())
                cb_win.configure(values=win_labels)
                if win_var.get() not in win_map and win_labels:
                    win_var.set(win_labels[0])

            ttk.Button(src_row2, text="↻ Refresh", command=refresh_windows).pack(side="left")

            fit_row = tk.Frame(cast_card, bg="#191928")
            fit_row.pack(fill="x", pady=(8, 6))
            tk.Label(fit_row, text="Aspect Fit:", bg="#191928", fg="#cfd3e6").pack(side="left", padx=(0, 8))
            for val, lbl in [("fit", "Fit (Black Bars)"), ("crop", "Crop Square"), ("stretch", "Stretch 64×64")]:
                ttk.Radiobutton(fit_row, text=lbl, variable=fit_var, value=val, command=save_cast_choice).pack(side="left", padx=6)

            def toggle_cast_from_studio() -> None:
                save_cast_choice()
                tray_app.toggle_cfg("screen_cast", ("eq_enabled", "pc_monitor"))
                cast_on_var.set(bool(tray_app.cfg.get("screen_cast")))
                pc_mon_var.set(bool(tray_app.cfg.get("pc_monitor")))
                cast_btn.configure(text="⏹ Stop Casting" if cast_on_var.get() else "▶ Start Screen / Window Cast")

            cast_btn = ttk.Button(
                cast_card,
                text="⏹ Stop Casting" if cast_on_var.get() else "▶ Start Screen / Window Cast",
                style="Accent.TButton",
                command=toggle_cast_from_studio,
            )
            cast_btn.pack(fill="x", pady=(6, 0))

            def refresh_preview() -> None:
                try:
                    stats = tray_app.stats_tracker.sample(tray_app.current_track_short())
                    frame64 = render_pc_monitor_frame(stats, layout)
                    zoomed = frame64.resize((240, 240), Image.Resampling.NEAREST)
                    photo = ImageTk.PhotoImage(zoomed, master=root)
                    preview_photo_ref[0] = photo
                    preview_lbl.configure(image=photo)
                    pc_mon_var.set(bool(tray_app.cfg.get("pc_monitor")))
                    cast_on_var.set(bool(tray_app.cfg.get("screen_cast")))
                except Exception:
                    pass

            def tick_loop() -> None:
                refresh_preview()
                root.after(700, tick_loop)

            refresh_preview()
            root.after(700, tick_loop)
            root.mainloop()
        finally:
            with _studio_lock:
                _studio_open = False

    threading.Thread(target=_run, daemon=True).start()
