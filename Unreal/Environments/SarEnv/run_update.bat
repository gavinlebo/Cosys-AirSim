@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64
cd /d "C:\Users\gavinlebo\Desktop\Thesis-proj\Cosys-AirSim\Unreal\Environments\Blocks"
set "PATH=.;C:\Program Files\CMake\bin;%PATH%"
call "C:\Users\gavinlebo\Desktop\Thesis-proj\Cosys-AirSim\Unreal\Environments\Blocks\update_from_git.bat"
echo UPDATE_SCRIPT_EXIT=%errorlevel%
