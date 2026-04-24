#pragma once
#include "Command.h"
#include <functional>
#include <map>
#include <string>
#include <vector>

class Shell {
public:
    Shell();
    void run();
    void execute(std::string cmd, std::vector<std::string> args);
    void handleIfElse(std::vector<std::string> args);
    void handleLoop(std::vector<std::string> args);
    void runScript(std::string path);
    void handleAlias(std::vector<std::string> args);
    double calculate(std::vector<std::string> args);

private:
    using ShellHandler = std::function<void(std::vector<std::string> args)>;

    std::vector<std::string> parseInput(std::string input);
    std::string trim(const std::string& text);
    void initializeShellCommands();
    void printHelp();

    bool running;
    std::vector<std::string> history;
    
    Command commandEngine;
    std::map<std::string, std::string> aliasMap;
    std::map<std::string, ShellHandler> shellCommandMap;
};
