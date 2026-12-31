@echo off
setlocal
title Menorah - waiting to flash. Leave this window open
set "KIT=%~dp0"
set "ASK=%KIT%flash-request.txt"
set REMOTE=1
set AUTO=1
rem An old request never runs by itself
if exist "%ASK%" del "%ASK%"
echo.
echo  This window lets Claude build and flash the menorah board while you are away.
echo  It only does something when you tell Claude to flash in the chat.
echo.
echo  Before you leave:
echo   - by cable: the board is plugged in by USB, and no other ESP32 is
echo   - over Wi-Fi: the menorah and this computer are on the same Wi-Fi
echo   - this computer is plugged in and set to never sleep
echo   - the Claude desktop app is open
echo.
echo  To stop: close this window.
echo.
echo  Waiting...

:wait
if exist "%ASK%" goto work
timeout /t 5 /nobreak >nul
goto wait

:work
rem The file holds one word: build, flash (erases the settings), keep (flash, keeps the settings) or air (over Wi-Fi, keeps the settings)
set WORD=
set KEEP=
set ONLYBUILD=
set AIR=
set /p WORD=<"%ASK%"
del "%ASK%"
if /i "%WORD%"=="build" goto build
if /i "%WORD%"=="keep" goto keep
if /i "%WORD%"=="flash" goto flash
if /i "%WORD%"=="air" goto air
echo  %DATE% %TIME%  Did not understand the request, nothing was done.
goto wait
:build
set ONLYBUILD=1
goto go
:keep
set KEEP=1
goto go
:air
set AIR=1
goto go
:flash
:go
echo  %DATE% %TIME%  Working: %WORD%
call "%KIT%BUILD AND FLASH.bat"
title Menorah - waiting to flash. Leave this window open
echo ALL DONE %WORD% >> "%KIT%build-log.txt"
echo  %DATE% %TIME%  Finished. Waiting...
goto wait
