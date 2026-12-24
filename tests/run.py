"""Тесты интерфейса digitalwall. Запуск: py tests\\run.py [--no-build] [имя теста ...]

Собирает во временной папке копию программы, где работа с фильтрами Windows (WFP) заменена
заглушками, и гоняет её на отдельном невидимом рабочем столе. Настоящий файрвол не затрагивается.
"""
import os, re, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = Path(tempfile.gettempdir()).resolve() / 'digitalwall-tests'
TIMEOUT = 120


def build():
    import stub
    stub.prepare(HERE.parent, OUT / 'build')
    env = dict(os.environ, _CL_='/MP4', VSLANG='1033')
    r = subprocess.run(['cmd', '/c', str(OUT / 'build' / 'build.bat')], env=env, stdin=subprocess.DEVNULL, capture_output=True)
    if r.returncode:
        log = (r.stdout + r.stderr).decode('utf-8', 'replace')
        bad = [l for l in log.splitlines() if 'error' in l]
        sys.exit('Сборка не удалась:\n' + '\n'.join(bad[:20] or log.splitlines()[-20:]))

    # every WFP call must be stubbed: the tested copy must not import the WFP library
    if b'fwpuclnt.dll' in (OUT / 'build' / 'bin' / '64' / 'digitalwall.exe').read_bytes().lower():
        (OUT / 'build' / 'bin' / '64' / 'digitalwall.exe').unlink()
        sys.exit('В тестовой сборке остались вызовы WFP, запускать её нельзя.')


def run(path):
    env = dict(os.environ, PYTHONIOENCODING='utf-8', DW_TESTS=str(OUT))
    p = subprocess.Popen([sys.executable, str(path)], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        out = p.communicate(timeout=TIMEOUT)[0]
    except subprocess.TimeoutExpired:
        # only this test and the copy it has started
        subprocess.run(['taskkill', '/F', '/T', '/PID', str(p.pid)], capture_output=True)
        out = p.communicate()[0] + b'\nFAIL timeout'
    return path.stem, p.returncode == 0, out.decode('utf-8', 'replace').strip()


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    args = sys.argv[1:]
    names = [a for a in args if a != '--no-build']
    tests = sorted(HERE.glob('test_*.py'))
    unknown = [n for n in names if not any(n in t.stem for t in tests)]
    if unknown:
        sys.exit('Нет таких тестов: ' + ', '.join(unknown))
    if names:
        tests = [t for t in tests if any(n in t.stem for n in names)]
    started = time.time()
    if '--no-build' not in args:
        build()
        print(f'Сборка: {time.time() - started:.0f} с', flush=True)
    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(run, tests))
    for name, ok, out in results:
        passed = len(re.findall(r'(?m)^ok ', out))
        print(f'{"OK  " if ok else "FAIL"} {name}: {passed} проверок')
        if not ok:
            print('\n'.join('     ' + l for l in out.splitlines() if not l.startswith('ok ')))
    print(f'Всего: {time.time() - started:.0f} с. Скриншоты: {OUT / "shots"}')
    sys.exit(any(not ok for _, ok, _ in results))


if __name__ == '__main__':
    main()
