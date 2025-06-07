#!/bin/bash
clear
gcc -c OGL.c
gcc -o OGL OGL.o -lGL -lGLU -lglut
./OGL


