#!/bin/bash
clear
gcc -c OGL.c 
gcc -o OGL OGL.o -lX11 -lGL -lGLU -lopenal -lsndfile
./OGL


