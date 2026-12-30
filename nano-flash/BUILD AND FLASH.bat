@echo off
setlocal
title Menorah firmware - build and flash
cd /d "%~dp0.."
set "KIT=%~dp0"
set "LOG=%KIT%build-log.txt"
set "OUT=.pio\build\menorah_nano"
set PYTHONUTF8=1
rem KEEP = leave the settings on the board, ONLYBUILD = do not flash, REMOTE = no key press at the end. Set by REMOTE FLASH.bat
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
