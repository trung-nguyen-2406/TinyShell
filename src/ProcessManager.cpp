#include "ProcessManager.h"
#include <TlHelp32.h>
#include <iostream>
#include <string>

using namespace std;

namespace {
	vector<DWORD> backgroundPids;

	string buildCommandLine(const vector<string>& args) {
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


void ProcessManager::startForeground(vector<string> args) {}

void ProcessManager::startBackground(vector<string> args) {}

void ProcessManager::listProcesses() {}

void ProcessManager::killProcess(DWORD pid) {}

void ProcessManager::suspendProc(DWORD pid) {}

void ProcessManager::resumeProc(DWORD pid) {}
