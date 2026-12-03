#!/usr/bin/env python3
"""Exercise weekend preferences in a temporary HOME; never touches the desktop."""
import json
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='snowarchy-weekend-') as temporary:
    base = Path(temporary)
    home, binaries = base / 'home', base / 'bin'
    home.mkdir(); binaries.mkdir()
    state = home / '.local/state/holiday-snow'
    state.mkdir(parents=True)
    weather = state / 'weather.json'
    preference = state / 'enabled'
    preference.write_text('1\n')
    weather.write_text(json.dumps({'density': 2, 'wind': 45, 'tractor': True}))
    mock = binaries / 'qs'
    mock.write_text('''#!/usr/bin/env python3
import sys
if sys.argv[1] != 'list': raise SystemExit('Weekend must not stop or restart the snow backend')
print('Process ID: 1234')
''')
    mock.chmod(0o755)
    env = dict(os.environ, HOME=str(home), PATH=str(binaries) + ':/usr/bin:/bin')
    def run(command):
        return subprocess.check_output([str(root / 'service/control'), command], env=env, text=True)
    assert json.loads(run('status'))['weekend'] is False
    run('weekend')
    on = json.loads(weather.read_text())
    assert on == {'density': 2, 'wind': 45, 'tractor': True, 'weekend': True}
    status = json.loads(run('status'))
    assert status['weekend'] is True and status['enabled'] and status['running']
    assert preference.read_text() == '1\n'
    run('calm')
    assert json.loads(weather.read_text())['wind'] == 0
    assert json.loads(weather.read_text())['weekend'] is True
    run('weekend')
    back = json.loads(weather.read_text())
    assert back['weekend'] is False and back['tractor'] is True and back['density'] == 2
    assert preference.read_text() == '1\n'
print('PASS: persistent weekend toggle, snow remains enabled, weather preserved, calm CLI retained')
