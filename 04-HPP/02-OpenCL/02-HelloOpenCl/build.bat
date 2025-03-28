cls
del *.exe
del *.obj
cl.exe /EHsc /I . HelloOpenCl.c /link OpenCL.lib /SUBSYSTEM:CONSOLE
HelloOpenCl.exe

