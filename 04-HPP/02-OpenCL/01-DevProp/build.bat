cls
del *.exe
del *.obj
cl.exe /EHsc /I "C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\include" DevProp.c 
link.exe DevProp.obj OpenCL.lib /LIBPATH:"C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v12.5\\lib\\x64" /SUBSYSTEM:CONSOLE
DevProp.exe
