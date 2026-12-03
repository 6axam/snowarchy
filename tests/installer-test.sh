#!/usr/bin/env bash
# Isolated integration tests; never uses the real HOME or running desktop.
set -euo pipefail
ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
python3 - "$ROOT" <<'PY'
import json, os, shutil, subprocess, sys, tempfile
from pathlib import Path
root = Path(sys.argv[1])
with tempfile.TemporaryDirectory(prefix='snowarchy-installer-test-') as temp:
    temp = Path(temp)
    source, home, binaries = temp/'checkout', temp/'home', temp/'bin'
    for directory in (source, home, binaries): directory.mkdir()
    for name in ('install.sh', 'uninstall.sh'): shutil.copy2(root/name, source/name)
    for name in ('i18n', 'service/backend', 'native'): (source/name).mkdir(parents=True)
    (source/'manifest.json').write_text(json.dumps({'id':'maks.holiday-snow','entryPoints':{'barWidget':'BarWidget.qml'}}))
    for name in ('BarWidget.qml','i18n/en.json','service/backend/shell.qml','native/CMakeLists.txt'):
        (source/name).write_text('{}')
    (source/'service/backend/secret.bak').write_text('not runtime')
    (source/'service/backend/imports/HolidaySnow').mkdir(parents=True)
    (source/'service/backend/imports/HolidaySnow/libholidaysnowplugin.so').write_text('stale')
    (source/'service/control').write_text('#!/bin/sh\nprintf "%s\\n" "$*" >> "$HOME/control.log"\n')
    mock = '''#!/usr/bin/env python3
import json, os, sys
from pathlib import Path
name=Path(sys.argv[0]).name
home=Path.home()
with (home/'commands.log').open('a') as log: log.write(name+' '+' '.join(sys.argv[1:])+'\\n')
if name=='pkg-config' and os.environ.get('FAIL_DEPS'): sys.exit(1)
if name=='ctest' and os.environ.get('FAIL_TESTS'): sys.exit(1)
if name=='cmake' and '-B' in sys.argv:
 build=Path(sys.argv[sys.argv.index('-B')+1]); (build/'HolidaySnow').mkdir(parents=True,exist_ok=True)
 (build/'HolidaySnow/qmldir').write_text('module HolidaySnow')
 (build/'HolidaySnow/libholidaysnowplugin.so').write_text('fresh native module')
if name=='qs':
 if sys.argv[1]=='list' and not (Path(sys.argv[-1])/'shell.qml').exists(): sys.exit(255)
 if sys.argv[1]=='list' and (home/'backend-running').exists(): print('Process ID: 1234')
 if sys.argv[1]=='kill':
  (home/'backend-running').unlink(missing_ok=True)
  if os.environ.get('KILL_RACE'): sys.exit(255)
if name=='omarchy':
 if sys.argv[2]=='validate': sys.exit(0)
 config=home/'.config/omarchy/shell.json'; data=json.loads(config.read_text()) if config.exists() else {}
 if sys.argv[2]=='disable': data['disabledPlugins']=['maks.holiday-snow']
 if sys.argv[2]=='enable': data.pop('disabledPlugins',None)
 config.parent.mkdir(parents=True,exist_ok=True); config.write_text(json.dumps(data))
'''
    for name in ('cmake','ctest','pkg-config','qs','omarchy','omarchy-shell'):
        path=binaries/name; path.write_text(mock); path.chmod(0o755)
    env = dict(os.environ, HOME=str(home), PATH=str(binaries)+':/usr/bin:/bin')
    def invoke(name, extra=None, ok=True):
        result=subprocess.run(['bash',str(source/name)],cwd='/',env=dict(env,**(extra or {})),capture_output=True,text=True)
        if (result.returncode==0) != ok:
            raise AssertionError(result.stdout+result.stderr)
        return result
    invoke('install.sh',{'FAIL_DEPS':'1'},ok=False)
    assert not (home/'.config').exists() and not (home/'.local').exists(), list(home.rglob('*'))
    invoke('install.sh',{'FAIL_TESTS':'1'},ok=False)
    assert not (home/'.config').exists() and not (home/'.local').exists(), list(home.rglob('*'))
    invoke('install.sh')
    target=home/'.config/omarchy/plugins/maks.holiday-snow'
    assert (target/'service/backend/imports/HolidaySnow/libholidaysnowplugin.so').read_text()=='fresh native module'
    assert not (target/'service/backend/secret.bak').exists()
    for alias in ('snowarchy','holiday-snow'): assert os.access(home/'.local/bin'/alias,os.X_OK)
    pref=home/'.local/state/holiday-snow/enabled'; pref.parent.mkdir(parents=True); pref.write_text('0\n')
    (target/'old-version-marker').write_text('old')
    # Accept the legacy launcher when upgrading an existing local installation.
    (home/'.local/bin/holiday-snow').write_text('#!/bin/sh\nexec "$HOME/.config/omarchy/plugins/maks.holiday-snow/service/control" "${1:-toggle}"\n')
    (home/'backend-running').write_text('running')
    invoke('install.sh',{'KILL_RACE':'1'})
    backups=list((home/'.local/state/snowarchy/backups').iterdir())
    assert len(backups)==2 and any((b/'plugin/old-version-marker').exists() for b in backups)
    assert pref.read_text()=='0\n' and not (home/'backend-running').exists()
    assert not (target/'old-version-marker').exists()
    assert (home/'control.log').read_text().splitlines()==['restore','restore']
    # Uninstall retains unrelated commands, state and other plugins.
    other=home/'.config/omarchy/plugins/other'; other.mkdir(); (other/'keep').touch()
    (home/'.local/bin/snowarchy').write_text('#!/bin/sh\necho unrelated\n')
    invoke('uninstall.sh')
    assert not target.exists() and (other/'keep').exists() and pref.exists()
    assert (home/'.local/bin/snowarchy').exists() and not (home/'.local/bin/holiday-snow').exists()
    assert len(list((home/'.local/state/snowarchy/backups').iterdir()))==2
    invoke('uninstall.sh')
print('Installer integration tests passed (isolated HOME; mocked build and desktop).')
PY
