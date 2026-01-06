#include "fs.h"
#include <filesystem>
#include <iostream>

using namespace std;
using namespace std::filesystem;

int createDirectory(const char* dirName) {
    if(!exists(dirName)) {
        if (create_directory(dirName)) {
            cout << "Directory created: " << dirName << "\n";
            return 0;
        } else {
            cerr << "Error creating directory: " << dirName << "\n";
            return -1;
        }
    }
//    cout << "Directory already there: " << dirName << "\n";
    return 1;
}