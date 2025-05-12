cls
del *.exe
del *.obj
cl.exe /c /EHsc Graph.c
link.exe Graph.obj /SUBSYSTEM:CONSOLE
Graph.exe
