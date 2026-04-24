#include "ProcessManager.h"
#include <windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <string>
#include <iomanip>
#include <codecvt>
#include <mutex>

using namespace std;

std::vector<ProcessInfo> ProcessManager::backgroundList;
std::mutex ProcessManager::bgMutex;

namespace {
	std::string exeFileToString(const TCHAR* tstr) {
        if (!tstr) return "";
        #ifdef UNICODE
            // UNICODE: TCHAR là wchar_t → cần convert
            int size = WideCharToMultiByte(CP_ACP, 0, tstr, -1, nullptr, 0, nullptr, nullptr);
            if (size == 0) return "";
            std::vector<char> buf(size);
            WideCharToMultiByte(CP_ACP, 0, tstr, -1, buf.data(), size, nullptr, nullptr);
            return std::string(buf.data());
        #else
            // Non-UNICODE: TCHAR là char → dùng trực tiếp
            return std::string(tstr);
        #endif
    }

	std::string buildCommandLine(const std::vector<std::string>& args) {
		string commandLine;
		for (size_t i = 0; i < args.size(); ++i) {
			string part = args[i];
			bool hasSpace = part.find(' ') != string::npos;

			if (hasSpace) {
				commandLine += "\"" + part + "\"";
			} else {
				commandLine += part;
			}

			if (i + 1 < args.size()) {
				commandLine += " ";
			}
		}
		return commandLine;
	}
}


void ProcessManager::startForeground(vector<string> args) {
    if (args.empty()) {
        cout << "Usage: start_foreground <program> [args...]" << endl;
        return;
    }

    string cmdLine = buildCommandLine(args);

    // CreateProcess cần buffer ghi được, không dùng const char*
    vector<char> buf(cmdLine.begin(), cmdLine.end());
    buf.push_back('\0');

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    if (!CreateProcessA(NULL, buf.data(),
                        NULL, NULL, FALSE,
                        0, NULL, NULL, &si, &pi)) {
        cout << "Error: Cannot start process. Code: " 
             << GetLastError() << endl;
        return;
    }

    cout << "Foreground: " << cmdLine 
         << " (PID: " << pi.dwProcessId << ")" << endl;

    // Chờ đến khi process kết thúc mới trả về shell
    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    cout << "Process exited with code: " << exitCode << endl;

    // Đóng cả 2 handle
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}


void ProcessManager::startBackground(vector<string> args) {
    if (args.empty()) {
        cout << "Usage: start_background <program> [args...]" << endl;
        return;
    }

    string cmdLine = buildCommandLine(args);
    vector<char> buf(cmdLine.begin(), cmdLine.end());
    buf.push_back('\0');

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    if (!CreateProcessA(NULL, buf.data(),
                        NULL, NULL, FALSE,
                        CREATE_NEW_CONSOLE,
                        NULL, NULL, &si, &pi)) {
        cout << "Error: Cannot start process. Code: "
             << GetLastError() << endl;
        return;
    }

    ProcessInfo info;
    info.pid = pi.dwProcessId;
    info.handle = pi.hProcess;
    info.name = args.empty() ? "unknown" : args[0];
    info.status = "Running";

    {
        std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
        ProcessManager::backgroundList.push_back(info);
    }

    cout << "Background: " << cmdLine
         << " (PID: " << pi.dwProcessId << ")" << endl;

    CloseHandle(pi.hThread);
}


void ProcessManager::listProcesses() {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) {
        cout << "Error: Cannot take snapshot." << endl;
        return;
    }

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(PROCESSENTRY32);

    cout << left
         << setw(8)  << "PID"
         << setw(35) << "Process Name"
         << "Status" << endl;
    cout << string(55, '-') << endl;

    if (Process32First(hSnap, &pe)) {
        do {
            HANDLE hProc = OpenProcess(
                PROCESS_QUERY_INFORMATION, FALSE, pe.th32ProcessID
            );

            string status;
            if (hProc == NULL) {
                status = "Access Denied";
            } else {
                DWORD code;
                GetExitCodeProcess(hProc, &code);
                status = (code == STILL_ACTIVE) ? "Running" : "Exited";
                CloseHandle(hProc);
            }

            cout << setw(8)  << pe.th32ProcessID
                 << setw(35) << exeFileToString(pe.szExeFile)
                 << status   << endl;

        } while (Process32Next(hSnap, &pe));
    }

CloseHandle(hSnap);
}

void ProcessManager::initializeProcessList() {
    std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
    for (auto& info : ProcessManager::backgroundList) {
        if (info.handle) {
            DWORD code;
            if (GetExitCodeProcess(info.handle, &code) && code != STILL_ACTIVE) {
                CloseHandle(info.handle);
                info.handle = NULL;
                info.status = "Exited";
            }
        }
    }
}

void ProcessManager::clearProcessList() {
    std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
    for (auto& info : ProcessManager::backgroundList) {
        if (info.handle) {
            CloseHandle(info.handle);
            info.handle = NULL;
        }
    }
    ProcessManager::backgroundList.clear();
}

void ProcessManager::listBackgroundProcesses() {
    std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
    if (ProcessManager::backgroundList.empty()) {
        cout << "No background processes." << endl;
        return;
    }
    cout << left
         << setw(8)  << "PID"
         << setw(35) << "Name"
         << "Status" << endl;
    cout << string(55, '-') << endl;
    for (const auto& info : ProcessManager::backgroundList) {
        cout << setw(8)  << info.pid
             << setw(35) << info.name
             << info.status << endl;
    }
}

void ProcessManager::findProc(string name) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(PROCESSENTRY32);

    bool found = false;
    cout << left << setw(8) << "PID" << "Name" << endl;
    cout << string(40, '-') << endl;

    if (Process32First(hSnap, &pe)) {
        do {
            string procName = exeFileToString(pe.szExeFile);
            // So sánh không phân biệt hoa thường
            string a = procName, b = name;
            for (auto& c : a) c = tolower(c);
            for (auto& c : b) c = tolower(c);

            if (a.find(b) != string::npos) {
                cout << setw(8) << pe.th32ProcessID 
                     << procName << endl;
                found = true;
            }
        } while (Process32Next(hSnap, &pe));
    }

    if (!found)
        cout << "No process found: " << name << endl;

    CloseHandle(hSnap);
}
void ProcessManager::killProcess(DWORD pid) {
    HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (hProc == NULL) {
        cout << "Error: Cannot open PID " << pid
             << ". Code: " << GetLastError() << endl;
        return;
    }

    if (TerminateProcess(hProc, 1)) {
        cout << "Process " << pid << " killed." << endl;

        // Xóa khỏi ProcessManager::backgroundList nếu có
        std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
        for (auto it = ProcessManager::backgroundList.begin();
             it != ProcessManager::backgroundList.end(); ++it) {
            if (it->pid == pid) {
                if (it->handle) CloseHandle(it->handle);
                ProcessManager::backgroundList.erase(it);
                break;
            }
        }
    } else {
        cout << "Error: Cannot kill PID " << pid
             << ". Code: " << GetLastError() << endl;
    }

    CloseHandle(hProc);
}

void ProcessManager::suspendProc(DWORD pid) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnap == INVALID_HANDLE_VALUE) {
        cout << "Error: Cannot take thread snapshot." << endl;
        return;
    }

    THREADENTRY32 te;
    te.dwSize = sizeof(THREADENTRY32);
    bool found = false;

    if (Thread32First(hSnap, &te)) {
        do {
            if (te.th32OwnerProcessID == pid) {
                HANDLE hThread = OpenThread(
                    THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID
                );
                if (hThread != NULL) {
                    SuspendThread(hThread);
                    CloseHandle(hThread);
                    found = true;
                }
            }
        } while (Thread32Next(hSnap, &te));
    }
    CloseHandle(hSnap);

    if (found) {
        cout << "Process " << pid << " suspended." << endl;
        // Cập nhật status trong ProcessManager::backgroundList
        std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
        for (auto& p : ProcessManager::backgroundList)
            if (p.pid == pid) { p.status = "Suspended"; break; }
    } else {
        cout << "Error: No threads found for PID " << pid << endl;
    }
}

void ProcessManager::resumeProc(DWORD pid) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnap == INVALID_HANDLE_VALUE) {
        cout << "Error: Cannot take thread snapshot." << endl;
        return;
    }

    THREADENTRY32 te;
    te.dwSize = sizeof(THREADENTRY32);
    bool found = false;

    if (Thread32First(hSnap, &te)) {
        do {
            if (te.th32OwnerProcessID == pid) {
                HANDLE hThread = OpenThread(
                    THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID
                );
                if (hThread != NULL) {
                    ResumeThread(hThread);
                    CloseHandle(hThread);
                    found = true;
                }
            }
        } while (Thread32Next(hSnap, &te));
    }
    CloseHandle(hSnap);

    if (found) {
        cout << "Process " << pid << " resumed." << endl;
        std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
        for (auto& p : ProcessManager::backgroundList)
            if (p.pid == pid) { p.status = "Running"; break; }
    } else {
        cout << "Error: No threads found for PID " << pid << endl;
    }
}
void ProcessManager::showCPUInfo() {
    SYSTEM_INFO si;
    GetSystemInfo(&si);

    cout << "CPU Information:" << endl;
    cout << "  Number of processors : " << si.dwNumberOfProcessors << endl;
    cout << "  Processor type       : " << si.dwProcessorType      << endl;
    cout << "  Processor level      : " << si.wProcessorLevel      << endl;
    cout << "  Page size            : " << si.dwPageSize << " bytes" << endl;
}

void ProcessManager::showMemInfo() {
    MEMORYSTATUSEX mem;
    mem.dwLength = sizeof(mem); // bắt buộc phải set trước khi gọi
    GlobalMemoryStatusEx(&mem);

    cout << "Memory Information:" << endl;
    cout << "  Total physical : " << mem.ullTotalPhys    / (1024*1024) << " MB" << endl;
    cout << "  Available      : " << mem.ullAvailPhys    / (1024*1024) << " MB" << endl;
    cout << "  Total virtual  : " << mem.ullTotalVirtual / (1024*1024) << " MB" << endl;
    cout << "  Avail virtual  : " << mem.ullAvailVirtual / (1024*1024) << " MB" << endl;
    cout << "  Memory load    : " << mem.dwMemoryLoad    << "%" << endl;
}

void ProcessManager::showUptime() {
    ULONGLONG ms      = GetTickCount64();
    ULONGLONG seconds = ms      / 1000;
    ULONGLONG minutes = seconds / 60;
    ULONGLONG hours   = minutes / 60;
    ULONGLONG days    = hours   / 24;

    cout << "System uptime: "
         << days         << " days, "
         << hours   % 24 << " hours, "
         << minutes % 60 << " minutes, "
         << seconds % 60 << " seconds"  << endl;
}