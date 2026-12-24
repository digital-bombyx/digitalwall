"""Удаление неиспользуемых и автоудаление исчезнувших приложений."""
from ui import *

AP=[('keep\\K.exe',1790000400,'is_enabled="true"'),('gone!\\Ghost.exe',1790000500,''),('gone!\\Allowed.exe',1790000500,'is_enabled="true"'),('gone!\\Locked.exe',1790000500,'is_undeletable="true"'),('Q:\\nodrive\\Usb.exe',1790000500,''),('blink\\Blink.exe',1790000500,'')]
d=setup('off',AP,B%'');a=App(d);a.main();time.sleep(1)
for i in range(3):a.send(0x113,1701)
ck('off: nothing removed',any(r['n']=='Ghost.exe' for r in a.dump()));
a.cmd(348);ck('menu switched on',any('[x]' in m and 'больше нет' in m for m in a.menu()))
ck("first check only marks",any(r['n']=='Ghost.exe' for r in a.dump()))
os.remove(d+'/blink/Blink.exe');a.send(0x113,1701);time.sleep(.5);n=[r['n'] for r in a.dump()]
ck('missing removed','Ghost.exe' not in n and 'Allowed.exe' not in n,n);ck('just disappeared kept until next check','Blink.exe' in n,n)
open(d+'/blink/Blink.exe','w').close();a.send(0x113,1701);a.send(0x113,1701);n=[r['n'] for r in a.dump()]
ck('returned file kept','Blink.exe' in n,n);ck('protected, other drive, existing kept',{'Locked.exe','Usb.exe','K.exe'}<=set(n),n)
ck('profile saved',not any('Ghost' in x for x in names(d)),names(d));ck('saved option','IsAutoPurgeMissing=true' in open(d+'/digitalwall.ini').read())
a.post(258);h=a.dialog();ck('toolbar purge asks',bool(h));a.shot('dlg_purge.png',h);a.answer(h,6);time.sleep(1);n=[r['n'] for r in a.dump()];ck('purge unused','Usb.exe' not in n and 'K.exe' in n,n)
a.kill();a=App(d);a.main();t=time.time();open(d+'/x','w');time.sleep(.5)
ck('option survives restart',any('[x]' in m and 'больше нет' in m for m in a.menu()));os.remove(d+'/keep/K.exe')
while time.time()-t<14 : time.sleep(.5)
ck('own timer: not removed after one check',any(r['n']=='K.exe' for r in a.dump()));ck('alive',a.alive()==259);a.kill()
