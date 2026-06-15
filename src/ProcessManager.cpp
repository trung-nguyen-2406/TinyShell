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
    volatile HANDLE gForegroundProcess = NULL;

    BOOL WINAPI handleConsoleCtrl(DWORD ctrlType) {
        if (ctrlType == CTRL_C_EVENT || ctrlType == CTRL_BREAK_EVENT) {
            HANDLE process = gForegroundProcess;
            if (process != NULL) {
                TerminateProcess(process, 130);
                gForegroundProcess = NULL;
            }
            return TRUE;
        }

        return FALSE;
    }

	std::string exeFileToString(const TCHAR* tstr) {
        if (!tstr) return "";
        #ifdef UNICODE
            int size = WideCharToMultiByte(CP_ACP, 0, tstr, -1, nullptr, 0, nullptr, nullptr);
            if (size == 0) return "";
            std::vector<char> buf(size);
            WideCharToMultiByte(CP_ACP, 0, tstr, -1, buf.data(), size, nullptr, nullptr);
            return std::string(buf.data());
        #else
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

void ProcessManager::enableCtrlCHandler() {
    SetConsoleCtrlHandler(handleConsoleCtrl, TRUE);
}


void ProcessManager::startForeground(vector<string> args) {
    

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
                        0, NULL, NULL, &si, &pi)) {
        cout << "Error: Cannot start process. Code: " 
             << GetLastError() << endl;
        return;
    }

    	gForegroundProcess = pi.hProcess;

    cout << "Foreground: " << cmdLine 
         << " (PID: " << pi.dwProcessId << ")" << endl;

    WaitForSingleObject(pi.hProcess, INFINITE);
    	gForegroundProcess = NULL;

    DWORD exitCode;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    cout << "Process exited with code: " << exitCode << endl;

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}


void ProcessManager::startBackground(vector<string> args) {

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
            TerminateProcess(info.handle, 0);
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
        std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
        for (auto& p : ProcessManager::backgroundList)
            if (p.pid == pid) { p.status = "Suspended"; break; }
    } else {
        cout << "Error: No threads found for PID " << pid << endl;
    }
}

void ProcessManager::killByName(string name) {
    std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
    bool found = false;
    for (const auto& p : ProcessManager::backgroundList) {
        string pname = p.name;
        string target = name;
        for (auto& c : pname) c = tolower(c);
        for (auto& c : target) c = tolower(c);
        if (pname.find(target) != string::npos) {
            found = true;
            HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, p.pid);
            if (hProc) { TerminateProcess(hProc, 1); CloseHandle(hProc); }
            cout << "Process " << p.pid << " (" << p.name << ") killed." << endl;
        }
    }
    if (!found) cout << "No background process found: " << name << endl;
}

void ProcessManager::suspendByName(string name) {
    std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
    bool found = false;
    for (auto& p : ProcessManager::backgroundList) {
        string pname = p.name;
        string target = name;
        for (auto& c : pname) c = tolower(c);
        for (auto& c : target) c = tolower(c);
        if (pname.find(target) != string::npos) {
            found = true;
            HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
            if (hSnap == INVALID_HANDLE_VALUE) continue;
            THREADENTRY32 te; te.dwSize = sizeof(THREADENTRY32);
            if (Thread32First(hSnap, &te)) {
                do {
                    if (te.th32OwnerProcessID == p.pid) {
                        HANDLE hThread = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
                        if (hThread) { SuspendThread(hThread); CloseHandle(hThread); }
                    }
                } while (Thread32Next(hSnap, &te));
            }
            CloseHandle(hSnap);
            p.status = "Suspended";
            cout << "Process " << p.pid << " (" << p.name << ") suspended." << endl;
        }
    }
    if (!found) cout << "No background process found: " << name << endl;
}

void ProcessManager::resumeByName(string name) {
    std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
    bool found = false;
    for (auto& p : ProcessManager::backgroundList) {
        string pname = p.name;
        string target = name;
        for (auto& c : pname) c = tolower(c);
        for (auto& c : target) c = tolower(c);
        if (pname.find(target) != string::npos) {
            found = true;
            HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
            if (hSnap == INVALID_HANDLE_VALUE) continue;
            THREADENTRY32 te; te.dwSize = sizeof(THREADENTRY32);
            if (Thread32First(hSnap, &te)) {
                do {
                    if (te.th32OwnerProcessID == p.pid) {
                        HANDLE hThread = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
                        if (hThread) { ResumeThread(hThread); CloseHandle(hThread); }
                    }
                } while (Thread32Next(hSnap, &te));
            }
            CloseHandle(hSnap);
            p.status = "Running";
            cout << "Process " << p.pid << " (" << p.name << ") resumed." << endl;
        }
    }
    if (!found) cout << "No background process found: " << name << endl;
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
