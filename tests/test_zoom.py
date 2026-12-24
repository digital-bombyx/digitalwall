"""Масштаб списков."""
from ui import *

d=setup('zoom',D4+[('solo\\Firefox.exe',1790000400,'is_enabled="true"')],B%'');a=App(d);a.main();time.sleep(1)
lv=U.GetDlgItem(a.h,106)
def z():a.log();a.op(1);return int(a.log().split('zoom ')[1].split()[0])
def wh(n,ctrl=8):a.send(0x20A,((120*n&0xffff)<<16)|ctrl,(300<<16)|300,h=lv)
def rowh():return a.send(0x1028,0,0,h=lv)
p0=rowh();ck('100 at start',z()==100,z());wh(1,0);ck('wheel without ctrl',z()==100);wh(3);ck('+3 = 130',z()==130,z());p1=rowh();ck('rows got bigger',p1<p0,(p0,p1))
wh(30);ck('max 250',z()==250,z());time.sleep(.3);a.shot('z250.png');wh(-60);ck('min 80',z()==80,z());a.shot('z80.png');wh(7);ck('150',z()==150,z());a.kill()
a=App(d);a.main();time.sleep(.8);lv=U.GetDlgItem(a.h,106);ck('zoom survives restart',z()==150,(z(),open(d+'/digitalwall.ini').read()));a.shot('z150.png')
a.cmd(350);ck('reset',z()==100 and rowh()==p0,(z(),rowh(),p0))
for i,t in enumerate(range(106,113)):
    a.op(5,0,t);time.sleep(.5);a.shot(f'tab{t}.png')
    h=U.GetDlgItem(a.h,t);a.send(0x20A,(120<<16)|8,0,h=h)
ck('wheel on every tab',z()==170,z());a.cmd(350);a.cmd(262);time.sleep(.5);ck('alive',a.alive()==259)
a.post(256);time.sleep(.1);ck('alive2',a.alive()==259);a.kill()
