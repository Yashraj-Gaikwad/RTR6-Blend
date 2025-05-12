cls
del *.exe
del *.obj
cl.exe /c /EHsc DoublyCircularLinkedList.c
link.exe DoublyCircularLinkedList.obj /SUBSYSTEM:CONSOLE
DoublyCircularLinkedList.exe
