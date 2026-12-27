@echo off
setlocal
title GU440 CC2510 NFC repair - clear NFC records only
pushd "%~dp0" || exit /b 1
python -X utf8 -u tools\repair_nfc.py %*
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" echo FAILED - check the message above.
if /i not "%~1"=="--dry-run" pause
exit /b %rc%
