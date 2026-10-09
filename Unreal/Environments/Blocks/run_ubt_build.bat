@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64
cd /d "C:\Users\gavinlebo\Desktop\Thesis-proj\Cosys-AirSim\Unreal\Environments\Blocks"
set "PATH=.;C:\Program Files (x86)\Microsoft Visual Studio\Installer;C:\Program Files\CMake\bin;%PATH%"
call "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" BlocksEditor Win64 Development -Project="C:\Users\gavinlebo\Desktop\Thesis-proj\Cosys-AirSim\Unreal\Environments\Blocks\Blocks.uproject" -WaitMutex
echo UBT_BUILD_EXIT=%errorlevel%
