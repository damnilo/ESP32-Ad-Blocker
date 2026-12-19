
import json
import tkinter as tk
from urllib import request, error

BASE = "http://192.168.0.50"

def api_get(path):
    with request.urlopen(BASE + path, timeout=5) as resp:
        return json.loads(resp.read().decode())

def api_send(path, method, body=None, timeout=5):
    data = None
    headers = {}

    if body is not None:
        data = json.dumps(body).encode()
        headers["Content-Type"] = "application/json"

    req = request.Request(BASE + path, data=data, headers=headers, method=method)

    with request.urlopen(req, timeout=timeout) as resp:
        return json.loads(resp.read().decode())

def refresh():
    try:
        st = api_get("/api/status")
        lists = api_get("/api/lists")
    except Exception as exc:
        message.set("Error: " + str(exc))
        return

    status_text.set(
            "queries: %s\nblocked: %s\npercentage: %s\nlast: %s\npause: %s\nuptime: %s\ntemp: %s C"
            % (st["queries"], st["blocked"], st["percent"], st["last_blocked"], st["paused"], st["uptime_s"], st["temp_c"])
    )

    white.delete(0, tk.END)
    for name in lists["whitelist"]:
        white.insert(tk.END, name)

    black.delete(0, tk.END)
    for name in lists["blacklist"]:
        black.insert(tk.END, name)

    message.set("refreshed")

def toggle():
    try:
        api_send("/api/toggle", "POST")
        refresh()
    except Exception as exc:
        message.set("Error: " + str(exc))

def add_to(path):
    name = domain.get().strip().lower()
    if name == "":
        message.set("Write domain")
        return
    
    try:
        api_send(path, "POST", {"domain": name})
        domain.set("")
        refresh()
    except Exception as exc:
        message.set("Error: " + str(exc))

def remove_from(path, box):
    selected = box.curselection()
    if not selected:
        message.set("Choose a domain from list")
        return
    
    name = box.get(selected[0])
    try:
        api_send(path, "DELETE", {"domain": name})
        refresh()
    except Exception as exc:
        message.set("Error: " + str(exc))

def update_list():
    message.set("Updating...")
    root.update()

    try:
        result = api_send("/api/update", "POST", timeout=60)
        message.set("Updated, domain: " + str(result["domains"]))
        refresh()
    except Exception as exc:
        message.set("Error: " + str(exc))

root = tk.Tk()
root.title("ESP32 Ad Blocker")

status_text = tk.StringVar(value="Status: ...")
message = tk.StringVar(value="")
domain = tk.StringVar()

tk.Label(root, textvariable=status_text, justify="left").pack(anchor="w")
tk.Label(root, textvariable=message).pack(anchor="w")

white = tk.Listbox(root, height=8)
black = tk.Listbox(root, height=8)
white.pack()
black.pack()

tk.Entry(root, textvariable=domain).pack()

tk.Button(root, text="Refresh", command=refresh).pack()
tk.Button(root, text="Pause / Continue", command=toggle).pack()
tk.Button(root, text="Add to whitelist", command=lambda: add_to("/api/whitelist")).pack()
tk.Button(root, text="Remove from whitelist", command=lambda: remove_from("/api/whitelist", white)).pack()
tk.Button(root, text="Add to blacklist", command=lambda: add_to("/api/blacklist")).pack()
tk.Button(root, text="Remove from blacklist", command=lambda: remove_from("/api/blacklist", black)).pack()
tk.Button(root, text="Update list", command=update_list).pack()

root.after(100, refresh)
root.mainloop()
