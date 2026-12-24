"""Вкладка «Соединения»: появление и исчезновение, группировка по программам."""
import socket
from ui import *

srv=socket.create_server(('127.0.0.1',0));port=srv.getsockname()[1]
def connect():return socket.create_connection(('127.0.0.1',port)),srv.accept()[0]
links=[connect(),connect()];me=os.path.basename(sys.executable).lower()  # 1 listening + 2 pairs = 5
d=setup('network',D4,(B%'').replace('CurrentTab=106','CurrentTab=112'));a=App(d);a.main()
def rows():return [r for r in a.dump(112) if r['n'].lower().split(' (')[0]==me]
def shown():return [r for r in rows() if not r['col'] and not r['hid']]
def text():return [r['n'].lower() for r in shown()]
def cells():
    a.log();a.op(8,0,112);return [l.split('|')[1:] for l in a.log().split('\n') if l.startswith('cell ')]
def mine():return [c for c in cells() if c[0].lower().split(' (')[0]==me]
def wait(cond,t=12):
    e=time.time()+t
    while time.time()<e:
        if cond():return True
        time.sleep(.3)
    return False
def select(r):a.op(4,0,112);a.op(2,r['i'],112)

ck('one row for the program',wait(lambda:text()==[f'{me} (5)']),text());a.shot('network.png')
c=mine()[0];ck('group has no address',c[1:9]==['']*8,c)
visible=[r for r in a.dump(112) if not r['col'] and not r['hid']];ck('other programs are listed too',len(visible)>3 and len(visible)<len(a.dump(112)),len(visible))
select(shown()[0]);time.sleep(5);ck('refresh keeps the group and selection',text()==[f'{me} (5)'] and shown()[0]['sel']==1,shown())
a.log();a.op(6,shown()[0]['i'],112);t=a.log();ck('group tooltip',me in t.lower(),t)

# close must not touch a collapsed group
select(shown()[0]);a.cmd(333);time.sleep(.5);ck('group is not closed',text()==[f'{me} (5)'],text())

lv=U.GetDlgItem(a.h,112)
K.VirtualAllocEx.restype=C.c_void_p;K.VirtualAllocEx.argtypes=[W.HANDLE,C.c_void_p,C.c_size_t,W.DWORD,W.DWORD];K.ReadProcessMemory.argtypes=[W.HANDLE,C.c_void_p,C.c_void_p,C.c_size_t,C.c_void_p]
mem=K.VirtualAllocEx(a.pi.p,None,64,0x3000,4)
def dbl(i):
    a.send(0x1013,i,0,lv);a.send(0x100E,i,mem,lv);r=W.RECT();K.ReadProcessMemory(a.pi.p,mem,C.byref(r),16,None);l=((r.top+r.bottom)//2<<16)|80
    for m,w in((0x201,1),(0x202,0),(0x203,1),(0x202,0)):U.PostMessageW(lv,m,w,l)
    time.sleep(.8)
dbl(shown()[0]['i']);ck('double click expands',text()==[me]*5,text());a.shot('network_expanded.png')
c=mine();ck('expanded rows have addresses',all(x[1]=='127.0.0.1' for x in c),c)
def together():
    o=[x[0].lower()==me for x in cells()];i=[k for k,v in enumerate(o) if v];return len(i)==5 and i[-1]-i[0]==4
for col in(0,3,8,9,11,0):
    a.op(9,col,112);ck(f'connections stay together, column {col}',together(),[x[0] for x in cells()])
time.sleep(2.5);ck('stays expanded after refresh',text()==[me]*5,text())
links.append(connect());ck('new connection appears in the group',wait(lambda:text()==[me]*7),text())
select(shown()[0]);a.cmd(352);ck('collapse',text()==[f'{me} (7)'],text())
select(shown()[0]);a.cmd(351);ck('expand from menu',text()==[me]*7,text());select(shown()[0]);a.cmd(352)

a.op(10,1,112);ck('search shows connections',text()==[me]*7,text());a.op(10,0,112);ck('grouped again after search',text()==[f'{me} (7)'],text())
a.cmd(349);ck('grouping is switched off',text()==[me]*7,text());a.cmd(349);ck('and on',text()==[f'{me} (7)'],text())
for t in(106,112):a.op(5,0,t);time.sleep(.3)
ck('grouped after switching tabs',text()==[f'{me} (7)'],text())

# new and closed connections must not flash before they are grouped
a.log();l=''
for _ in range(4):
    x=connect();time.sleep(2.2)
    for s in x:s.close()
    l+=a.log()
ck('list is painted',l.count('painted')>10,l.count('painted'));ck('no ungrouped rows are painted',l.count('flash')==0,l.count('flash'))
ck('group is back',wait(lambda:text()==[f'{me} (7)']),text())

# the row which represents the group is closed, selection must survive
select(shown()[0])
for l in links:
    for s in l:s.setsockopt(socket.SOL_SOCKET,socket.SO_LINGER,struct.pack('HH',1,0));s.close()
ck('closed connections are removed',wait(lambda:text()==[me]),text());ck('selection survives',shown()[0]['sel']==1,shown())
srv.close();ck('nothing is left',wait(lambda:not rows()),rows());ck('alive',a.alive()==259);a.kill()
