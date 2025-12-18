#!/bin/bash
clear
g++ -c OGL.cpp -I/usr/include
g++ -o OGL OGL.o -lGL -lGLEW -lX11 -lXpm -lm
./OGL
