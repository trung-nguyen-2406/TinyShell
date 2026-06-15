REM TinyShell - Script kiem thu toan dien | Chay: script scripts/test.bat

REM [1] help
help

REM [2] date / time
date
time

REM [3] built-in: echo, pwd, dir
echo Testing built-in commands:
pwd
dir

REM [4] calc
calc 10 + 5
calc 3 * 7

REM [5] PATH
printPath
addPath "C:\Users\Admin\TinyShell\test"
printPath

REM [6] alias
alias myloop "bg loop_abc.exe"
alias myloop

REM [7] fg (shell doi tien trinh ket thuc)
fg loop_abc.exe

REM [8] bg x2 (de co PID cho suspend/resume/kill)
bg loop_abc.exe
bg loop_abc.exe

REM [9] jobs - liet ke background process (PID, Cmd, Status)
jobs

REM [10] suspend / resume / kill - thay <PID> bang PID thuc tu output jobs
REM   suspend <PID>
REM   resume <PID>
REM   kill <PID>

REM [11] chay bg qua alias
myloop
jobs

REM [12] quan ly tien trinh (suspend/resume/kill - xem test\test_process.bat)
script test\test_process.bat

REM [13] thuc thi file .bat
script test\test_features.bat

REM [14] history
history

REM [15] exit
exit
