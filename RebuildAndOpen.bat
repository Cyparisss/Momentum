@echo off
echo === SandWalker : compilation complete puis ouverture de l'editeur ===
echo (ferme l'editeur Unreal avant de lancer ce fichier)
"C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" SandWalkerEditor Win64 Development "%~dp0SandWalker.uproject" -waitmutex
if errorlevel 1 (
  echo.
  echo *** ECHEC DE LA COMPILATION ***
  pause
  exit /b 1
)
start "" "%~dp0SandWalker.uproject"
