cls
del *.exe
del *.obj
cl.exe /EHsc /I "C:\\CL" MatMul.cpp 
link.exe MatMul.obj OpenCL.lib /LIBPATH:"C:\\CL" /SUBSYSTEM:CONSOLE
MatMul.exe

