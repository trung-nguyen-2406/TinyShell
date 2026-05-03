#include <iostream>
#include "Shell.h"
#include "ProcessManager.h"

using namespace std;

int main() {
    ProcessManager::enableCtrlCHandler(); 

    Shell shell;
    shell.run();

    ProcessManager::clearProcessList(); 

    return 0;
}