#!/bin/bash
clear
gcc -c -I /usr/include/AL OGL.c
gcc -o OGL OGL.o -lX11 -lGL -lGLU -lm -lopenal -lalut
./OGL


