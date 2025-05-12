cls
del *.exe
del *.obj
cl.exe /c /EHsc Queue.c
link.exe Queue.obj /SUBSYSTEM:CONSOLE
Queue.exe
