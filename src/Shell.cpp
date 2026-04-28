#include "Shell.h"
#include "ProcessManager.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

Shell::Shell() : running(true) {
    initializeShellCommands();
}

string Shell::trim(const string& text) {
    const string whitespace = " \t\r\n";
    const size_t begin = text.find_first_not_of(whitespace);
    if (begin == string::npos) {
        return "";
    }

    const size_t end = text.find_last_not_of(whitespace);
    return text.substr(begin, end - begin + 1);
}

vector<string> Shell::parseInput(string input) {
    vector<string> tokens;
    string current;
    bool inQuotes = false;

    for (char c : input) {
        if (c == '"') {
            inQuotes = !inQuotes;
            continue;
        }

        if (!inQuotes && (c == ' ' || c == '\t')) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
            continue;
        }

        current.push_back(c);
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

void Shell::initializeShellCommands() {
    shellCommandMap["if"] = [this](vector<string> args) { handleIfElse(args); };
    shellCommandMap["loop"] = [this](vector<string> args) { handleLoop(args); };
    shellCommandMap["script"] = [this](vector<string> args) {
        if (args.empty()) {
            cout << "Usage: script <path>\n";
            return;
        }
        runScript(args[0]);
    };
    shellCommandMap["alias"] = [this](vector<string> args) { handleAlias(args); };
}

void Shell::printHelp() {
    cout << "not implemented yet\n";
}

void Shell::run() {
    string input;
    while (running) {
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE); // đổi màu prompt
        SetConsoleTextAttribute(hConsole, 14);
        cout << "TinyShell> ";
        SetConsoleTextAttribute(hConsole, 7);
        getline(cin, input);
        if (!cin) {
            break;
        }

        input = trim(input);
        if (input.empty()) {
            continue;
        }

        history.push_back(input);

        vector<string> tokens = parseInput(input);
        if (tokens.empty()) {
            continue;
        }

        string cmd = tokens[0];
        vector<string> args(tokens.begin() + 1, tokens.end());
        execute(cmd, args);
    }
}

void Shell::execute(string cmd, vector<string> args) {

    // Các lệnh shell cơ bản

    if (cmd == "exit") {
        running = false;
        return;
    }

    if (cmd == "help") {
        printHelp();
        return;
    }

    if (cmd == "history") {
        for (size_t i = 0; i < history.size(); ++i) {
            cout << i + 1 << ": " << history[i] << "\n";
        }
        return;
    }

    if (cmd == "calc") {
        cout << calculate(args) << "\n";
        return;
    }

    // Các lệnh if, loop, alias, script,... 

    if (shellCommandMap.count(cmd) > 0) {
        shellCommandMap[cmd](args);
        return;
    }

    // Các lệnh progress manager

    if (cmd == "fg") {
        if (args.empty()) {
            cout << "Usage: fg <program> [args...]" << endl;
            return;
        }
        ProcessManager::startForeground(args);
        return;
    }

    if (cmd == "bg") {
        if (args.empty()) {
            cout << "Usage: bg <program> [args...]" << endl;
            return;
        }
        ProcessManager::startBackground(args);
        return;
    }

    if (cmd == "ps") {
        ProcessManager::listProcesses();
        return;
    }

    if (cmd == "kill") {
        if (args.empty()) {
            cout << "Usage: kill <pid>\n";
            return;
        }
        ProcessManager::killProcess(static_cast<DWORD>(stoul(args[0])));
        return;
    }

    if (cmd == "suspend") {
        if (args.empty()) {
            cout << "Usage: suspend <pid>\n";
            return;
        }
        ProcessManager::suspendProc(static_cast<DWORD>(stoul(args[0])));
        return;
    }

    if (cmd == "resume") {
        if (args.empty()) {
            cout << "Usage: resume <pid>\n";
            return;
        }
        ProcessManager::resumeProc(static_cast<DWORD>(stoul(args[0])));
        return;
    }

    if (cmd == "find") {
        if (args.empty()) {
            cout << "Usage: find <process_name>\n";
            return;
        }
        ProcessManager::findProc(args[0]);
        return;
    }

    // Các lệnh trong command
    if (commandEngine.commands.count(cmd) > 0) {
        commandEngine.commands[cmd](args);
        return;
    }

    vector<string> external;
    external.push_back(cmd);
    external.insert(external.end(), args.begin(), args.end());
    ProcessManager::startForeground(external);
    
}

void Shell::handleIfElse(vector<string> args) {}

void Shell::handleLoop(vector<string> args) {}

void Shell::runScript(string path) {
    ifstream scriptFile(path);
    if (!scriptFile) {
        cout << "Couldn't open script " << path << "\n";
        return;
    }

    string line;
    while (getline(scriptFile, line)) {
        line = trim(line);
        if (line.empty()) {
            continue; 
        }

        vector<string> tokens = parseInput(line);
        if (tokens.empty()) {
            continue;
        }

        string cmd = tokens[0];
        vector<string> args(tokens.begin() + 1, tokens.end());
        execute(cmd, args);
    }
}

void Shell::handleAlias(vector<string> args) {}

double Shell::calculate(vector<string> args) {return 0.0;}