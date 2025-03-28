cls
del *.exe
del *.obj
cl.exe /c /EHsc Window.c
link.exe Window.obj user32.lib gdi32.lib winmm.lib /SUBSYSTEM:Windows
Window.exe


