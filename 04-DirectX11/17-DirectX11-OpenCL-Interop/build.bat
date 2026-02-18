cls
del *.exe
del *.res
del *.obj
del *.o

REM OpenCL SDK path (adjust if OpenCL is installed in a different location)
set OPENCL_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.0

REM Compile D3D.cpp with OpenCL headers
cl.exe /c /EHsc /I"%OPENCL_PATH%\include" D3D.cpp

REM Compile resource file
rc.exe D3D.rc 

REM Link with OpenCL library and DirectX libraries
link.exe D3D.obj D3D.res dxgi.lib d3d11.lib d3dcompiler.lib user32.lib gdi32.lib winmm.lib /LIBPATH:"%OPENCL_PATH%\lib\x64" OpenCL.lib /SUBSYSTEM:Windows

REM Run the executable
D3D.exe


