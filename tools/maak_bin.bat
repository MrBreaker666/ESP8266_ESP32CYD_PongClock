@echo off
rem ==========================================================================
rem  maak_bin.bat - maakt van de GitHub-zip een .bin voor "Firmware bijwerken"
rem
rem  Gebruik: sleep de zip (ESP8266_ESP32CYD_PongClock-main.zip) op dit bestand,
rem           of dubbelklik: dan wordt de nieuwste zip in Downloads gebruikt.
rem  Nodig:   Arduino IDE 2 (gewoon of portable) met de esp32-core 2.0.17
rem           en/of de esp8266-core, en de bibliotheken.
rem  Resultaat: pongclock_cyd_vX.bin / pongclock_wemos_vX.bin naast de zip. Voor de T-Deck ook
rem           pongclock_tdeck_volledig_vX.bin: voor Launcher (SD-kaart) en voor USB vanaf 0x0.
rem  Verslag: maak_bin_log.txt naast dit script.
rem ==========================================================================

rem Het eigenlijke werk draait in een tweede cmd. Gaat daar iets mis (ook een
rem tikfout in dit script), dan blijft dit venster toch open met de melding.
if "%~1"=="__binnen" goto :binnen
title Pong Clock - .bin maken
cmd /d /c ""%~f0" __binnen "%~1""
echo.
echo Het verslag staat in: %~dp0maak_bin_log.txt
echo.
pause
exit /b

:binnen
setlocal EnableExtensions DisableDelayedExpansion
set "ZIP=%~2"
set "HIER=%~dp0"
set "LOG=%HIER%maak_bin_log.txt"
set "PADFILE=%HIER%maak_bin_pad.txt"
> "%LOG%" echo maak_bin.bat gestart %DATE% %TIME%

rem ---- 1. arduino-cli zoeken ----
set "CLI="
if exist "%PADFILE%" set /p CLI=<"%PADFILE%"
if not defined CLI goto :zoek
if exist "%CLI%" goto :cligevonden
set "CLI="

:zoek
call :probeer "%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
call :probeer "%ProgramFiles%\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
if defined CLI goto :cligevonden

echo arduino-cli.exe zoeken, even geduld...
call :zoekin "%HIER%."
call :zoekin "%USERPROFILE%\Desktop"
call :zoekin "%USERPROFILE%\OneDrive\Bureaublad"
call :zoekin "%USERPROFILE%\Documents"
call :zoekin "%USERPROFILE%\Downloads"
call :zoekin "C:\Arduino"
if defined CLI goto :cligevonden

echo.
echo arduino-cli.exe niet gevonden.
echo Plak het pad van je Arduino IDE-map, bijvoorbeeld D:\arduino-ide_2.3.11_Windows_64bit
echo Tip: in Verkenner rechtsklik op de adresbalk, dan "Adres als tekst kopieren".
set "IDEDIR="
set /p "IDEDIR=Pad: "
if not defined IDEDIR goto :geencli
set IDEDIR=%IDEDIR:"=%
call :probeer "%IDEDIR%\resources\app\lib\backend\resources\arduino-cli.exe"
call :probeer "%IDEDIR%\arduino-cli.exe"
call :zoekin "%IDEDIR%"
if defined CLI goto :cligevonden

:geencli
echo.
echo FOUT: arduino-cli.exe niet gevonden.
>> "%LOG%" echo FOUT: arduino-cli.exe niet gevonden
exit /b 1

:cligevonden
> "%PADFILE%" echo %CLI%
echo Arduino CLI: %CLI%
>> "%LOG%" echo CLI: %CLI%

rem ---- waar staan de borden en bibliotheken? ----
rem IDE 2 (ook de zip-versie): %LOCALAPPDATA%\Arduino15 en Documenten\Arduino, instellingen in
rem %USERPROFILE%\.arduinoIDE\arduino-cli.yaml. Een map "portable" bij de IDE gaat voor.
set "CFG="
if exist "%USERPROFILE%\.arduinoIDE\arduino-cli.yaml" set CFG=--config-file "%USERPROFILE%\.arduinoIDE\arduino-cli.yaml"
for %%R in ("%CLI%\..\..\..\..\..\..") do set "IDEROOT=%%~fR"
for %%R in ("%CLI%\..") do set "CLIDIR=%%~fR"
set "PORT="
if exist "%IDEROOT%\portable\" set "PORT=%IDEROOT%\portable"
if not defined PORT if exist "%CLIDIR%\portable\" set "PORT=%CLIDIR%\portable"
if not defined PORT goto :geenportable
echo Portable map: %PORT%
>> "%LOG%" echo Portable: %PORT%
set "CFG="
set "ARDUINO_DIRECTORIES_DATA=%PORT%"
set "ARDUINO_DIRECTORIES_DOWNLOADS=%PORT%\staging"
set "ARDUINO_DIRECTORIES_USER=%PORT%"
if exist "%PORT%\sketchbook\" set "ARDUINO_DIRECTORIES_USER=%PORT%\sketchbook"
:geenportable

echo.
echo Geinstalleerde borden:
"%CLI%" %CFG% core list
"%CLI%" %CFG% core list >> "%LOG%" 2>&1

rem ---- 2. welke zip? ----
if defined ZIP goto :zipgekozen
for /f "delims=" %%Z in ('dir /b /o-d "%USERPROFILE%\Downloads\*PongClock*.zip" 2^>nul') do if not defined ZIP set "ZIP=%USERPROFILE%\Downloads\%%Z"
:zipgekozen
if not defined ZIP goto :geenzip
if not exist "%ZIP%" goto :geenzip
for %%Z in ("%ZIP%") do set "UIT=%%~dpZ"
echo.
echo Zip: %ZIP%
>> "%LOG%" echo Zip: %ZIP%
goto :uitpakken
:geenzip
echo.
echo FOUT: geen zip gevonden. Sleep de zip van GitHub op dit bestand.
>> "%LOG%" echo FOUT: geen zip
exit /b 1

rem ---- 3. uitpakken ----
:uitpakken
set "WERK=%TEMP%\pongclock_build"
if exist "%WERK%\" rd /s /q "%WERK%"
mkdir "%WERK%"
echo Uitpakken...
powershell -NoProfile -Command "Expand-Archive -LiteralPath $env:ZIP -DestinationPath $env:WERK -Force"
if errorlevel 1 goto :uitpakfout
set "SKETCH="
for /d %%D in ("%WERK%\*") do if exist "%%D\firmware\pongclock_esp8266\pongclock_esp8266.ino" set "SKETCH=%%D\firmware\pongclock_esp8266"
if defined SKETCH goto :sketchok
:uitpakfout
echo FOUT: uitpakken mislukt, of geen firmware\pongclock_esp8266 in de zip.
>> "%LOG%" echo FOUT: uitpakken of sketch niet gevonden
exit /b 1
:sketchok

set "VER=onbekend"
for /f "tokens=3" %%V in ('findstr /c:"#define FW_NUMBER" "%SKETCH%\config.h"') do set "VER=%%~V"
echo Versie: %VER%

rem ---- 4. welk board? ----
echo.
echo  1 = CYD (ESP32-2432S028R)
echo  2 = Wemos D1 mini (ESP8266)
echo  3 = CYD en Wemos
echo  4 = LilyGO T-Deck (ESP32-S3)
choice /c 1234 /n /m "Kies 1, 2, 3 of 4: "
set "KEUZE=%ERRORLEVEL%"
set "OK=0"
if "%KEUZE%"=="1" call :bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs"
if "%KEUZE%"=="3" call :bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs"
if "%KEUZE%"=="2" call :bouw wemos "esp8266:esp8266:d1_mini"
if "%KEUZE%"=="3" call :bouw wemos "esp8266:esp8266:d1_mini"
if "%KEUZE%"=="4" call :bouw tdeck "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=min_spiffs,USBMode=hwcdc,CDCOnBoot=cdc"
if "%KEUZE%"=="4" if "%OK%"=="1" call :volledig tdeck "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=min_spiffs,USBMode=hwcdc,CDCOnBoot=cdc" esp32s3
echo.
if "%OK%"=="1" echo Klaar. Upload de .bin in de webinterface: Systeem - Firmware bijwerken.
if "%OK%"=="1" if "%KEUZE%"=="4" echo T-Deck met Launcher: zet het bestand met "volledig" in de naam op de SD-kaart en installeer het met Launcher.
if not "%OK%"=="1" echo Er is geen .bin gemaakt, zie de meldingen hierboven.
exit /b 0

rem ==== hulpjes ====
:probeer
if defined CLI exit /b 0
if exist "%~1" set "CLI=%~1"
exit /b 0

:zoekin
if defined CLI exit /b 0
if not exist "%~1\" exit /b 0
for /f "delims=" %%F in ('dir /s /b "%~1\arduino-cli.exe" 2^>nul') do if not defined CLI set "CLI=%%F"
exit /b 0

rem %1 = naam, %2 = FQBN (tussen aanhalingstekens)
:bouw
echo.
echo === %1 bouwen, dit duurt een paar minuten ===
>> "%LOG%" echo === %1 %~2 ===
set "OUTDIR=%WERK%\out_%1"
"%CLI%" %CFG% compile --fqbn "%~2" --output-dir "%OUTDIR%" "%SKETCH%" >> "%LOG%" 2>&1
if errorlevel 1 goto :bouwfout
if not exist "%OUTDIR%\pongclock_esp8266.ino.bin" goto :bouwfout
copy /y "%OUTDIR%\pongclock_esp8266.ino.bin" "%UIT%pongclock_%1_%VER%.bin" >nul
echo Gemaakt: %UIT%pongclock_%1_%VER%.bin
>> "%LOG%" echo Gemaakt: %UIT%pongclock_%1_%VER%.bin
set "OK=1"
exit /b 0
:bouwfout
echo FOUT bij het bouwen voor %1. De laatste regels uit het verslag:
powershell -NoProfile -Command "Get-Content -LiteralPath $env:LOG -Tail 25"
exit /b 1

rem %1 = naam, %2 = FQBN, %3 = chip: bootloader + partities + boot_app0 + programma in een bestand (vanaf 0x0).
rem Voor de T-Deck: dat bestand heeft Launcher nodig om de spiffs-partitie voor de instellingen aan te maken.
:volledig
set "OUTDIR=%WERK%\out_%1"
set "PROPS=%WERK%\props_%1.txt"
"%CLI%" %CFG% compile --fqbn "%~2" --show-properties "%SKETCH%" > "%PROPS%" 2>> "%LOG%"
set "ESPDIR=" & set "PLATDIR=" & set "FMODE=" & set "FFREQ=" & set "FSIZE=" & set "BLADDR="
for /f "usebackq tokens=1,* delims==" %%A in ("%PROPS%") do (
  if "%%A"=="runtime.tools.esptool_py.path" set "ESPDIR=%%B"
  if "%%A"=="runtime.platform.path" set "PLATDIR=%%B"
  if "%%A"=="build.flash_mode" set "FMODE=%%B"
  if "%%A"=="build.flash_freq" set "FFREQ=%%B"
  if "%%A"=="build.flash_size" set "FSIZE=%%B"
  if "%%A"=="build.bootloader_addr" set "BLADDR=%%B"
)
if not exist "%ESPDIR%\esptool.exe" goto :volledigfout
"%ESPDIR%\esptool.exe" --chip %3 merge_bin -o "%UIT%pongclock_%1_volledig_%VER%.bin" --flash_mode %FMODE% --flash_freq %FFREQ% --flash_size %FSIZE% %BLADDR% "%OUTDIR%\pongclock_esp8266.ino.bootloader.bin" 0x8000 "%OUTDIR%\pongclock_esp8266.ino.partitions.bin" 0xe000 "%PLATDIR%\tools\partitions\boot_app0.bin" 0x10000 "%OUTDIR%\pongclock_esp8266.ino.bin" >> "%LOG%" 2>&1
if errorlevel 1 goto :volledigfout
echo Gemaakt: %UIT%pongclock_%1_volledig_%VER%.bin (voor Launcher op de SD-kaart, of USB vanaf 0x0)
>> "%LOG%" echo Gemaakt: %UIT%pongclock_%1_volledig_%VER%.bin
exit /b 0
:volledigfout
echo FOUT: het volledige bestand voor %1 kon niet gemaakt worden (esptool niet gevonden of fout, zie verslag).
>> "%LOG%" echo FOUT: volledig bestand %1, esptool: %ESPDIR%
exit /b 1
