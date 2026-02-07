cls
del *.exe
del *.obj
cl.exe /c /EHsc Map.c
link.exe Map.obj /SUBSYSTEM:CONSOLE
Map.exe
