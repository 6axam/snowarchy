#!/usr/bin/env bash
# Build and install Snowarchy into the current user's Omarchy shell.
set -euo pipefail
if [[ ${1:-} == --help || ${1:-} == -h ]]; then
  printf 'Usage: ./install.sh\nBuilds, tests, backs up and installs Snowarchy for the current user.\n'
  exit 0
fi
[[ $# == 0 ]] || { echo 'Unknown argument. Use --help.' >&2; exit 1; }
ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
missing=()
for command in python3 cmake ctest make g++ pkg-config qs omarchy omarchy-shell; do
  command -v "$command" >/dev/null || missing+=("$command")
done
if (( ${#missing[@]} )); then
  printf 'Missing commands: %s\n' "${missing[*]}" >&2
  printf 'Install build dependencies: omarchy pkg add cmake make gcc qt6-base qt6-declarative\nRun this inside a working Omarchy session with Quickshell (qs).\n' >&2
  exit 1
fi
if ! pkg-config --atleast-version=6.10.0 Qt6Core Qt6Gui Qt6Qml Qt6Quick; then
  printf 'Qt 6.10+ development packages are required.\nInstall: omarchy pkg add cmake make gcc qt6-base qt6-declarative\n' >&2
  exit 1
fi
python3 - "$ROOT" <<'PY'
import datetime, json, os, shutil, subprocess, sys, tempfile, time
from pathlib import Path

root = Path(sys.argv[1])
home = Path.home()
plugin_id = 'maks.holiday-snow'
target = home / '.config/omarchy/plugins' / plugin_id
shell_config = home / '.config/omarchy/shell.json'
wrappers = [home / '.local/bin' / name for name in ('snowarchy', 'holiday-snow')]
state = home / '.local/state/snowarchy'
wrapper_text = '''#!/usr/bin/env bash
# Snowarchy managed launcher
exec "$HOME/.config/omarchy/plugins/maks.holiday-snow/service/control" "${@:-toggle}"
'''
legacy_wrapper_text = '''#!/bin/sh
exec "$HOME/.config/omarchy/plugins/maks.holiday-snow/service/control" "${1:-toggle}"
'''


def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)

def progress(message):
    print('❄ ' + message, flush=True)

def stop_backend():
    # qs requires an existing shell.qml even when querying for no instances.
    if not (target / 'service/backend/shell.qml').is_file():
        return
    backend = str(target / 'service/backend')
    def running():
        result = run('qs', 'list', '-p', backend, capture_output=True, text=True)
        return 'Process ID:' in result.stdout
    if running():
        result = subprocess.run(['qs', 'kill', '-p', backend], capture_output=True)
        if result.returncode and running():
            raise RuntimeError('Could not stop the snow backend.')
        for _ in range(100):
            if not running():
                return
            time.sleep(.05)
        raise RuntimeError('Snow backend is still running; refusing to replace its native library.')

backup = None
mutated = False
try:
    # Reject incomplete or unexpected checkouts before any installed files change.
    manifest = json.loads((root / 'manifest.json').read_text())
    if manifest.get('id') != plugin_id or manifest.get('entryPoints', {}).get('barWidget') != 'BarWidget.qml':
        raise RuntimeError('Unexpected plugin manifest; expected maks.holiday-snow / BarWidget.qml.')
    for name in ('BarWidget.qml', 'i18n/en.json', 'service/control', 'service/backend/shell.qml', 'native/CMakeLists.txt'):
        if not (root / name).is_file():
            raise RuntimeError('Incomplete checkout: missing ' + name)
    if target.is_symlink() or any(wrapper.is_symlink() for wrapper in wrappers):
        raise RuntimeError('Plugin directory or launcher is a symlink; move it aside before installing.')
    for wrapper in wrappers:
        if wrapper.exists() and wrapper.read_text() not in (wrapper_text, legacy_wrapper_text):
            raise RuntimeError('An unrelated ' + str(wrapper) + ' exists; move it aside before installing.')
    if shell_config.exists():
        json.loads(shell_config.read_text())
    # Confirm IPC is available before spending time building or changing config.
    run('omarchy-shell', 'shell', 'ping', stdout=subprocess.DEVNULL)
    progress('Building the native snow renderer…')
    build = root / 'build/native'
    run('cmake', '-S', str(root / 'native'), '-B', str(build), '-DCMAKE_BUILD_TYPE=Release', '-DBUILD_TESTING=ON')
    run('cmake', '--build', str(build), '--parallel', str(min(os.cpu_count() or 2, 8)))
    progress('Running snow physics tests…')
    run('ctest', '--test-dir', str(build), '--output-on-failure')
    module = build / 'HolidaySnow'
    for name in ('qmldir', 'libholidaysnowplugin.so'):
        if not (module / name).is_file():
            raise RuntimeError('Build did not produce HolidaySnow/' + name)
    # Stage only runtime inputs: never copy build artifacts, caches or private backups.
    with tempfile.TemporaryDirectory(prefix='snowarchy-stage-') as temp:
        staged = Path(temp) / plugin_id
        staged.mkdir()
        for name in ('manifest.json', 'BarWidget.qml'):
            shutil.copy2(root / name, staged / name)
        shutil.copytree(root / 'i18n', staged / 'i18n', ignore=shutil.ignore_patterns('__pycache__', '*.pyc'))
        (staged / 'service/backend').mkdir(parents=True)
        shutil.copy2(root / 'service/control', staged / 'service/control')
        for path in (root / 'service/backend').iterdir():
            if path.is_file() and path.suffix in ('.qml', '.js', '.py', '.json', '.wav', '.ttf', '.txt', '.png'):
                shutil.copy2(path, staged / 'service/backend' / path.name)
        shutil.copytree(module, staged / 'service/backend/imports/HolidaySnow', ignore=shutil.ignore_patterns('*.o', '*.cpp', '*.h'))
        (staged / 'service/control').chmod(0o755)
        run('omarchy', 'plugin', 'validate', str(staged))
        progress('Saving a local backup…')
        stamp = datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
        backup = state / 'backups' / stamp
        backup.mkdir(parents=True)
        if target.exists():
            shutil.copytree(target, backup / 'plugin', symlinks=True)
        if shell_config.exists():
            shutil.copy2(shell_config, backup / 'shell.json')
        for wrapper in wrappers:
            if wrapper.exists():
                shutil.copy2(wrapper, backup / wrapper.name)
        preference = home / '.local/state/holiday-snow/enabled'
        config = json.loads(shell_config.read_text()) if shell_config.exists() else {}
        (backup / 'install-state.json').write_text(json.dumps({
            'plugin_id': plugin_id, 'previous_plugin': target.exists(),
            'disabled': plugin_id in config.get('disabledPlugins', []),
            'snow_enabled': not preference.exists() or preference.read_text().strip() == '1',
        }, indent=2) + '\n')
        progress('Stopping snow before replacing the renderer…')
        mutated = True
        if target.exists():
            run('omarchy', 'plugin', 'disable', plugin_id)
        stop_backend()
        target.parent.mkdir(parents=True, exist_ok=True)
        if target.exists():
            shutil.rmtree(target)
        shutil.copytree(staged, target)
        for wrapper in wrappers:
            wrapper.parent.mkdir(parents=True, exist_ok=True)
            wrapper.write_text(wrapper_text)
            wrapper.chmod(0o755)
        run('omarchy-shell', 'shell', 'rescanPlugins')
        run('omarchy', 'plugin', 'enable', plugin_id, '--section', 'centerEnd')
        run(str(target / 'service/control'), 'restore')
    progress('Snowarchy is installed. Use the snowflake in the bar or run snowarchy.')
    print('Backup: ' + str(backup))
except Exception as error:
    print('Snowarchy install failed: ' + str(error), file=sys.stderr)
    if mutated and backup:
        print('Your previous files are saved in: ' + str(backup), file=sys.stderr)
        print('The plugin may be disabled; fix the error and run ./install.sh again.', file=sys.stderr)
    sys.exit(1)
PY
