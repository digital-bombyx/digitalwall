"""Группировка одинаковых приложений: галочка, меню, удаление."""
from ui import *

d=setup('group',D4+[('nx\\node.exe',1790000100,'is_enabled="true"'),('ny\\node.exe',1790000200,'is_enabled="true"'),('nz\\node.exe',1790000300,''),('solo\\Firefox.exe',1790000400,'is_enabled="true"')],B%'')
a=App(d);a.main();time.sleep(1.5)
r=find(a,'Discord.exe (4)');a.log();a.op(6,r['i']);t=a.log();ck('tooltip lists members',t.count('Discord.exe')>=4,t)
def toggle(n,btn):
    r=find(a,n);th=threading.Thread(target=lambda:a.op(3,r['i']));th.start();h=a.dialog();
    if h: a.shot(f'dlg_{btn}.png',h);a.answer(h,btn)
    th.join();time.sleep(.6);return h
h=toggle('Discord.exe (4)',7);ck('confirm shown for a group',bool(h));ck('No keeps everything off',('Discord.exe (4)',0) in vis(a),vis(a))
a.log();toggle('Discord.exe (4)',6);l=a.log();ck('Yes enables all 4',('Discord.exe (4)',1) in vis(a),vis(a));ck('filters made for 4 apps',l.count('appfilter 1')==4,l)
a.log();r=find(a,'Discord.exe (4)');a.op(3,r['i']);time.sleep(.6);l=a.log();ck('disable all 4',('Discord.exe (4)',0) in vis(a) and l.count('appfilter 0')==4,(vis(a),l))
# menu commands act on the whole group
r=find(a,'Discord.exe (4)');a.op(4);a.op(2,r['i']);a.post(331);h=a.dialog(2)
if h:a.answer(h,6)
time.sleep(.8);ck('menu "check" applies to group',('Discord.exe (4)',1) in vis(a),vis(a))
a.cmd(349);time.sleep(.6);v=vis(a);ck('ungroup shows all rows',[n for n,_ in v].count('Discord.exe')==4,v);ck('all 4 enabled separately',v.count(('Discord.exe',1))==4,v)
a.cmd(349);time.sleep(.6);ck('group again',('Discord.exe (4)',1) in vis(a),vis(a))
r=find(a,'Discord.exe (4)');a.op(4);a.op(2,r['i']);a.post(333);h=a.dialog();a.shot('dlg_del.png',h);a.answer(h,7);time.sleep(.6)
ck('delete: No keeps',('Discord.exe (4)',1) in vis(a),vis(a))
r=find(a,'Discord.exe (4)');a.op(4);a.op(2,r['i']);a.post(333);h=a.dialog();a.answer(h,6);time.sleep(1)
ck('delete removes all 4',not any('Discord' in x['n'] for x in a.dump()));ck('profile without them',not any('Discord' in n for n in names(d)),names(d));ck('others kept',sum('node.exe' in n for n in names(d))==3)
r=find(a,'node.exe');a.op(4);a.op(2,r['i']);a.post(331);h=a.dialog(2)
if h:a.answer(h,6)
time.sleep(.8);ck('single joins the allowed group',('node.exe (3)',1) in vis(a),vis(a));ck('alive',a.alive()==259);a.kill()
