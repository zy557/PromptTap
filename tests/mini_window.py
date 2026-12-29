"""Launch the actual .cmd with isolated files, then close the grid without selecting a row."""
import os, subprocess, time, shutil, tempfile
from pathlib import Path
import win32gui,win32process,win32con
import psutil

root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(dir=root/'tests') as temp:
    dest=Path(temp)
    (dest/'prompttap.ini').write_bytes(b'[ui]\r\nlanguage=zh\r\n')
    (dest/'prompts').mkdir()
    (dest/'prompts'/'sample.txt').write_text('中文多行提示词\n第二行',encoding='utf8')
    mini=Path(shutil.copy2(root/'PromptTapMini.cmd',dest))
    info=subprocess.STARTUPINFO()
    info.dwFlags=subprocess.STARTF_USESHOWWINDOW
    info.wShowWindow=win32con.SW_HIDE
    p=subprocess.Popen([os.environ['ComSpec'],'/d','/c',str(mini)],cwd=temp,
                       creationflags=subprocess.CREATE_NEW_CONSOLE,startupinfo=info,
                       stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    try:
        end=time.monotonic()+16
        while time.monotonic()<end and p.poll() is None:
            children={c.pid for c in psutil.Process(p.pid).children(recursive=True)}
            grids=[]
            def visit(h,_):
                if win32process.GetWindowThreadProcessId(h)[1] in children and win32gui.IsWindowVisible(h):
                    grids.append(h)
                return True
            win32gui.EnumWindows(visit,None)
            if grids:
                h=grids[0]
                title=win32gui.GetWindowText(h)
                print('mini window:',title,win32gui.GetClassName(h))
                time.sleep(1.2)
                win32gui.PostMessage(h,win32con.WM_CLOSE,0,0)
                assert 'PromptTap' in title and '复制' in title
                time.sleep(1)
                if p.poll() is None and win32gui.IsWindow(h):
                    win32gui.PostMessage(h,win32con.WM_KEYDOWN,win32con.VK_ESCAPE,0)
                    win32gui.PostMessage(h,win32con.WM_KEYUP,win32con.VK_ESCAPE,0)
                assert p.wait(timeout=10)==0
                print('passed: actual Windows PowerShell grid and exit')
                break
            time.sleep(.12)
        else:
            if p.poll() is not None: print(p.stdout.read().decode('utf-8','replace')[:1000])
            raise RuntimeError('Grid did not appear')
    finally:
        if p.poll() is None:
            for c in psutil.Process(p.pid).children(recursive=True): c.terminate()
            p.terminate()
            p.wait(timeout=5)
