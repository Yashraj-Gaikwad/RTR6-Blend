cls
del *.exe
del *.obj
cl.exe /EHsc /I "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0\include" MatMul.cpp 
link.exe MatMul.obj OpenCL.lib "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0\lib\x64" /SUBSYSTEM:CONSOLE
MatMul.exe

