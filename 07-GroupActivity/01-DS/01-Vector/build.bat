cls
del *.exe
del *.obj
cl.exe /c /EHsc Vector.c
link.exe Vector.obj /SUBSYSTEM:CONSOLE
Vector.exe
