#include "ProcessManager.h"
#include <windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <string>
#include <iomanip>
#include <codecvt>
#include <mutex>
#include <algorithm>

using namespace std;

std::vector<ProcessInfo> ProcessManager::backgroundList;
std::mutex ProcessManager::bgMutex;

namespace {
    volatile HANDLE gForegroundProcess = NULL;

    struct WindowSearchContext {
        std::vector<HWND>* handles;
    };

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

    BOOL CALLBACK collectTopLevelWindows(HWND hwnd, LPARAM lParam) {
        if (!IsWindow(hwnd) || !IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) != NULL) {
            return TRUE;
        }

        auto* context = reinterpret_cast<WindowSearchContext*>(lParam);
        context->handles->push_back(hwnd);
        return TRUE;
    }

    std::vector<HWND> snapshotTopLevelWindows() {
        std::vector<HWND> handles;
        WindowSearchContext context{&handles};
        EnumWindows(collectTopLevelWindows, reinterpret_cast<LPARAM>(&context));
        return handles;
    }

    bool isKnownWindow(const std::vector<HWND>& knownHandles, HWND hwnd) {
        return std::find(knownHandles.begin(), knownHandles.end(), hwnd) != knownHandles.end();
    }

    HWND waitForNewWindow(const std::vector<HWND>& beforeHandles, DWORD ownerPid, DWORD timeoutMs) {
        const DWORD pollIntervalMs = 100;
        DWORD waitedMs = 0;

        while (waitedMs <= timeoutMs) {
            std::vector<HWND> currentHandles = snapshotTopLevelWindows();
            HWND fallbackWindow = NULL;

            for (HWND hwnd : currentHandles) {
                if (isKnownWindow(beforeHandles, hwnd)) {
                    continue;
                }

                DWORD windowPid = 0;
                GetWindowThreadProcessId(hwnd, &windowPid);
                if (windowPid == ownerPid) {
                    return hwnd;
                }

                if (fallbackWindow == NULL) {
                    fallbackWindow = hwnd;
                }
            }

            if (fallbackWindow != NULL) {
                return fallbackWindow;
            }

            Sleep(pollIntervalMs);
            waitedMs += pollIntervalMs;
        }

        return NULL;
    }

    bool closeTrackedWindow(HWND hwnd) {
        if (hwnd == NULL || !IsWindow(hwnd)) {
            return false;
        }

        DWORD_PTR result = 0;
        SendMessageTimeout(
            hwnd,
            WM_CLOSE,
            0,
            0,
            SMTO_ABORTIFHUNG,
            2000,
            &result
        );

        for (int i = 0; i < 20; ++i) {
            if (!IsWindow(hwnd)) {
                return true;
            }
            Sleep(100);
        }

        return !IsWindow(hwnd);
    }

    std::vector<DWORD> collectProcessTree(DWORD rootPid) {
        std::vector<std::pair<DWORD, DWORD>> edges;
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap == INVALID_HANDLE_VALUE) {
            return {rootPid};
        }

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(PROCESSENTRY32);
        if (Process32First(hSnap, &pe)) {
            do {
                edges.push_back({pe.th32ParentProcessID, pe.th32ProcessID});
            } while (Process32Next(hSnap, &pe));
        }
        CloseHandle(hSnap);

        std::vector<DWORD> pids{rootPid};
        for (size_t i = 0; i < pids.size(); ++i) {
            DWORD parentPid = pids[i];
            for (const auto& edge : edges) {
                if (edge.first != parentPid) {
                    continue;
                }

                if (std::find(pids.begin(), pids.end(), edge.second) == pids.end()) {
                    pids.push_back(edge.second);
                }
            }
        }

        return pids;
    }

    bool waitForExitIfRunning(DWORD pid, DWORD timeoutMs) {
        HANDLE hProc = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (hProc == NULL) {
            return true;
        }

        DWORD exitCode = STILL_ACTIVE;
        bool alreadyExited = GetExitCodeProcess(hProc, &exitCode) && exitCode != STILL_ACTIVE;
        if (alreadyExited) {
            CloseHandle(hProc);
            return true;
        }

        DWORD waitResult = WaitForSingleObject(hProc, timeoutMs);
        CloseHandle(hProc);
        return waitResult == WAIT_OBJECT_0;
    }

    bool forceTerminateIfRunning(DWORD pid, DWORD& errorCode) {
        HANDLE hProc = OpenProcess(
            PROCESS_TERMINATE | SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION,
            FALSE,
            pid
        );
        if (hProc == NULL) {
            DWORD openError = GetLastError();
            if (openError == ERROR_INVALID_PARAMETER) {
                return true;
            }
            errorCode = openError;
            return false;
        }

        DWORD exitCode = STILL_ACTIVE;
        bool alreadyExited = GetExitCodeProcess(hProc, &exitCode) && exitCode != STILL_ACTIVE;
        if (alreadyExited) {
            CloseHandle(hProc);
            return true;
        }

        if (!TerminateProcess(hProc, 1)) {
            errorCode = GetLastError();
            CloseHandle(hProc);
            return false;
        }

        WaitForSingleObject(hProc, 2000);
        CloseHandle(hProc);
        return true;
    }

    bool killProcessTree(DWORD pid, DWORD& errorCode) {
        std::vector<DWORD> processTree = collectProcessTree(pid);
        string cmdLine = "taskkill /PID " + to_string(pid) + " /T /F";
        vector<char> buf(cmdLine.begin(), cmdLine.end());
        buf.push_back('\0');

        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        ZeroMemory(&si, sizeof(si));
        ZeroMemory(&pi, sizeof(pi));
        si.cb = sizeof(si);

        if (!CreateProcessA(NULL, buf.data(),
                            NULL, NULL, FALSE,
                            CREATE_NO_WINDOW,
                            NULL, NULL, &si, &pi)) {
            errorCode = GetLastError();
            return false;
        }

        WaitForSingleObject(pi.hProcess, INFINITE);

        DWORD exitCode = 0;
        bool gotExitCode = GetExitCodeProcess(pi.hProcess, &exitCode);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        if (!gotExitCode) {
            errorCode = GetLastError();
            return false;
        }

        if (exitCode == 0) {
            errorCode = ERROR_SUCCESS;
        } else {
            errorCode = exitCode;
        }

        bool allExited = true;
        for (auto it = processTree.rbegin(); it != processTree.rend(); ++it) {
            if (waitForExitIfRunning(*it, 1500)) {
                continue;
            }

            DWORD terminateError = ERROR_SUCCESS;
            if (!forceTerminateIfRunning(*it, terminateError)) {
                allExited = false;
                if (errorCode == ERROR_SUCCESS) {
                    errorCode = terminateError;
                }
                continue;
            }

            if (!waitForExitIfRunning(*it, 1500)) {
                allExited = false;
                if (errorCode == ERROR_SUCCESS) {
                    errorCode = WAIT_TIMEOUT;
                }
            }
        }

        if (allExited) {
            errorCode = ERROR_SUCCESS;
            return true;
        }
        return false;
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
    std::vector<HWND> existingWindows = snapshotTopLevelWindows();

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
    info.windowHandle = waitForNewWindow(existingWindows, pi.dwProcessId, 3000);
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
bool isProcessAlive(DWORD pid) {
    HANDLE h = OpenProcess(
        PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid
    );
    if (h == NULL) return false;  

    DWORD exitCode = STILL_ACTIVE;
    GetExitCodeProcess(h, &exitCode);
    CloseHandle(h);
    return exitCode == STILL_ACTIVE;
}
void ProcessManager::killProcess(DWORD pid) {
    HWND trackedWindow = NULL;
    HANDLE trackedHandle = NULL;
    string processName = "";

    {
        std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
        for (const auto& info : ProcessManager::backgroundList) {
            if (info.pid == pid) {
                trackedWindow = info.windowHandle;
                trackedHandle = info.handle;
                processName = info.name;
                break;
            }
        }
    }

    if (trackedWindow != NULL) {
        closeTrackedWindow(trackedWindow);
        waitForExitIfRunning(pid, 1000);
    }

    DWORD errorCode = ERROR_SUCCESS;
    killProcessTree(pid, errorCode);

    if (trackedWindow != NULL && IsWindow(trackedWindow)) {
        DWORD realPid = 0;
        GetWindowThreadProcessId(trackedWindow, &realPid);
        if (realPid != 0 && realPid != pid) {
            DWORD err = ERROR_SUCCESS;
            killProcessTree(realPid, err);
        }
    }

    {
        std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);
        for (auto it = ProcessManager::backgroundList.begin();
             it != ProcessManager::backgroundList.end(); ++it) {
            if (it->pid == pid) {
                if (it->handle) CloseHandle(it->handle);
                ProcessManager::backgroundList.erase(it);
                break;
            }
        }
    }

    if (!isProcessAlive(pid)) {
        cout << "Process " << pid << " killed." << endl;
    } else {
        cout << "Warning: Cannot kill PID " << pid
             << ". Process may still be running." << endl;
    }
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

void ProcessManager::killAll() {
    std::lock_guard<std::mutex> lock(ProcessManager::bgMutex);

    if (ProcessManager::backgroundList.empty()) {
        cout << "No background processes to kill." << endl;
        return;
    }

    vector<pair<DWORD, string>> systemProcesses;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(PROCESSENTRY32);
        if (Process32First(hSnap, &pe)) {
            do {
                string pName = exeFileToString(pe.szExeFile);
                for (auto& c : pName) c = tolower(c);
                systemProcesses.push_back({pe.th32ProcessID, pName});
            } while (Process32Next(hSnap, &pe));
        }
        CloseHandle(hSnap);
    }

    int killed = 0;
    int failed = 0;

    for (auto& info : ProcessManager::backgroundList) {
    if (info.windowHandle != NULL) {
        closeTrackedWindow(info.windowHandle);
    }

    DWORD errorCode = ERROR_SUCCESS;
    killProcessTree(info.pid, errorCode);

    if (info.windowHandle != NULL && IsWindow(info.windowHandle)) {
        DWORD realPid = 0;
        GetWindowThreadProcessId(info.windowHandle, &realPid);
        if (realPid != 0 && realPid != info.pid) {
            DWORD err = ERROR_SUCCESS;
            killProcessTree(realPid, err);
        }
    }

    if (info.handle) CloseHandle(info.handle);

    if (!isProcessAlive(info.pid)) {
        cout << "Killed: " << info.name
             << " (PID: " << info.pid << ")" << endl;
        killed++;
    } else {
        cout << "Warning: Cannot kill " << info.name
             << " (PID: " << info.pid << ")" << endl;
        failed++;
    }
}

    ProcessManager::backgroundList.clear();
    cout << "Total killed: " << killed << " process(es).";
    if (failed > 0) {
        cout << " Failed: " << failed << " process(es).";
    }
    cout << endl;
}
