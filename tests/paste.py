"""Exercise the paste path against a test-only target and capture its keyboard events."""
from check import *

def run(d):
    exe=d/'paste-test.exe'
    subprocess.run(['gcc','-Os','-municode','-mwindows','-nostdlib','-include','../tests/target.h',
                    '-Wl,--entry=start','shelf.c','app.res','-o',str(exe),'-lkernel32','-luser32',
                    '-lgdi32','-lshell32','-lole32','-luuid','-lmsvcrt','-lgcc'],cwd=root/'src',check=True)
    (d/'prompttap.ini').write_bytes(b'[ui]\r\nlanguage=zh\r\n')
    data=d/'prompts';data.mkdir()
    (data/'step.txt').write_text('#!PT1\tT\t测试\t目标测试\n左{cursor}右方',encoding='utf8')
    p=subprocess.Popen([exe])
    def popup():
        return next((h for h in windows(p.pid) if class_name(h)=='#32770' and ui.IsWindowVisible(h)),None)
    def main():
        dlg=popup()
        if dlg:ui.PostMessage(dlg,k.WM_CLOSE,0,0)
        return next((h for h in windows(p.pid) if class_name(h).startswith('PromptTap_') and ui.IsWindowVisible(h)),None)
    try:
        win=wait_for(main,8)
        wait_for(lambda:ui.IsWindowVisible(win))
        ui.PostMessage(win,k.WM_COMMAND,61,0)
        q=wait_for(popup)
        assert ui.GetWindowText(q).endswith('使用模板')
        ui.PostMessage(q,k.WM_COMMAND,k.IDOK,0)
        wait_for(lambda:not ui.IsWindowVisible(win))
        time.sleep(.8)
        if popup():
            msgs=[]
            ui.EnumChildWindows(popup(),lambda h,_:msgs.append(ui.GetWindowText(h)) or True,None)
            print('Focus guard blocked test',ascii(msgs))
            ui.PostMessage(popup(),k.WM_CLOSE,0,0)
        result=(d/'input.bin').read_bytes()
        assert result==bytes([17,0,86,0,86,0,17,0,37,0,37,0,37,0,37,0]),result
        assert (d/'clip.bin').read_bytes().decode('utf16')=='左右方'
        print('PASS simulated target, captured Ctrl+V, two Left keys, no Enter')
        (d/'input.bin').unlink()
        send(win,k.WM_COMMAND,40,0)
        ui.PostMessage(win,k.WM_COMMAND,61,0)
        q=wait_for(popup)
        (d/'changed.tmp').touch()
        ui.PostMessage(q,k.WM_COMMAND,k.IDOK,0)
        wait_for(lambda:not ui.IsWindow(q))
        box=wait_for(popup)
        assert not (d/'input.bin').exists()
        ui.PostMessage(box,k.WM_CLOSE,0,0)
        wait_for(lambda:not ui.IsWindow(box))
        time.sleep(.18)
        print('PASS change of focused control blocks paste')
        send(win,k.WM_COMMAND,44,0)
        assert p.wait(4)==0
    finally:
        if p.poll() is None:p.terminate();p.wait(4)
with tempfile.TemporaryDirectory(dir=root/'tests') as d:run(Path(d))
