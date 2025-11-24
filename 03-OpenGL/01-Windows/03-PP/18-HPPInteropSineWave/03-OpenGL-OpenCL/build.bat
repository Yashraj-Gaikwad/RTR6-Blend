cls
del *.exe
del *.res
del *.obj
cl.exe /c /EHsc /I C:\glew-2.1.0\include  /I "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0\include" OGL.cpp
rc.exe OGL.rc 
link.exe OGL.obj OGL.res /LIBPATH:C:\glew-2.1.0\lib\Release\x64 /LIBPATH:"C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0\lib\x64" user32.lib gdi32.lib winmm.lib /SUBSYSTEM:Windows
OGL.exe
