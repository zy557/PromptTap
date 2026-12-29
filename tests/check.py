"""Exercise only an isolated copy of the built application on Windows."""
import ctypes as C
import os
import shutil
import subprocess
import tempfile
import time
from pathlib import Path
from ctypes import wintypes as w
import psutil
from PIL import Image
import win32gui as ui
import win32ui
import win32con as k
import win32process as proc
import sys
mock='--mock' in sys.argv

root = Path(__file__).resolve().parents[1]
user = C.windll.user32
user.SetProcessDpiAwarenessContext(C.c_void_p(-4))
user.SendMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]
user.SendMessageW.restype = w.LPARAM
send = user.SendMessageW
def enter(hwnd, value):
    buf = C.create_unicode_buffer(value)
    send(hwnd, k.EM_SETSEL, 0, -1)
    send(hwnd, k.EM_REPLACESEL, 1, C.addressof(buf))
def read(hwnd):
    length = send(hwnd, k.WM_GETTEXTLENGTH, 0, 0)
    buf = C.create_unicode_buffer(length+1)
    send(hwnd, k.WM_GETTEXT, length+1, C.addressof(buf))
    return buf.value
def class_name(hwnd):
    try:
        return ui.GetClassName(hwnd)
    except ui.error as exc:
        if exc.winerror!=1400: raise
        return ''
def windows(pid):
    found = []
    def visit(h, _):
        try:
            if proc.GetWindowThreadProcessId(h)[1]==pid:
                found.append(h)
        except ui.error as exc:
            if exc.winerror!=1400: raise
        return True
    ui.EnumWindows(visit, None)
    return found
def wait_for(test, timeout=4):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        result = test()
        if result: return result
        time.sleep(.05)
    raise RuntimeError('Timeout at '+str(test.__code__.co_firstlineno))
def screenshot(hwnd, name):
    time.sleep(.3)
    x,y,r,b=ui.GetWindowRect(hwnd)
    width,height=r-x,b-y
    hdc=ui.GetWindowDC(hwnd)
    dc=win32ui.CreateDCFromHandle(hdc)
    target=dc.CreateCompatibleDC()
    bmp=win32ui.CreateBitmap()
    bmp.CreateCompatibleBitmap(dc,width,height)
    target.SelectObject(bmp)
    assert user.PrintWindow(hwnd,target.GetSafeHdc(),2)
    img=Image.frombuffer('RGB',(width,height),bmp.GetBitmapBits(True),'raw','BGRX',0,1)
    img.save(root/'tests'/name)
    ui.DeleteObject(bmp.GetHandle())
    target.DeleteDC()
    dc.DeleteDC()
    ui.ReleaseDC(hwnd,hdc)
def report(pid, title):
    m=psutil.Process(pid).memory_info()
    print(title, 'working_set', m.rss,'private_bytes',m.private,flush=True)
def exercise(d):
    exe=d/'test-shelf.exe'
    if mock:
        subprocess.run(['gcc','-Os','-municode','-mwindows','-nostdlib','-include','../tests/mock.h',
                        '-Wl,--entry=start','shelf.c','app.res','-o',str(exe),
                        '-lkernel32','-luser32','-lgdi32','-lshell32','-lole32','-luuid','-lmsvcrt','-lgcc'],
                       cwd=root/'src',check=True)
    else:
        shutil.copy2(root/'PromptTap.exe',exe)
    (d/'prompttap.ini').write_bytes(b'[ui]\r\nlanguage=zh\r\n')
    data=d/'prompts'
    data.mkdir()
    p=subprocess.Popen([exe])
    def dialog():
        return next((h for h in windows(p.pid) if class_name(h)=='#32770' and ui.IsWindowVisible(h)),None)
    try:
        def main_window():
            if p.poll() is not None: raise RuntimeError('Exited: '+hex(p.returncode & 0xffffffff))
            modal=dialog()
            if modal: ui.PostMessage(modal,k.WM_CLOSE,0,0)
            return next((h for h in windows(p.pid) if class_name(h).startswith('PromptTap_') and ui.IsWindowVisible(h)),None)
        win=wait_for(main_window,8)
        find=lambda n:ui.GetDlgItem(win,n)
        query,lst,edit=find(10),find(11),find(12)
        def press(n):
            send(win,k.WM_COMMAND,n,0)
            time.sleep(.1)
        def toggle():
            send(win,k.WM_HOTKEY,1,0)
            time.sleep(.2)
        def count(): return send(lst,k.LB_GETCOUNT,0,0)
        print('window',ui.GetWindowRect(win),'controls',query,lst,edit,flush=True)
        report(p.pid,'empty')
        screenshot(win,'empty.png')
        assert count()==0
        first='会议纪要整理\r\n将以下讨论整理为决议、负责人和截止日期。保留原文中的数字与日期。📋'
        enter(edit,first)
        assert ui.IsWindowEnabled(find(18))
        press(18)
        assert count()==1 and read(edit)==first
        firstfile=next(data.glob('*.txt'))
        assert firstfile.read_bytes().decode('utf8')==first
        press(13)
        assert read(edit)==''
        enter(edit,'给初学者讲清楚\r\n请用生活里的例子解释这个概念，再给出一个小练习。')
        press(18)
        assert count()==2 and read(edit).startswith('给初')
        for i,txt in enumerate([
            '英文邮件润色\nPlease polish this email. Keep the tone warm and concise.',
            '整理研究思路\n从以下材料提取研究问题、关键假设与验证方法。',
            '代码审查\n请检查这段代码的边界条件，并为每个问题给出最小复现。',
            '压缩一段文字\n在保留关键信息的前提下，把下面这段话缩短到 100 字以内。',
            '提炼阅读笔记\n用三句话概括文章的核心观点，再列出两条支持它的证据。\n\n最后，提出一个值得继续追问的问题。']):
            f=data/f'Agent_{i}.txt'
            f.write_bytes(txt.encode('utf-8-sig'))
            t=time.time()-3600*(6-i)
            os.utime(f,(t,t))
        wait_for(lambda:count()==7)
        press(41)
        screenshot(win,'library.png')
        report(p.pid,'visible_7')
        enter(query,'EMAIL')
        assert count()==1 and 'polish' in read(edit)
        enter(query,'截止日期')
        assert count()==1 and read(edit)==first
        enter(query,'随机无结果xyz')
        assert count()==0
        enter(query,'会议')
        assert count()==1 and read(edit)==first
        print('passed: add, UTF-8 BOM/LF, auto-refresh, search, sorting')
        if mock:
            press(19)
            assert not ui.IsWindowVisible(win)
            assert (d/'clip.bin').read_bytes().decode('utf-16le')==first
            report(p.pid,'tray')
            toggle()
            assert ui.IsWindowVisible(win) and read(edit)==first
            print('passed: captured clipboard payload and touch')
            ui.PostMessage(win,k.WM_COMMAND,45,0)
            q=wait_for(dialog)
            assert ui.GetWindowText(q)=='按需启动'
            ui.PostMessage(q,k.WM_CLOSE,0,0)
            wait_for(lambda:list(d.glob('*.lnk')))
            wait_for(lambda:not ui.IsWindow(q) and ui.IsWindowEnabled(win))
            time.sleep(.2)
            print('passed: native shortcut created in test folder')
        else:
            print('real clipboard left alone')
            press(15)
            report(p.pid,'tray')
            toggle()
            assert ui.IsWindowVisible(win)
        enter(query,'会议')
        enter(edit,'这是本地草稿，需保留')
        press(15)
        assert not ui.IsWindowVisible(win)
        toggle()
        assert read(edit)=='这是本地草稿，需保留'
        firstfile.write_text('外部修改',encoding='utf8')
        ui.PostMessage(win,k.WM_COMMAND,18,0)
        q=wait_for(dialog)
        ui.PostMessage(q,k.WM_COMMAND,k.IDYES,0)
        wait_for(lambda:count()==8)
        assert firstfile.read_text(encoding='utf8')=='外部修改'
        assert read(edit)=='这是本地草稿，需保留'
        ui.PostMessage(win,k.WM_COMMAND,17,0)
        q=wait_for(dialog)
        ui.PostMessage(q,k.WM_COMMAND,k.IDOK,0)
        wait_for(lambda:count()==7)
        assert len(list((d/'trash').glob('*.txt')))==1
        print('passed: draft, external conflict and trash')
        other=subprocess.run([exe],timeout=5)
        assert other.returncode==0 and p.poll() is None
        press(44)
        assert p.wait(4)==0
        print('passed: single instance and exit')
        p=subprocess.Popen([exe,'--once'])
        win=wait_for(main_window,8)
        time.sleep(.3)
        report(p.pid,'on_demand_7')
        press(19 if mock else 15)
        assert p.wait(4)==0
        print('passed: on-demand exit')
    finally:
        if p.poll() is None:
            p.terminate()
            p.wait(timeout=4)
if __name__=='__main__':
    with tempfile.TemporaryDirectory(dir=root/'tests') as td:
        exercise(Path(td))
