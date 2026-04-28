@echo off
echo hello

for /l %%i in (1,1,3) do (
	echo loop %%i
)

if exist "%WINDIR%\System32\notepad.exe" (
	start "" notepad.exe
) else (
	echo Notepad was not found.
)
