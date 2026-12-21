#include "commands.hpp"
#include "obsidian.hpp"
#include "review.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

void printUsageError(const std::string& usage)
{
    std::cerr << "Usage: " << usage << "\n";
}

}

int main(int argc, char* argv[])
{
    using namespace cprog;

    if (argc < 2) {
        help();
        return 0;
    }

    const std::string command = argv[1];

    try {
        if (command == "help" || command == "--help" || command == "-h") {
            if (argc > 3) {
                printUsageError("cprog help [command]");
                return 2;
            }
            help(argc == 3 ? argv[2] : "");
            return 0;
        }

        if (command == "list") {
            if (argc != 2) {
                printUsageError("cprog list");
                return 2;
            }
            listProblemSets();
            return 0;
        }

        if (command == "new-set") {
            if (argc != 3 || std::string(argv[2]).empty()) {
                printUsageError("cprog new-set <set-name>");
                return 2;
            }
            if (!newProblemSet(argv[2])) {
                return 1;
            }
            if (!newProblemSetObsidian(sanitizeFilename(argv[2]))) {
                std::cerr << "The problem set was created, but its Obsidian index "
                             "could not be updated.\n";
                return 1;
            }
            return 0;
        }

        if (command == "delete-set") {
            if (argc != 3 || std::string(argv[2]).empty()) {
                printUsageError("cprog delete-set <set-name>");
                return 2;
            }
            const std::string setName = sanitizeFilename(argv[2]);
            if (std::filesystem::is_directory(archiveDir / setName)) {
                std::cout << "Permanently delete problem set '" << setName
                          << "' and all its archived solutions? [y/N]: ";
                std::string answer;
                if (!std::getline(std::cin, answer) ||
                    (answer != "y" && answer != "Y")) {
                    std::cout << "Deletion cancelled.\n";
                    return 0;
                }
            }
            return deleteSet(argv[2]) ? 0 : 1;
        }

        if (command == "start-set") {
            if (argc != 3 || std::string(argv[2]).empty()) {
                printUsageError("cprog start-set <set-name>");
                return 2;
            }
            return start(argv[2]) ? 0 : 1;
        }

        if (command == "archive-dir") {
            if (argc != 2) {
                printUsageError("cprog archive-dir");
                return 2;
            }
            return openArchiveCode() ? 0 : 1;
        }

        if (command == "edit-template") {
            if (argc != 2) {
                printUsageError("cprog edit-template");
                return 2;
            }
            return editTemplate() ? 0 : 1;
        }

        if (command == "list-problems") {
            if (argc != 3 || std::string(argv[2]).empty()) {
                printUsageError("cprog list-problems <set-name>");
                return 2;
            }
            return listAllProblems(argv[2]) ? 0 : 1;
        }

        if (command == "review") {
            if (argc == 2) {
                return reviewFromAllProblems() ? 0 : 1;
            } else if (argc == 3 && !std::string(argv[2]).empty()) {
                return reviewFromSet(argv[2]) ? 0 : 1;
            } else {
                printUsageError("cprog review [set-name]");
                return 2;
            }
        }
    } catch (const std::filesystem::filesystem_error& error) {
        std::cerr << "File operation failed: " << error.what() << "\n";
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "cprog failed: " << error.what() << "\n";
        return 1;
    }

    std::cerr << "Unknown command: " << command << "\n"
              << "Run 'cprog help' to see available commands.\n";
    return 2;
}
