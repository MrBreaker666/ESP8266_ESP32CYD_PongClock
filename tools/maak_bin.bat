@echo off
setlocal EnableExtensions EnableDelayedExpansion
rem ==========================================================================
rem  maak_bin.bat - maakt van de GitHub-zip een .bin voor "Firmware bijwerken"
rem
rem  Gebruik: sleep de zip (ESP8266_PongClock-cyd.zip) op dit bestand,
rem           of dubbelklik: dan wordt de nieuwste zip in Downloads gebruikt.
rem  Nodig:   Arduino IDE 2 met de esp32-core (2.0.17) en/of de esp8266-core,
rem           en de bibliotheken die je al hebt geinstalleerd.
rem  Resultaat: pongclock_cyd_vX.bin / pongclock_wemos_vX.bin naast de zip.
rem ==========================================================================

title Pong Clock - .bin maken

rem ---- 1. arduino-cli van de Arduino IDE zoeken ----
set "CLI="
for %%P in (
  "%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
  "%ProgramFiles%\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
  "%ProgramFiles(x86)%\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
) do if not defined CLI if exist %%P set "CLI=%%~P"
if not defined CLI (
  echo.
  echo FOUT: arduino-cli.exe van de Arduino IDE niet gevonden.
  echo Gezocht in:
  echo   %LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\
  echo   %ProgramFiles%\Arduino IDE\resources\app\lib\backend\resources\
  echo Staat de Arduino IDE ergens anders? Zet het pad dan bovenaan dit bestand bij CLI.
  goto :fout
)
echo Arduino CLI: %CLI%

rem de IDE bewaart zijn eigen instellingen (cores, bibliotheken) hier:
set "CFG="
if exist "%USERPROFILE%\.arduinoIDE\arduino-cli.yaml" set "CFG=--config-file "%USERPROFILE%\.arduinoIDE\arduino-cli.yaml""

rem ---- 2. welke zip? ----
set "ZIP=%~1"
if not defined ZIP (
  for /f "delims=" %%Z in ('dir /b /o-d "%USERPROFILE%\Downloads\ESP8266_PongClock*.zip" 2^>nul') do if not defined ZIP set "ZIP=%USERPROFILE%\Downloads\%%Z"
)
if not defined ZIP (
  echo.
  echo FOUT: geen zip gevonden. Sleep de zip van GitHub op dit bestand.
  goto :fout
)
if not exist "%ZIP%" (
  echo FOUT: bestand bestaat niet: %ZIP%
  goto :fout
)
for %%Z in ("%ZIP%") do set "UIT=%%~dpZ"
echo Zip: %ZIP%

rem ---- 3. uitpakken ----
set "WERK=%TEMP%\pongclock_build"
if exist "%WERK%" rd /s /q "%WERK%"
mkdir "%WERK%"
echo Uitpakken...
powershell -NoProfile -Command "Expand-Archive -LiteralPath $env:ZIP -DestinationPath $env:WERK -Force" || (echo FOUT: uitpakken mislukt. & goto :fout)

set "SKETCH="
for /d %%D in ("%WERK%\*") do if exist "%%D\firmware\pongclock_esp8266\pongclock_esp8266.ino" set "SKETCH=%%D\firmware\pongclock_esp8266"
if not defined SKETCH (
  echo FOUT: firmware\pongclock_esp8266\pongclock_esp8266.ino niet gevonden in de zip.
  goto :fout
)

rem versie uit config.h, bijv. v15.62
set "VER=onbekend"
for /f "tokens=3" %%V in ('findstr /c:"#define FW_NUMBER" "%SKETCH%\config.h"') do set "VER=%%~V"
echo Versie: %VER%

rem ---- 4. welk board? ----
echo.
echo  1 = CYD (ESP32-2432S028R)
echo  2 = Wemos D1 mini (ESP8266)
echo  3 = allebei
choice /c 123 /n /m "Kies 1, 2 of 3: "
set "KEUZE=%ERRORLEVEL%"

set "OK=0"
if "%KEUZE%"=="1" call :bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs"
if "%KEUZE%"=="3" call :bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs"
if "%KEUZE%"=="2" call :bouw wemos "esp8266:esp8266:d1_mini"
if "%KEUZE%"=="3" call :bouw wemos "esp8266:esp8266:d1_mini"

echo.
if "%OK%"=="0" goto :fout
echo Klaar. Upload de .bin in de webinterface: Systeem ^> Firmware bijwerken.
pause
exit /b 0

rem ---- compileren: %1 = naam, %2 = FQBN ----
:bouw
echo.
echo === %~1 bouwen (%~2), dit duurt een paar minuten ===
set "OUTDIR=%WERK%\out_%~1"
"%CLI%" %CFG% compile --fqbn %~2 --output-dir "%OUTDIR%" "%SKETCH%"
if errorlevel 1 (
  echo.
  echo FOUT bij het bouwen voor %~1. Kijk naar de rode tekst hierboven.
  echo Tip: lukt het wel in de Arduino IDE met hetzelfde board? Stuur dan deze tekst door.
  exit /b 1
)
if not exist "%OUTDIR%\pongclock_esp8266.ino.bin" (
  echo FOUT: geen .bin gemaakt voor %~1.
  exit /b 1
)
copy /y "%OUTDIR%\pongclock_esp8266.ino.bin" "%UIT%pongclock_%~1_%VER%.bin" >nul
echo Gemaakt: %UIT%pongclock_%~1_%VER%.bin
set "OK=1"
exit /b 0

:fout
echo.
echo Er ging iets mis, zie hierboven.
pause
exit /b 1
