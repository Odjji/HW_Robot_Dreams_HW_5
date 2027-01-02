#pragma once

#include <string>
#include <vector>

struct ScenarioRecord {
    int id = 0;
    int total_parts = 0;
    std::vector<std::string> parts;
};
