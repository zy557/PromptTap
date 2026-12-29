"""Run against a disposable library. No desktop keystrokes or clipboard access."""
from check import *
import re

def run(d):
    exe=d/'shortcuts.exe'
    subprocess.run(['gcc','-Os','-municode','-mwindows','-nostdlib','-include','../tests/keys.h',
                    '-Wl,--entry=start','shelf.c','app.res','-o',str(exe),'-lkernel32','-luser32',
                    '-lgdi32','-lshell32','-lole32','-luuid','-lmsvcrt','-lgcc'],cwd=root/'src',check=True)
    data=d/'prompts'
    data.mkdir()
    (data/'sample.txt').write_text('Alpha',encoding='utf8')
    ini=d/'prompttap.ini'
    ini.write_bytes(b'[ui]\r\nlanguage=zh\r\n[keys]\r\nindex=3\r\npaste=0\r\n')
    def popup():
        return next((h for h in windows(p.pid) if class_name(h)=='#32770' and ui.IsWindowVisible(h)),None)
    def main():
        if p.poll() is not None: raise RuntimeError(p.returncode)
        h=popup()
        if h: ui.PostMessage(h,k.WM_CLOSE,0,0)
        return next((h for h in windows(p.pid) if class_name(h).startswith('PromptTap_') and ui.IsWindowVisible(h)),None)
    def key(h,vk,mods=''):
        for name in ('shift','control','alt'):
            f=d/(name+'.tmp')
            if name in mods: f.touch()
            elif f.exists(): f.unlink()
        ui.PostMessage(h,k.WM_KEYDOWN,vk,1)
        time.sleep(.11)
    def dialog(n):
        ui.PostMessage(win,k.WM_COMMAND,n,0)
        return wait_for(popup)
    def finish(q,ok):
        ui.PostMessage(q,k.WM_COMMAND,k.IDOK if ok else k.IDCANCEL,0)
        wait_for(lambda:not ui.IsWindow(q))
        time.sleep(.08)
    def select(q,id,i):
        ctl=ui.GetDlgItem(q,id)
        combo=id==421
        send(ctl,k.CB_SETCURSEL if combo else k.LB_SETCURSEL,i,0)
        send(q,k.WM_COMMAND,id|((k.CBN_SELCHANGE if combo else k.LBN_SELCHANGE)<<16),ctl)
    def field(n): return ui.GetDlgItem(q,n)
    def click(n): send(win,k.WM_COMMAND,n,0)
    def done(): click(44); assert p.wait(4)==0
    p=subprocess.Popen([exe])
    try:
        win=wait_for(main,8)
        search,edit=[ui.GetDlgItem(win,n) for n in (10,12)]
        key(search,k.VK_RETURN,'shift')
        assert ui.IsWindowVisible(win) and not (d/'clip.bin').exists()
        click(66)
        send(edit,k.EM_SETSEL,5,5)
        key(edit,k.VK_RETURN,'shift')
        assert read(edit)=='Alpha\r\n',repr(read(edit))
        key(edit,k.VK_RETURN)
        assert read(edit)=='Alpha\r\n\r\n'
        enter(edit,'Beta');click(18)
        key(search,k.VK_RETURN,'control shift')
        wait_for(lambda:(d/'input.bin').exists())
        assert (d/'input.bin').read_bytes()==bytes([17,0,86,0,86,0,17,0])
        assert (d/'clip.bin').read_bytes().decode('utf-16le')=='Beta'
        (d/'input.bin').unlink()
        click(40)
        print('PASS Shift+Enter, plain Enter, Ctrl+Shift+Enter, no unintended paste')
        key(search,0xbc,'control')
        q=wait_for(popup)
        assert send(field(401),k.LB_GETCOUNT,0,0)==25
        assert read(field(403))=='Alt + Shift + P'
        select(q,401,1)
        screenshot(q,'keys.png')
        assert read(field(403))=='Ctrl + Shift + Enter'
        key(field(403),k.VK_RETURN,'shift')
        assert '保留' in read(field(407))
        key(field(403),k.VK_F2)
        assert '冲突' in read(field(407))
        key(field(403),k.VK_F6)
        assert read(field(403))=='F6'
        select(q,401,0)
        key(field(403),ord('9'),'control alt')
        assert read(field(403))=='Ctrl + Alt + 9'
        finish(q,True)
        assert b'v1=03390075' in ini.read_bytes() and b'paste=0' in ini.read_bytes()
        key(search,k.VK_F6)
        wait_for(lambda:(d/'input.bin').exists())
        click(40); done()
        p=subprocess.Popen([exe])
        win=wait_for(main,8)
        q=dialog(71)
        assert read(field(403))=='Ctrl + Alt + 9'
        saved=ini.read_bytes()
        # Occupy a different chord and ensure a rejected save keeps the previous registration.
        if user.RegisterHotKey(None,52,3,ord('8')):
            try:
                key(field(403),ord('8'),'control alt')
                send(q,k.WM_COMMAND,k.IDOK,0)
                assert '占用' in read(field(407)) and ini.read_bytes()==saved
                assert not user.RegisterHotKey(None,53,3,ord('9'))
                print('PASS busy system hotkey rolls back without changing the active binding')
            finally:
                user.UnregisterHotKey(None,52)
            finish(q,False)
            q=dialog(71)
        select(q,401,1); assert read(field(403))=='F6'
        send(q,k.WM_COMMAND,405,0); assert read(field(403))=='未设置'
        send(q,k.WM_COMMAND,406,0); assert read(field(403))=='Ctrl + Shift + Enter'
        send(q,k.WM_COMMAND,408,0); finish(q,False)
        q=dialog(71);select(q,401,1);assert read(field(403))=='F6'
        finish(q,False)
        print('PASS legacy migration, custom global/paste shortcuts, persistence, conflicts, clear/reset/cancel')
        search,edit,title=[ui.GetDlgItem(win,n) for n in (10,12,26)]
        key(search,ord('B'),'control')
        q=wait_for(popup)
        count=lambda:send(field(422),k.LB_GETCOUNT,0,0)
        assert count()==24
        select(q,421,1)
        assert count()==3,count()
        select(q,421,0)
        enter(field(420),'no-such-item'); assert count()==0 and not ui.IsWindowEnabled(field(1))
        enter(field(420),'lwjd');assert count()==1 and '论文精读' in read(field(423))
        enter(field(420),'fabric');assert count()==3
        key(field(420),k.VK_DOWN)
        assert 'analyze_claims' in read(field(425))
        enter(field(420),'Git diff'); assert count()==1
        enter(field(420),'')
        select(q,422,8)
        screenshot(q,'gallery.png')
        titles=[]
        for i in range(24):
            select(q,422,i)
            name=read(field(423)).split('  ·  ')[0]
            body=read(field(424))
            assert name not in titles and '[[Input=' in body and read(field(425))
            assert len(re.findall(r'\[\[Input=[^\]]+\]\]',body))==body.count('[[')
            assert '{clipboard}' in body or '{cursor}' in body
            titles.append(name)
        finish(q,False)
        assert read(edit)=='Beta'
        print('PASS gallery, categories, search by pinyin/body/source, arrows, cancellation')
        for i,name in enumerate(titles):
            q=dialog(70);select(q,422,i)
            body=read(field(424))
            finish(q,True)
            assert read(title)==name and read(edit)==body
            assert len(list(data.glob('*.txt')))==i+1
            click(18)
            assert len(list(data.glob('*.txt')))==i+2
            q=dialog(62)
            assert read(q).endswith('使用模板'),name
            for n in range(320,328):
                f=user.GetDlgItem(q,n)
                if f and not read(f): enter(f,'sample')
            wait_for(lambda:ui.IsWindowEnabled(field(1)))
            assert '[[Input=' not in read(field(311)).split('摘要：')[0]
            finish(q,False)
        print('PASS all 24 templates create drafts, save and expand in preview')
        done()
    finally:
        if p.poll() is None: p.terminate(); p.wait(4)
with tempfile.TemporaryDirectory(dir=root/'tests') as d: run(Path(d))
