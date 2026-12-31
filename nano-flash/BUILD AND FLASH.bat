@echo off
setlocal
title Menorah firmware - build and flash
cd /d "%~dp0.."
set "KIT=%~dp0"
set "LOG=%KIT%build-log.txt"
set "OUT=.pio\build\menorah_nano"
set PYTHONUTF8=1
rem KEEP = leave the settings on the board, ONLYBUILD = do not flash, AIR = send it over Wi-Fi, no cable, settings stay. REMOTE = no key press at the end. Set by REMOTE FLASH.bat
set "ERASE=--erase-all"
if defined KEEP set "ERASE="
set UV_PYTHON_INSTALL_DIR=%KIT%tools\python
set UV_CACHE_DIR=%KIT%tools\cache
echo Started %DATE% %TIME% > "%LOG%"

where git >nul 2>&1 || (echo Git is missing. Install it from https://git-scm.com then run this again. & echo NO GIT >> "%LOG%" & goto stop)
where node >nul 2>&1 || (echo Node.js is missing. Install it from https://nodejs.org then run this again. & echo NO NODE >> "%LOG%" & goto stop)

echo.
echo  STEP 1 of 3: getting the build tools. Only slow the first time.
if not exist "%KIT%tools\env\Scripts\python.exe" (
  "%KIT%uv.exe" venv --seed --python 3.12 "%KIT%tools\env" >> "%LOG%" 2>&1 || goto bad
)
"%KIT%tools\env\Scripts\python.exe" -m pip install -r requirements.txt >> "%LOG%" 2>&1 || goto bad

echo.
echo  STEP 2 of 3: building. The first time downloads a lot and can take 10 to 30 minutes.
echo  Nothing moves here while it works. Leave this window open.
"%KIT%tools\env\Scripts\python.exe" -m platformio run -e menorah_nano >> "%LOG%" 2>&1 || goto bad
if not exist "%OUT%\firmware.bin" goto bad
echo BUILD OK >> "%LOG%"
echo  Built.
if defined ONLYBUILD goto stop
if defined AIR goto air

:flash
echo.
echo  STEP 3 of 3: flashing. This ERASES the Nano ESP32.
echo  Plug it in. Unplug other ESP32 boards. Close the Arduino IDE.
echo.
if defined AUTO goto autoflash
pause
"%KIT%esptool.exe" --chip esp32s3 --baud 921600 write_flash %ERASE% --flash_mode dio --flash_freq 80m --flash_size 16MB 0x0 "%OUT%\bootloader.bin" 0x8000 "%OUT%\partitions.bin" 0xe000 "%KIT%boot_app0.bin" 0x10000 "%OUT%\firmware.bin"
if errorlevel 1 goto noflash
echo FLASH OK >> "%LOG%"
echo.
echo  DONE. Press the RST button on the board once.
echo  Then on your phone, join the Wi-Fi that starts with Menorah- (no password).
goto stop

:autoflash
"%KIT%esptool.exe" --chip esp32s3 --baud 921600 write_flash %ERASE% --flash_mode dio --flash_freq 80m --flash_size 16MB 0x0 "%OUT%\bootloader.bin" 0x8000 "%OUT%\partitions.bin" 0xe000 "%KIT%boot_app0.bin" 0x10000 "%OUT%\firmware.bin" >> "%LOG%" 2>&1
if errorlevel 1 (echo FLASH FAILED >> "%LOG%" & echo  Could not connect to the board. & goto stop)
echo FLASH OK >> "%LOG%"
echo  FLASHED. Press RST on the board once.
goto stop

:air
echo.
echo  STEP 3 of 3: sending it over Wi-Fi. Leave the menorah plugged in.
rem Where the menorah is: menorah-address.txt if there is one (a name or number like 192.168.1.50), then its own name on the Wi-Fi, then its own Wi-Fi
set "ADDR="
if exist "%KIT%menorah-address.txt" set /p ADDR=<"%KIT%menorah-address.txt"
set "FOUND="
for %%A in (%ADDR% wled-d3bd08.local 4.3.2.1) do if not defined FOUND call :look %%A
if not defined FOUND (
  echo AIR NOT FOUND >> "%LOG%"
  echo  Could not find the menorah. Is it on the same Wi-Fi as this computer?
  goto stop
)
echo Sending to %FOUND% >> "%LOG%"
set "CODE="
curl -s -S -m 300 -o "%KIT%air-answer.tmp" -w "%%{http_code}" -F "update=@%OUT%\firmware.bin;filename=menorah-update.bin" "http://%FOUND%/update" > "%KIT%air-code.tmp" 2>> "%LOG%"
set /p CODE=<"%KIT%air-code.tmp"
if not "%CODE%"=="200" (
  echo AIR FAILED, answer %CODE% >> "%LOG%"
  type "%KIT%air-answer.tmp" >> "%LOG%" 2>nul
  echo  The menorah did not take it. It keeps its old version.
  goto stop
)
echo  Sent. Waiting until the menorah is back.
timeout /t 15 /nobreak >nul
set "WAS=%FOUND%"
set "FOUND="
for /l %%N in (1,1,15) do if not defined FOUND (
  call :look %WAS%
  if not defined FOUND timeout /t 4 /nobreak >nul
)
if not defined FOUND (
  echo AIR SENT, but the menorah did not come back yet >> "%LOG%"
  echo  It was sent, but the menorah did not come back yet. Look at it.
  goto stop
)
curl -s -m 8 "http://%FOUND%/json/info" >> "%LOG%" 2>nul
echo. >> "%LOG%"
echo AIR OK >> "%LOG%"
echo  DONE. The menorah has the new version and kept its settings.
goto stop

:noflash
echo FLASH FAILED >> "%LOG%"
echo.
echo  It could not flash. The build is fine, so only this step is needed again:
echo   1. Join the B1 and GND pins with a wire
echo   2. Press RST once
echo   3. Take the wire off. The light should be purple or yellow
echo  Then press a key here to try again, or close the window.
goto flash

:bad
echo STOPPED WITH AN ERROR >> "%LOG%"
echo.
echo  The build stopped with an error. Tell Claude "it stopped" and it can read the log.

:stop
echo.
if defined REMOTE goto end
pause
:end
exit /b 0

rem Is our menorah at this address? It answers with its settings, "mine" is one of them
:look
curl -s -m 6 "http://%~1/menorah" > "%KIT%air-look.tmp" 2>nul
if errorlevel 1 exit /b 1
findstr /c:"mine" "%KIT%air-look.tmp" >nul 2>&1
if errorlevel 1 exit /b 1
set "FOUND=%~1"
exit /b 0
