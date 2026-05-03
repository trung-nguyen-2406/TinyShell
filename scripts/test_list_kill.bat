:: test_list_kill.bat
:: Test lenh list de xem tien trinh va kill de ket thuc

REM Chay 2 process background
notepad &
calc &

REM Hien thi danh sach tien trinh (PID, name, status)
list

REM Kill tat ca background process dang chay
kill 0
