#include "problem_reference.hpp"

#include "commands.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

namespace cprog {
namespace {

std::filesystem::path referencePath(const std::string& setName,
                                    const std::string& problemName)
{
    return archiveDir / setName / (problemName + ".problem-reference.txt");
}

std::string trim(const std::string& value)
{
    const std::string whitespace = " \t\r\n";
    const std::size_t first = value.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1);
}

bool loadProblemReference(const std::string& setName,
                          const std::string& problemName,
                          std::string& reference)
{
    const std::filesystem::path path = referencePath(setName, problemName);
    reference.clear();
    if (!std::filesystem::exists(path)) {
        return true;
    }
    if (!std::filesystem::is_regular_file(path)) {
        std::cerr << "Problem reference path is not a file: " << path << "\n";
        return false;
    }

    std::ifstream input(path);
    if (!input.is_open()) {
        std::cerr << "Could not read problem reference: " << path << "\n";
        return false;
    }
    std::ostringstream contents;
    contents << input.rdbuf();
    if (input.bad()) {
        std::cerr << "Could not finish reading problem reference: "
                  << path << "\n";
        return false;
    }
    reference = trim(contents.str());
    return true;
}

}

bool saveProblemReference(const std::string& setName,
                          const std::string& problemName,
                          const std::string& reference)
{
    const std::string cleanedReference = trim(reference);
    if (cleanedReference.empty()) {
        std::cerr << "A problem reference cannot be empty.\n";
        return false;
    }

    const std::filesystem::path path = referencePath(setName, problemName);
    std::ofstream output(path, std::ios::trunc);
    if (!output.is_open()) {
        std::cerr << "Could not save problem reference: " << path << "\n";
        return false;
    }
    output << cleanedReference << '\n';
    output.flush();
    if (!output) {
        std::cerr << "Could not finish writing problem reference: "
                  << path << "\n";
        return false;
    }
    return true;
}

bool promptProblemReference(const std::string& problemName,
                            std::string& reference)
{
    while (true) {
        std::cout << "Enter the problem URL or another location for '"
                  << problemName << "' (required): ";
        if (!std::getline(std::cin, reference)) {
            std::cerr << "A problem reference is required; operation cancelled.\n";
            return false;
        }
        reference = trim(reference);
        if (!reference.empty()) {
            return true;
        }
        std::cout << "The problem reference cannot be empty.\n";
    }
}

bool ensureProblemReference(const std::string& setName,
                            const std::string& problemName,
                            std::string& reference)
{
    if (!loadProblemReference(setName, problemName, reference)) {
        return false;
    }
    if (!reference.empty()) {
        return true;
    }
    if (!promptProblemReference(problemName, reference)) {
        return false;
    }
    return saveProblemReference(setName, problemName, reference);
}

}
