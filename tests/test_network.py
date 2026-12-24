"""Вкладка «Соединения»: живое соединение появляется и исчезает."""
import socket
from ui import *

srv=socket.create_server(('127.0.0.1',0));port=srv.getsockname()[1]
cli=socket.create_connection(('127.0.0.1',port));peer=srv.accept()[0];me=os.path.basename(sys.executable).lower()
d=setup('network',D4,(B%'').replace('CurrentTab=106','CurrentTab=112'));a=App(d);a.main()
def rows():return [r for r in a.dump(112) if r['n'].lower()==me]
def wait(cond,t=12):
    e=time.time()+t
    while time.time()<e:
        if cond():return True
        time.sleep(.5)
    return False
ck('own connections are listed',wait(lambda:len(rows())>=3),rows())
n=len(a.dump(112));ck('other programs are listed too',n>len(rows()),n)
time.sleep(5);ck('no duplicates after refresh',len(rows())==3,rows());a.shot('network.png')
for t in(106,112):a.op(5,0,t);time.sleep(.3)
ck('listed after switching tabs',len(rows())==3,rows())
cli.close();peer.close();srv.close()
ck('closed connections are removed',wait(lambda:not rows()),rows());ck('alive',a.alive()==259);a.kill()
