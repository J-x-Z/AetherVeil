@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
cl /nologo /utf-8 /std:c++20 /EHsc /MT /O2 /DUNICODE /D_UNICODE /DNDEBUG /bigobj /W3 /LD /Fobuild\glass_xaml.obj windows\glass_xaml.cpp /Fe:build\AetherVeil.Glass.dll user32.lib windowsapp.lib ole32.lib oleaut32.lib uuid.lib /link /INCREMENTAL:NO /EXPORT:DllGetClassObject,PRIVATE /EXPORT:DllCanUnloadNow,PRIVATE
if errorlevel 1 exit /b 1
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $id=(Get-FileHash -Algorithm SHA256 -LiteralPath 'build\AetherVeil.Glass.dll').Hash; [IO.File]::WriteAllText('build\glass.id',$id,[Text.Encoding]::ASCII)"
if errorlevel 1 exit /b 1
set /p "glassid="<build\glass.id
if not defined glassid exit /b 1
>build\glass_id.h echo #define VEIL_GLASS_ID L"%glassid%"
move /Y "build\AetherVeil.Glass.dll" "build\AetherVeil.Glass.%glassid%.dll" >nul
exit /b %errorlevel%
