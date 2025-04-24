cls
del *.exe
del *.obj
cl.exe /EHsc /I "C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\include" MatMul.c 
link.exe MatMul.obj OpenCL.lib /LIBPATH:"C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\lib\\x64" /SUBSYSTEM:CONSOLE
MatMul.exe

