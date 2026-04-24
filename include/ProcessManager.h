#pragma once
#include <string>
#include <vector>
#include <windows.h>
#include <mutex>

//thêm struct vào đây process cần những thuộc tính gì cũng được
struct ProcessInfo {
    DWORD pid;
    HANDLE handle;
    std::string name;
    std::string status; // Running, Suspended, etc.
};
class ProcessManager {
public:
    static void startForeground(std::vector<std::string> args); 
    static void startBackground(std::vector<std::string> args); // hoặc cho làm 1 cũng được hoặc tạo thêm struct cho nó thêm cấu trúc cũng được
    static void listProcesses();
    static void listBackgroundProcesses();

    static void findProc(std::string name);

    static void killProcess(DWORD pid);
    static void suspendProc(DWORD pid);
    static void resumeProc(DWORD pid);

    static void showCPUInfo();
    static void showMemInfo();
    static void showUptime();
private: 
    static std::vector<ProcessInfo> backgroundList; 
    static std::mutex bgMutex;
    //static std::string buildCommandLine(std::vector<std::string> args);
    static void initializeProcessList();
    static void clearProcessList();
};

