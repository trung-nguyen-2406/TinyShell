#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <algorithm>

class Command {
public:
	Command();

	void showCPUInfo();
	void showMemInfo();
	void showUptime();
	void showDate();
	void showTime();

	void clearScreen();
	void print(std::vector<std::string> args);

	void createDirectory(std::string path);
	void removeDirectory(std::string path);
	void changeDirectory(std::string path);
	void printWorkingDirectory();
	void listDir();
	void listTree(std::string path, int level);

	void fileOps(std::string cmd, std::vector<std::string> args);
	void showFileSize(std::string path);
	
	void setEnv(std::vector<std::string> args);
	void unsetEnv(std::vector<std::string> args);
	void printEnv(std::vector<std::string> args);
	void listEnv();

	void addToPath(std::vector<std::string> args);
	void removeFromPath(std::vector<std::string> args);
	void printPath();
	void findInPath(std::vector<std::string> args);

	std::map<std::string, std::function<void(std::vector<std::string> args)>> commands;

private:
	std::vector<std::string> sessionPaths;
	void initializeMaps();
};

