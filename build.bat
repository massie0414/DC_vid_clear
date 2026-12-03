@echo off
rem DreamSDK の環境で make を実行します
set MSYSTEM=MSYS
set CHERE_INVOKING=1
set "PROJECT_DIR=%~dp0"
C:\DreamSDK\usr\bin\bash.exe -l -c "cd \"$(cygpath -u \"$PROJECT_DIR\")\" && make %*"
