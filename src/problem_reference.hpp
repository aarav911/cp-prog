#pragma once

#include <string>

namespace cprog {

bool promptProblemReference(const std::string& problemName,
                            std::string& reference);
bool ensureProblemReference(const std::string& setName,
                           const std::string& problemName,
                           std::string& reference);
bool saveProblemReference(const std::string& setName,
                          const std::string& problemName,
                          const std::string& reference);

}
