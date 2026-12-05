#!/usr/bin/env python3
"""DeepNova Stream for Linux Mint: desktop capture -> ESP32-S3 ST7735 over USB CDC."""
from __future__ import annotations
import threading, time, queue
import tkinter as tk
from tkinter import ttk, messagebox

from dnfr_protocol import WIDTH as W, HEIGHT as H, frame_packets, stop_packet

try:
    import serial
    from serial.tools import list_ports
    from mss import mss
    from PIL import Image, ImageTk
except ImportError as exc:
    raise SystemExit(f"Missing dependency: {exc}. Install with: pip install -r requirements.txt")

class StreamApp(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("DeepNova Stream — Linux")
        self.geometry("660x470")
        self.minsize(620, 440)
        self.ser = None
        self.active_port = None
        self.ready_at = 0.0
        self.worker = None
        self.streaming = False
        self.stop_event = threading.Event()
        self.messages = queue.Queue()
        self.seq = 0
        self._build()
        self.refresh_ports()
        self.after(80, self._drain_messages)
        self.protocol("WM_DELETE_WINDOW", self.close)

    def _build(self):
        root = ttk.Frame(self, padding=12); root.pack(fill="both", expand=True)
        ttk.Label(root, text="DEEPNOVA STREAM", font=("TkDefaultFont", 16, "bold")).pack(anchor="w")
        ttk.Label(root, text="Linux desktop → USB CDC → ESP32-S3 → ST7735 160×128").pack(anchor="w", pady=(0, 10))
        conn = ttk.LabelFrame(root, text="Device", padding=8); conn.pack(fill="x")
        self.port = tk.StringVar()
        self.ports = ttk.Combobox(conn, textvariable=self.port, state="readonly", width=30); self.ports.pack(side="left", padx=(0, 6))
        ttk.Button(conn, text="Refresh", command=self.refresh_ports).pack(side="left")
        self.connect_btn = ttk.Button(conn, text="Connect", command=self.connect); self.connect_btn.pack(side="left", padx=6)
        self.status = tk.StringVar(value="Disconnected")
        ttk.Label(conn, textvariable=self.status).pack(side="left", padx=8)

        opts = ttk.LabelFrame(root, text="Capture", padding=8); opts.pack(fill="x", pady=10)
        self.monitor = tk.StringVar(value="1"); self.fps = tk.IntVar(value=10)
        self.fit = tk.StringVar(value="fit"); self.rotate = tk.StringVar(value="0")
        line = ttk.Frame(opts); line.pack(fill="x", pady=3)
        ttk.Label(line, text="Monitor").pack(side="left"); self.monbox = ttk.Combobox(line, textvariable=self.monitor, values=["1"], width=6, state="readonly"); self.monbox.pack(side="left", padx=6)
        ttk.Label(line, text="FPS").pack(side="left", padx=(14, 0)); ttk.Spinbox(line, from_=1, to=25, textvariable=self.fps, width=5).pack(side="left", padx=6)
        ttk.Label(line, text="Fit").pack(side="left", padx=(14, 0)); ttk.Combobox(line, textvariable=self.fit, values=["fit", "fill", "stretch"], width=9, state="readonly").pack(side="left", padx=6)
        ttk.Label(line, text="Rotate").pack(side="left", padx=(14, 0)); ttk.Combobox(line, textvariable=self.rotate, values=["0", "90", "180", "270"], width=6, state="readonly").pack(side="left", padx=6)

        actions = ttk.Frame(root); actions.pack(fill="x", pady=4)
        self.start_btn = ttk.Button(actions, text="Start streaming", command=self.start, state="disabled"); self.start_btn.pack(side="left")
        self.stop_btn = ttk.Button(actions, text="Stop", command=self.stop, state="disabled"); self.stop_btn.pack(side="left", padx=8)
        ttk.Label(actions, text="RGB565 · row CRC16 · complete-frame commit").pack(side="right")

        panel = ttk.LabelFrame(root, text="Preview (scaled representation)", padding=8); panel.pack(fill="both", expand=True, pady=8)
        self.preview = ttk.Label(panel, text="Connect the ESP32 and start streaming", anchor="center")
        self.preview.pack(fill="both", expand=True)
        self.stats = tk.StringVar(value="Frames: 0  |  Errors: 0")
        ttk.Label(root, textvariable=self.stats).pack(anchor="w")
        ttk.Label(root, text="Tip: close DeepNova Studio and disable the old Serial Mirror before connecting.", foreground="#777").pack(anchor="w", pady=(5, 0))

    def refresh_ports(self):
        found = list(list_ports.comports())
        # Prefer USB serial adapters; ttyS* are usually motherboard UARTs, not the ESP32.
        found.sort(key=lambda p: (0 if p.device.startswith(("/dev/ttyACM", "/dev/ttyUSB")) else 1, p.device))
        ports = [p.device for p in found]
        self.ports["values"] = ports
        if not self.ser and ports and self.port.get() not in ports: self.port.set(ports[0])
        try:
            with mss() as cap:
                count = max(1, len(cap.monitors) - 1)
                self.monbox["values"] = [str(i) for i in range(1, count + 1)]
                if int(self.monitor.get() or 1) > count: self.monitor.set("1")
        except Exception: pass

    def connect(self):
        if self.ser:
            self.disconnect(); return
        if not self.port.get():
            messagebox.showwarning("No port", "Select the ESP32-S3 serial port."); return
        try:
            chosen = self.port.get()
            self.ser = serial.Serial(chosen, 115200, timeout=0.15, write_timeout=2)
            self.active_port = chosen
            # Opening native USB CDC can reset ESP32-S3. Let firmware finish booting.
            self.ready_at = time.monotonic() + 2.5
            time.sleep(0.15); self.ser.reset_input_buffer()
            self.ports.configure(state="disabled")
            self.connect_btn.configure(text="Disconnect"); self.start_btn.configure(state="normal")
            self.status.set(f"Connected: {self.active_port} · waiting for board boot")
        except Exception as exc:
            self.ser = None; messagebox.showerror("Connection error", str(exc))

    def disconnect(self):
        self.stop()
        if self.ser:
            try: self.ser.close()
            except Exception: pass
        self.ser = None
        self.active_port = None
        self.ports.configure(state="readonly")
        self.connect_btn.configure(text="Connect"); self.start_btn.configure(state="disabled")
        self.status.set("Disconnected")

    def start(self):
        if not self.ser or self.worker and self.worker.is_alive(): return
        try: fps = max(1, min(25, int(self.fps.get())))
        except Exception: fps = 10
        self.stop_event.clear()
        try:
            wait = self.ready_at - time.monotonic()
            if wait > 0:
                self.status.set(f"Waiting {wait:.1f}s for ESP32 boot…")
                self.update_idletasks()
                time.sleep(wait)
            self.ser.reset_input_buffer()
            self.ser.write(b"DN_STREAM 1\n"); self.ser.flush()
            deadline = time.monotonic() + 3.0
            reply = ""
            while time.monotonic() < deadline:
                line = self.ser.readline().decode("ascii", errors="replace").strip()
                if not line:
                    continue
                if line.startswith("DN_STREAM;READY;"):
                    reply = line
                    break
                if line.startswith("DN_STREAM;ERR;"):
                    raise RuntimeError(f"Firmware rejected stream start: {line}")
            if not reply:
                raise RuntimeError(
                    f"No DN_STREAM READY from {self.active_port or 'serial port'} after 3 seconds.\n\n"
                    "Check that this is the ESP32-S3 port (/dev/ttyACM* or /dev/ttyUSB*), "
                    "the 1.5 firmware is flashed, DeepNova Studio is disconnected, and Serial Mirror is OFF."
                )
        except Exception as exc:
            messagebox.showerror("USB stream start failed", str(exc)); return
        self.status.set("Starting stream…")
        self.worker = threading.Thread(target=self._capture_loop, args=(fps,), daemon=True)
        self.streaming = True
        self.worker.start()
        self.start_btn.configure(state="disabled"); self.stop_btn.configure(state="normal")

    def stop(self):
        if self.worker and self.worker.is_alive():
            self.stop_event.set()
            self.worker.join(timeout=1.5)
        if self.streaming and self.ser and self.ser.is_open:
            try: self.ser.write(stop_packet(self.seq)); self.ser.flush()
            except Exception: pass
        self.streaming = False
        self.start_btn.configure(state="normal" if self.ser else "disabled")
        self.stop_btn.configure(state="disabled")
        if self.ser: self.status.set("Stream stopped")

    def _make_frame(self, raw, monitor):
        im = Image.frombytes("RGB", (monitor["width"], monitor["height"]), raw, "raw", "BGRX")
        rot = int(self.rotate.get())
        if rot: im = im.rotate(rot, expand=True)
        mode = self.fit.get()
        if mode == "stretch":
            im = im.resize((W, H), Image.Resampling.BILINEAR)
        else:
            scale = max(W / im.width, H / im.height) if mode == "fill" else min(W / im.width, H / im.height)
            nw, nh = max(1, round(im.width * scale)), max(1, round(im.height * scale))
            im = im.resize((nw, nh), Image.Resampling.BILINEAR)
            canvas = Image.new("RGB", (W, H), (0, 0, 0))
            x, y = (W - nw) // 2, (H - nh) // 2
            if mode == "fill":
                left, top = max(0, -x), max(0, -y)
                im = im.crop((left, top, left + W, top + H)); canvas = im
            else: canvas.paste(im, (x, y))
            im = canvas
        # Convert RGB888 to little-endian RGB565 (ESP32 native uint16_t layout).
        pix = im.convert("RGB").tobytes()
        out = bytearray(W * H * 2)
        j = 0
        for i in range(0, len(pix), 3):
            r, g, b = pix[i], pix[i + 1], pix[i + 2]
            value = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            out[j] = value & 255; out[j + 1] = value >> 8; j += 2
        return im, out

    def _capture_loop(self, fps):
        frames = errors = 0
        period = 1.0 / fps
        try:
            with mss() as cap:
                idx = max(1, min(len(cap.monitors) - 1, int(self.monitor.get())))
                mon = cap.monitors[idx]
                while not self.stop_event.is_set() and self.ser and self.ser.is_open:
                    start = time.monotonic()
                    shot = cap.grab(mon)
                    preview, raw = self._make_frame(shot.raw, mon)
                    seq = self.seq; self.seq = (self.seq + 1) & 0xFFFF
                    self.ser.write(frame_packets(seq, raw))
                    frames += 1
                    if frames % 3 == 0:
                        thumb = preview.resize((320, 256), Image.Resampling.NEAREST)
                        self.messages.put(("preview", thumb.copy(), frames, errors))
                    delay = period - (time.monotonic() - start)
                    if delay > 0: self.stop_event.wait(delay)
        except Exception as exc:
            self.messages.put(("error", str(exc)))
        finally:
            self.messages.put(("finished", frames, errors))

    def _drain_messages(self):
        try:
            while True:
                msg = self.messages.get_nowait()
                if msg[0] == "preview":
                    photo = ImageTk.PhotoImage(msg[1]); self.preview.configure(image=photo, text=""); self.preview.image = photo
                    self.stats.set(f"Frames sent: {msg[2]}  |  Errors: {msg[3]}")
                    self.status.set("Streaming live")
                elif msg[0] == "error": self.status.set("Stream error"); messagebox.showerror("Stream error", msg[1])
                elif msg[0] == "finished":
                    if self.streaming and self.ser and self.ser.is_open:
                        try: self.ser.write(stop_packet(self.seq)); self.ser.flush()
                        except Exception: pass
                    self.streaming = False
                    self.start_btn.configure(state="normal" if self.ser else "disabled"); self.stop_btn.configure(state="disabled")
        except queue.Empty: pass
        self.after(80, self._drain_messages)

    def close(self):
        self.stop_event.set()
        if self.worker and self.worker.is_alive(): self.worker.join(timeout=1)
        if self.ser:
            try:
                if self.streaming: self.ser.write(stop_packet(self.seq))
                self.ser.close()
            except Exception: pass
        self.destroy()


if __name__ == "__main__":
    StreamApp().mainloop()
