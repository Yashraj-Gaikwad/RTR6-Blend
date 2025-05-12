cls
del *.exe
del *.obj
cl.exe /c /EHsc DoublyLinkedList.c
link.exe DoublyLinkedList.obj /SUBSYSTEM:CONSOLE
DoublyLinkedList.exe
