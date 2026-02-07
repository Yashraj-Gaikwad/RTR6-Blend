cls
del *.exe
del *.obj
cl.exe /EHsc /I "C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v13.0\\include" DevProp.c 
link.exe /LIBPATH:"C:\\Program Files\\NVIDIA GPU Computing Toolkit\\CUDA\\v13.0\\lib\\x64" DevProp.obj OpenCL.lib /SUBSYSTEM:CONSOLE /OUT:DevProp.exe
DevProp.exe
