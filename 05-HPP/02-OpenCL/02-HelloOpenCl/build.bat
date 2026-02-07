cls
del *.exe
del *.obj
cl.exe /EHsc /I "C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\include" HelloOpenCl.c 
link.exe HelloOpenCl.obj OpenCL.lib /LIBPATH:"C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\lib\\x64" /SUBSYSTEM:CONSOLE
HelloOpenCl.exe

