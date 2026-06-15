REM test_process.bat - kiem tra quan ly tien trinh (bg, jobs, suspend, resume, kill)
REM Chay tay sau khi co PID tu output cua jobs: script test\test_process.bat

REM [1] Khoi dong 2 tien trinh background
bg loop_abc.exe
bg loop_abc.exe

REM [2] Liet ke background process -> lay PID
jobs

REM [3] Tim kiem process theo ten
find loop_abc.exe

REM [4] Suspend / Resume / Kill
REM Thay <PID> bang PID thuc tu output o buoc [2]
REM   suspend <PID>
REM   resume <PID>
REM   kill <PID>

REM [5] Kiem tra lai sau khi kill
jobs
