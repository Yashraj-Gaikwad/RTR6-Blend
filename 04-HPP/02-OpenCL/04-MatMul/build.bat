cls
del *.exe
del *.obj
cl.exe /EHsc /I . MatMul.cpp /link OpenCL.lib /SUBSYSTEM:CONSOLE
MatMul.exe

