@echo off
setlocal
title GU440 ERASE + FLASH CC2510 JS0C1
pushd "%~dp0" || exit /b 1
python -X utf8 -u tools\flash_one.py CC2510 JS0C1 %*
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" echo FAILED - check the message above.
if /i not "%~1"=="--dry-run" pause
exit /b %rc%
