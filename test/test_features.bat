REM ============================================================
REM  test_features.bat
REM  File .bat được TinyShell thực thi qua lệnh: script test\test_features.bat
REM  Mục đích: kiểm tra tính năng "Shell có thể thực thi file *.bat"
REM  (YÊU CẦU: Shell có thể thực hiện được file *.bat)
REM ============================================================

REM --- Dòng bắt đầu bằng @ sẽ bị TinyShell bỏ qua (đúng theo runScript) ---
@echo off

REM --- Test lệnh echo từ TinyShell khi đọc file .bat ---
echo Hello from test_features.bat!

REM --- Test lệnh date và time bên trong file .bat ---
date
time

REM --- Test lệnh pwd và dir bên trong file .bat ---
pwd
dir

REM --- Test lệnh calc bên trong file .bat ---
calc 100 - 58

REM --- Kết thúc ---
echo .bat file executed successfully by TinyShell!
