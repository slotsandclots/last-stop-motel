@echo off
setlocal
set "UE=C:\Users\P\Epic Games\UE_5.9\Engine"
call "%UE%\Build\BatchFiles\Build.bat" LastStopMotelEditor Win64 Development -Project="%~dp0LastStopMotel.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6
exit /b %errorlevel%
