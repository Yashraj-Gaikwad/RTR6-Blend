cl.exe /c /EHsc UserControlledInfiniteLoop.c
link.exe UserControlledInfiniteLoop.obj /SUBSYSTEM:CONSOLE
UserControlledInfiniteLoop.exe
