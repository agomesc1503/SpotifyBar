@echo off
rem Compila SpotifyBar.exe con el g++ de MSYS2 (ucrt64).
cd /d "%~dp0"
set PATH=C:\msys64\ucrt64\bin;%PATH%
windres app.rc -O coff -o app.res || exit /b 1
g++ -std=c++17 -Os -s -Wall -static -municode -mwindows -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -Wl,--gc-sections ^
 SpotifyBar.cpp app.res -o SpotifyBar.exe -lgdiplus -lruntimeobject -lshcore -lshlwapi -lole32 -loleaut32 -lwinhttp -lcrypt32 -lbcrypt -lws2_32 || exit /b 1
del app.res