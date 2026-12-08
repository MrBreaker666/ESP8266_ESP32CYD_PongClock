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
rem Gevonden pad wordt onthouden in maak_bin_pad.txt naast dit script.
set "CLI="
set "PADFILE=%~dp0maak_bin_pad.txt"
if exist "%PADFILE%" set /p CLI=<"%PADFILE%"
if defined CLI if not exist "%CLI%" set "CLI="

rem gewone installatie
if not defined CLI for %%P in (
  "%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
  "%ProgramFiles%\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
) do if not defined CLI if exist %%P set "CLI=%%~P"

rem portable / zip-versie: zoeken in de map van dit script, Bureaublad, Documenten, Downloads en C:\
if not defined CLI (
  echo arduino-cli.exe zoeken, even geduld...
  for %%D in ("%~dp0." "%USERPROFILE%\Desktop" "%USERPROFILE%\OneDrive\Bureaublad" "%USERPROFILE%\Documents" "%USERPROFILE%\Downloads" "C:\Arduino" "C:\Tools" "D:\") do (
    if not defined CLI if exist "%%~D" (
      for /f "delims=" %%F in ('dir /s /b "%%~D\arduino-cli.exe" 2^>nul') do if not defined CLI set "CLI=%%F"
    )
  )
)

rem nog steeds niet: vragen
if not defined CLI (
  echo.
  echo arduino-cli.exe niet gevonden.
  echo Plak het pad van je Arduino IDE-map, bijvoorbeeld  D:\arduino-ide_2.3.6_Windows_64bit
  echo ^(rechtsklik in de adresbalk van Verkenner ^> Adres kopieren^)
  set /p "IDEDIR=Pad: "
  set "IDEDIR=!IDEDIR:"=!"
  if exist "!IDEDIR!\resources\app\lib\backend\resources\arduino-cli.exe" set "CLI=!IDEDIR!\resources\app\lib\backend\resources\arduino-cli.exe"
  if not defined CLI if exist "!IDEDIR!\arduino-cli.exe" set "CLI=!IDEDIR!\arduino-cli.exe"
  if not defined CLI for /f "delims=" %%F in ('dir /s /b "!IDEDIR!\arduino-cli.exe" 2^>nul') do if not defined CLI set "CLI=%%F"
)
if not defined CLI (
  echo.
  echo FOUT: ook daar geen arduino-cli.exe gevonden.
  goto :fout
)
> "%PADFILE%" echo %CLI%
echo Arduino CLI: %CLI%

rem Instellingen van de IDE: cores en bibliotheken.
rem - IDE 2 (ook de zip-versie) bewaart ze in %LOCALAPPDATA%\Arduino15 en Documenten\Arduino,
rem   met de instellingen in %USERPROFILE%\.arduinoIDE\arduino-cli.yaml
rem - een echte portable map ("portable" naast de IDE) gaat voor
set "CFG="
if exist "%USERPROFILE%\.arduinoIDE\arduino-cli.yaml" set "CFG=--config-file "%USERPROFILE%\.arduinoIDE\arduino-cli.yaml""
for %%R in ("%CLI%\..\..\..\..\..\..") do set "IDEROOT=%%~fR"
for %%R in ("%CLI%\..") do set "CLIDIR=%%~fR"
set "PORT="
if exist "%IDEROOT%\portable" set "PORT=%IDEROOT%\portable"
if not defined PORT if exist "%CLIDIR%\portable" set "PORT=%CLIDIR%\portable"
if defined PORT (
  echo Portable map: !PORT!
  set "CFG="
  set "ARDUINO_DIRECTORIES_DATA=!PORT!"
  set "ARDUINO_DIRECTORIES_DOWNLOADS=!PORT!\staging"
  if exist "!PORT!\sketchbook" (set "ARDUINO_DIRECTORIES_USER=!PORT!\sketchbook") else (set "ARDUINO_DIRECTORIES_USER=!PORT!")
)

rem controle: is de esp32-core er?
"%CLI%" %CFG% core list | findstr /i "esp32:esp32 esp8266:esp8266"
if errorlevel 1 (
  echo.
  echo LET OP: deze arduino-cli ziet geen esp32- of esp8266-core.
  echo Waarschijnlijk staan je cores en bibliotheken op een andere plek. Stuur deze tekst door.
)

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
