@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
if /i not "%~1"=="--generated" (
    python -X utf8 -B tools\join.py build
    if errorlevel 1 exit /b 1
)
call aethc -I field -O 2 --target native --emit-obj field/portable.aeth -o build/loom.obj
if errorlevel 1 exit /b 1
call aethc -I glass -O 2 --target native --emit-obj glass/bridge.aeth -o build/glass.obj
if errorlevel 1 exit /b 1
call windows\glass.cmd
if errorlevel 1 exit /b 1
rc /nologo /fo build\art.res windows\Veil.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /MT /EHsc /DUNICODE /D_UNICODE /Ibuild /Fobuild\host.obj windows\host.cpp build\loom.obj build\glass.obj build\art.res opengl32.lib gdi32.lib user32.lib dwmapi.lib shell32.lib shlwapi.lib gdiplus.lib ole32.lib oleaut32.lib uuid.lib advapi32.lib bcrypt.lib /link /STACK:8388608 /alternatename:___chkstk_ms=__chkstk /SUBSYSTEM:WINDOWS /MANIFEST:NO /OUT:"build\Aether Veil.exe"
if errorlevel 1 exit /b 1
if /i "%~1"=="--setup" makensis -INPUTCHARSET UTF8 windows\setup.nsi
exit /b %errorlevel%
