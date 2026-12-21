#pragma once

#include <string>

namespace cprog {

bool newProblemSetObsidian(const std::string& setName);
bool createAndOpenProblemInObsidian(
    const std::string& setName,
    const std::string& problemName);
bool openExistingProblemNote(const std::string& problemName);
bool openInObsidian(const std::string& problemName);

}
