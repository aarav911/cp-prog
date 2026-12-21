#include "commands.hpp"
#include "obsidian.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace cprog {
namespace {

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

void clearDirectory(const std::filesystem::path& directory)
{
    std::filesystem::create_directories(directory);
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        std::filesystem::remove_all(entry.path());
    }
}

std::string quoteWindowsArgument(const std::string& value)
{
    std::string quoted = "\"";
    for (char character : value) {
        if (character == '"') {
            quoted += "\\\"";
        } else {
            quoted += character;
        }
    }
    quoted += '"';
    return quoted;
}

bool launchApplication(const std::string& command, const std::string& appName)
{
    if (std::system(command.c_str()) == 0) {
        return true;
    }
    std::cerr << "Could not launch " << appName
              << ". Check that it is installed and available in PATH.\n";
    return false;
}

bool hasArchivedSolution(const std::string& setName, const std::string& problemName)
{
    return std::filesystem::is_regular_file(
        archiveDir / setName / (problemName + ".cpp"));
}

void copyTemplateToWorkspace(const std::string& problemName)
{
    if (!std::filesystem::exists(cpTemplate) ||
        !std::filesystem::is_directory(cpTemplate)) {
        throw std::runtime_error("Template folder not found: " + cpTemplate.string());
    }
    if (!std::filesystem::is_regular_file(cpTemplate / "main.cpp")) {
        throw std::runtime_error(
            "Template is missing its required main.cpp: " +
            (cpTemplate / "main.cpp").string());
    }

    clearDirectory(codeDir);
    for (const auto& entry : std::filesystem::directory_iterator(cpTemplate)) {
        std::string filename = entry.path().filename().string();
        if (filename == "main.cpp") {
            filename = problemName + ".cpp";
        }
        std::filesystem::copy(
            entry.path(),
            codeDir / filename,
            std::filesystem::copy_options::recursive |
                std::filesystem::copy_options::overwrite_existing);
    }
}

bool appendIndexEntry(const std::filesystem::path& indexPath,
                      const std::string& problemName)
{
    std::ofstream index(indexPath, std::ios::app);
    if (!index.is_open()) {
        std::cerr << "Could not open problem index for writing: "
                  << indexPath << "\n";
        return false;
    }

    index << problemName << " @ " << currentDateTime() << '\n';
    index.flush();
    if (!index) {
        std::cerr << "Could not write problem index: " << indexPath << "\n";
        return false;
    }
    return true;
}

void printWorkspaceHelp()
{
    std::cout
        << "Workspace commands:\n"
        << "  new <problem-name>          Start a problem without notes\n"
        << "  new -n <problem-name>       Start a problem and open its Obsidian note\n"
        << "  new --notes <problem-name>  Alias for new -n\n"
        << "  resume <problem-name>       Reopen an archived solution\n"
        << "  current                     Show the active problem\n"
        << "  open-note                   Open a note for the active problem\n"
        << "  save                        Archive the active problem as unsolved\n"
        << "  solved                      Archive the active problem as solved\n"
        << "  discard                     Clear the active workspace without saving\n"
        << "  help                        Show this command list\n"
        << "  quit / exit                 Leave the workspace\n";
}

bool archiveCurrentProblem(const std::string& setName,
                           const std::string& problemName,
                           bool solved)
{
    const std::filesystem::path source = codeDir / (problemName + ".cpp");
    const std::filesystem::path destination = archiveDir / setName / source.filename();
    if (!std::filesystem::is_regular_file(source)) {
        std::cerr << "The active source file is missing: " << source << "\n"
                  << "The problem remains active; no index entry was added.\n";
        return false;
    }

    std::filesystem::copy_file(
        source, destination, std::filesystem::copy_options::overwrite_existing);

    const std::string indexName =
        solved ? "solvedProblems.txt" : "unsolvedProblems.txt";
    if (!appendIndexEntry(archiveDir / setName / indexName, problemName)) {
        std::cerr << "The solution was copied to the archive, but its index "
                     "entry could not be written.\n";
        return false;
    }

    clearDirectory(codeDir);
    std::cout << (solved ? "Marked solved: " : "Saved for later: ")
              << problemName << "\n";
    return true;
}

void startNewProblem(const std::string& setName,
                     const std::string& problemName,
                     bool withNotes,
                     std::string& currentProblem)
{
    if (!currentProblem.empty()) {
        std::cout << "A problem is already active: " << currentProblem << "\n"
                  << "Save, solve, or discard it before starting another.\n";
        return;
    }
    if (hasArchivedSolution(setName, problemName)) {
        std::cout << "A saved solution named '" << problemName
                  << "' already exists in this set. Use 'resume "
                  << problemName << "' to reopen it.\n";
        return;
    }

    copyTemplateToWorkspace(problemName);
    currentProblem = problemName;
    launchApplication("code " + quoteWindowsArgument(codeDir.string()), "VS Code");

    if (withNotes) {
        createAndOpenProblemInObsidian(setName, problemName);
    }
    std::cout << "Problem workspace ready: " << problemName << "\n";
}

void resumeProblem(const std::string& setName,
                   const std::string& problemName,
                   std::string& currentProblem)
{
    if (!currentProblem.empty()) {
        std::cout << "A problem is already active: " << currentProblem << "\n"
                  << "Save, solve, or discard it before resuming another.\n";
        return;
    }

    const std::filesystem::path solution =
        archiveDir / setName / (problemName + ".cpp");
    if (!std::filesystem::is_regular_file(solution)) {
        std::cout << "No saved solution named '" << problemName
                  << "' exists in this set.\n";
        return;
    }
    if (!std::filesystem::exists(cpTemplate) ||
        !std::filesystem::is_directory(cpTemplate)) {
        std::cerr << "Template folder not found: " << cpTemplate << "\n";
        return;
    }

    clearDirectory(codeDir);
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

    currentProblem = problemName;
    launchApplication("code " + quoteWindowsArgument(codeDir.string()), "VS Code");
    std::cout << "Resumed: " << problemName << "\n";
}

}

std::string sanitizeFilename(std::string name)
{
    const std::string invalid = "<>:\"/\\|?*";
    for (char& character : name) {
        if (invalid.find(character) != std::string::npos ||
            static_cast<unsigned char>(character) < 32 ||
            std::isspace(static_cast<unsigned char>(character))) {
            character = '_';
        }
    }

    while (!name.empty() && (name.back() == '.' || name.back() == ' ')) {
        name.pop_back();
    }
    while (!name.empty() && name.front() == ' ') {
        name.erase(name.begin());
    }
    if (name.empty() || name == "." || name == "..") {
        return "untitled";
    }

    std::string deviceName = name.substr(0, name.find('.'));
    std::transform(deviceName.begin(), deviceName.end(), deviceName.begin(),
                   [](unsigned char character) {
                       return static_cast<char>(std::toupper(character));
                   });
    const bool numberedDevice =
        deviceName.size() == 4 &&
        (deviceName.compare(0, 3, "COM") == 0 ||
         deviceName.compare(0, 3, "LPT") == 0) &&
        deviceName[3] >= '1' && deviceName[3] <= '9';
    if (deviceName == "CON" || deviceName == "PRN" ||
        deviceName == "AUX" || deviceName == "NUL" || numberedDevice) {
        name.insert(name.begin(), '_');
    }

    return name;
}

void help(const std::string& topic)
{
    if (!topic.empty()) {
        if (topic == "start-set") {
            std::cout << "Usage: cprog start-set <set-name>\n"
                      << "Opens an interactive workspace for an existing set.\n";
            return;
        }
        if (topic == "new-set") {
            std::cout << "Usage: cprog new-set <set-name>\n"
                      << "Creates a set and its solved/unsolved indexes.\n";
            return;
        }
        if (topic == "delete-set") {
            std::cout << "Usage: cprog delete-set <set-name>\n"
                      << "Permanently deletes a set and its archived solutions.\n";
            return;
        }
        if (topic == "list-problems") {
            std::cout << "Usage: cprog list-problems <set-name>\n"
                      << "Lists the solved and unsolved problems in a set.\n";
            return;
        }
        if (topic == "list") {
            std::cout << "Usage: cprog list\n"
                      << "Lists available problem sets.\n";
            return;
        }
        if (topic == "new" || topic == "resume" || topic == "save" ||
            topic == "solved" || topic == "discard" || topic == "current" ||
            topic == "open-note") {
            printWorkspaceHelp();
            return;
        }
        if (topic == "review") {
            std::cout << "Usage: cprog review [set-name]\n"
                      << "Reviews problems in one set or across all sets.\n"
                      << "Review commands: open, next, complete, quit.\n";
            return;
        }
        if (topic == "archive-dir") {
            std::cout << "Usage: cprog archive-dir\n"
                      << "Opens the archive root in Explorer.\n";
            return;
        }
        if (topic == "edit-template") {
            std::cout << "Usage: cprog edit-template\n"
                      << "Opens the template folder in VS Code.\n";
            return;
        }
        std::cout << "No detailed help for '" << topic
                  << "'. Run 'cprog help' for all commands.\n";
        return;
    }

    std::cout
        << "CP PROG - Competitive Programming Practice Workspace\n"
        << "Usage: cprog <command> [arguments]\n\n"
        << "Commands:\n"
        << "  list                         List problem sets\n"
        << "  new-set <name>               Create a problem set\n"
        << "  delete-set <name>            Permanently delete a problem set\n"
        << "  start-set <name>             Enter a problem-set workspace\n"
        << "  list-problems <name>         List solved and unsolved problems\n"
        << "  review [set-name]            Review one set or all sets\n"
        << "  archive-dir                  Open the archive folder\n"
        << "  edit-template                Open the template in VS Code\n"
        << "  help [command]               Show help\n\n"
        << "Quick start:\n"
        << "  cprog new-set contests\n"
        << "  cprog start-set contests\n"
        << "  cprog review contests\n\n";
    printWorkspaceHelp();
}

bool newProblemSet(const std::string& rawSetName)
{
    const std::string setName = sanitizeFilename(rawSetName);
    std::filesystem::create_directories(archiveDir);
    const std::filesystem::path setPath = archiveDir / setName;
    if (std::filesystem::exists(setPath)) {
        std::cerr << "A problem set named '" << setName
                  << "' already exists.\n";
        return false;
    }

    std::filesystem::create_directory(setPath);
    std::ofstream solvedIndex(setPath / "solvedProblems.txt");
    std::ofstream unsolvedIndex(setPath / "unsolvedProblems.txt");
    if (!solvedIndex.is_open() || !unsolvedIndex.is_open()) {
        solvedIndex.close();
        unsolvedIndex.close();
        std::filesystem::remove_all(setPath);
        std::cerr << "Could not initialize the problem-set indexes.\n";
        return false;
    }
    solvedIndex.close();
    unsolvedIndex.close();
    if (!solvedIndex || !unsolvedIndex) {
        std::filesystem::remove_all(setPath);
        std::cerr << "Could not finish initializing the problem-set indexes.\n";
        return false;
    }

    std::cout << "Created problem set '" << setName << "'.\n";
    return true;
}

void listProblemSets()
{
    std::filesystem::create_directories(archiveDir);
    std::vector<std::string> setNames;
    for (const auto& entry : std::filesystem::directory_iterator(archiveDir)) {
        if (entry.is_directory()) {
            setNames.push_back(entry.path().filename().string());
        }
    }
    std::sort(setNames.begin(), setNames.end());

    std::cout << "Problem sets\n"
              << "------------\n";
    if (setNames.empty()) {
        std::cout << "No problem sets yet. Create one with "
                     "'cprog new-set <name>'.\n";
        return;
    }

    for (const std::string& setName : setNames) {
        std::cout << "  " << setName << '\n';
    }
    std::cout << "\n" << setNames.size() << " set(s).\n";
}

bool listAllProblems(const std::string& rawSetName)
{
    const std::string setName = sanitizeFilename(rawSetName);
    const std::filesystem::path setPath = archiveDir / setName;
    if (!std::filesystem::is_directory(setPath)) {
        std::cerr << "Problem set '" << setName << "' does not exist.\n";
        return false;
    }

    std::cout << "Problems in " << setName << "\n"
              << "====================\n";
    for (const std::string indexName :
         {"solvedProblems.txt", "unsolvedProblems.txt"}) {
        const std::filesystem::path indexPath = setPath / indexName;
        std::ifstream index(indexPath);
        const bool solved = indexName == "solvedProblems.txt";
        std::cout << (solved ? "\nSolved\n------\n" : "\nUnsolved\n--------\n");
        if (!index.is_open()) {
            std::cout << "  (index file is missing)\n";
            continue;
        }

        std::string line;
        bool found = false;
        while (std::getline(index, line)) {
            if (!line.empty()) {
                std::cout << "  " << line << '\n';
                found = true;
            }
        }
        if (index.bad()) {
            std::cerr << "Could not read problem index: " << indexPath << "\n";
            return false;
        }
        if (!found) {
            std::cout << "  (none)\n";
        }
    }
    return true;
}

bool deleteSet(const std::string& rawSetName)
{
    const std::string setName = sanitizeFilename(rawSetName);
    const std::filesystem::path setPath = archiveDir / setName;
    if (!std::filesystem::is_directory(setPath)) {
        std::cerr << "Problem set '" << setName << "' does not exist.\n";
        return false;
    }

    std::filesystem::remove_all(setPath);
    std::cout << "Deleted problem set '" << setName
              << "' and its archived solutions.\n";
    return true;
}

bool start(const std::string& rawSetName)
{
    const std::string setName = sanitizeFilename(rawSetName);
    if (!std::filesystem::is_directory(archiveDir / setName)) {
        std::cerr << "Problem set '" << setName << "' does not exist.\n"
                  << "Create it with 'cprog new-set " << setName << "'.\n";
        return false;
    }
    std::filesystem::create_directories(codeDir);

    std::string currentProblem;
    std::cout << "Workspace: " << setName << "\n"
              << "Type 'help' to see commands, or 'quit' to leave.\n";

    std::string input;
    while (true) {
        std::cout << setName << " >> ";
        if (!std::getline(std::cin, input)) {
            std::cout << "\nLeaving workspace. Any active files remain in "
                         "the workspace directory.\n";
            break;
        }

        std::stringstream commandStream(input);
        std::string command;
        commandStream >> command;
        if (command.empty()) {
            continue;
        }

        if (command == "quit" || command == "exit") {
            if (currentProblem.empty()) {
                std::cout << "Left workspace.\n";
                break;
            }

            std::cout << "Discard active problem '" << currentProblem
                      << "' and leave? [y/N]: ";
            std::string answer;
            if (!std::getline(std::cin, answer)) {
                std::cout << "\nLeaving without clearing the active files.\n";
                break;
            }
            if (answer == "y" || answer == "Y") {
                clearDirectory(codeDir);
                std::cout << "Discarded '" << currentProblem
                          << "'. Left workspace.\n";
                break;
            }
            std::cout << "Kept active problem. Use save, solved, or discard "
                         "before leaving.\n";
            continue;
        }

        if (command == "help") {
            printWorkspaceHelp();
            continue;
        }

        if (command == "new") {
            std::string arguments;
            std::getline(commandStream >> std::ws, arguments);
            if (arguments.empty()) {
                std::cout << "Usage: new [-n|--notes] <problem-name>\n";
                continue;
            }

            bool withNotes = false;
            std::string problemName;
            std::stringstream argumentStream(arguments);
            std::string firstArgument;
            argumentStream >> firstArgument;
            if (firstArgument == "-n" || firstArgument == "--notes") {
                withNotes = true;
                std::getline(argumentStream >> std::ws, problemName);
            } else {
                problemName = arguments;
            }
            if (problemName.empty()) {
                std::cout << "Usage: new [-n|--notes] <problem-name>\n";
                continue;
            }

            startNewProblem(setName, sanitizeFilename(problemName), withNotes,
                            currentProblem);
            continue;
        }

        if (command == "resume") {
            std::string problemName;
            std::getline(commandStream >> std::ws, problemName);
            if (problemName.empty()) {
                std::cout << "Usage: resume <problem-name>\n";
                continue;
            }
            problemName = sanitizeFilename(problemName);
            if (problemName.size() > 4 &&
                problemName.compare(problemName.size() - 4, 4, ".cpp") == 0) {
                problemName.resize(problemName.size() - 4);
            }
            resumeProblem(setName, problemName, currentProblem);
            continue;
        }

        if (command == "current") {
            if (currentProblem.empty()) {
                std::cout << "No active problem.\n";
            } else {
                std::cout << "Active problem: " << currentProblem << "\n";
            }
            continue;
        }

        if (command == "open-note") {
            if (currentProblem.empty()) {
                std::cout << "No active problem. Start or resume one first.\n";
            } else {
                createAndOpenProblemInObsidian(setName, currentProblem);
            }
            continue;
        }

        if (command == "save" || command == "solved") {
            if (currentProblem.empty()) {
                std::cout << "No active problem. Use 'new' or 'resume' first.\n";
                continue;
            }
            if (archiveCurrentProblem(setName, currentProblem,
                                     command == "solved")) {
                currentProblem.clear();
            }
            continue;
        }

        if (command == "discard") {
            if (currentProblem.empty()) {
                std::cout << "No active problem to discard.\n";
                continue;
            }
            clearDirectory(codeDir);
            std::cout << "Discarded '" << currentProblem << "'.\n";
            currentProblem.clear();
            continue;
        }

        std::cout << "Unknown workspace command: " << command << "\n"
                  << "Type 'help' to see available commands.\n";
    }
    return true;
}

bool openArchiveCode()
{
    std::filesystem::create_directories(archiveDir);
    return launchApplication(
        "explorer " + quoteWindowsArgument(archiveDir.string()),
        "Windows Explorer");
}

bool editTemplate()
{
    if (!std::filesystem::is_directory(cpTemplate)) {
        std::cerr << "Template folder not found: " << cpTemplate << "\n";
        return false;
    }
    return launchApplication(
        "code " + quoteWindowsArgument(cpTemplate.string()), "VS Code");
}

}
