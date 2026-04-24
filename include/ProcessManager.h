#pragma once
#include <string>
#include <vector>
#include <windows.h>

//thêm struct vào đây process cần những thuộc tính gì cũng được

class ProcessManager {
public:
    static void startForeground(std::vector<std::string> args); 
    static void startBackground(std::vector<std::string> args); // hoặc cho làm 1 cũng được hoặc tạo thêm struct cho nó thêm cấu trúc cũng được
    static void listProcesses();

    static void findProc(std::string name);

    static void killProcess(DWORD pid);
    static void suspendProc(DWORD pid);
    static void resumeProc(DWORD pid);
private: 
    void initializeProcessList();
    void clearProcessList();
};

