"""Windows integration tests, rebuilt with fake clipboard and key output."""
from check import *
import struct
import re

def run(d):
    exe=d/'features.exe'
    subprocess.run(['gcc','-Os','-municode','-mwindows','-nostdlib','-include','../tests/mock.h',
                    '-Wl,--entry=start','shelf.c','app.res','-o',str(exe),'-lkernel32','-luser32',
                    '-lgdi32','-lshell32','-lole32','-luuid','-lmsvcrt','-lgcc'],cwd=root/'src',check=True)
    (d/'prompttap.ini').write_bytes(b'[ui]\r\nlanguage=zh\r\n')
    data=d/'prompts';data.mkdir()
    def seed(name,text):
        (data/name).write_bytes(text.encode('utf-8'))
    source='#!PT1\tPT\t论文审稿\t模拟审稿\n请以[[Input=投稿会议|WWW]]审稿人的视角分析下文。\n\n重点关注[[Input=关注内容|实验设计]]，指出文中证据和改进建议。\n\n投稿会议为 [[Input=投稿会议]]。\n\n{clipboard}'
    seed('review.txt',source)
    seed('plain.txt','{date} 这是一条普通文本，[[Input=示例]]')
    seed('draft.txt','#!PT1\tT\t学术写作\t论文润色\n请润色这段文字。[[Clipboard]]')
    seed('plan.txt','#!PT1\t-\t科研\t研究思路分析\n对比两种方法，列出可证伪的研究假设。')
    seed('trans.txt','#!PT1\tT\t中英翻译\t中英翻译\n翻译为 [[Input=语言|English]]\n{clipboard}')
    seed('long.txt','#!PT1\t-\t学术写作\t长篇论证检查\n'+'研究数据 ABCD。\r\n'*10000+'请核查结论 🌿')
    seed('clock.txt','#!PT1\tT\t科研\t实验日志\n{datetime} / {date} / {time} {cursor}结尾')
    p=subprocess.Popen([exe])
    def popup():
        return next((h for h in windows(p.pid) if class_name(h)=='#32770' and ui.IsWindowVisible(h)),None)
    def visible():
        q=popup()
        if q:ui.PostMessage(q,k.WM_CLOSE,0,0)
        return next((h for h in windows(p.pid) if class_name(h).startswith('PromptTap_') and ui.IsWindowVisible(h)),None)
    try:
        win=wait_for(visible,8)
        search,ls,edit,title=[ui.GetDlgItem(win,n) for n in (10,11,12,26)]
        count=lambda:send(ls,k.LB_GETCOUNT,0,0)
        def click(n):send(win,k.WM_COMMAND,n,0);time.sleep(.07)
        def modal(n):
            ui.PostMessage(win,k.WM_COMMAND,n,0)
            return wait_for(popup)
        def dismiss(q,ok=True):
            ui.PostMessage(q,k.WM_COMMAND,1 if ok else 2,0)
            wait_for(lambda:not ui.IsWindow(q))
            time.sleep(.18)
        def reopen():
            wait_for(lambda:not ui.IsWindowVisible(win))
            send(win,k.WM_HOTKEY,1,0)
            wait_for(lambda:ui.IsWindowVisible(win))
        def result():return (d/'clip.bin').read_bytes().decode('utf-16le')
        assert count()==7 and read(title)=='模拟审稿'
        screenshot(win,'research.png')
        enter(search,'lwrs')
        assert count()==1 and read(title)=='论文润色',(count(),read(title))
        enter(search,'科研 假设')
        assert count()==1 and read(title)=='研究思路分析'
        enter(search,'')
        click(102);assert count()==4
        click(101);assert count()==1 and read(title)=='模拟审稿'
        click(103);assert count()==1 and read(title)==''
        click(19);reopen();assert result()=='{date} 这是一条普通文本，[[Input=示例]]'
        assert read(title)=='模拟审稿'
        print('PASS categories, pins, pinyin, AND search, legacy text')
        q=modal(19)
        field=lambda n:ui.GetDlgItem(q,n)
        assert read(field(320))=='WWW' and read(field(321))=='实验设计'
        enter(field(320),'SIGIR');wait_for(lambda:read(field(311)).count('SIGIR')==2)
        screenshot(q,'preview.png')
        expected=read(field(311))
        assert '{date} [[Input=原样保留]]' in expected
        dismiss(q,False)
        assert ui.IsWindowVisible(win) and not result().startswith('请以')
        q=modal(19);enter(field(320),'SIGIR');dismiss(q);reopen()
        assert result()==expected and (data/'review.txt').read_bytes()==source.encode('utf8')
        click(63);reopen()
        assert result().startswith('请以[[Input=') and result().endswith('{clipboard}')
        print('PASS template preview, duplicate fields, cancellation, literal clipboard, raw copy')
        enter(search,'核查结论')
        assert count()==1 and len(read(edit))>100000
        q=modal(67);enter(field(301),'核查结论');dismiss(q)
        a=w.DWORD();b=w.DWORD()
        send(edit,k.EM_GETSEL,C.addressof(a),C.addressof(b))
        assert a.value>100000 and b.value==a.value+4,(a.value,b.value)
        click(60);assert read(title).endswith('副本')
        enter(title,'长文小结');enter(edit,'缩短这篇论文的摘要。')
        q=modal(65);enter(field(301),'论文小结');dismiss(q)
        click(18);assert count()==8 and read(title)=='长文小结'
        click(23)
        enter(search,'论文小结')
        assert count()==1 and read(title)=='长文小结'
        enter(search,'')
        assert read(title)=='长文小结'
        click(23)
        assert read(title)=='长文小结'
        enter(search,'学术写作 核查结论');assert count()==1 and len(read(edit))>100000
        print('PASS >100k find, duplicate, new category, pin, unpin, original intact')
        q=modal(70);enter(field(420),'模拟审稿');dismiss(q)
        assert read(title)=='模拟审稿' and '{clipboard}' in read(edit)
        enter(title,'评审演练');click(18)
        assert count()==9 and read(title)=='评审演练'
        enter(search,'实验日志')
        q=modal(19);assert re.match(r'\d{4}-\d\d-\d\d \d\d:\d\d / \d{4}-\d\d-\d\d / \d\d:\d\d 结尾',read(field(311)))
        dismiss(q);reopen()
        print('PASS research draft, clock and cursor marker')
        enter(search,'论文润色');q=modal(19)
        assert '摘要：' in read(field(311));dismiss(q,False)
        click(44);assert p.wait(4)==0
    finally:
        if p.poll() is None:p.terminate();p.wait(4)
with tempfile.TemporaryDirectory(dir=root/'tests') as d:run(Path(d))
