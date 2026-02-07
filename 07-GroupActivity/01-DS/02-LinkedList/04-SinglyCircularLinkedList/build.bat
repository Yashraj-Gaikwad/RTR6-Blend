cls
del *.exe
del *.obj
cl.exe /c /EHsc SinglyCircularLinkedList.c
link.exe SinglyCircularLinkedList.obj /SUBSYSTEM:CONSOLE
SinglyCircularLinkedList.exe
