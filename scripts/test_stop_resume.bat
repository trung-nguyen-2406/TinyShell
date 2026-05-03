:: test_stop_resume.bat
:: Test lenh stop va resume tren background process

REM Chay mot process background
notepad &

REM Xem danh sach - status phai la "running"
list

REM Dung process lai (thay <PID> bang PID that tu lenh list)
stop <PID>

REM Xem danh sach - status phai la "suspended"
list

REM Tiep tuc chay process
resume <PID>

REM Xem danh sach - status phai la "running" lai
list
