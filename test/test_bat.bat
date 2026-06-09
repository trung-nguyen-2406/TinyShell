@echo off
echo === TinyShell .bat execution test ===
echo Current directory: %CD%
echo System date: %DATE%
echo System time: %TIME%

SET MY_VAR=HelloFromBat
echo MY_VAR = %MY_VAR%

echo Listing files:
dir /b

echo === Done ===
