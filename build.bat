@echo off
setlocal
set "MSVC=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Tools\MSVC\14.29.30133"
set "SDK_INC=C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0"
set "SDK_LIB=C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0"
set "PATH=%MSVC%\bin\Hostx86\x86;%PATH%"
set "INCLUDE=%MSVC%\include;%SDK_INC%\ucrt;%SDK_INC%\um;%SDK_INC%\shared"
set "LIB=%SDK_LIB%\ucrt\x86;%SDK_LIB%\um\x86"

if not exist "E:\Games\GTA6HUD_Mod\build" mkdir "E:\Games\GTA6HUD_Mod\build"

lib.exe /nologo /MACHINE:X86 /DEF:"E:\Games\GTA6HUD_Mod\src\msvcrt_x86.def" /OUT:"E:\Games\GTA6HUD_Mod\build\msvcrt_x86.lib"
if errorlevel 1 exit /b 1

cl.exe /nologo /O2 /GS- /EHs-c- /GR- /Zc:threadSafeInit- /W3 /DNOMINMAX /D_HAS_EXCEPTIONS=0 /DUNICODE /D_UNICODE /c ^
    "E:\Games\GTA6HUD_Mod\src\main.cpp" ^
    "E:\Games\GTA6HUD_Mod\src\crt_shim.cpp" ^
    /Fo:"E:\Games\GTA6HUD_Mod\build\\"
if errorlevel 1 exit /b 1

link.exe /nologo /DLL /NODEFAULTLIB /SAFESEH:NO /ENTRY:DllMain /MACHINE:X86 /SUBSYSTEM:WINDOWS ^
    /OUT:"E:\Games\GTA6HUD_Mod\build\GTA6HUD.asi" ^
    "E:\Games\GTA6HUD_Mod\build\main.obj" ^
    "E:\Games\GTA6HUD_Mod\build\crt_shim.obj" ^
    "E:\Games\GTA6HUD_Mod\build\msvcrt_x86.lib" ^
    ucrt.lib kernel32.lib user32.lib gdi32.lib gdiplus.lib d3d9.lib
if errorlevel 1 exit /b 1

echo Build SUCCEEDED: E:\Games\GTA6HUD_Mod\build\GTA6HUD.asi
