@echo off
REM Rebuild the editor code (C++) of Momentum, then reopen the project. Close the Unreal Editor first.
set "PROJ=%~dp0SandWalker.uproject"
call "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" SandWalkerEditor Win64 Development -Project="%PROJ%" -WaitMutex
if errorlevel 1 (
  echo.
  echo BUILD FAILED - see the messages above.
  pause
  exit /b 1
)
echo.
echo BUILD OK - opening the project...
start "" "%PROJ%"
