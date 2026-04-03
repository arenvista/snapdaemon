#include "keyboard.hpp"
#include <iostream>

using namespace std;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: sudo ./snapkey /dev/input/eventX" << endl;
        cerr << "(Replace eventX with your target keyboard device)" << endl;
        return 1;
    }

    cout << "Initalizing Snapkey\n";
    VirtualKeyboard virtKeyboard;
    
    // Initialize standard/device components
    if (virtKeyboard.initKeyboard(argv[1]) != 0) {
        cout << "Exiting\n";
        return 1;
    }

    // Run the main input interception loop
    virtKeyboard.Run();

    cout << "Exiting\n";
    return 0;
}
