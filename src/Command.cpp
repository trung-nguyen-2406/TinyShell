#include <windows.h>
#include "Command.h"
#include <cstring>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

Command::Command() {
	initializeMaps();
}

void Command::initializeMaps() {
	commands["cpu"] = [this](vector<string>) { showCPUInfo(); };
	commands["mem"] = [this](vector<string>) { showMemInfo(); };
	commands["uptime"] = [this](vector<string>) { showUptime(); };
	commands["date"] = [this](vector<string>) { showDate(); };
	commands["time"] = [this](vector<string>) { showTime(); };

	commands["cls"] = [this](vector<string>) { clearScreen(); };
	commands["echo"] = [this](vector<string> args) { print(args); };
	
	commands["mkdir"] = [this](vector<string> args) {
		if (args.empty()) {
			cout << "Usage: mkdir <path>\n";
			return;
		}
		createDirectory(args[0]);
	};
	commands["rmdir"] = [this](vector<string> args) {
		if (args.empty()) {
			cout << "Usage: rmdir <path>\n";
			return;
		}
		removeDirectory(args[0]);
	};
	commands["cd"] = [this](vector<string> args) {
		if (args.empty()) {
			cout << "Usage: cd <path>\n";
			return;
		}
		changeDirectory(args[0]);
	};

	commands["pwd"] = [this](vector<string>) { printWorkingDirectory(); };
	commands["dir"] = [this](vector<string>) { listDir(); };
	commands["tree"] = [this](vector<string> args) {
		string path = args.empty() ? "." : args[0];
		listTree(path, 0);
	};

	commands["cp"] = [this](vector<string> args) { fileOps("copy", args); };
	commands["mv"] = [this](vector<string> args) { fileOps("move", args); };
	commands["rm"] = [this](vector<string> args) { fileOps("delete", args); };
	commands["filesize"] = [this](vector<string> args) {
		if (args.empty()) {
			cout << "Usage: filesize <path>\n";
			return;
		}
		showFileSize(args[0]);
	};

	commands["setEnv"] = [this](vector<string> args) { 
		if (args.size() < 2) {
			cout << "Usage: setEnv <name> <value>\n";
			return;
		}
		setEnv(args); 
	};
	commands["unsetEnv"] = [this](vector<string> args) { 
		if (args.empty()) {
			cout << "Usage: unsetEnv <name>\n";
			return;
		}
		unsetEnv(args); 
	};
	commands["printEnv"] = [this](vector<string> args) { 
		if (args.empty()) {
			cout << "Usage: printEnv <name>\n";
			return;
		}
		printEnv(args); 
	};
	commands["listEnv"] = [this](vector<string>) { 
		listEnv(); 
	};
	commands["addPath"] = [this](vector<string> args) {
		if (args.empty()) {
			cout << "Usage: addPath <dir>\n";
			return;
		}
		addToPath(args);
	};
	commands["removePath"] = [this](vector<string> args) {
		if (args.empty()) {
			cout << "Usage: removePath <dir>\n";
			return;
		}
		removeFromPath(args);
	};
	commands["printPath"] = [this](vector<string>) { printPath(); };
	commands["findInPath"] = [this](vector<string> args) {
		if (args.empty()) {
			cout << "Usage: findInPath <program>\n";
			return;
		}
		findInPath(args);
	};
}

void Command::showCPUInfo() {
	SYSTEM_INFO si;
    GetSystemInfo(&si);

    cout << "CPU Information:" << endl;
    cout << "  Number of processors : " << si.dwNumberOfProcessors << endl;
    cout << "  Processor type       : " << si.dwProcessorType      << endl;
    cout << "  Processor level      : " << si.wProcessorLevel      << endl;
    cout << "  Page size            : " << si.dwPageSize << " bytes" << endl;
}

void Command::showMemInfo() {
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

void Command::showUptime() {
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

void Command::showDate() {
	SYSTEMTIME st;
	GetLocalTime(&st);
	cout << "Current date: "
		 << setw(2) << setfill('0') << st.wDay   << "/"
		 << setw(2) << setfill('0') << st.wMonth << "/"
		 << st.wYear  << endl;
    cout << setfill(' ');  
}

void Command::showTime() {
	SYSTEMTIME st;
	GetLocalTime(&st);
	cout << "Current time: "
		 << setw(2) << setfill('0') << st.wHour   << ":"
		 << setw(2) << setfill('0') << st.wMinute << ":"
		 << setw(2) << setfill('0') << st.wSecond << endl;
	cout << setfill(' ');  
}

void Command::clearScreen() {
	system("cls");
}

void Command::print(vector<string> args) {
	for (size_t i = 0; i < args.size(); ++i) {
		cout << args[i];
		if (i + 1 < args.size()) {
			cout << " ";
		}
	}
	cout << "\n";
}

void Command::createDirectory(string path) {
    if (CreateDirectoryA(path.c_str(), nullptr)) {
        cout << "Directory created: " << path << "\n";
        return;
    }

    DWORD err = GetLastError();
    if (err == ERROR_ALREADY_EXISTS) {
        cout << "Directory already exists: " << path << "\n";
    } else if (err == ERROR_PATH_NOT_FOUND) {
        cout << "Parent path not found: " << path << "\n";
    } else {
        cout << "Failed to create directory: " << path
             << " (Error: " << err << ")\n";
    }
}

void Command::removeDirectory(string path) {
    if (RemoveDirectoryA(path.c_str())) {
        cout << "Directory removed: " << path << "\n"; 
        return;
    }
    string cmd = "cmd /c rd /s /q \"" + path + "\"";
    int result = system(cmd.c_str());
    if (result != 0) {
        cout << "Failed to remove directory: " << path << "\n";
    } else {
        cout << "Directory removed: " << path << "\n"; 
    }
}

void Command::changeDirectory(string path) {
    if (!SetCurrentDirectoryA(path.c_str())) {
        cout << "Failed to change directory: " << path << "\n";
    } else {
        cout << "Changed to: " << path << "\n"; 
    }
}

void Command::printWorkingDirectory() {
	char buffer[MAX_PATH];
	DWORD result = GetCurrentDirectoryA(MAX_PATH, buffer);
	if (result == 0 || result > MAX_PATH) {
		cout << "Failed to read current directory\n";
		return;
	}
	cout << buffer << "\n";
}

void Command::listDir() {
    WIN32_FIND_DATAA fileData;
    HANDLE hFind = FindFirstFileA("*", &fileData);
    if (hFind == INVALID_HANDLE_VALUE) {
        cout << "Failed to list directory\n";
        return;
    }

    do {
        string name = fileData.cFileName;
        if (name == "." || name == "..") continue; 

        cout << name;
        if (fileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            cout << " <dir>";
        }
        cout << "\n";
    } while (FindNextFileA(hFind, &fileData));

    FindClose(hFind);
}

void Command::listTree(string path, int level) {
	string mask = path + "\\*";

	WIN32_FIND_DATAA fileData;
	HANDLE hFind = FindFirstFileA(mask.c_str(), &fileData);
	if (hFind == INVALID_HANDLE_VALUE) {
		if (level == 0) {
			cout << "Failed to read tree for " << path << "\n";
		}
		return;
	}

	do {
		string name = fileData.cFileName;
		if (name == "." || name == "..") {
			continue;
		}

		for (int i = 0; i < level; ++i) {
			cout << "  ";
		}

		cout << "|- " << name << "\n";

		if (fileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
			listTree(path + "\\" + name, level + 1);
		}
	} while (FindNextFileA(hFind, &fileData));

	FindClose(hFind);
}

void Command::fileOps(string cmd, vector<string> args) {
	if (cmd == "copy") {
		if (args.size() < 2) {
			cout << "Usage: cp <source> <dest>\n";
			return;
		}

		DWORD attr = GetFileAttributesA(args[0].c_str());
		if (attr == INVALID_FILE_ATTRIBUTES) {
			cout << "Source not found: " << args[0] << "\n";
			return;
		}

		if (attr & FILE_ATTRIBUTE_DIRECTORY) {
			string xcopyCmd = "xcopy \"" + args[0] + "\" \"" + args[1] + "\" /E /I /Q";
			system(xcopyCmd.c_str());
		}
		return;
	}

	if (cmd == "move") {
		if (args.size() < 2) {
			cout << "Usage: mv <source> <dest>\n";
			return;
		}
		if (!MoveFileA(args[0].c_str(), args[1].c_str())) {
			cout << "Move failed\n";
		}
		return;
	}

	if (cmd == "delete") {
		if (args.empty()) {
			cout << "Usage: rm <path>\n";
			return;
		}

		DWORD attr = GetFileAttributesA(args[0].c_str());
		if (attr == INVALID_FILE_ATTRIBUTES) {
			cout << "Not found: " << args[0] << "\n";
			return;
		}

		if (attr & FILE_ATTRIBUTE_DIRECTORY) {
			string rdCmd = "cmd /c rd /s /q \"" + args[0] + "\"";
			int result = system(rdCmd.c_str());
			if (result != 0) {
				cout << "Failed to delete directory: " << args[0] << "\n";
			} else {
				cout << "Deleted: " << args[0] << "\n";
			}
		} else {
			if (!DeleteFileA(args[0].c_str())) {
				cout << "Delete failed: " << args[0] << "\n";
			} else {
				cout << "Deleted: " << args[0] << "\n";
			}
		}
	}
}

void Command::showFileSize(string path) {
	HANDLE hFile = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		cout << "Could not open " << path << "\n";
		return;
	}

	LARGE_INTEGER size;
	if (!GetFileSizeEx(hFile, &size)) {
		cout << "Failed to read file size\n";
		CloseHandle(hFile);
		return;
	}

	cout << path << ": " << size.QuadPart << " bytes\n";
	CloseHandle(hFile);
}

void Command::setEnv(vector<string> args) {
    string name = args[0];
    string value;
    for (size_t i = 1; i < args.size(); ++i) {
        if (i > 1) value += " ";
        value += args[i];
    }
    try {
        _putenv_s(name.c_str(), value.c_str());
        cout << name << "=" << value << "\n";
    } catch (const exception& e) {
        cout << "Failed to set environment variable: " << e.what() << "\n";
    }
}

void Command::unsetEnv(vector<string> args) {
	string name = args[0];
	try {
		_putenv_s(name.c_str(), "");
		cout << args[0] << " unset\n";
	} catch (const exception& e) {
		cout << "Failed to unset environment variable: " << e.what() << "\n";
	}
}

void Command::printEnv(vector<string> args) {
	char* value = nullptr;
	size_t len = 0;
	if (_dupenv_s(&value, &len, args[0].c_str()) == 0 && value != nullptr) {
		cout << args[0] << "=" << value << "\n";
		free(value);
	} else {
		cout << "Environment variable not found" << "\n";
	}
}

void Command::listEnv() {
	char** envs = _environ;
	while (*envs) {
		cout << *envs << "\n";
		envs++;
	}
}

void Command::addToPath(vector<string> args) {
    string dir = args[0];
    char* pathValue = nullptr;
    size_t len = 0;
    if (_dupenv_s(&pathValue, &len, "PATH") == 0 && pathValue != nullptr) {
        string newPath = string(pathValue) + ";" + dir;
        free(pathValue);
        try {
            _putenv_s("PATH", newPath.c_str());
			sessionPaths.push_back(dir);
            cout << "Added " << dir << " to PATH\n"; 
        } catch (const exception& e) {
            cout << "Failed to add to PATH: " << e.what() << "\n";
        }
    } else {
        cout << "Failed to read PATH variable\n";
    }
}
void Command::removeFromPath(vector<string> args) {
    string dir = args[0];
	sessionPaths.erase(std::remove(sessionPaths.begin(), sessionPaths.end(), dir), sessionPaths.end());
    char* pathValue = nullptr;
    size_t len = 0;
    if (_dupenv_s(&pathValue, &len, "PATH") == 0 && pathValue != nullptr) {
        string pathStr(pathValue);
        free(pathValue);

        istringstream ss(pathStr);
        string entry;
		string newPath;
        bool first = true;
        bool found = false;

        while (getline(ss, entry, ';')) {
            if (entry != dir && !entry.empty()) {
                if (!first) newPath += ";";
                newPath += entry;
                first = false;
            } else if (entry == dir) {
                found = true;
            }
        }

        if (found) {
            if (_putenv_s("PATH", newPath.c_str()) == 0) {
                cout << "[Success] Removed from PATH: " << dir << "\n";
            } else {
                cout << "[Error] Failed to update PATH environment variable.\n";
            }
        } else {
            cout << "[Info] Path not found in system PATH.\n";
        }
    }
}

void Command::printPath() {
	char* pathValue = nullptr;
	size_t len = 0;
	if (_dupenv_s(&pathValue, &len, "PATH") == 0 && pathValue != nullptr) {
		string pathStr(pathValue);
        free(pathValue);
        cout << "\n================ SYSTEM PATH ================\n";
        istringstream ss(pathStr);
        string entry;
        while (getline(ss, entry, ';')) {
            if (!entry.empty()) {
                cout << "  " << entry << "\n";
            }
        }

        cout << "\n========= ADDED BY TINYSHELL SESSION ========\n";
        if (sessionPaths.empty()) {
            cout << "  (No paths added in this session)\n";
        } else {
            for (const auto& p : sessionPaths) {
                cout << p << "\n";
            }
        }
    } else {
        cout << "[Error] Failed to read PATH variable\n";
    }
}

void Command::findInPath(vector<string> args) {
	string program = args[0];
	char* pathValue = nullptr;
	size_t len = 0;
	if (_dupenv_s(&pathValue, &len, "PATH") == 0 && pathValue != nullptr) {
		string pathStr(pathValue);
		free(pathValue);

		istringstream ss(pathStr);
		string dir;
		while (getline(ss, dir, ';')) {
			string fullPath = dir + "\\" + program;
			if (GetFileAttributesA(fullPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
				cout << "Found: " << fullPath << "\n";
				return;
			}
		}
		cout << "Program not found in PATH\n";
	} else {
		cout << "Failed to read PATH variable\n";
	}
}