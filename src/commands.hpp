#pragma once

#include <filesystem>
#include <string>

namespace cprog {

inline const std::filesystem::path archiveDir =
    "C:\\Users\\aarav\\_Desktop\\Competitive Programming\\code";
inline const std::filesystem::path cpTemplate =
    "C:\\Users\\aarav\\_Desktop\\Competitive Programming\\template";
inline const std::filesystem::path codeDir =
    "C:\\Users\\aarav\\Code\\cp";
inline const std::filesystem::path noteDir =
    "C:\\Users\\aarav\\_Desktop\\Competitive Programming\\note-dir";
inline const std::filesystem::path cpSolutionsRepoDir =
    "C:\\Users\\aarav\\Code\\Cp-solutions";
inline const std::string cpSolutionsRepoUrl =
    "https://github.com/aarav911/Cp-solutions.git";

std::string sanitizeFilename(std::string name);
void help(const std::string& topic = "");
bool newProblemSet(const std::string& setName);
void listProblemSets();
bool listAllProblems(const std::string& setName);
bool start(const std::string& setName);
bool openArchiveCode();
bool editTemplate();
bool deleteSet(const std::string& setName);

}
