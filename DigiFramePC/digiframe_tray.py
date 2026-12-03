"""
DigiFrame Windows Companion (System Tray App)
---------------------------------------------
Standalone tray utility for DigiFrame 64x64 Wi-Fi Smart Clock.
Features:
  - Right-click taskbar tray menu by the clock
  - Live Desktop Audio EQ (WASAPI loopback FFT -> UDP port 4210, no BLE pairing needed)
  - Windows Now Playing sync (Spotify / YouTube / Chrome / Apple Music / VLC via WinRT GSMTC)
  - PC System Monitor mode (CPU / RAM / Battery / In-Call / Gaming card)
  - Windows Notification / Toast mirroring -> DigiFrame /api/notif
  - Live Desktop Screen Cast (64x64 RGB565 via /api/cast)
  - Quick controls: Back to Clock, Celebrate, Send Message, Focus & Pomodoro Loop, Brightness, Web Dashboard
  - Auto-discovery on local network & optional "Start with Windows" registry toggle
"""

import asyncio
import concurrent.futures
import io
import ipaddress
import json
import math
import os
import socket
import subprocess
import sys
import threading
import time
import webbrowser
import winreg
from pathlib import Path

import mss
import numpy as np
import psutil
import pyaudiowpatch as pyaudio
import pystray
import requests
import urllib3
from PIL import Image, ImageDraw, ImageEnhance
from pystray import MenuItem as Item

urllib3.disable_warnings(urllib3.exceptions.InsecureRequestWarning)

from pc_studio import (
    PcStatsTracker,
    capture_cast_source,
    default_pc_layout,
    list_monitors,
    list_open_windows,
    open_pc_studio,
    render_pc_monitor_frame,
)

try:
    from winrt.windows.media.control import (
        GlobalSystemMediaTransportControlsSessionManager as MediaManager,
        GlobalSystemMediaTransportControlsSessionPlaybackStatus as PlaybackStatus,
    )
    from winrt.windows.storage.streams import DataReader
    HAS_WINRT_MEDIA = True
except Exception:
    HAS_WINRT_MEDIA = False

try:
    from winrt.windows.ui.notifications import (
        KnownNotificationBindings,
        NotificationKinds,
    )
    from winrt.windows.ui.notifications.management import (
        UserNotificationListener,
        UserNotificationListenerAccessStatus,
    )
    HAS_WINRT_NOTIF = True
except Exception:
    HAS_WINRT_NOTIF = False


APP_NAME = "DigiFrameCompanion"
CONFIG_DIR = Path(os.environ.get("APPDATA", str(Path.home()))) / "DigiFrame"
CONFIG_PATH = CONFIG_DIR / "tray_config.json"
UDP_EQ_PORT = 4210
UDP_CAST_PORT = 4211
CAST_MAX_FPS = 25
STARTUP_REG_PATH = r"Software\Microsoft\Windows\CurrentVersion\Run"

MEETING_PROCS = {
    "zoom.exe": "Zoom Call",
    "teams.exe": "MS Teams Call",
    "ms-teams.exe": "MS Teams Call",
    "webexmta.exe": "Webex Call",
    "slack.exe": "Slack Huddle",
}

GAME_OR_MEDIA_PROCS = {
    "steamwebhelper.exe": "Steam Ready",
    "obs64.exe": "OBS Studio",
    "valorant.exe": "Playing Valorant",
    "cs2.exe": "Playing CS2",
    "minecraft.exe": "Minecraft",
    "javaw.exe": "Minecraft / Java",
    "eldenring.exe": "Elden Ring",
    "cyberpunk2077.exe": "Cyberpunk 2077",
    "fortniteclient-win64-shipping.exe": "Fortnite",
    "League of Legends.exe": "League of Legends",
}


def load_config() -> dict:
    defaults = {
        "host": "digiframe.local",
        "auto_now_playing": True,
        "now_playing_art": True,
        "eq_enabled": False,
        "pc_monitor": False,
        "toast_mirror": False,
        "screen_cast": False,
        "pc_layout": default_pc_layout(),
        "cast_source": {
            "type": "monitor",
            "mon_idx": 1,
            "win_hwnd": 0,
            "win_title": "",
            "fit": "fit",
        },
    }
    try:
        if CONFIG_PATH.exists():
            data = json.loads(CONFIG_PATH.read_text(encoding="utf-8"))
            if isinstance(data, dict):
                defaults.update(data)
    except Exception:
        pass
    return defaults


def save_config(cfg: dict) -> None:
    try:
        CONFIG_DIR.mkdir(parents=True, exist_ok=True)
        CONFIG_PATH.write_text(json.dumps(cfg, indent=2), encoding="utf-8")
    except Exception:
        pass


def get_startup_command() -> str:
    if getattr(sys, "frozen", False):
        return f'"{sys.executable}"'
    return f'"{sys.executable}" "{Path(__file__).resolve()}"'


def is_autostart_enabled() -> bool:
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, STARTUP_REG_PATH, 0, winreg.KEY_READ) as key:
            val, _ = winreg.QueryValueEx(key, APP_NAME)
            return bool(val)
    except FileNotFoundError:
        return False
    except Exception:
        return False


def set_autostart(enabled: bool) -> bool:
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, STARTUP_REG_PATH, 0, winreg.KEY_SET_VALUE) as key:
            if enabled:
                winreg.SetValueEx(key, APP_NAME, 0, winreg.REG_SZ, get_startup_command())
            else:
                try:
                    winreg.DeleteValue(key, APP_NAME)
                except FileNotFoundError:
                    pass
        return True
    except Exception:
        return False


def create_tray_icon(connected: bool = False, active_mode: str = "") -> Image.Image:
    """Draws a crisp 64x64 pixel-frame tray icon inspired by a 64x64 RGB LED matrix."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # Dark bevel outer frame
    d.rounded_rectangle([2, 2, 61, 61], radius=10, fill=(14, 18, 28, 255), outline=(65, 195, 255, 255), width=3)
    # Mini LED matrix dots / equalizer bars
    bar_colors = [
        (0, 235, 255, 255),
        (56, 255, 175, 255),
        (255, 215, 64, 255),
        (255, 92, 138, 255),
        (165, 120, 255, 255),
    ]
    heights = [22, 34, 28, 38, 20] if active_mode else [14, 24, 32, 24, 14]
    for i, h in enumerate(heights):
        x0 = 11 + i * 9
        y1 = 49
        y0 = y1 - h
        d.rectangle([x0, y0, x0 + 6, y1], fill=bar_colors[i])
    # Top corner connection status LED
    dot_col = (52, 235, 120, 255) if connected else (255, 170, 50, 255)
    d.ellipse([47, 7, 56, 16], fill=dot_col)
    return img


def ask_text_dialog(title: str, prompt: str, initial: str = "") -> str | None:
    """Opens a compact dark-styled Tkinter input box in front of active windows."""
    result: list[str | None] = [None]

    def _run() -> None:
        import tkinter as tk
        from tkinter import simpledialog

        root = tk.Tk()
        root.withdraw()
        root.attributes("-topmost", True)
        val = simpledialog.askstring(title, prompt, initialvalue=initial, parent=root)
        result[0] = val
        root.destroy()

    t = threading.Thread(target=_run)
    t.start()
    t.join()
    return result[0]


def show_info_dialog(title: str, message: str) -> None:
    def _run() -> None:
        import tkinter as tk
        from tkinter import messagebox

        root = tk.Tk()
        root.withdraw()
        root.attributes("-topmost", True)
        messagebox.showinfo(title, message, parent=root)
        root.destroy()

    threading.Thread(target=_run, daemon=True).start()


def bgr_or_rgb_to_rgb565_le_bytes(rgb_img: Image.Image) -> bytes:
    """Converts a 64x64 PIL RGB image into 8192 bytes of RGB565 little-endian."""
    arr = np.asarray(rgb_img.convert("RGB"), dtype=np.uint16)
    r5 = (arr[:, :, 0] & 0xF8) << 8
    g6 = (arr[:, :, 1] & 0xFC) << 3
    b5 = arr[:, :, 2] >> 3
    packed = (r5 | g6 | b5).astype("<u2")
    return packed.tobytes()


class DigiFrameTrayApp:
    def __init__(self) -> None:
        self.cfg = load_config()
        self.stop_event = threading.Event()
        self.session = requests.Session()
        self.resolved_ip: str | None = None
        self.last_ip_resolve = 0.0
        self.connected = False
        self.frame_info: dict = {}
        self.last_track_key = ""
        self.last_track_short = ""
        self.last_notif_ids: set[int] = set()
        self.notif_listener_ready: bool | None = None
        self.icon: pystray.Icon | None = None
        self.stats_tracker = PcStatsTracker()
        self._udp_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._host_lock = threading.Lock()

    def save_cfg(self) -> None:
        save_config(self.cfg)

    def current_track_short(self) -> str:
        return self.last_track_short

    # ---------------- Networking & Discovery ----------------

    def get_host(self) -> str:
        with self._host_lock:
            return str(self.cfg.get("host", "digiframe.local")).strip() or "digiframe.local"

    def set_host(self, host: str) -> None:
        cleaned = host.strip().replace("http://", "").replace("https://", "").rstrip("/")
        if not cleaned:
            return
        with self._host_lock:
            self.cfg["host"] = cleaned
            self.resolved_ip = None
            self.last_ip_resolve = 0.0
            save_config(self.cfg)
        self.refresh_status()

    def resolve_ip(self) -> str | None:
        host = self.get_host()
        try:
            ipaddress.ip_address(host)
            self.resolved_ip = host
            return host
        except ValueError:
            pass
        now = time.monotonic()
        if self.resolved_ip and (now - self.last_ip_resolve) < 30.0:
            return self.resolved_ip
        try:
            ip = socket.gethostbyname(host)
            self.resolved_ip = ip
            self.last_ip_resolve = now
            return ip
        except Exception:
            return self.resolved_ip

    def base_url(self) -> str:
        ip = self.resolve_ip() or self.get_host()
        return f"http://{ip}"

    def api_get(self, path: str, timeout: float = 2.0) -> requests.Response | None:
        try:
            resp = self.session.get(f"{self.base_url()}{path}", timeout=timeout)
            return resp
        except Exception:
            return None

    def api_post(self, path: str, data: dict | bytes | None = None, timeout: float = 2.0) -> bool:
        try:
            url = f"{self.base_url()}{path}"
            if isinstance(data, (bytes, bytearray)):
                r = self.session.post(
                    url,
                    data=data,
                    headers={"Content-Type": "application/octet-stream"},
                    timeout=timeout,
                )
            else:
                r = self.session.post(url, data=data or {}, timeout=timeout)
            return r.status_code < 400
        except Exception:
            return False

    def send_udp_eq(self, bands: list[int]) -> None:
        ip = self.resolve_ip()
        if not ip:
            return
        pkt = b"EQ:" + bytes(max(0, min(64, int(v * 2))) for v in bands[:16])
        try:
            self._udp_sock.sendto(pkt, (ip, UDP_EQ_PORT))
        except Exception:
            pass

    def send_udp_frame565(self, frame_8192: bytes, frame_id: int) -> None:
        ip = self.resolve_ip()
        if not ip or len(frame_8192) < 8192:
            return
        fid = frame_id & 0xFF
        try:
            for strip in range(8):
                pkt = b"DF" + bytes((fid, strip)) + frame_8192[strip * 1024:(strip + 1) * 1024]
                self._udp_sock.sendto(pkt, (ip, UDP_CAST_PORT))
                time.sleep(0.0012)
        except Exception:
            pass

    def push_cast_frame_tcp(self, frame_8192: bytes, ticker: str = "") -> bool:
        ip = self.resolve_ip() or self.get_host()
        try:
            r = self.session.post(
                f"https://{ip}/api/cast",
                data=frame_8192,
                headers={"Content-Type": "application/octet-stream"},
                verify=False,
                timeout=2.5,
            )
            if r.status_code < 400:
                if ticker:
                    self.api_post("/api/media", {"t": ticker})
                return True
            return False
        except Exception:
            return False

    def refresh_status(self) -> None:
        resp = self.api_get("/api/config", timeout=2.0)
        if resp is not None and resp.status_code == 200:
            try:
                self.frame_info = resp.json()
                self.connected = True
                if self.frame_info.get("ip"):
                    self.resolved_ip = self.frame_info["ip"]
            except Exception:
                self.connected = False
        else:
            self.connected = False
        self.update_icon_appearance()

    def discover_frame(self, silent: bool = False) -> str | None:
        # 1. Try mDNS digiframe.local first
        for candidate in ("digiframe.local", self.get_host()):
            try:
                r = requests.get(f"http://{candidate}/api/config", timeout=1.5)
                if r.status_code == 200 and "bright" in r.text:
                    ip = r.json().get("ip") or candidate
                    self.set_host(ip)
                    if not silent:
                        show_info_dialog("DigiFrame Found", f"Connected to DigiFrame at {ip}")
                    return ip
            except Exception:
                pass

        # 2. Scan local private /24 IPv4 subnets from psutil interfaces
        subnets: set[ipaddress.IPv4Network] = set()
        for addrs in psutil.net_if_addrs().values():
            for addr in addrs:
                if addr.family == socket.AF_INET and not addr.address.startswith("127.") and not addr.address.startswith("169.254."):
                    try:
                        net = ipaddress.IPv4Network(f"{addr.address}/24", strict=False)
                        subnets.add(net)
                    except Exception:
                        pass

        def _probe(ip_str: str) -> str | None:
            try:
                r = requests.get(f"http://{ip_str}/api/config", timeout=0.45)
                if r.status_code == 200 and '"clkStyle"' in r.text:
                    return ip_str
            except Exception:
                pass
            return None

        found_ip: str | None = None
        candidates = [str(host) for net in list(subnets)[:2] for host in net.hosts()]
        with concurrent.futures.ThreadPoolExecutor(max_workers=48) as pool:
            for res in pool.map(_probe, candidates):
                if res:
                    found_ip = res
                    break

        if found_ip:
            self.set_host(found_ip)
            if not silent:
                show_info_dialog("DigiFrame Found", f"Connected to DigiFrame at {found_ip}")
            return found_ip

        if not silent:
            show_info_dialog(
                "DigiFrame Not Found",
                "Could not auto-detect DigiFrame on your local Wi-Fi.\n"
                "Make sure both PC and DigiFrame are on the same network, or enter the IP shown on DigiFrame.",
            )
        return None

    # ---------------- Background Feature Workers ----------------

    def status_worker(self) -> None:
        # Initial quick discovery if default mDNS fails
        self.refresh_status()
        if not self.connected:
            self.discover_frame(silent=True)
        while not self.stop_event.wait(12.0):
            self.refresh_status()

    def eq_worker(self) -> None:
        """Captures desktop WASAPI loopback audio and streams 16 FFT bands via UDP 4210."""
        was_enabled = False
        peak_env = 0.02
        smooth = np.zeros(16, dtype=np.float32)

        while not self.stop_event.is_set():
            if not self.cfg.get("eq_enabled"):
                if was_enabled:
                    was_enabled = False
                    self.update_icon_appearance()
                self.stop_event.wait(0.25)
                continue

            if not was_enabled:
                was_enabled = True
                self.api_post("/api/ambient", {"s": "5"})
                self.update_icon_appearance()

            pa = None
            stream = None
            try:
                pa = pyaudio.PyAudio()
                wasapi_info = pa.get_host_api_info_by_type(pyaudio.paWASAPI)
                default_speakers = pa.get_device_info_by_index(wasapi_info["defaultOutputDevice"])
                loopback = None
                if default_speakers.get("isLoopbackDevice"):
                    loopback = default_speakers
                else:
                    for lb in pa.get_loopback_device_info_generator():
                        if default_speakers["name"] in lb["name"]:
                            loopback = lb
                            break
                    if loopback is None:
                        for lb in pa.get_loopback_device_info_generator():
                            loopback = lb
                            break

                if loopback is None:
                    self.stop_event.wait(1.5)
                    continue

                rate = int(loopback["defaultSampleRate"])
                ch = max(1, int(loopback["maxInputChannels"]))
                chunk = 1024 if rate <= 48000 else 2048
                stream = pa.open(
                    format=pyaudio.paInt16,
                    channels=ch,
                    rate=rate,
                    frames_per_buffer=chunk,
                    input=True,
                    input_device_index=loopback["index"],
                )

                freqs = np.fft.rfftfreq(chunk, d=1.0 / rate)
                edges = np.geomspace(45.0, min(12000.0, rate * 0.45), 17)
                band_masks = [(freqs >= edges[i]) & (freqs < edges[i + 1]) for i in range(16)]
                window = np.hanning(chunk).astype(np.float32)

                last_amb_keepalive = 0.0
                while not self.stop_event.is_set() and self.cfg.get("eq_enabled"):
                    raw = stream.read(chunk, exception_on_overflow=False)
                    samples = np.frombuffer(raw, dtype=np.int16).astype(np.float32) / 32768.0
                    if ch > 1:
                        samples = samples.reshape(-1, ch).mean(axis=1)
                    if len(samples) != chunk:
                        continue

                    mag = np.abs(np.fft.rfft(samples * window)) / (chunk * 0.5)
                    raw_bands = np.array(
                        [float(np.mean(mag[m])) if np.any(m) else 0.0 for m in band_masks],
                        dtype=np.float32,
                    )
                    # Gentle perceptual tilt toward highs
                    raw_bands *= np.linspace(0.85, 1.55, 16, dtype=np.float32)
                    cur_max = float(np.max(raw_bands))
                    peak_env = max(0.015, peak_env * 0.96, cur_max * 0.92)
                    norm = np.clip((raw_bands / peak_env) * 24.0, 0.0, 24.0)

                    # Fast attack, smooth decay
                    smooth = np.where(norm > smooth, smooth * 0.35 + norm * 0.65, smooth * 0.72 + norm * 0.28)
                    self.send_udp_eq([int(round(v)) for v in smooth])

                    now = time.monotonic()
                    if now - last_amb_keepalive > 10.0:
                        last_amb_keepalive = now
                        # Ensure frame stays in Ambient EQ mode when newly started
                        pass
            except Exception:
                self.stop_event.wait(1.0)
            finally:
                try:
                    if stream is not None:
                        stream.stop_stream()
                        stream.close()
                except Exception:
                    pass
                try:
                    if pa is not None:
                        pa.terminate()
                except Exception:
                    pass

    async def _poll_media_and_toasts(self) -> None:
        media_mgr = None
        if HAS_WINRT_MEDIA:
            try:
                media_mgr = await MediaManager.request_async()
            except Exception:
                media_mgr = None

        notif_listener = None
        if HAS_WINRT_NOTIF:
            try:
                notif_listener = UserNotificationListener.current
            except Exception:
                notif_listener = None

        while not self.stop_event.is_set():
            # 1. Windows Now Playing (GSMTC)
            if self.cfg.get("auto_now_playing") and media_mgr is not None:
                try:
                    sess = media_mgr.get_current_session()
                    if sess is not None:
                        pb = sess.get_playback_info()
                        if pb and pb.playback_status == PlaybackStatus.PLAYING:
                            props = await sess.try_get_media_properties_async()
                            title = (props.title or "").strip()
                            artist = (props.artist or "").strip()
                            src = (sess.source_app_user_model_id or "").lower()
                            key = f"{artist}|{title}|{src}"
                            if title and key != self.last_track_key:
                                self.last_track_key = key
                                self.last_track_short = (f"{artist} - {title}" if artist else title)[:24]
                                icon = "spot" if "spotify" in src else ("yt" if ("chrome" in src or "edge" in src or "firefox" in src) else "note")
                                col = "#1db954" if icon == "spot" else ("#ff4058" if icon == "yt" else "#38c8ff")
                                sub = f"{artist} - {title}" if artist else title
                                header = "SPOTIFY" if icon == "spot" else "NOW PLAYING"
                                pushed_art = False
                                if self.cfg.get("now_playing_art", True) and not self.cfg.get("screen_cast"):
                                    try:
                                        thumb_ref = getattr(props, "thumbnail", None)
                                        if thumb_ref is not None:
                                            stream = await thumb_ref.open_read_async()
                                            size = int(stream.size)
                                            if 0 < size <= 4 * 1024 * 1024:
                                                reader = DataReader(stream.get_input_stream_at(0))
                                                loaded = await reader.load_async(size)
                                                raw = bytearray(loaded)
                                                reader.read_bytes(raw)
                                                art_img = Image.open(io.BytesIO(bytes(raw))).convert("RGB")
                                                aw, ah = art_img.size
                                                side = min(aw, ah)
                                                art_sq = art_img.crop(((aw - side) // 2, (ah - side) // 2, (aw + side) // 2, (ah + side) // 2)).resize((64, 64), Image.Resampling.BILINEAR)
                                                art_sq = ImageEnhance.Color(art_sq).enhance(1.25)
                                                payload = bgr_or_rgb_to_rgb565_le_bytes(art_sq)
                                                self.api_post("/api/caststart")
                                                time.sleep(0.2)
                                                pushed_art = self.push_cast_frame_tcp(payload, sub[:90])
                                    except Exception:
                                        pushed_art = False
                                if not pushed_art:
                                    self.api_post("/api/card", {"t": header, "s": sub[:90], "i": icon, "c": col})
                except Exception:
                    pass

            # 2. Windows Toast Mirroring
            if self.cfg.get("toast_mirror") and notif_listener is not None:
                try:
                    if self.notif_listener_ready is None:
                        status = await notif_listener.request_access_async()
                        self.notif_listener_ready = status == UserNotificationListenerAccessStatus.ALLOWED
                    if self.notif_listener_ready:
                        notifs = await notif_listener.get_notifications_async(NotificationKinds.TOAST)
                        for n in notifs:
                            nid = int(n.id)
                            if nid in self.last_notif_ids:
                                continue
                            self.last_notif_ids.add(nid)
                            if len(self.last_notif_ids) > 200:
                                self.last_notif_ids = set(list(self.last_notif_ids)[-100:])
                            try:
                                binding = n.notification.visual.get_binding(KnownNotificationBindings.toast_generic)
                                if not binding:
                                    continue
                                elems = list(binding.get_text_elements())
                                lines = [e.text.strip() for e in elems if getattr(e, "text", "").strip()]
                                if not lines:
                                    continue
                                app_name = ""
                                try:
                                    app_name = (n.app_info.display_info.display_name or "").strip()
                                except Exception:
                                    pass
                                sender = app_name or lines[0]
                                body = " - ".join(lines[:2])
                                cid = (app_name or "win")[:10].lower().replace(" ", "_")
                                self.api_post("/api/notif", {"id": cid or "pc", "s": sender[:20], "t": body[:80]})
                            except Exception:
                                pass
                except Exception:
                    pass

            await asyncio.sleep(2.0)

    def winrt_worker(self) -> None:
        if not (HAS_WINRT_MEDIA or HAS_WINRT_NOTIF):
            return
        try:
            asyncio.run(self._poll_media_and_toasts())
        except Exception:
            pass

    def pc_monitor_worker(self) -> None:
        was_enabled = False
        frame_id = 0
        while not self.stop_event.is_set():
            if not self.cfg.get("pc_monitor"):
                if was_enabled:
                    was_enabled = False
                    if not self.cfg.get("screen_cast"):
                        self.api_post("/api/stop")
                    self.update_icon_appearance()
                self.stop_event.wait(0.35)
                continue

            if not was_enabled:
                if not self.resolve_ip():
                    self.discover_frame(silent=True)
                if self.api_post("/api/caststart"):
                    was_enabled = True
                    time.sleep(0.25)
                self.update_icon_appearance()

            try:
                stats = self.stats_tracker.sample(self.current_track_short())
                layout = self.cfg.get("pc_layout") or default_pc_layout()
                img64 = render_pc_monitor_frame(stats, layout)
                payload = bgr_or_rgb_to_rgb565_le_bytes(img64)
                if not self.push_cast_frame_tcp(payload):
                    self.send_udp_frame565(payload, frame_id)
                frame_id = (frame_id + 1) & 0xFF
            except Exception:
                pass
            self.stop_event.wait(1.0)

    def screen_cast_worker(self) -> None:
        was_casting = False
        while not self.stop_event.is_set():
            if not self.cfg.get("screen_cast"):
                if was_casting:
                    was_casting = False
                    if not self.cfg.get("pc_monitor"):
                        self.api_post("/api/stop")
                    self.update_icon_appearance()
                self.stop_event.wait(0.25)
                continue

            if not was_casting:
                if not self.resolve_ip():
                    self.discover_frame(silent=True)
                if self.api_post("/api/caststart"):
                    was_casting = True
                    time.sleep(0.25)
                self.update_icon_appearance()

            try:
                with mss.mss() as sct:
                    frame_id = 0
                    while not self.stop_event.is_set() and self.cfg.get("screen_cast"):
                        t0 = time.monotonic()
                        cast_cfg = self.cfg.get("cast_source") or {}
                        frame64 = capture_cast_source(sct, cast_cfg)
                        if frame64 is not None:
                            payload = bgr_or_rgb_to_rgb565_le_bytes(frame64)
                            if frame_id == 0:
                                if not self.push_cast_frame_tcp(payload):
                                    self.send_udp_frame565(payload, frame_id)
                            else:
                                self.send_udp_frame565(payload, frame_id)
                            frame_id = (frame_id + 1) & 0xFF
                        elapsed = time.monotonic() - t0
                        wait_s = max(0.005, (1.0 / CAST_MAX_FPS) - elapsed)
                        if self.stop_event.wait(wait_s):
                            break
            except Exception:
                self.stop_event.wait(0.5)

    # ---------------- Tray Menu Actions ----------------

    def update_icon_appearance(self) -> None:
        if not self.icon:
            return
        active = ""
        if self.cfg.get("screen_cast"):
            active = "Cast"
        elif self.cfg.get("eq_enabled"):
            active = "EQ"
        elif self.cfg.get("pc_monitor"):
            active = "PC"
        try:
            self.icon.icon = create_tray_icon(self.connected, active)
            ip_txt = self.resolved_ip or self.get_host()
            state_txt = f"Connected ({ip_txt})" if self.connected else f"Offline ({ip_txt})"
            if active:
                state_txt += f" • {active}"
            self.icon.title = f"DigiFrame — {state_txt}"
        except Exception:
            pass

    def toggle_cfg(self, key: str, mutually_exclusive: tuple[str, ...] = ()) -> None:
        new_val = not bool(self.cfg.get(key))
        self.cfg[key] = new_val
        if new_val:
            for other in mutually_exclusive:
                self.cfg[other] = False
        save_config(self.cfg)
        if key == "auto_now_playing" and new_val:
            self.last_track_key = ""
        if key == "eq_enabled" and not new_val:
            self.api_post("/api/stop")
        if key == "pc_monitor" and not new_val:
            self.api_post("/api/stop")
        self.update_icon_appearance()

    def on_send_message(self, _icon=None, _item=None) -> None:
        msg = ask_text_dialog("Send to DigiFrame", "Message to display on your 64×64 LED matrix:")
        if msg and msg.strip():
            self.api_post("/api/msg", {"t": msg.strip()})

    def on_show_qr_custom(self, _icon=None, _item=None) -> None:
        txt = ask_text_dialog("Show QR Code", "Enter a URL or short text to render on DigiFrame:")
        if txt and txt.strip():
            self.api_post("/api/qr", {"t": txt.strip()})

    def on_pin_sticky(self, _icon=None, _item=None) -> None:
        note = ask_text_dialog("Sticky Note", "Enter a sticky note or habit reminder:")
        if note is not None:
            self.api_post("/api/sticky", {"t": note.strip(), "bump": "1"})

    def on_set_ip(self, _icon=None, _item=None) -> None:
        val = ask_text_dialog(
            "DigiFrame Address",
            "Enter your DigiFrame IP address or hostname (default: digiframe.local):",
            initial=self.get_host(),
        )
        if val:
            self.set_host(val)

    def on_find_frame(self, _icon=None, _item=None) -> None:
        threading.Thread(target=self.discover_frame, args=(False,), daemon=True).start()

    def on_open_web(self, _icon=None, _item=None) -> None:
        webbrowser.open(self.base_url())

    def on_set_brightness(self, val: int) -> None:
        self.api_post("/api/brightness", {"v": str(val)})

    def on_quit(self, _icon=None, _item=None) -> None:
        if self.cfg.get("screen_cast"):
            self.cfg["screen_cast"] = False
            self.api_post("/api/stop")
        self.stop_event.set()
        if self.icon:
            self.icon.stop()

    def on_open_studio(self, _icon=None, _item=None) -> None:
        open_pc_studio(self)

    def select_cast_monitor(self, mon_idx: int) -> None:
        cs = self.cfg.setdefault("cast_source", {})
        cs["type"] = "monitor"
        cs["mon_idx"] = mon_idx
        save_config(self.cfg)
        if not self.cfg.get("screen_cast"):
            self.toggle_cfg("screen_cast", ("eq_enabled", "pc_monitor"))

    def select_cast_window(self, hwnd: int, title: str) -> None:
        cs = self.cfg.setdefault("cast_source", {})
        cs["type"] = "window"
        cs["win_hwnd"] = hwnd
        cs["win_title"] = title
        save_config(self.cfg)
        if not self.cfg.get("screen_cast"):
            self.toggle_cfg("screen_cast", ("eq_enabled", "pc_monitor"))

    def set_cast_fit(self, fit: str) -> None:
        cs = self.cfg.setdefault("cast_source", {})
        cs["fit"] = fit
        save_config(self.cfg)

    def _make_mon_action(self, mon_idx: int):
        return lambda: self.select_cast_monitor(mon_idx)

    def _make_mon_checked(self, mon_idx: int):
        return lambda _item: (
            (self.cfg.get("cast_source") or {}).get("type", "monitor") == "monitor"
            and (self.cfg.get("cast_source") or {}).get("mon_idx", 1) == mon_idx
        )

    def _make_win_action(self, hwnd: int, title: str):
        return lambda: self.select_cast_window(hwnd, title)

    def _make_win_checked(self, hwnd: int):
        return lambda _item: (
            (self.cfg.get("cast_source") or {}).get("type", "monitor") == "window"
            and (self.cfg.get("cast_source") or {}).get("win_hwnd", 0) == hwnd
        )

    def _make_fit_action(self, fit: str):
        return lambda: self.set_cast_fit(fit)

    def _make_fit_checked(self, fit: str):
        return lambda _item: (self.cfg.get("cast_source") or {}).get("fit", "fit") == fit

    def _build_cast_source_menu(self) -> pystray.Menu:
        def _items():
            out = [Item("🎛 Open PC Studio (Full Picker)...", self.on_open_studio), pystray.Menu.SEPARATOR]
            for idx, lbl in list_monitors():
                out.append(
                    Item(
                        f"🖥 {lbl}",
                        self._make_mon_action(idx),
                        checked=self._make_mon_checked(idx),
                    )
                )
            out.append(pystray.Menu.SEPARATOR)
            wins = list_open_windows()[:12]
            if wins:
                for hwnd, title in wins:
                    out.append(
                        Item(
                            f"🗔 {title[:36]}",
                            self._make_win_action(hwnd, title),
                            checked=self._make_win_checked(hwnd),
                        )
                    )
            else:
                out.append(Item("(No open windows found)", None, enabled=False))
            out.append(pystray.Menu.SEPARATOR)
            for val, lbl in [("fit", "Aspect: Fit (Bars)"), ("crop", "Aspect: Crop Square"), ("stretch", "Aspect: Stretch")]:
                out.append(
                    Item(
                        lbl,
                        self._make_fit_action(val),
                        checked=self._make_fit_checked(val),
                    )
                )
            return out

        return pystray.Menu(_items)

    def build_menu(self) -> pystray.Menu:
        return pystray.Menu(
            Item(lambda _: f"{'● Connected' if self.connected else '○ Connecting...'} ({self.resolved_ip or self.get_host()})", None, enabled=False),
            Item("🎛 PC Studio (Layout & Cast Picker)...", self.on_open_studio, default=True),
            pystray.Menu.SEPARATOR,
            Item(
                "🎵 Sync Now Playing (Auto)",
                lambda: self.toggle_cfg("auto_now_playing"),
                checked=lambda _: bool(self.cfg.get("auto_now_playing")),
            ),
            Item(
                "🎨 Push Album Cover Art (64×64)",
                lambda: self.toggle_cfg("now_playing_art"),
                checked=lambda _: bool(self.cfg.get("now_playing_art", True)),
            ),
            Item(
                "📊 Live Desktop Audio EQ",
                lambda: self.toggle_cfg("eq_enabled", ("pc_monitor", "screen_cast")),
                checked=lambda _: bool(self.cfg.get("eq_enabled")),
            ),
            Item(
                "🖥 Cast PC Screen / Window (25 FPS)",
                lambda: self.toggle_cfg("screen_cast", ("eq_enabled", "pc_monitor")),
                checked=lambda _: bool(self.cfg.get("screen_cast")),
            ),
            Item("📺 Pick Screen / Window / Fit", self._build_cast_source_menu()),
            Item(
                "✨ Visualizers & Scenes",
                pystray.Menu(
                    Item("💿 Vinyl Turntable (#7)", lambda: self.api_post("/api/ambient", {"s": "7"})),
                    Item("🎧 Radial Beat Ring (#8)", lambda: self.api_post("/api/ambient", {"s": "8"})),
                    Item("⚡ Bass Matrix (#9)", lambda: self.api_post("/api/ambient", {"s": "9"})),
                    Item("〰 Live Waveform (#10)", lambda: self.api_post("/api/ambient", {"s": "10"})),
                    Item("📊 Classic Equalizer (#5)", lambda: self.api_post("/api/ambient", {"s": "5"})),
                    Item("🌌 Aurora (#6)", lambda: self.api_post("/api/ambient", {"s": "6"})),
                    Item("🔁 Start Playlist Carousel", lambda: self.api_post("/api/playlist", {"on": "1"})),
                    Item("⏹ Stop Playlist", lambda: self.api_post("/api/playlist", {"on": "0"})),
                ),
            ),
            Item(
                "📱 Show QR Code",
                pystray.Menu(
                    Item("Web Dashboard QR", lambda: self.api_post("/api/qr", {"web": "1"})),
                    Item("Wi-Fi Guest QR", lambda: self.api_post("/api/qr", {"wifi": "1"})),
                    Item("Custom URL / Text...", self.on_show_qr_custom),
                ),
            ),
            Item(
                "📌 Sticky & Streak",
                pystray.Menu(
                    Item("+1d Bump Streak", lambda: self.api_post("/api/sticky", {"bump": "1"})),
                    Item("Pin Note + Bump...", self.on_pin_sticky),
                    Item("Clear Sticky", lambda: self.api_post("/api/sticky", {"clr": "1"})),
                ),
            ),
            Item(
                "⚙ PC System Monitor (Static List)",
                lambda: self.toggle_cfg("pc_monitor", ("eq_enabled", "screen_cast")),
                checked=lambda _: bool(self.cfg.get("pc_monitor")),
            ),
            Item(
                "🔔 Mirror Windows Notifications",
                lambda: self.toggle_cfg("toast_mirror"),
                checked=lambda _: bool(self.cfg.get("toast_mirror")),
            ),
            pystray.Menu.SEPARATOR,
            Item("🕒 Back to Clock", lambda: (self.cfg.update({"eq_enabled": False, "pc_monitor": False, "screen_cast": False}), save_config(self.cfg), self.api_post("/api/stop"), self.update_icon_appearance())),
            Item("🎉 Celebrate!", lambda: self.api_post("/api/celebrate")),
            Item("💬 Send Message...", self.on_send_message),
            Item(
                "🍅 Focus & Pomodoro",
                pystray.Menu(
                    Item("Start Pomodoro 25/5 Loop", lambda: self.api_post("/api/timer", {"loop": "1", "w": "1500", "b": "300"})),
                    Item("5m Break", lambda: self.api_post("/api/timer", {"s": "300"})),
                    Item("15m Focus", lambda: self.api_post("/api/timer", {"s": "900"})),
                    Item("25m Focus", lambda: self.api_post("/api/timer", {"s": "1500"})),
                    Item("Stop Timer", lambda: self.api_post("/api/timer", {"s": "0"})),
                ),
            ),
            Item(
                "☀ Brightness",
                pystray.Menu(
                    Item("Dim (15%)", lambda: self.on_set_brightness(38)),
                    Item("Medium (40%)", lambda: self.on_set_brightness(102)),
                    Item("Bright (70%)", lambda: self.on_set_brightness(178)),
                    Item("Max (100%)", lambda: self.on_set_brightness(255)),
                ),
            ),
            pystray.Menu.SEPARATOR,
            Item("🌐 Open Web Dashboard", self.on_open_web),
            Item("🔍 Auto-Find DigiFrame", self.on_find_frame),
            Item("✎ Set DigiFrame IP / Host...", self.on_set_ip),
            Item(
                "🚀 Start with Windows",
                lambda: set_autostart(not is_autostart_enabled()),
                checked=lambda _: is_autostart_enabled(),
            ),
            pystray.Menu.SEPARATOR,
            Item("Exit DigiFrame Companion", self.on_quit),
        )

    def run(self, smoke_test: bool = False) -> None:
        self.icon = pystray.Icon(
            APP_NAME,
            create_tray_icon(False, ""),
            f"DigiFrame — Starting ({self.get_host()})",
            self.build_menu(),
        )
        if smoke_test:
            # Verify all modules load, dynamic pystray submenus validate, and UI components load
            _ = create_tray_icon(True, "EQ")
            menu = self.build_menu()
            _ = bool(menu)
            for it in menu.items:
                _ = it.checked
                _ = it.enabled
                if it.submenu is not None:
                    _ = bool(it.submenu)
                    for sub_it in it.submenu.items:
                        _ = sub_it.checked
                        _ = sub_it.enabled
            _ = list_monitors()
            _ = list_open_windows()
            _ = render_pc_monitor_frame(self.stats_tracker.sample("Test Track"), self.cfg["pc_layout"])
            import PIL.ImageTk  # noqa: F401
            import tkinter.colorchooser  # noqa: F401
            print("SMOKE_OK", f"winrt_media={HAS_WINRT_MEDIA}", f"winrt_notif={HAS_WINRT_NOTIF}")
            return

        for target in (
            self.status_worker,
            self.eq_worker,
            self.winrt_worker,
            self.pc_monitor_worker,
            self.screen_cast_worker,
        ):
            threading.Thread(target=target, daemon=True).start()

        self.icon.run()


def main() -> None:
    smoke = "--smoke-test" in sys.argv
    app = DigiFrameTrayApp()
    app.run(smoke_test=smoke)


if __name__ == "__main__":
    main()
