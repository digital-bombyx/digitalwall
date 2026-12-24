"""Разворачивание группы и доступ отдельных приложений."""
from ui import *

d=setup('exp',[(f'tor{i}\\lyrebird.exe',1790000000+i,'is_enabled="true"') for i in range(5)]+[('off\\lyrebird.exe',1790000009,''),('mid\\Mumble.exe',1790000003,'is_enabled="true"'),('nx\\node.exe',1790000100,''),('ny\\node.exe',1790000200,'')],B%'')
a=App(d);a.main();time.sleep(1.5)
lv=U.GetDlgItem(a.h,106)
K.VirtualAllocEx.restype=C.c_void_p;K.VirtualAllocEx.argtypes=[W.HANDLE,C.c_void_p,C.c_size_t,W.DWORD,W.DWORD];K.ReadProcessMemory.argtypes=[W.HANDLE,C.c_void_p,C.c_void_p,C.c_size_t,C.c_void_p]
mem=K.VirtualAllocEx(a.pi.p,None,64,0x3000,4)
def rect(i):
    a.send(0x100E,i,mem,lv);r=W.RECT();K.ReadProcessMemory(a.pi.p,mem,C.byref(r),16,None);return r
def dbl(i,x):
    r=rect(i);l=((r.top+r.bottom)//2<<16)|x
    for m,w in((0x201,1),(0x202,0),(0x203,1),(0x202,0)):U.PostMessageW(lv,m,w,l)
    time.sleep(1)
ly=lambda:[x for x in vis(a) if x[0].startswith('lyre')]
ck('starts grouped',sorted(ly())==[('lyrebird.exe',0),('lyrebird.exe (5)',1)],ly())
dbl(find(a,'lyrebird.exe (5)')['i'],150);v=ly();a.shot('e1.png')
ck('double click expands to 6 rows with folders',len(v)==6 and all('\u2014 ' in n and '\\run\\exp' in n for n,_ in v),v)
ck('no dialog was opened',a.dialog(.5) is None);ck('other group stays',('node.exe (2)',0) in vis(a),vis(a))
order=[r for r in a.dump() if not r['hid'] and r['g']==0];n=[r['n'] for r in sorted(order,key=lambda r:r['i'])];ck('rows are adjacent',[x.startswith('lyre') for x in n].count(True)==5 and max(i for i,x in enumerate(n) if x.startswith('lyre'))-min(i for i,x in enumerate(n) if x.startswith('lyre'))==4,n)
r=next(r for r in a.dump() if 'tor2' in r['n']);a.log();a.op(3,r['i']);time.sleep(.6);l=a.log();v=ly()
ck('uncheck changes only one app',sum(c for _,c in v)==4 and [c for n,c in v if 'tor2' in n]==[0] and l.count('appfilter')==1,(v,l))
def enabled():
    return sorted(re.search(r'\\(\w+)\\lyre',m).group(1) for m in re.findall(r'<item [^>]*lyrebird[^>]*is_enabled="true"[^>]*',open(d+'/profile.xml',encoding='utf-8').read()))
time.sleep(.5);ck('saved in profile',enabled()==['tor0','tor1','tor3','tor4'],enabled())
r=next(r for r in a.dump() if 'off' in r['n'] and 'lyre' in r['n']);a.log();th=threading.Thread(target=lambda:a.op(3,r['i']));th.start();h=a.dialog()
if h:a.answer(h,6)
th.join();time.sleep(.6);l=a.log();ck('check allows only one app',l.count('appfilter 1')==1 and [c for n,c in ly() if '\\off' in n]==[1],(ly(),l))
r=next(r for r in a.dump() if 'tor0' in r['n']);a.op(4);a.op(2,r['i']);a.cmd(352);time.sleep(.6);ck('collapse',sorted(ly())==[('lyrebird.exe',0),('lyrebird.exe (5)',1)],ly());a.shot('e2.png')
r=find(a,'lyrebird.exe (5)');a.op(4);a.op(2,r['i']);a.cmd(351);time.sleep(.5);ck('menu expand',len(ly())==6,ly())
a.op(4);r=next(r for r in a.dump() if 'tor1' in r['n']);a.op(2,r['i']);a.post(333);h=a.dialog()
if h:a.answer(h,6)
time.sleep(1);ck('delete removes only one',len(ly())==5 and not any('tor1' in n for n,_ in ly()),ly())
a.cmd(349);time.sleep(.5);a.cmd(349);time.sleep(.5);ck('regroup from View menu collapses',('lyrebird.exe (4)',1) in vis(a),vis(a))
dbl(find(a,'node.exe (2)')['i'],15);h=a.dialog(1)
if h:a.answer(h,7);time.sleep(.5)
ck('checkbox double click does not expand',('node.exe (2)',0) in vis(a) or ('node.exe (2)',1) in vis(a),vis(a))
ck('alive',a.alive()==259);a.kill()
