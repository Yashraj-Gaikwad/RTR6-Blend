#!/bin/bash
clear
g++ -Wall -std=c++17 -c OGL.cpp -I/usr/include
g++ -o OGL OGL.o -lGL -lGLEW -lX11 -lXpm -lXxf86vm -lpthread -lm
./OGL
