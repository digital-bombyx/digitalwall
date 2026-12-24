"""Управление тестовой копией digitalwall на невидимом рабочем столе и общие функции тестов."""
import atexit,os,re,shutil,struct,sys,threading,time
import ctypes as C,ctypes.wintypes as W
from PIL import Image

S=os.environ['DW_TESTS'].replace('\\','/')  # set by run.py
SHOTS=S+'/shots';os.makedirs(SHOTS,exist_ok=True)
RUNNING=[]

C.windll.user32.SetProcessDpiAwarenessContext(C.c_void_p(-4));U=C.WinDLL('user32',use_last_error=True);G=C.WinDLL('gdi32');K=C.WinDLL('kernel32',use_last_error=True)
U.CreateDesktopW.restype=C.c_void_p;U.SetThreadDesktop.argtypes=[C.c_void_p]
U.SendMessageTimeoutW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM,W.UINT,W.UINT,C.POINTER(C.c_size_t)]
U.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
for n in('GetDC','GetWindowDC','GetDlgItem','GetMenu','GetSubMenu'):getattr(U,n).restype=C.c_void_p
U.GetDlgItem.argtypes=[W.HWND,C.c_int];U.PrintWindow.argtypes=[W.HWND,C.c_void_p,W.UINT];U.GetMenu.argtypes=[W.HWND];U.GetSubMenu.argtypes=[C.c_void_p,C.c_int]
U.GetMenuStringW.argtypes=[C.c_void_p,W.UINT,W.LPWSTR,C.c_int,W.UINT];U.GetMenuItemCount.argtypes=[C.c_void_p];U.GetMenuState.argtypes=[C.c_void_p,W.UINT,W.UINT]
U.GetWindowDC.argtypes=[W.HWND]
for n in('CreateCompatibleDC','CreateCompatibleBitmap','SelectObject'):getattr(G,n).restype=C.c_void_p
G.CreateCompatibleDC.argtypes=[C.c_void_p];G.CreateCompatibleBitmap.argtypes=[C.c_void_p,C.c_int,C.c_int];G.SelectObject.argtypes=[C.c_void_p,C.c_void_p]
G.GetDIBits.argtypes=[C.c_void_p,C.c_void_p,W.UINT,W.UINT,C.c_void_p,C.c_void_p,W.UINT]
class SI(C.Structure):_fields_=[('cb',W.DWORD),('r',W.LPWSTR),('desk',W.LPWSTR),('title',W.LPWSTR)]+[(f'a{i}',W.DWORD) for i in range(8)]+[('show',W.WORD),('cb2',W.WORD),('r2',C.c_void_p),('i',W.HANDLE),('o',W.HANDLE),('e',W.HANDLE)]
class PI(C.Structure):_fields_=[('p',W.HANDLE),('t',W.HANDLE),('pid',W.DWORD),('tid',W.DWORD)]
hd=U.CreateDesktopW('dwtest',None,None,0,0x10000000,None);assert hd and U.SetThreadDesktop(hd),C.get_last_error()
EP=C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
class App:
    def __init__(s,d,env=None):
        s.d=d;si=SI();si.cb=C.sizeof(si);si.desk='dwtest';si.a7=1;si.show=1;s.pi=PI();RUNNING.append(s)
        if env: os.environ.update(env)
        ok=K.CreateProcessW(d+'/digitalwall.exe',None,None,None,False,0,None,d,C.byref(si),C.byref(s.pi));assert ok,C.get_last_error()
        if env:
            for k in env: del os.environ[k]
    def wins(s):
        r=[]
        def cb(h,_):
            p=W.DWORD();U.GetWindowThreadProcessId(h,C.byref(p))
            if p.value==s.pi.pid and U.IsWindowVisible(h):
                b=C.create_unicode_buffer(300);U.GetClassNameW(h,b,300);c=b.value;U.GetWindowTextW(h,b,300);r.append((h,c,b.value))
            return True
        U.EnumDesktopWindows(C.c_void_p(hd),EP(cb),0);return r
    def main(s,t=15):
        e=time.time()+t
        while time.time()<e:
            for h,c,n in s.wins():
                if U.GetDlgItem(h,106): s.h=h;return h
            time.sleep(.1)
        raise Exception('no main '+str(s.wins()))
    def send(s,m,w=0,l=0,h=None,t=20000):
        r=C.c_size_t();ok=U.SendMessageTimeoutW(h or s.h,m,w,l,0,t,C.byref(r))
        assert ok,('send',m,C.get_last_error(),s.wins());return r.value
    def cmd(s,i): s.send(0x111,i)
    def post(s,i): U.PostMessageW(s.h,0x111,i,0)
    def op(s,o,l=0,id=0): s.send(0x8000+99,o|(id<<16),l)
    def log(s):
        p=s.d+'/test.log'
        for _ in range(200):  # the program may be writing right now
            try:
                if not os.path.exists(p): return ''
                with open(p,'r+',encoding='utf-8-sig') as f: t=f.read();f.seek(0);f.truncate();return t
            except PermissionError: time.sleep(.01)
        raise Exception('log is locked')
    def dump(s,id=0):
        s.log();s.op(1,0,id);r=[]
        for l in s.log().split('\n'):
            if l.startswith('item '):
                a=l[5:].split('|');r.append(dict(i=int(a[0]),n=a[1],g=int(a[2][1:]),chk=int(a[3][3:]),sel=int(a[4][3:]),hid=int(a[5][3:]),col=int(a[6][3:]),cnt=int(a[7][3:]),p=a[8]))
        return r
    def shot(s,f,h=None):
        h=h or s.h;r=W.RECT();U.GetWindowRect(h,C.byref(r));w,q=r.right-r.left,r.bottom-r.top
        d=U.GetWindowDC(h);m=G.CreateCompatibleDC(d);b=G.CreateCompatibleBitmap(d,w,q);G.SelectObject(m,b);U.PrintWindow(h,m,2)
        bi=struct.pack('<IiiHHIIiiII',40,w,-q,1,32,0,0,0,0,0,0);buf=C.create_string_buffer(w*q*4);G.GetDIBits(m,b,0,q,buf,bi,0)
        Image.frombuffer('RGB',(w,q),buf.raw,'raw','BGRX',0,1).save(SHOTS+'/'+f)
    def dialog(s,t=5,cls='#32770'):
        e=time.time()+t
        while time.time()<e:
            for h,c,n in s.wins():
                if c==cls and h!=getattr(s,'h',0): return h
            time.sleep(.05)
    def answer(s,h,b): U.PostMessageW(h,0x466,b,0)
    def menu(s,m=None,ind=0):
        m=m or U.GetMenu(s.h);o=[]
        for i in range(U.GetMenuItemCount(m)):
            b=C.create_unicode_buffer(200);U.GetMenuStringW(m,i,b,200,0x400);st=U.GetMenuState(m,i,0x400);sub=U.GetSubMenu(m,i)
            o.append('  '*ind+('[x] ' if st&8 and not sub else '')+(b.value or '---'))
            if sub:o+=s.menu(sub,ind+1)
        return o
    def alive(s):
        c=W.DWORD();K.GetExitCodeProcess(s.pi.p,C.byref(c));return c.value
    def kill(s): K.TerminateProcess(s.pi.p,0);K.WaitForSingleObject(s.pi.p,3000)
def setup(name,apps,ini='',rules=''):
    d=S+'/run/'+name;shutil.rmtree(d,True);os.makedirs(d);shutil.copy(S+'/build/bin/64/digitalwall.exe',d);open(d+'/portable.dat','w').write('x')
    x='<?xml version="1.0" encoding="UTF-8"?>\n<root version="6" type="3" timestamp="1798112074">\n<apps>\n'
    for n,(p,ts,at) in enumerate(apps):
        q=d.replace('/','\\')+'\\'+p if not p[1:2]==':' else p
        if '!' in q: q=q.replace('!','')
        else:
            if q.startswith(d.replace('/','\\')): os.makedirs(os.path.dirname(q),exist_ok=True);open(q,'w').close()
        x+=f'<item path="{q}" timestamp="{ts}" {at}/>\n'
    x+='</apps>\n<rules_custom>\n'+rules.replace('@',d.replace('/','\\'))+'</rules_custom>\n</root>\n'
    open(d+'/profile.xml','w',encoding='utf-8').write(x)
    if ini: open(d+'/simplewall.ini','w').write(ini)
    return d

# helpers
P=[0,0]
def ck(n,c,x=''):
    P[0 if c else 1]+=1;print(('ok   ' if c else 'FAIL ')+n,x if not c else '')
def vis(a): return [(r['n'],r['chk']) for r in a.dump() if not r['hid'] and r['g']!=1337]
def find(a,n): return next(r for r in a.dump() if r['n']==n and r['g']!=1337)
B='[simplewall]\nCurrentTab=106\nIsStartMinimized=false\n%s\n[simplewall\\window]\nPosition=20,20\nSize=1200,760\n'
D4=[(f'disc{i}\\Discord.exe',1790000000+i,'') for i in range(4)]
def names(d): 
    t=open(d+'/profile.xml',encoding='utf-8').read();return re.findall(r'path="([^"]+)"',t)

@atexit.register
def finish():
    for a in RUNNING:a.kill()
    sys.stdout.flush()
    if P[1] or not P[0]:os._exit(1)
