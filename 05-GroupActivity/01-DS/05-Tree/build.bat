cls
del *.exe
del *.obj
cl.exe /c /EHsc BST.c
link.exe BST.obj /SUBSYSTEM:CONSOLE
BST.exe
