cl.exe /c /EHsc CommandLineArgumentsApplication.c
link.exe CommandLineArgumentsApplication.obj /SUBSYSTEM:CONSOLE
CommandLineArgumentsApplication.exe 10 20
