"""SystemStateManager GUI - connects to SystemStateManager.elf on PS5."""

import os
import socket
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk


DEFAULT_HOST = "192.168.69.44"
SERVER_PORT = 9112
DEPLOY_PORT = 9021
TIMEOUT = 5.0


def send_command(host: str, port: int, cmd: str) -> str:
    try:
        with socket.create_connection((host, port), timeout=TIMEOUT) as s:
            s.sendall((cmd + "\n").encode())
            data = b""
            while b"\n" not in data:
                chunk = s.recv(512)
                if not chunk:
                    break
                data += chunk
            return data.decode(errors="replace").strip()
    except OSError as e:
        return f"ERR connect: {e}"


def deploy_elf(host: str, path: str) -> str:
    try:
        with open(path, "rb") as f:
            data = f.read()
        with socket.create_connection((host, DEPLOY_PORT), timeout=10) as s:
            s.sendall(data)
        return f"OK deployed {os.path.basename(path)} ({len(data)} bytes)"
    except OSError as e:
        return f"ERR deploy: {e}"


class SystemStateManagerGUI(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("PS5 SystemStateManager")
        self.resizable(False, False)
        self._build()

    def _build(self):
        pad = {"padx": 8, "pady": 5}

        conn_frame = ttk.LabelFrame(self, text="Connection & Deploy")
        conn_frame.grid(row=0, column=0, columnspan=2, sticky="ew", **pad)

        ttk.Label(conn_frame, text="PS5 IP:").grid(row=0, column=0, sticky="w", padx=4)
        self.host_var = tk.StringVar(value=DEFAULT_HOST)
        ttk.Entry(conn_frame, textvariable=self.host_var, width=16).grid(row=0, column=1, padx=4)

        ttk.Button(conn_frame, text="Ping Server", command=self._ping).grid(row=0, column=2, padx=8)
        ttk.Button(conn_frame, text="Deploy Payload (ELF)...", command=self._deploy_payload).grid(
            row=0, column=3, padx=8
        )

        self._default_elf_dir = os.path.dirname(__file__)

        pwr_frame = ttk.LabelFrame(self, text="System State")
        pwr_frame.grid(row=1, column=0, sticky="nsew", **pad)

        btn_cfg = [
            ("REBOOT", "#1565C0", "#E3F2FD", self._reboot,
             "Restart PS5\nsceSystemServiceRequestReboot()"),
            ("SHUTDOWN", "#B71C1C", "#FFEBEE", self._shutdown,
             "Power off PS5\nsceShellCoreUtilRequestShutdown(2)"),
            ("REST MODE", "#E65100", "#FFF3E0", self._restmode,
             "Enter Rest Mode (S3)\nsceSystemStateMgrEnterStandby(0)"),
            ("EJECT", "#1B5E20", "#E8F5E9", self._eject,
             "Eject disc\n/dev/cd0 CDIOCEJECT"),
        ]

        for i, (label, bg, fg, cmd, tip) in enumerate(btn_cfg):
            frame = tk.Frame(pwr_frame, bg=fg, relief="groove", bd=2)
            frame.grid(row=i, column=0, pady=6, padx=10, sticky="ew")

            tk.Button(
                frame,
                text=label,
                bg=bg,
                fg="white",
                activebackground=bg,
                activeforeground="white",
                font=("Segoe UI", 13, "bold"),
                width=14,
                command=cmd,
            ).pack(side="left", padx=8, pady=6)

            tk.Label(
                frame,
                text=tip,
                bg=fg,
                font=("Consolas", 8),
                justify="left",
                fg="#555555",
            ).pack(side="left", padx=4, pady=4)

        notes_frame = ttk.LabelFrame(self, text="Mapping")
        notes_frame.grid(row=1, column=1, sticky="nsew", **pad)

        notes_text = (
            "TCP port: 9112\n"
            "Deploy port: 9021\n\n"
            "REBOOT:\n"
            "  SystemStateManager_Reboot()\n\n"
            "SHUTDOWN:\n"
            "  SystemStateManager_Shutdown()\n"
            "  sceShellCoreUtilRequestShutdown(2)\n\n"
            "REST MODE:\n"
            "  SystemStateManager_RestMode()\n"
            "  sceSystemStateMgrEnterStandby(0)\n\n"
            "EJECT:\n"
            "  SystemStateManager_EjectDisc()\n"
            "  /dev/cd0 CDIOCALLOW + CDIOCEJECT"
        )
        tk.Label(notes_frame, text=notes_text, font=("Consolas", 8), justify="left", anchor="nw").pack(
            padx=8, pady=8, fill="both"
        )

        self.status_var = tk.StringVar(value="Ready - deploy SystemStateManager.elf, then Ping")
        ttk.Label(self, textvariable=self.status_var, relief="sunken", anchor="w").grid(
            row=2, column=0, columnspan=2, sticky="ew", padx=8, pady=(0, 8)
        )

    def _host(self):
        return self.host_var.get().strip()

    def _cmd(self, cmd: str) -> str:
        resp = send_command(self._host(), SERVER_PORT, cmd)
        self.status_var.set(f"{cmd} -> {resp}")
        return resp

    def _ping(self):
        self.status_var.set("Pinging...")
        self.update()
        resp = self._cmd("STATUS")
        if resp.startswith("OK"):
            messagebox.showinfo("Ping", f"Server reachable!\n{resp}")
        else:
            messagebox.showerror("Ping", f"No response:\n{resp}\n\nDeploy SystemStateManager.elf first.")

    def _confirm_action(self, action: str, detail: str) -> bool:
        return messagebox.askyesno(
            f"Confirm {action}",
            f"Are you sure you want to {action} the PS5?\n\n{detail}\n\nThis action will be immediate.",
            icon="warning",
        )

    def _reboot(self):
        if not self._confirm_action("REBOOT", "The PS5 will restart immediately."):
            return
        resp = self._cmd("REBOOT")
        if resp.startswith("OK"):
            self.status_var.set("Rebooting... PS5 will disconnect shortly.")
        else:
            messagebox.showerror("Reboot Failed", resp)

    def _shutdown(self):
        if not self._confirm_action("SHUTDOWN", "The PS5 should power off immediately."):
            return
        resp = self._cmd("SHUTDOWN")
        if resp.startswith("OK"):
            self.status_var.set("Shutting down... PS5 will disconnect shortly.")
        else:
            messagebox.showerror("Shutdown Failed", resp)

    def _restmode(self):
        if not self._confirm_action(
            "REST MODE",
            "The PS5 will enter rest mode.\nLED: White Blink -> Orange -> Orange Blink -> suspended",
        ):
            return
        resp = self._cmd("RESTMODE")
        if resp.startswith("OK"):
            self.status_var.set("Entering rest mode... LED should change color.")
        elif resp.startswith("ERR"):
            messagebox.showerror("Rest Mode Failed", resp)
        else:
            self.status_var.set(f"RESTMODE -> {resp}")

    def _eject(self):
        resp = self._cmd("EJECT")
        if resp.startswith("OK"):
            self.status_var.set(f"Eject sent -> {resp}")
        else:
            messagebox.showerror("Eject Failed", resp)

    def _deploy_payload(self):
        path = filedialog.askopenfilename(
            title="Select PS5 ELF payload",
            filetypes=[("PS5 ELF", "*.elf"), ("All files", "*.*")],
            initialdir=self._default_elf_dir,
        )
        if not path:
            return
        self.status_var.set(f"Deploying {os.path.basename(path)}...")
        self.update()

        def _do():
            result = deploy_elf(self._host(), path)
            self.after(0, lambda: self.status_var.set(result))

        threading.Thread(target=_do, daemon=True).start()


if __name__ == "__main__":
    app = SystemStateManagerGUI()
    app.mainloop()
