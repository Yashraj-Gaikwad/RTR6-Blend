cls
del *.exe
del *.obj
cl.exe /c /EHsc /I C:\freeglut\include OGL.c
link.exe OGL.obj /LIBPATH:C:\freeglut\lib\x64 /SUBSYSTEM:CONSOLE
OGL.exe
