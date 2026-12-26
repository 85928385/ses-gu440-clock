@echo off
setlocal
title GU440 ERASE + FLASH EFR32FG22 JS
pushd "%~dp0" || exit /b 1
python -X utf8 -u tools\flash_one.py EFR32FG22 JS %*
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" echo FAILED - check the message above.
if /i not "%~1"=="--dry-run" pause
exit /b %rc%
