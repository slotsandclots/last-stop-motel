@echo off
setlocal
set "UE=C:\Users\P\Epic Games\UE_5.9\Engine\Binaries\Win64"
if not exist "%~dp0Binaries\Win64\UnrealEditor-LastStopMotel.dll" (
    call "%~dp0Build Demo.cmd"
    if errorlevel 1 goto failed
)
if /i "%~1"=="-check" goto check
start "" "%UE%\UnrealEditor.exe" "%~dp0LastStopMotel.uproject" -game -windowed -ResX=1440 -ResY=810 -nosplash -NoLiveCoding -NoP4 -noanalytics -ExecCmds="t.MaxFPS 90"
exit /b
:check
"%UE%\UnrealEditor-Cmd.exe" "%~dp0LastStopMotel.uproject" -game -windowed -ResX=1280 -ResY=720 -RenderOffscreen -MotelCheck -ExecCmds="t.MaxFPS 60" -NoLiveCoding -NoSplash -Unattended -NoSound -NoP4 -noanalytics -abslog="%~dp0Saved\Playtest.log"
if errorlevel 1 exit /b 1
findstr /C:"MOTEL CHECK PASSED" "%~dp0Saved\Playtest.log"
exit /b %errorlevel%
:failed
echo Unable to build Last Stop Motel.
pause
