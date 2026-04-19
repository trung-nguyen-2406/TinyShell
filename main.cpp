#include <iostream>
#include <string>
#include <vector>
#include <sstream>

using namespace std;
int main() {
    string command_string;
    cout << "Hi" << endl;
    while (true) {
        cout << ">> ";
        getline(cin, command_string);
        if (command_string == "exit") {
            cout << "Goodbye" << endl;
            break;
        }
        if (command_string.empty()) {
            continue; 
        } 
        else if (command_string == "help") {
            cout << "Commands: " << endl;
            cout << "  exit - Exit the program" << endl;
            cout << "  help - Display this help message" << endl;
            cout << "  ..." << endl;
        } 
        else {
            cout << "Command '" << command_string << "' is not recognized" << endl;
        }
    }
    return 0;
}