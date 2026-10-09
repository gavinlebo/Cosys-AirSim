@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64
cd /d "%~dp0"
set "PATH=.;C:\Program Files (x86)\Microsoft Visual Studio\Installer;C:\Program Files\CMake\bin;%PATH%"
call "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" SarEnvEditor Win64 Development -Project="%~dp0SarEnv.uproject" -WaitMutex
set "BUILD_RESULT=%errorlevel%"
echo UBT_BUILD_EXIT=%BUILD_RESULT%
exit /b %BUILD_RESULT%
