#include "Shell.h"
#include "ProcessManager.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cctype>

using namespace std;

Shell::Shell() : running(true) {
    ProcessManager::enableCtrlCHandler();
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
    cout << "TinyShell help!\n";
    cout << "\n";
    cout << "Core shell commands:\n";
    cout << "  help                     Show this help\n";
    cout << "  exit                     Exit TinyShell\n";
    cout << "  history                  Show entered commands\n";
    cout << "  calc <expr>              Evaluate an expression using PowerShell\n";
    cout << "  script <path>            Run a batch script (.bat)\n";
    cout << "  alias [name value|-d name]  Create, list, view, or delete aliases\n";
    cout << "\n";
    cout << "Process commands:\n";
    cout << "  fg <program> [args...]   Run a program in the foreground\n";
    cout << "  bg <program> [args...]   Run a program in the background\n";
    cout << "  ps (or globallist)       List all running processes\n";
    cout << "  mylist (or jobs)         List background processes started from this shell\n";
    cout << "  kill <pid>               Terminate a process\n";
    cout << "  killall                  Kill all background processes started from this shell\n";
    cout << "  suspend <pid>            Suspend a process\n";
    cout << "  resume <pid>             Resume a suspended process\n";
    cout << "  find <name>              Search processes by name\n";
    cout << "\n";
    cout << "Built-in command set:\n";
    cout << "  cpu                      Show CPU information\n";
    cout << "  mem                      Show memory information\n";
    cout << "  uptime                   Show system uptime\n";
    cout << "  date                     Show current date\n";
    cout << "  time                     Show current time\n";
    cout << "  cls                      Clear the screen\n";
    cout << "  echo <text...>           Print text\n";
    cout << "  mkdir <path>             Create a directory\n";
    cout << "  rmdir <path>             Remove a directory\n";
    cout << "  cd <path>                Change current directory\n";
    cout << "  pwd                      Print current directory\n";
    cout << "  dir                      List files in current directory\n";
    cout << "  tree [path]              Show directory tree\n";
    cout << "  cp <src> <dst>           Copy a file\n";
    cout << "  mv <src> <dst>           Move a file\n";
    cout << "  rm <path>                Delete a file\n";
    cout << "  filesize <path>          Show file size\n";
    cout << "  setEnv <name> <value>    Set an environment variable\n";
    cout << "  unsetEnv <name>          Remove an environment variable\n";
    cout << "  printEnv <name>          Print one environment variable\n";
    cout << "  listEnv                  List all environment variables\n";
    cout << "  addPath <dir>            Add a directory to PATH\n";
    cout << "  removePath <dir>         Remove a directory from PATH\n";
    cout << "  printPath                Print the PATH variable\n";
    cout << "  findInPath <program>     Find a program in PATH\n";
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
     if (cmd == "mylist" || cmd == "jobs") {
        cout << "\n--- MY CHILD PROCESSES ---\n";
        ProcessManager::initializeProcessList(); // Cập nhật trạng thái sống/chết
        ProcessManager::listBackgroundProcesses();
        return;
    }
    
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

    if (cmd == "ps" || cmd == "globallist") {
        cout << "\n--- ALL PROCESSES ---\n";
        ProcessManager::listProcesses();
        return;
    }

    if (cmd == "kill") {
        if (args.empty()) {
            cout << "Usage: kill <pid|name>\n";
            return;
        }
        if (isdigit((unsigned char)args[0][0]))
            ProcessManager::killProcess(static_cast<DWORD>(stoul(args[0])));
        else
            ProcessManager::killByName(args[0]);
        return;
    }
    if (cmd == "killall") {
        ProcessManager::killAll();
        return;
    }
    if (cmd == "suspend") {
        if (args.empty()) {
            cout << "Usage: suspend <pid|name>\n";
            return;
        }
        if (isdigit((unsigned char)args[0][0]))
            ProcessManager::suspendProc(static_cast<DWORD>(stoul(args[0])));
        else
            ProcessManager::suspendByName(args[0]);
        return;
    }

    if (cmd == "resume") {
        if (args.empty()) {
            cout << "Usage: resume <pid|name>\n";
            return;
        }
        if (isdigit((unsigned char)args[0][0]))
            ProcessManager::resumeProc(static_cast<DWORD>(stoul(args[0])));
        else
            ProcessManager::resumeByName(args[0]);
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
    string ext;
    if (path.length() >= 4) {
        ext = path.substr(path.length() - 4);
        for (auto& c : ext) c = tolower(c);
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

        if (ext == ".bat") {
            if (line[0] == '@') continue;
            if (line.size() >= 3) {
                string prefix = line.substr(0, 3);
                for (auto& c : prefix) c = tolower(c);
                if (prefix == "rem") continue;
            }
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
