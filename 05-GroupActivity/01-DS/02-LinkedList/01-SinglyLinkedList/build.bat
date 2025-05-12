cls
del *.exe
del *.obj
cl.exe /c /EHsc SinglyLinkedList.c
link.exe SinglyLinkedList.obj /SUBSYSTEM:CONSOLE
SinglyLinkedList.exe
