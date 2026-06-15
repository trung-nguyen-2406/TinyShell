REM ============================================================
REM  TinyShell - Script kiểm thử toàn diện
REM  Chạy bằng lệnh: script scripts/test.bat
REM ============================================================

REM --- [1] Lệnh help: in danh sách các lệnh hỗ trợ ---
help

REM --- [2] Lệnh date / time: lệnh đặc biệt (YÊU CẦU: exit, help, date, time, dir,...) ---
date
time

REM --- [3] Lệnh dir / pwd / echo: các lệnh built-in cơ bản ---
echo Testing built-in commands:
pwd
dir

REM --- [4] Lệnh calc: tính biểu thức ---
calc 10 + 5
calc 3 * 7

REM --- [5] path / addPath / printPath: xem và đặt lại biến môi trường PATH ---
printPath
addPath "C:\Users\Admin\TinyShell\test"
printPath

REM --- [6] alias: tạo và kiểm tra alias ---
alias myloop "bg loop_abc.exe"
alias myloop

REM --- [7] fg: chạy tiến trình foreground (shell phải đợi kết thúc) ---
fg loop_abc.exe

REM --- [8] bg: chạy tiến trình background (song song với shell) ---
REM  Chạy 2 tiến trình background để có PID cho test kill/suspend/resume
bg loop_abc.exe
bg loop_abc.exe

REM --- [9] jobs / mylist: liệt kê background process (PId, Cmd, Status) ---
jobs

REM --- [10] suspend: dừng (STOP) một background process ---
REM  Lấy PID từ output của jobs ở bước trên rồi suspend
REM  Ở đây dùng alias để chạy tự động: suspend PID đầu tiên trong danh sách
REM  (Trong test thực tế, người dùng thay <PID> bằng PID thực)

REM --- [11] resume: tiếp tục một background process đã bị suspend ---
REM  (Trong test thực tế, người dùng thay <PID> bằng PID thực)

REM --- [12] kill: kết thúc một background process ---
REM  (Trong test thực tế, người dùng thay <PID> bằng PID thực)

REM --- [13] Dùng alias đã tạo ở bước 6 để chạy bg qua alias ---
myloop
jobs

REM --- [14] script: thực thi file .bat (YÊU CẦU: Shell có thể thực thi file *.bat) ---
script test\test_features.bat

REM --- [15] history: xem lại lịch sử lệnh đã nhập ---
history

REM --- [16] exit: thoát TinyShell ---
exit
