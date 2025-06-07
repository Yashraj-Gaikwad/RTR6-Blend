#!/bin/bash
clear
gcc -c XWindow.c 
gcc -o XWindow XWindow.o -lX11 
./XWindow


