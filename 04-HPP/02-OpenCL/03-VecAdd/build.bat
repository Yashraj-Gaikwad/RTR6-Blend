cls
del *.exe
del *.obj
cl.exe /EHsc /I . VecAdd.cpp /link OpenCL.lib /SUBSYSTEM:CONSOLE
VecAdd.exe

