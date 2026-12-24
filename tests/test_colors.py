"""Подсветка строк с ненайденным файлом."""
from ui import *

d=setup('red',D4+[('nx\\node.exe',1790000100,'is_enabled="true"'),('ny\\node.exe',1790000200,'is_enabled="true"'),('solo\\Firefox.exe',1790000400,'is_enabled="true"'),('gone!\\Ghost.exe',1790000500,''),('gone!\\Allowed.exe',1790000500,'is_enabled="true"')],B%'')
a=App(d);a.main();time.sleep(1.5);a.shot('colors.png')
im=Image.open(SHOTS+'/colors.png').convert('RGB');rows=[y for y in range(im.height) if im.getpixel((700,y))==(255,124,148)];ck('two missing apps are red',40<len(rows)<56,len(rows));a.kill()
