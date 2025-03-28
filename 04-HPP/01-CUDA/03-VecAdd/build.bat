cls
del *.exe
del *.exp
del *.lib
nvcc -o VecAdd.exe VecAdd.cu
VecAdd.exe

