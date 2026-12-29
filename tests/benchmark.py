"""Measure the release EXE, without using the user's library, clipboard or settings."""
from check import *
import json
import statistics

def measure(folder):
    exe=folder/'PromptTap.exe'
    shutil.copy2(root/exe.name,exe)
    # Use the legacy Ctrl+Alt+K fallback to avoid the installed instance's default.
    (folder/'prompttap.ini').write_bytes(b'[ui]\r\nlanguage=zh\r\n[keys]\r\nindex=1\r\n')
    data=folder/'prompts'
    data.mkdir()
    for i in range(100):
        line=f'Prompt {i:03}\r\n'
        (data/f'p{i}.txt').write_bytes((line+'A'*(1024-len(line))).encode('ascii'))
    p=subprocess.Popen([exe])
    def visible():
        for h in windows(p.pid):
            if ui.IsWindowVisible(h):
                if class_name(h)=='#32770': raise RuntimeError('Choose a free hotkey for the benchmark')
                if class_name(h).startswith('PromptTap_'): return h
    try:
        win=wait_for(visible,10)
        assert send(ui.GetDlgItem(win,11),k.LB_GETCOUNT,0,0)==100
        process=psutil.Process(p.pid)
        def sample():
            time.sleep(1.5)
            mem=process.memory_info()
            return [mem.private,mem.rss]
        shown=sample()
        send(win,k.WM_COMMAND,15,0)
        assert not ui.IsWindowVisible(win)
        hidden=sample()
        send(win,k.WM_COMMAND,44,0)
        assert p.wait(4)==0
        return shown+hidden
    finally:
        if p.poll() is None: p.terminate();p.wait(4)

if __name__=='__main__':
    rows=[]
    for _ in range(5):
        with tempfile.TemporaryDirectory(dir=root/'tests') as folder:
            rows.append(measure(Path(folder)))
    report=dict(exe_bytes=(root/'PromptTap.exe').stat().st_size,windows_build=sys.getwindowsversion().build,
                columns=['open_private','open_working_set','tray_private','tray_working_set'],
                samples_bytes=rows,median_MiB=[round(statistics.median(col)/1048576,2) for col in zip(*rows)])
    print(json.dumps(report,indent=2))
