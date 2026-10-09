@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64
cd /d "%~dp0"
set "PATH=.;C:\Program Files\CMake\bin;%PATH%"
call "%~dp0build.cmd"
set "BUILD_RESULT=%errorlevel%"
echo BUILD_SCRIPT_EXIT=%BUILD_RESULT%
exit /b %BUILD_RESULT%
