#!/usr/bin/env python3
"""Report only cursor coordinates via Hyprland IPC; never captures keys or clicks."""
import json, os, socket, sys, time
signature=os.environ.get('HYPRLAND_INSTANCE_SIGNATURE','')
path=f'/run/user/{os.getuid()}/hypr/{signature}/.socket.sock'
previous=None
while True:
    started=time.monotonic()
    try:
        with socket.socket(socket.AF_UNIX,socket.SOCK_STREAM) as connection:
            connection.settimeout(.08)
            connection.connect(path)
            connection.sendall(b'j/cursorpos')
            payload=bytearray()
            while len(payload)<4096:
                part=connection.recv(4096)
                if not part: break
                payload.extend(part)
        value=json.loads(payload)
        position=(float(value['x']),float(value['y']))
        if position!=previous:
            print(json.dumps(position,separators=(',',':')),flush=True)
            previous=position
    except (OSError,ValueError,KeyError):
        time.sleep(.2)
    time.sleep(max(0,.034-(time.monotonic()-started)))
