cls
del *.exe
del *.obj
cl.exe /EHsc /I "C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\include" VecAdd.c 
link.exe VecAdd.obj OpenCL.lib /LIBPATH:"C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\lib\\x64" /SUBSYSTEM:CONSOLE
VecAdd.exe

