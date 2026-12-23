#include "review.hpp"

#include "commands.hpp"
#include "obsidian.hpp"
#include "problem_reference.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cprog {
namespace {

struct ProblemReference {
    std::string problemName;
    std::string setName;
    std::chrono::system_clock::time_point reviewedAt;
};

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

std::optional<std::chrono::system_clock::time_point> parseDateTime(
    const std::string& value)
{
    std::tm parsedTime = {};
    std::istringstream input(value);
    input >> std::get_time(&parsedTime, "%Y-%m-%d %H:%M:%S");
    if (input.fail()) {
        return std::nullopt;
    }
    input >> std::ws;
    if (!input.eof()) {
        return std::nullopt;
    }

    const std::time_t timestamp = std::mktime(&parsedTime);
    if (timestamp == static_cast<std::time_t>(-1)) {
        return std::nullopt;
    }
    return std::chrono::system_clock::from_time_t(timestamp);
}

std::string currentDateTime()
{
    const std::time_t now = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    const std::tm* localTime = std::localtime(&now);
    if (!localTime) {
        throw std::runtime_error("Could not determine the current local time.");
    }

    std::ostringstream result;
    result << std::put_time(localTime, "%Y-%m-%d %H:%M:%S");
    return result.str();
}

ProblemReference findEarliestProblem(const std::filesystem::path& scope,
                                    const std::string& requiredSet = "")
{
    ProblemReference earliest;
    earliest.reviewedAt = std::chrono::system_clock::time_point::max();

    if (!std::filesystem::is_directory(scope)) {
        return {};
    }

    std::vector<std::filesystem::path> setPaths;
    if (!requiredSet.empty()) {
        setPaths.push_back(scope);
    } else {
        for (const auto& entry : std::filesystem::directory_iterator(scope)) {
            if (entry.is_directory()) {
                setPaths.push_back(entry.path());
            }
        }
        std::sort(setPaths.begin(), setPaths.end());
    }

    for (const auto& setPath : setPaths) {
        const std::string setName = requiredSet.empty()
            ? setPath.filename().string()
            : requiredSet;
        for (const char* indexName :
             {"solvedProblems.txt", "unsolvedProblems.txt"}) {
            const std::filesystem::path indexPath = setPath / indexName;
            if (!std::filesystem::exists(indexPath)) {
                continue;
            }

            std::ifstream index(indexPath);
            if (!index.is_open()) {
                std::cerr << "Could not read review index: " << indexPath << "\n";
                continue;
            }

            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(index, line)) {
                ++lineNumber;
                const std::size_t separator = line.find('@');
                if (separator == std::string::npos) {
                    if (!trim(line).empty()) {
                        std::cerr << "Ignoring malformed index entry at "
                                  << indexPath << ":" << lineNumber << ".\n";
                    }
                    continue;
                }

                const std::string problemName = trim(line.substr(0, separator));
                const std::string dateText = trim(line.substr(separator + 1));
                const auto reviewedAt = parseDateTime(dateText);
                if (problemName.empty() || !reviewedAt) {
                    std::cerr << "Ignoring malformed index entry at "
                              << indexPath << ":" << lineNumber << ".\n";
                    continue;
                }

                if (reviewedAt.value() < earliest.reviewedAt) {
                    earliest = {problemName, setName, reviewedAt.value()};
                }
            }
            if (index.bad()) {
                std::cerr << "Error while reading review index: "
                          << indexPath << "\n";
            }
        }
    }

    return earliest.problemName.empty() ? ProblemReference{} : earliest;
}

ProblemReference findEarliestInSet(const std::string& rawSetName)
{
    const std::string setName = sanitizeFilename(rawSetName);
    const std::filesystem::path setPath = archiveDir / setName;
    if (!std::filesystem::is_directory(setPath)) {
        std::cerr << "Problem set '" << setName << "' does not exist.\n";
        return {};
    }
    return findEarliestProblem(setPath, setName);
}

ProblemReference findEarliestAcrossSets()
{
    return findEarliestProblem(archiveDir);
}

bool updateDateTime(const std::string& problemName,
                    const std::string& setName)
{
    const std::filesystem::path setPath = archiveDir / setName;
    if (!std::filesystem::is_directory(setPath)) {
        std::cerr << "Problem set '" << setName << "' does not exist.\n";
        return false;
    }

    const std::string updatedTimestamp = currentDateTime();
    const std::vector<std::string> indexNames = {
        "solvedProblems.txt", "unsolvedProblems.txt"};
    bool matchedProblem = false;
    bool updatedProblem = false;

    for (const std::string& indexName : indexNames) {
        const std::filesystem::path indexPath = setPath / indexName;
        if (!std::filesystem::exists(indexPath)) {
            continue;
        }

        std::ifstream input(indexPath);
        if (!input.is_open()) {
            std::cerr << "Could not read problem index: " << indexPath << "\n";
            return false;
        }

        std::vector<std::string> lines;
        std::string line;
        bool changed = false;
        while (std::getline(input, line)) {
            const std::size_t separator = line.find('@');
            if (separator != std::string::npos &&
                trim(line.substr(0, separator)) == problemName) {
                line = line.substr(0, separator + 1) + " " + updatedTimestamp;
                changed = true;
                matchedProblem = true;
            }
            lines.push_back(line);
        }
        if (input.bad()) {
            std::cerr << "Could not finish reading problem index: "
                      << indexPath << "\n";
            return false;
        }
        input.close();

        if (!changed) {
            continue;
        }

        std::ofstream output(indexPath, std::ios::trunc);
        if (!output.is_open()) {
            std::cerr << "Could not update problem index: " << indexPath << "\n";
            return false;
        }
        for (const std::string& updatedLine : lines) {
            output << updatedLine << '\n';
        }
        output.flush();
        if (!output) {
            std::cerr << "Could not finish writing problem index: "
                      << indexPath << "\n";
            return false;
        }
        updatedProblem = true;
    }

    if (!matchedProblem) {
        std::cerr << "No index entry found for '" << problemName
                  << "' in set '" << setName << "'.\n";
        return false;
    }
    if (updatedProblem) {
        std::cout << "Updated review time for '" << problemName << "'.\n";
    }
    return updatedProblem;
}

void clearCodeDir()
{
    if (!std::filesystem::exists(codeDir)) {
        return;
    }
    if (!std::filesystem::is_directory(codeDir)) {
        throw std::runtime_error("Workspace path is not a directory: " +
                                 codeDir.string());
    }
    for (const auto& entry : std::filesystem::directory_iterator(codeDir)) {
        std::filesystem::remove_all(entry.path());
    }
}

std::string quoteWindowsArgument(const std::string& value)
{
    return "\"" + value + "\"";
}

bool openProblem(const ProblemReference& problem)
{
    const std::filesystem::path solution =
        archiveDir / problem.setName / (problem.problemName + ".cpp");
    if (!std::filesystem::is_regular_file(solution)) {
        std::cerr << "Archived source file not found: " << solution << "\n";
        return false;
    }
    if (!std::filesystem::is_directory(cpTemplate)) {
        std::cerr << "Template folder not found: " << cpTemplate << "\n";
        return false;
    }

    std::string problemReference;
    if (!ensureProblemReference(problem.setName, problem.problemName,
                                problemReference)) {
        return false;
    }
    std::filesystem::create_directories(codeDir);
    clearCodeDir();
    std::filesystem::copy_file(
        solution, codeDir / solution.filename(),
        std::filesystem::copy_options::overwrite_existing);
    for (const auto& entry : std::filesystem::directory_iterator(cpTemplate)) {
        if (entry.path().extension() != ".cpp") {
            std::filesystem::copy(
                entry.path(), codeDir,
                std::filesystem::copy_options::recursive |
                    std::filesystem::copy_options::overwrite_existing);
        }
    }

    if (std::system(("code " + quoteWindowsArgument(codeDir.string())).c_str()) != 0) {
        std::cerr << "Could not launch VS Code. Check that 'code' is available in PATH.\n";
    }
    if (!openExistingProblemNote(problem.problemName)) {
        std::cerr << "The source is ready, but the Obsidian note could not be opened.\n";
    }
    std::cout << "Reviewing " << problem.problemName
              << " [" << problem.setName << "].\n"
              << "Problem reference: " << problemReference << "\n";
    return true;
}

bool runReviewSession(bool allSets, const std::string& setName)
{
    if (!allSets && !std::filesystem::is_directory(archiveDir / setName)) {
        std::cerr << "Problem set '" << setName << "' does not exist.\n";
        return false;
    }

    std::optional<ProblemReference> currentProblem;
    bool workspaceOpen = false;
    std::string input;
    std::cout << (allSets
        ? "Reviewing all problem sets. Type 'help' for commands.\n"
        : "Reviewing set '" + setName + "'. Type 'help' for commands.\n");

    while (true) {
        std::cout << "review >> ";
        if (!std::getline(std::cin, input)) {
            if (workspaceOpen) {
                clearCodeDir();
            }
            break;
        }

        std::istringstream commandStream(input);
        std::string command;
        commandStream >> command;
        if (command.empty()) {
            continue;
        }

        if (command == "help") {
            std::cout
                << "Review commands:\n"
                << "  open      Open the oldest problem\n"
                << "  next      Mark the active problem reviewed and show the next one\n"
                << "  complete  Mark the active problem reviewed and clear the workspace\n"
                << "  quit      Leave; you will be asked about an active review\n";
            continue;
        }

        if (command == "open") {
            if (!currentProblem) {
                ProblemReference selected = allSets
                    ? findEarliestAcrossSets()
                    : findEarliestInSet(setName);
                if (selected.problemName.empty()) {
                    std::cout << "No indexed problems are available to review.\n";
                    continue;
                }
                if (!openProblem(selected)) {
                    continue;
                }
                currentProblem = std::move(selected);
                workspaceOpen = true;
            } else if (!openProblem(currentProblem.value())) {
                continue;
            } else {
                workspaceOpen = true;
            }
            continue;
        }

        if (command == "next") {
            if (currentProblem) {
                if (!updateDateTime(currentProblem->problemName,
                                    currentProblem->setName)) {
                    std::cout << "Review remains active; resolve the index issue "
                                 "or use 'quit' to leave.\n";
                    continue;
                }
                currentProblem.reset();
                workspaceOpen = false;
                clearCodeDir();
            }

            const ProblemReference nextProblem = allSets
                ? findEarliestAcrossSets()
                : findEarliestInSet(setName);
            if (nextProblem.problemName.empty()) {
                std::cout << "No indexed problems are available to review.\n";
            } else {
                std::string problemReference;
                if (!ensureProblemReference(nextProblem.setName,
                                            nextProblem.problemName,
                                            problemReference)) {
                    continue;
                }
                std::cout << "Next: " << nextProblem.problemName;
                if (allSets) {
                    std::cout << " [" << nextProblem.setName << "]";
                }
                std::cout << ".\nProblem reference: " << problemReference
                          << "\nType 'open' to load it.\n";
            }
            continue;
        }

        if (command == "complete") {
            if (!currentProblem) {
                std::cout << "No problem is currently open for review.\n";
                continue;
            }
            if (!updateDateTime(currentProblem->problemName,
                               currentProblem->setName)) {
                std::cout << "Review remains active because its timestamp "
                             "could not be updated.\n";
                continue;
            }
            clearCodeDir();
            workspaceOpen = false;
            currentProblem.reset();
            std::cout << "Review completed. Type 'next' for another problem "
                         "or 'quit' to leave.\n";
            continue;
        }

        if (command == "quit" || command == "exit") {
            if (currentProblem) {
                std::cout << "Mark '" << currentProblem->problemName
                          << "' as reviewed before leaving? [y/N]: ";
                std::string answer;
                if (!std::getline(std::cin, answer)) {
                    if (workspaceOpen) {
                        clearCodeDir();
                    }
                    break;
                }
                if ((answer == "y" || answer == "Y") &&
                    !updateDateTime(currentProblem->problemName,
                                    currentProblem->setName)) {
                    std::cout << "Timestamp was not updated; review session "
                                 "remains open.\n";
                    continue;
                }
            }
            if (workspaceOpen) {
                clearCodeDir();
                workspaceOpen = false;
            }
            std::cout << "Review session ended.\n";
            break;
        }

        std::cout << "Unknown review command: " << command
                  << ". Type 'help' to see available commands.\n";
    }
    return true;
}

}

bool reviewFromAllProblems()
{
    return runReviewSession(true, "");
}

bool reviewFromSet(const std::string& rawSetName)
{
    return runReviewSession(false, sanitizeFilename(rawSetName));
}

}
