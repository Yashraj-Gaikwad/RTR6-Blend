cls
del *.exe
del *.res
del *.obj
cl.exe /c /EHsc OGL.cpp
rc.exe OGL.rc 
link.exe OGL.obj OGL.res user32.lib gdi32.lib winmm.lib /SUBSYSTEM:Windows
OGL.exe
