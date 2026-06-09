# TinyShell

**TinyShell** là một trình mô phỏng hệ vỏ (Shell) trên Windows được viết bằng C++, tập trung vào việc quản lý tiến trình và khai thác hệ thống thông qua **WinAPI**.

## 1. Hướng dẫn Biên dịch (Build)

### Cần
- Windows
- CMake (3.16+)
- Một trình biên dịch C++17, ví dụ Visual Studio/MSVC hoặc g++ từ MSYS2

### Chạy với Visual Studio/MSVC
```
cmake -S . -B build
cmake --build build --config Release
.\build\Release\TinyShell.exe
```

### Chạy với MinGW/MSYS2
```
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe
cmake --build build
.\build\TinyShell.exe
```
## 2. Danh sách câu lệnh (Command Reference)

### 1. Quản lý tiến trình (Process Control)
| Lệnh | Tham số | Mô tả |
| :--- | :--- | :--- |
| `globallist` | (ps) | Liệt kê TOÀN BỘ tiến trình đang chạy trong Windows. |
| `mylist` | (jobs) | Liệt kê các tiến trình do TinyShell tạo ra và quản lý. |
| `bg` | `<path> [args]` | Chạy ứng dụng ngầm trong một cửa sổ riêng. |
| `fg` | `<path> [args]` | Chạy ứng dụng trực tiếp trên giao diện Shell hiện tại. |
| `kill` | `<pid>` | Dừng ép buộc một tiến trình đang chạy. |
| `killall` | | Dừng toàn bộ tiến trình nền do TinyShell tạo ra. |
| `suspend` | `<pid>` | Tạm dừng hoạt động của một tiến trình (Freeze). |
| `resume` | `<pid>` | Tiếp tục hoạt động của tiến trình đang tạm dừng. |
| `find` | `<name>` | Tìm kiếm PID của tiến trình theo tên. |

### 2. Thông tin hệ thống (System Info)
| Lệnh | Mô tả |
| :--- | :--- |
| `cpu` | Hiển thị thông tin phần cứng CPU (Processors, Level, Type). |
| `mem` | Hiển thị trạng thái bộ nhớ RAM (Total, Available, Load %). |
| `uptime` | Thời gian hệ thống đã hoạt động liên tục. |
| `date` / `time` | Hiển thị ngày và giờ hiện tại của hệ thống. |

### 3. Tiện ích Shell (Shell Utilities)
| Lệnh | Mô tả |
| :--- | :--- |
| `help` | Hiển thị menu hướng dẫn này. |
| `exit` | Thoát TinyShell và dọn dẹp các tiến trình con. |
| `cls` | Xóa sạch màn hình Terminal. |
| `history` | Xem lại danh sách các lệnh đã nhập. |
| `alias` | Tạo tên gợi nhớ cho các câu lệnh phức tạp. |
| `script <path>` | Thực thi một file kịch bản gồm các lệnh TinyShell, mỗi dòng một lệnh. |
| `calc <expr>` | Tính toán biểu thức toán học thông qua PowerShell. |

### 4. Thao tác File & Môi trường
*   **File:** `cd`, `pwd`, `dir`, `tree`, `mkdir`, `rmdir`, `cp`, `mv`, `rm`, `filesize`.
*   **Environment:** `setEnv`, `unsetEnv`, `printEnv`, `listEnv`, `addPath`, `removePath`, `printPath`, `findInPath`.

## 5. Chạy thử nghiệm (Testing)
Dự án đi kèm folder `test` để kiểm tra các tính năng `suspend/resume/kill`. Các file trong `scripts` chỉ là script thử nghiệm cục bộ, không phải phần bắt buộc của chương trình.
1. Biên dịch app test: `g++ dummy_app.cpp -o dummy_app.exe`
2. Trong TinyShell, gõ: `bg .\dummy_app.exe TestApp`
3. Sử dụng `mylist` để lấy PID và thử nghiệm các lệnh điều khiển.
