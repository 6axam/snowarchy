#!/usr/bin/env bash
# Remove only Snowarchy's runtime files; retain preferences and backups.
set -euo pipefail
if [[ ${1:-} == --help || ${1:-} == -h ]]; then
  printf 'Usage: ./uninstall.sh\nDisables Snowarchy and removes its plugin and managed launcher. Backups and snow preferences remain.\n'
  exit 0
fi
[[ $# == 0 ]] || { echo 'Unknown argument. Use --help.' >&2; exit 1; }
for command in python3 qs omarchy omarchy-shell; do
  command -v "$command" >/dev/null || { echo "Missing command: $command" >&2; exit 1; }
done
python3 - <<'PY'
import json, shutil, subprocess, sys, time
from pathlib import Path
home = Path.home()
target = home / '.config/omarchy/plugins/maks.holiday-snow'
wrappers = [home / '.local/bin' / name for name in ('snowarchy', 'holiday-snow')]
wrapper_text = '''#!/usr/bin/env bash
# Snowarchy managed launcher
exec "$HOME/.config/omarchy/plugins/maks.holiday-snow/service/control" "${@:-toggle}"
'''
legacy_wrapper_text = '''#!/bin/sh
exec "$HOME/.config/omarchy/plugins/maks.holiday-snow/service/control" "${1:-toggle}"
'''

def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)
try:
    if target.is_symlink():
        raise RuntimeError('Plugin directory is a symlink; refusing to remove it.')
    if target.exists():
        manifest = json.loads((target / 'manifest.json').read_text())
        if manifest.get('id') != 'maks.holiday-snow':
            raise RuntimeError('Unexpected plugin manifest; refusing to remove it.')
        print('❄ Disabling Snowarchy…', flush=True)
        run('omarchy', 'plugin', 'disable', 'maks.holiday-snow')
        backend = str(target / 'service/backend')
        def running():
            return 'Process ID:' in run('qs', 'list', '-p', backend, capture_output=True, text=True).stdout
        if running():
            result = subprocess.run(['qs', 'kill', '-p', backend], capture_output=True)
            if result.returncode and running():
                raise RuntimeError('Could not stop the snow backend.')
            for _ in range(100):
                if not running():
                    break
                time.sleep(.05)
            else:
                raise RuntimeError('Backend is still running; refusing to delete its renderer.')
        shutil.rmtree(target)
        run('omarchy-shell', 'shell', 'rescanPlugins')
    for wrapper in wrappers:
        if wrapper.is_file() and not wrapper.is_symlink() and wrapper.read_text() in (wrapper_text, legacy_wrapper_text):
            wrapper.unlink()
    print('❄ Snowarchy removed. Local preferences and backups were kept.')
except Exception as error:
    print('Snowarchy uninstall failed: ' + str(error), file=sys.stderr)
    sys.exit(1)
PY
