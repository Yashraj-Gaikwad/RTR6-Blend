cls
del *.exe
del *.exp
del *.lib
nvcc -o HelloCuda.exe HelloCuda.cu
HelloCuda.exe

