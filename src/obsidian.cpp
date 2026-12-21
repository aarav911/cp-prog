#include "obsidian.hpp"

#include "commands.hpp"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace cprog {
namespace {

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

bool appendWikiLinkIfMissing(const std::filesystem::path& filePath,
                             const std::string& target)
{
    const std::string link = "[[" + target + "]]";
    std::ifstream existing(filePath);
    if (existing.is_open()) {
        std::string line;
        while (std::getline(existing, line)) {
            if (trim(line) == link) {
                return true;
            }
        }
        if (existing.bad()) {
            std::cerr << "Could not read Obsidian index: " << filePath << "\n";
            return false;
        }
    }

    std::filesystem::create_directories(filePath.parent_path());
    std::ofstream output(filePath, std::ios::app);
    if (!output.is_open()) {
        std::cerr << "Could not update Obsidian index: " << filePath << "\n";
        return false;
    }
    output << link << '\n';
    output.flush();
    if (!output) {
        std::cerr << "Could not write Obsidian index: " << filePath << "\n";
        return false;
    }
    return true;
}

bool ensureFileExists(const std::filesystem::path& filePath)
{
    std::filesystem::create_directories(filePath.parent_path());
    if (std::filesystem::exists(filePath)) {
        if (std::filesystem::is_regular_file(filePath)) {
            return true;
        }
        std::cerr << "Obsidian note path is not a file: " << filePath << "\n";
        return false;
    }

    std::ofstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Could not create Obsidian note: " << filePath << "\n";
        return false;
    }
    file.flush();
    if (!file) {
        std::cerr << "Could not finish creating Obsidian note: "
                  << filePath << "\n";
        return false;
    }
    return true;
}

std::string encodeUriComponent(const std::string& value)
{
    static const char hex[] = "0123456789ABCDEF";
    std::ostringstream encoded;
    for (unsigned char character : value) {
        if (std::isalnum(character) || character == '-' || character == '_' ||
            character == '.' || character == '~') {
            encoded << static_cast<char>(character);
        } else {
            encoded << '%' << hex[character >> 4] << hex[character & 0x0F];
        }
    }
    return encoded.str();
}

}

bool newProblemSetObsidian(const std::string& rawSetName)
{
    const std::string setName = sanitizeFilename(rawSetName);
    const std::filesystem::path masterIndex = noteDir / "problem-set-list.md";
    const std::filesystem::path setNote =
        noteDir / "problem-sets" / (setName + ".md");

    if (!ensureFileExists(setNote)) {
        return false;
    }
    return appendWikiLinkIfMissing(masterIndex, setName);
}

bool createAndOpenProblemInObsidian(const std::string& rawSetName,
                                    const std::string& rawProblemName)
{
    const std::string setName = sanitizeFilename(rawSetName);
    const std::string problemName = sanitizeFilename(rawProblemName);
    const std::filesystem::path problemNote =
        noteDir / "notes" / (problemName + ".md");
    const std::filesystem::path setNote =
        noteDir / "problem-sets" / (setName + ".md");

    if (!ensureFileExists(problemNote) || !ensureFileExists(setNote)) {
        return false;
    }
    if (!appendWikiLinkIfMissing(setNote, problemName)) {
        return false;
    }
    return openInObsidian(problemName);
}

bool openExistingProblemNote(const std::string& rawProblemName)
{
    const std::string problemName = sanitizeFilename(rawProblemName);
    const std::filesystem::path problemNote =
        noteDir / "notes" / (problemName + ".md");
    if (!std::filesystem::exists(problemNote)) {
        return true;
    }
    if (!std::filesystem::is_regular_file(problemNote)) {
        std::cerr << "Obsidian note path is not a file: "
                  << problemNote << "\n";
        return false;
    }
    return openInObsidian(problemName);
}

bool openInObsidian(const std::string& rawProblemName)
{
    const std::string problemName = sanitizeFilename(rawProblemName);
    const std::string uri =
        "obsidian://open?vault=Competitive%20Programming&file=notes/" +
        encodeUriComponent(problemName);
    const std::string command = "start \"\" \"" + uri + "\"";
    if (std::system(command.c_str()) == 0) {
        return true;
    }

    std::cerr << "Could not open Obsidian. Check that the "
                 "'Competitive Programming' vault is available.\n";
    return false;
}

}
