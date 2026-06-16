#pragma once
#include <string>
#include <vector>
#include <windows.h>
#include <mutex>

//thêm struct vào đây process cần những thuộc tính gì cũng được
struct ProcessInfo {
    DWORD pid;
    HANDLE handle;
    HWND windowHandle;
    std::string name;
    std::string status; // Running, Suspended, etc.
};
class ProcessManager {
public:
    static void enableCtrlCHandler();
    static void startForeground(std::vector<std::string> args); 
    static void startBackground(std::vector<std::string> args); // hoặc cho làm 1 cũng được hoặc tạo thêm struct cho nó thêm cấu trúc cũng được
    static void listProcesses();
    static void listBackgroundProcesses();

    static void findProc(std::string name);

    static void killProcess(DWORD pid);
    static void killByName(std::string name);
    static void suspendProc(DWORD pid);
    static void suspendByName(std::string name);
    static void resumeProc(DWORD pid);
    static void resumeByName(std::string name);
    static void initializeProcessList();
    static void clearProcessList();

    static void killAll();
private: 
    static std::vector<ProcessInfo> backgroundList; 
    static std::mutex bgMutex;

};

