cls
del *.exe
del *.res
del *.obj
del *.o

set CUDA_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0

nvcc.exe -c SineWave.cu -o SineWave.obj
cl.exe /c /EHsc /I"%CUDA_PATH%\include" D3D.cpp
rc.exe D3D.rc 
link.exe D3D.obj SineWave.obj D3D.res user32.lib gdi32.lib winmm.lib /LIBPATH:"%CUDA_PATH%\lib\x64" cudart.lib /SUBSYSTEM:Windows
D3D.exe


