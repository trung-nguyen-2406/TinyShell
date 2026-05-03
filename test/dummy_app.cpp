#include <iostream>
#include <windows.h>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
    string appName = (argc > 1) ? argv[1] : "Testing progress";
    int count = 1;

    cout << "=======================================\n";
    cout << "[+] " << appName << " started!\n";
    cout << "=======================================\n";

    while (true) {
        cout << "[" << appName << "] Running loop iteration " << count++ << "..." << endl;
        Sleep(2000); // Tạm dừng 2 giây để in chậm lại cho dễ nhìn
    }

    return 0;
}