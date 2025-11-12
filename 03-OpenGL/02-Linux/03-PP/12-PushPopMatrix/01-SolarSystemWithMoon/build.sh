#!/bin/bash
clear
g++ -c OGL.cpp
g++ -o OGL OGL.o -L . -lX11 -lGLEW -lGL -lm -lSphere
./OGL
