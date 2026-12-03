@echo off
rem flycast で ELF を直接起動します
if not exist "%~dp0vid_clear.elf" call "%~dp0build.bat"
start "" "C:\flycast\flycast.exe" "%~dp0vid_clear.elf"
