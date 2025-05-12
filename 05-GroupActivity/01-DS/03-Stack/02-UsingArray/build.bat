cls
del *.exe
del *.obj
cl.exe /c /EHsc Stack.c
link.exe Stack.obj /SUBSYSTEM:CONSOLE
Stack.exe
