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

    // check alias trước
    if (aliasMap.count(cmd) > 0) {
        string aliasValue = aliasMap[cmd];
        vector<string> aliasTokens = parseInput(aliasValue);
        if (!aliasTokens.empty()) {
            string newCmd = aliasTokens[0];
            vector<string> newArgs;
            if (aliasTokens.size() > 1) {
                newArgs.insert(newArgs.end(), aliasTokens.begin() + 1, aliasTokens.end());
            }
            newArgs.insert(newArgs.end(), args.begin(), args.end());
            cmd = newCmd;
            args = std::move(newArgs);
        }
    }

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
        calculate(args);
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

void Shell::handleIfElse(vector<string> args) {
    cout << "Future works XD\n";
}

void Shell::handleLoop(vector<string> args) {
    cout << "Future works XD\n";
}

void Shell::runScript(string path) {
    string lower = path;
    for (auto &c : lower) c = (char)tolower((unsigned char)c);
    if (lower.size() >= 4) {
        string ext = lower.substr(lower.size() - 4);
        if (ext == ".bat" || ext == ".cmd") {
            vector<string> cmdArgs = {"cmd", "/c", path};
            ProcessManager::startForeground(cmdArgs);
            return;
        }
    }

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

void Shell::handleAlias(vector<string> args) {
    if (args.empty()) {
        if (aliasMap.empty()) {
            cout << "No aliases defined\n";
            return;
        }
        for (const auto &p : aliasMap) {
            cout << "alias " << p.first << " = " << p.second << "\n";
        }
        return;
    }

    //alias -d name để xóa
    if (args.size() >= 2 && args[0] == "-d") {
        string name = args[1];
        auto it = aliasMap.find(name);
        if (it != aliasMap.end()) {
            aliasMap.erase(it);
            cout << "alias " << name << " removed\n";
        } else {
            cout << "alias: " << name << " not found\n";
        }
        return;
    }

    // alias name xem 1 alias
    if (args.size() == 1) {
        string name = args[0];
        auto it = aliasMap.find(name);
        if (it != aliasMap.end()) {
            cout << "alias " << name << " = " << it->second << "\n";
        } else {
            cout << "alias: " << name << " not found\n";
        }
        return;
    }

    // alias name value set 1 alias
    string name = args[0];
    string value;
    for (size_t i = 1; i < args.size(); ++i) {
        if (i > 1) value += ' ';
        value += args[i];
    }
    aliasMap[name] = value;
    cout << "alias " << name << " = " << value << " set\n";
}

void Shell::calculate(vector<string> args) {
    if (args.empty()) {
        cout << "Usage: calc <expression>\n";
        return;
    }

    string expr;
    for (size_t i = 0; i < args.size(); ++i) {
        if (i > 0) expr += ' ';
        expr += args[i];
    }

    string command = "powershell -NoProfile -Command \"Write-Output (" + expr + ")\"";
    system(command.c_str());
}