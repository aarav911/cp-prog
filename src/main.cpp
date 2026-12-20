#include <iostream>
#include <filesystem>
#include <string>
#include "commands.hpp"
using namespace std;
using namespace filesystem;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        help();
        return 0;
    }

    string command = argv[1];

    if (command == "help" || command == "--help" || command == "-h") {
        help(argc >= 3 ? argv[2] : "");
        return 0;
    }
    if (command == "list") {
        listProblemSets();
        return 0;
    }
    if (command == "new-set") {
        if (argc < 3) {
            cerr << "Missing argument: cprog new-set <set-name>\n";
            return 1;
        }
        newProblemSet(argv[2]);
        return 0;
    }
    if (command == "delete-set") {
        if (argc < 3) {
            cerr << "Missing argument: cprog delete-set <set-name>\n";
            return 1;
        }
        deleteSet(argv[2]);
        return 0;
    }
    if (command == "start-set") {
        if (argc < 3) {
            cerr << "Missing argument: cprog start-set <set-name>\n";
            return 1;
        }
        start(argv[2]);
        return 0;
    }
    if (command == "archive-dir") {
        openArchiveCode();
        return 0;
    }
    if (command == "edit-template") {
        editTemplate();
        return 0;
    }
    if (command == "list-problems") {
        if (argc < 3) {
            cerr << "Missing argument: cprog list-problems <set-name>\n";
            return 1;
        }
        listAllProblems(argv[2]);
        return 0;
    }

    cerr << "Unknown command: " << command << "\n";
    cerr << "Run 'cprog help' to see available commands.\n";
    return 1;
}


