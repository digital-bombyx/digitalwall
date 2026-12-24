"""Окно настроек, перенос настроек из simplewall, запрет запуска рядом с ним."""
from ui import *

d=setup('set',D4,B%'IsDarkThemeEnabled=false\nLanguage=English');a=App(d);a.main();time.sleep(1)
a.post(253);h=a.dialog();ck('settings open',bool(h));time.sleep(.5)
nav=U.GetDlgItem(h,115);n=0;it=a.send(0x110A,0,0,h=nav)
while it:
    a.send(0x110B,9,it,h=nav);time.sleep(.35);a.shot(f'settings{n}.png',h);n+=1;it=a.send(0x110A,1,it,h=nav)
ck('all pages open',n==7,n);ck('alive',a.alive()==259);a.kill()

d=setup('mig',D4,'');os.remove(d+'/portable.dat');ap=d+'/fake/Henry++';N=ap+'/digitalwall';env={'APPDATA':d.replace('/','\\')+'\\fake'}
os.makedirs(ap+'/simplewall');open(ap+'/simplewall/profile.xml','w').write('PROFILE')
open(ap+'/simplewall/simplewall.ini','w').write('[simplewall]\nA=1\nB=x\n[simplewall\\colors]\nC=2\n[other]\nZ=1\n')
a=App(d,env);a.main();a.kill()
ck('profile copied',open(N+'/profile.xml').read()=='PROFILE')
t=open(N+'/digitalwall.ini').read();ck('sections renamed','[digitalwall]' in t and '[digitalwall\\colors]' in t and 'B=x' in t and 'simplewall' not in t,t)
open(N+'/profile.xml','w').write('NEW');a=App(d,env);a.main();a.kill()
ck('second start does not overwrite',open(N+'/profile.xml').read()=='NEW');ck('old files untouched',open(ap+'/simplewall/profile.xml').read()=='PROFILE')

d=setup('mutex',D4,'');a=App(d,{'DW_MUTEX':'1'});h=a.dialog();ck('refuses to run next to simplewall',bool(h),a.wins())
if h:a.shot('mutex.png',h);a.answer(h,1);time.sleep(1);ck('and exits',a.alive()!=259)
