#include <bits/stdc++.h>

using namespace std;
int main() {
    int n = 0;
    while (true) {
        cout << "Loop " << n++ << "\n";
        this_thread::sleep_for(chrono::seconds(1));
    }
    return 0;
}