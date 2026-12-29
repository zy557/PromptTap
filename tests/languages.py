"""Switch UI languages without replacing a draft or translating user content."""
from check import *

def test(d):
    exe=d/'bilingual.exe'
    subprocess.run(['gcc','-Os','-municode','-mwindows','-nostdlib','-include','../tests/mock.h',
                    '-Wl,--entry=start','shelf.c','app.res','-o',str(exe),'-lkernel32','-luser32',
                    '-lgdi32','-lshell32','-lole32','-luuid','-lmsvcrt','-lgcc'],cwd=root/'src',check=True)
    ini=d/'prompttap.ini'
    ini.write_bytes(b'[ui]\r\nlanguage=zh\r\n[keys]\r\nindex=1\r\npaste=1\r\n')
    data=d/'prompts'; data.mkdir()
    original=b'#!PT1\tP\tWork\tMy Note\r\nTest note'
    (data/'note.txt').write_bytes(original)
    def dialog():
        return next((h for h in windows(p.pid) if class_name(h)=='#32770' and ui.IsWindowVisible(h)),None)
    def start():
        return next((h for h in windows(p.pid) if class_name(h).startswith('PromptTap_') and ui.IsWindowVisible(h)),None)
    def cmd(n):send(win,k.WM_COMMAND,n,0)
    def control(n):return ui.GetDlgItem(win,n)
    def popup(n):
        ui.PostMessage(win,k.WM_COMMAND,n,0)
        return wait_for(dialog)
    def finish(dlg,ok=False):
        ui.PostMessage(dlg,k.WM_COMMAND,1 if ok else 2,0)
        wait_for(lambda:not ui.IsWindow(dlg))
        time.sleep(.09)
    p=subprocess.Popen([exe])
    try:
        win=wait_for(start)
        assert read(control(13))=='新建'
        enter(control(10),'Note')
        cmd(13)
        enter(control(26),'未保存 / Draft')
        enter(control(12),'内容\r\n第二行')
        send(control(27),k.BM_CLICK,0,0)
        assert read(control(13))=='New' and read(control(18))=='Save'
        assert read(control(26))=='未保存 / Draft' and read(control(12))=='内容\r\n第二行'
        assert b'language=en' in ini.read_bytes() and b'paste=1' in ini.read_bytes()
        cmd(18)
        enter(control(10),'内容')
        cmd(27)
        assert read(control(10))=='内容' and read(control(13))=='新建'
        cmd(27)
        cmd(44); assert p.wait(4)==0
        p=subprocess.Popen([exe])
        win=wait_for(start)
        assert read(control(13))=='New'
        print('PASS live switching, draft, search, preferences and restart')
        q=popup(71)
        assert read(q).endswith('Keyboard shortcuts') and read(ui.GetDlgItem(q,405))=='Clear'
        screenshot(q,'keys_en.png')
        finish(q)
        for i in range(24):
            q=popup(70)
            box=ui.GetDlgItem(q,422)
            assert send(box,k.LB_GETCOUNT,0,0)==24
            send(box,k.LB_SETCURSEL,i,0)
            send(q,k.WM_COMMAND,422 | k.LBN_SELCHANGE<<16,box)
            name=read(ui.GetDlgItem(q,423)).split('  ·  ')[0]
            body=read(ui.GetDlgItem(q,424))
            assert '[[Input=' in body and all(ord(c)<0x4e00 for c in name+body)
            if i==2: screenshot(q,'gallery_en.png')
            finish(q,True)
            assert read(control(26))==name and read(control(12))==body
            if i==0: screenshot(win,'draft_en.png')
            cmd(18)
            q=popup(62)
            assert read(q).endswith('Use template') and read(ui.GetDlgItem(q,1))=='Copy'
            for j in range(320,328):
                f=user.GetDlgItem(q,j)
                if f and not read(f): enter(f,'Sample')
            wait_for(lambda:ui.IsWindowEnabled(ui.GetDlgItem(q,1)))
            assert '[[Input=' not in read(ui.GetDlgItem(q,311)).split('摘要：')[0]
            finish(q)
        assert (data/'note.txt').read_bytes()==original and len(list(data.glob('*.txt')))==26
        cmd(27)
        q=popup(70);assert read(q).endswith('模板库')
        finish(q)
        cmd(44); assert p.wait(4)==0
        print('PASS all 24 English templates saved and previewed, existing library untouched')
    finally:
        if p.poll() is None: p.terminate(); p.wait(4)

with tempfile.TemporaryDirectory(dir=root/'tests') as d:test(Path(d))
