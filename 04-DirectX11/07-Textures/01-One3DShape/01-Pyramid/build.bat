cls
del *.exe
del *.res
del *.obj
cl.exe /c /EHsc D3D.cpp
rc.exe D3D.rc 
link.exe  /LIBPATH:".\directXTK" D3D.obj D3D.res user32.lib gdi32.lib winmm.lib DirectXTK.lib /SUBSYSTEM:Windows
D3D.exe


