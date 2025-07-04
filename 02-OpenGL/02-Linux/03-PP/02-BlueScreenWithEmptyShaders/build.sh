#!/bin/bash
clear
gcc -c OGL.c 
gcc -o OGL OGL.o -lX11 -lGLEW -lGL -ldl -lm -lpthread 
./OGL


