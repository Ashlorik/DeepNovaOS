"""DeepNova Studio - live UI tuner for DeepNovaOS 1.6 over USB CDC serial.

This is a host-side configurator, not a Windows kernel driver. It talks to the
firmware's NOVA_UI line protocol and can preview the home layout locally.
"""
from __future__ import annotations
import tkinter as tk
from tkinter import ttk, messagebox
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    serial = None
    list_ports = None

THEMES = ["Midnight", "Matrix", "Cyberpunk", "Ocean", "Terminal", "Light", "Mono"]
ACCENTS = ["Capri", "Cyan", "Green", "Amber", "Blue", "Violet"]
PALETTES = [
    ("#080612", "#1a1630", "#ff286a"), ("#000a02", "#04200c", "#32ff78"),
    ("#0c0a00", "#2c2404", "#ffb000"), ("#020a16", "#08223c", "#00c8ff"),
    ("#0c0600", "#261400", "#ffb000"), ("#ececf2", "#ccccda", "#5050ff"),
    ("#0a0a0a", "#242424", "#b0b0b0")
]
ACCENT_COLORS = ["#ff286a", "#00c8ff", "#32ff78", "#ffb000", "#508cff", "#b464ff"]

class DeepNovaStudio(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("DeepNova Studio 1.6")
        self.geometry("940x690")
        self.minsize(820, 620)
        self.ser = None
        self.pending = {}
        self.rx_buffer = bytearray()
        self.values = dict(bright=200, accent=0, theme=0, offx=0, offy=0,
                           invert=1, rgb=0, portrait=0, home=100, gap=4, row=12,
                           style=0, wall=1, cols=3, radius=5, clock=1, battery=1, anim=1)
        self._build()
        self.refresh_ports()
        self.after(100, self._poll_serial)

    def _build(self):
        root = ttk.Frame(self, padding=12); root.pack(fill="both", expand=True)
        top = ttk.Frame(root); top.pack(fill="x")
        ttk.Label(top, text="DEEPNOVA STUDIO", font=("Segoe UI", 17, "bold")).pack(side="left")
        ttk.Label(top, text="Live interface tuning · USB Serial", foreground="#777").pack(side="left", padx=14)
        conn = ttk.LabelFrame(root, text="Connection", padding=8); conn.pack(fill="x", pady=(10,8))
        self.port_var = tk.StringVar()
        self.port_box = ttk.Combobox(conn, textvariable=self.port_var, width=18, state="readonly")
        self.port_box.pack(side="left", padx=4)
        ttk.Button(conn, text="Refresh", command=self.refresh_ports).pack(side="left", padx=4)
        self.connect_btn = ttk.Button(conn, text="Connect", command=self.toggle_connection); self.connect_btn.pack(side="left", padx=4)
        self.status = ttk.Label(conn, text="Not connected", foreground="#b36b20"); self.status.pack(side="left", padx=12)
        body = ttk.Frame(root); body.pack(fill="both", expand=True)
        left = ttk.Frame(body); left.pack(side="left", fill="both", expand=True, padx=(0,10))
        right = ttk.LabelFrame(body, text="Live preview", padding=10); right.pack(side="right", fill="y")

        display = ttk.LabelFrame(left, text="Display", padding=8); display.pack(fill="x", pady=5)
        self._slider(display, "Brightness", "bright", 10, 255)
        self._slider(display, "Panel offset X", "offx", -16, 16)
        self._slider(display, "Panel offset Y", "offy", -16, 16)
        row = ttk.Frame(display); row.pack(fill="x", pady=3)
        ttk.Label(row, text="Theme").pack(side="left")
        self.theme_var = tk.StringVar(value=THEMES[0])
        theme = ttk.Combobox(row, textvariable=self.theme_var, values=THEMES, state="readonly", width=15)
        theme.pack(side="left", padx=8); theme.bind("<<ComboboxSelected>>", self._theme_changed)
        ttk.Label(row, text="Accent").pack(side="left", padx=(14,0))
        self.accent_var = tk.StringVar(value=ACCENTS[0])
        accent = ttk.Combobox(row, textvariable=self.accent_var, values=ACCENTS, state="readonly", width=12)
        accent.pack(side="left", padx=8); accent.bind("<<ComboboxSelected>>", self._accent_changed)
        toggles = ttk.Frame(display); toggles.pack(fill="x", pady=3)
        self.invert_var = tk.BooleanVar(value=True); self.rgb_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(toggles, text="Invert panel", variable=self.invert_var, command=lambda:self._set("invert", int(self.invert_var.get()))).pack(side="left")
        ttk.Checkbutton(toggles, text="RGB/BGR swap", variable=self.rgb_var, command=lambda:self._set("rgb", int(self.rgb_var.get()))).pack(side="left", padx=12)

        layout = ttk.LabelFrame(left, text="Layout", padding=8); layout.pack(fill="x", pady=5)
        self.portrait_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(layout, text="Portrait home screen (vertical)", variable=self.portrait_var,
                        command=lambda:self._set("portrait", int(self.portrait_var.get()))).pack(anchor="w")
        self._slider(layout, "Home tile scale", "home", 80, 100)
        self._slider(layout, "Tile spacing", "gap", 2, 8)
        self._slider(layout, "Menu row height", "row", 10, 16)
        extra = ttk.LabelFrame(left, text="Appearance", padding=8); extra.pack(fill="x", pady=5)
        self.style_var = tk.StringVar(value="Cards")
        self.wall_var = tk.StringVar(value="Grid")
        line = ttk.Frame(extra); line.pack(fill="x", pady=2)
        ttk.Label(line, text="Home style").pack(side="left")
        st = ttk.Combobox(line, textvariable=self.style_var, values=["Cards","Outline","Neon"], state="readonly", width=12)
        st.pack(side="left", padx=6); st.bind("<<ComboboxSelected>>", lambda _ : self._set("style", ["Cards","Outline","Neon"].index(self.style_var.get())))
        ttk.Label(line, text="Wallpaper").pack(side="left", padx=(10,0))
        wa = ttk.Combobox(line, textvariable=self.wall_var, values=["Plain","Grid","Scanlines","Stars"], state="readonly", width=12)
        wa.pack(side="left", padx=6); wa.bind("<<ComboboxSelected>>", lambda _ : self._set("wall", ["Plain","Grid","Scanlines","Stars"].index(self.wall_var.get())))
        self._slider(extra, "Landscape columns", "cols", 2, 3)
        self._slider(extra, "Corner radius", "radius", 2, 8)
        checks = ttk.Frame(extra); checks.pack(fill="x", pady=2)
        self.clock_var=tk.BooleanVar(value=True); self.battery_var=tk.BooleanVar(value=True); self.anim_var=tk.BooleanVar(value=True)
        ttk.Checkbutton(checks,text="Clock",variable=self.clock_var,command=lambda:self._set("clock",int(self.clock_var.get()))).pack(side="left")
        ttk.Checkbutton(checks,text="Battery",variable=self.battery_var,command=lambda:self._set("battery",int(self.battery_var.get()))).pack(side="left",padx=8)
        ttk.Checkbutton(checks,text="Selection pulse",variable=self.anim_var,command=lambda:self._set("anim",int(self.anim_var.get()))).pack(side="left",padx=8)
        actions = ttk.Frame(left); actions.pack(fill="x", pady=10)
        ttk.Button(actions, text="Read from device", command=self.read_device).pack(side="left")
        ttk.Button(actions, text="Save to device", command=self.save_device).pack(side="left", padx=8)
        ttk.Button(actions, text="Reset preview", command=self.reset_preview).pack(side="left")
        ttk.Label(left, text="Changes are previewed locally and sent live. Save writes persistent settings.\nTurn off Serial Mirror before connecting; Studio uses 115200 baud USB CDC.",
                  foreground="#777", justify="left").pack(anchor="w", pady=4)

        self.preview = tk.Canvas(right, width=320, height=410, bg="#171717", highlightthickness=0)
        self.preview.pack()
        ttk.Label(right, text="Preview is an approximation of the device home screen.", wraplength=300,
                  foreground="#777").pack(anchor="w", pady=(8,0))
        self._draw_preview()

    def _slider(self, parent, label, key, lo, hi):
        line = ttk.Frame(parent); line.pack(fill="x", pady=2)
        ttk.Label(line, text=label, width=19).pack(side="left")
        var = tk.DoubleVar(value=self.values[key])
        value_label = ttk.Label(line, text=str(self.values[key]), width=5, anchor="e")
        value_label.pack(side="right")
        scale = ttk.Scale(line, from_=lo, to=hi, variable=var,
                          command=lambda v,k=key,l=value_label:self._slider_changed(k, v, l))
        scale.pack(side="left", fill="x", expand=True, padx=8)
        setattr(self, f"var_{key}", var)

    def _slider_changed(self, key, raw, label):
        value = int(round(float(raw))); self.values[key] = value; label.configure(text=str(value))
        self._draw_preview(); self._debounce(key, value)

    def _debounce(self, key, value):
        old = self.pending.get(key)
        if old: self.after_cancel(old)
        self.pending[key] = self.after(180, lambda:self._set(key, value))

    def _set(self, key, value):
        self.values[key] = int(value); self._draw_preview()
        if self.ser and self.ser.is_open:
            try: self.ser.write(f"NOVA_UI {key} {int(value)}\n".encode("ascii"))
            except Exception as e: self._set_status(f"Serial error: {e}", True)

    def _theme_changed(self, _=None):
        v = THEMES.index(self.theme_var.get()); self._set("theme", v)

    def _accent_changed(self, _=None):
        v = ACCENTS.index(self.accent_var.get()); self._set("accent", v)

    def refresh_ports(self):
        ports = [] if list_ports is None else [p.device for p in list_ports.comports()]
        self.port_box["values"] = ports
        if ports and self.port_var.get() not in ports: self.port_var.set(ports[0])

    def toggle_connection(self):
        if self.ser:
            try: self.ser.close()
            except Exception: pass
            self.ser = None; self.connect_btn.configure(text="Connect"); self._set_status("Disconnected"); return
        if serial is None:
            messagebox.showerror("Missing dependency", "Install dependencies first:\npython -m pip install -r requirements.txt"); return
        port = self.port_var.get()
        if not port: messagebox.showwarning("Select port", "Select the ESP32-S3 COM port first."); return
        try:
            self.ser = serial.Serial(port, 115200, timeout=0.02, write_timeout=0.2)
            time.sleep(0.15); self.ser.reset_input_buffer(); self.rx_buffer.clear()
            self.connect_btn.configure(text="Disconnect"); self._set_status(f"Connected: {port}", False)
            self.after(900, self.read_device)
        except Exception as e:
            self.ser = None; messagebox.showerror("Connection failed", str(e))

    def read_device(self):
        if not self.ser: return
        self.ser.write(b"NOVA_UI?\n")
        self._set_status("Reading device settings…", False)

    def save_device(self):
        if not self.ser: messagebox.showinfo("Not connected", "Connect to the ESP32 first."); return
        self.ser.write(b"NOVA_UI save\n"); self._set_status("Settings saved to NVS", False)

    def reset_preview(self):
        defaults = dict(bright=200, accent=0, theme=0, offx=0, offy=0, invert=1, rgb=0,
                        portrait=0, home=100, gap=4, row=12, style=0, wall=1, cols=3,
                        radius=5, clock=1, battery=1, anim=1)
        for k,v in defaults.items():
            self.values[k]=v
            if hasattr(self,f"var_{k}"): getattr(self,f"var_{k}").set(v)
        self.theme_var.set(THEMES[0]); self.accent_var.set(ACCENTS[0])
        self.invert_var.set(True); self.rgb_var.set(False); self.portrait_var.set(False)
        self.style_var.set("Cards"); self.wall_var.set("Grid")
        self.clock_var.set(True); self.battery_var.set(True); self.anim_var.set(True)
        self._draw_preview()

    def _apply_device_values(self, line):
        if not line.startswith("NOVA_UI;"): return
        for pair in line.strip().split(";")[1:]:
            if "=" not in pair: continue
            k,v=pair.split("=",1)
            if k in self.values:
                try: self.values[k]=int(v)
                except ValueError: pass
        for k in ("bright","offx","offy","home","gap","row"):
            if hasattr(self,f"var_{k}"): getattr(self,f"var_{k}").set(self.values[k])
        self.theme_var.set(THEMES[self.values["theme"]%len(THEMES)])
        self.accent_var.set(ACCENTS[self.values["accent"]%len(ACCENTS)])
        self.invert_var.set(bool(self.values["invert"])); self.rgb_var.set(bool(self.values["rgb"]))
        self.portrait_var.set(bool(self.values["portrait"]))
        self.style_var.set(["Cards","Outline","Neon"][self.values["style"]%3])
        self.wall_var.set(["Plain","Grid","Scanlines","Stars"][self.values["wall"]%4])
        self.clock_var.set(bool(self.values["clock"])); self.battery_var.set(bool(self.values["battery"]))
        self.anim_var.set(bool(self.values["anim"]))
        self._draw_preview(); self._set_status("Device settings synchronized", False)

    def _poll_serial(self):
        if self.ser and self.ser.is_open:
            try:
                waiting = self.ser.in_waiting
                if waiting:
                    self.rx_buffer.extend(self.ser.read(waiting))
                    while b"\n" in self.rx_buffer:
                        raw, _, rest = self.rx_buffer.partition(b"\n")
                        self.rx_buffer = bytearray(rest)
                        line = raw.decode("utf-8", errors="ignore").strip()
                        if line.startswith("NOVA_UI;"): self._apply_device_values(line)
            except Exception as e: self._set_status(f"Serial error: {e}", True)
        self.after(100,self._poll_serial)

    def _set_status(self, text, error=False):
        self.status.configure(text=text, foreground="#b33a3a" if error else "#26834a")

    def _draw_preview(self):
        c=self.preview;c.delete("all")
        theme=self.values["theme"]%len(PALETTES); bg,panel,accent=PALETTES[theme]
        if self.values["accent"]<len(ACCENT_COLORS): accent=ACCENT_COLORS[self.values["accent"]]
        portrait=bool(self.values["portrait"]); w,h=(256,320) if portrait else (320,256)
        x0=(320-w)//2;y0=12
        c.create_rectangle(x0,y0,x0+w,y0+h,fill=bg,outline="#777")
        if self.values["wall"] == 1:
            for gx in range(x0, x0+w, 20): c.create_line(gx,y0+22,gx,y0+h,fill=panel)
            for gy in range(y0+22, y0+h, 20): c.create_line(x0,gy,x0+w,gy,fill=panel)
        elif self.values["wall"] == 2:
            for gy in range(y0+25, y0+h, 7): c.create_line(x0,gy,x0+w,gy,fill=panel)
        c.create_rectangle(x0,y0,x0+w,y0+22,fill=panel,outline="")
        c.create_text(x0+10,y0+11,text="DEEPNOVA",fill=accent,anchor="w",font=("Segoe UI",9,"bold"))
        names=["Tools","Games","Demos","Network","Files","System","Settings"]
        gap=self.values["gap"]
        if portrait:
            cols=2;tile_w=(w-12-gap)//2;tile_h=max(24,int(30*self.values["home"]/100));start_y=y0+31
        else:
            cols=2 if self.values["cols"] == 2 else 3
            tile_w=(w-12-(cols-1)*gap)//cols
            rows=(len(names)+cols-1)//cols
            tile_h=max(18,min(56,int((h-58-(rows-1)*gap)/rows))*self.values["home"]/100);start_y=y0+38
        for i,name in enumerate(names):
            col=i%cols;row=i//cols
            xx=x0+6+col*(tile_w+gap); yy=start_y+row*(tile_h+gap)
            selected=(i==1)
            style=self.values["style"]
            fill=(accent if selected and style==0 else (bg if style==1 else panel))
            outline=accent if selected or style==2 else "#777"
            c.create_rectangle(xx,yy,xx+tile_w,yy+tile_h,fill=fill,outline=outline,width=2 if selected else 1)
            if style==2: c.create_rectangle(xx+3,yy+3,xx+6,yy+tile_h-3,fill=accent,outline="")
            text_color=bg if selected and style==0 else (accent if selected else ("#eeeeee" if theme!=5 else "#222222"))
            c.create_text(xx+tile_w/2,yy+tile_h/2,text=name,fill=text_color,font=("Segoe UI",8))
        c.create_text(x0+w/2,y0+h-9,text="STICK MOVE   A OPEN   B BACK",fill="#888",font=("Segoe UI",7))

    def destroy(self):
        if self.ser:
            try:self.ser.close()
            except Exception:pass
        super().destroy()

if __name__ == "__main__":
    DeepNovaStudio().mainloop()
