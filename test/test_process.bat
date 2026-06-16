REM test_process.bat - kiem tra quan ly tien trinh (bg, jobs, suspend, resume, kill)
REM Chay: script test\test_process.bat

REM [1] Khoi dong 2 tien trinh background
bg loop_abc.exe
bg loop_abc.exe

REM [2] Liet ke -> xac nhan chay song song (foreground mode: Running)
jobs

REM [3] Tim kiem tien trinh theo ten
find loop_abc.exe

REM [4] Suspend theo ten -> kiem tra status = Suspended
suspend loop_abc.exe
jobs

REM [5] Resume theo ten -> kiem tra status = Running
resume loop_abc.exe
jobs

REM [6] Kill theo ten -> kiem tra bi xoa khoi danh sach
kill loop_abc.exe
jobs
