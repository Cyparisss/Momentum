@echo off
REM Package Momentum (Win64, Development) into Momentum_Build next to the project. Close the Unreal Editor first.
set "PROJ=%~dp0SandWalker.uproject"
set "OUT=%~dp0Momentum_Build"
call "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJ%" -target=Momentum -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="%OUT%" -utf8output
if errorlevel 1 (
  echo.
  echo BUILD FAILED - see the messages above.
  pause
  exit /b 1
)
echo.
echo BUILD OK: %OUT%\Windows\Momentum.exe
start "" "%OUT%\Windows"
pause
