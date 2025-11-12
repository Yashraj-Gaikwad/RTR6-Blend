cls
del /Q *.obj
del /Q scenes\*.obj
for /r scenes %%f in (*.obj) do del "%%f" >nul 2>&1
del /Q OGL_main.exe
del /Q OGL.res

echo.
echo ======== COMPILING CPP FILES ========

cl.exe /c /EHsc ^
OGL_main.cpp ^
scenes\common.cpp ^
scenes\opening\*.cpp ^
scenes\end_credits\*.cpp ^
scenes\scene_1\*.cpp ^
scenes\scene_2\*.cpp ^
scenes\scene_3\*.cpp ^
scenes\scene_4\*.cpp ^
scenes\scene_5\*.cpp ^
scenes\scene_6\*.cpp ^
scenes\scene_7\*.cpp ^
scenes\scene_8\*.cpp ^
scenes\scene_9\*.cpp ^
scenes\scene_10\*.cpp

echo.
echo ======== COMPILING RESOURCES ========

rc.exe OGL.rc

echo.
echo ======== LINKING ========

link.exe *.obj OGL.res ^
opengl32.lib glu32.lib gdi32.lib user32.lib kernel32.lib winmm.lib ^
/out:OGL_main.exe /SUBSYSTEM:WINDOWS

echo.
echo ======== BUILD SUCCESS ========
OGL_main.exe

endlocal
