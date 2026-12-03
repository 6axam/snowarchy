#!/usr/bin/env python3
"""Read-only RSS/PSS report for the installed Snowarchy backend and its children."""
import json
import re
import subprocess
from pathlib import Path

backend = Path.home() / '.config/omarchy/plugins/maks.holiday-snow/service/backend'
listing = subprocess.check_output(['qs', 'list', '-p', str(backend)], text=True)
match = re.search(r'Process ID:\s*(\d+)', listing)
if not match:
    raise SystemExit('Snowarchy is not running.')
main = int(match[1])
parents = {}
for entry in Path('/proc').iterdir():
    if not entry.name.isdecimal():
        continue
    try:
        parents[int(entry.name)] = int((entry / 'stat').read_text().rsplit(')', 1)[1].split()[1])
    except (OSError, ValueError, IndexError):
        pass
pids = {main}
while True:
    children = {pid for pid, parent in parents.items() if parent in pids}
    if children <= pids:
        break
    pids |= children
rows = []
for pid in sorted(pids):
    try:
        content = Path(f'/proc/{pid}/smaps_rollup').read_text()
        values = dict((key, int(amount)) for key, amount in re.findall(r'^(\w+):\s+(\d+) kB$', content, re.M))
        rows.append({'pid': pid, 'rss_MiB': round(values.get('Rss', 0) / 1024, 2),
                     'pss_MiB': round(values.get('Pss', 0) / 1024, 2),
                     'private_MiB': round((values.get('Private_Clean', 0) + values.get('Private_Dirty', 0)) / 1024, 2)})
    except OSError:
        pass
print(json.dumps({'processes': rows, 'total_pss_MiB': round(sum(row['pss_MiB'] for row in rows), 2),
                  'total_rss_MiB': round(sum(row['rss_MiB'] for row in rows), 2)}, indent=2))
