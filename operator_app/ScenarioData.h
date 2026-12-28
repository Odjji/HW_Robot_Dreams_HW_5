#pragma once

#include <string>
#include <vector>
#include <cstdint>



struct TargetItem {
    double x{0.0};
    double y{0.0};
    int hp{0};
    std::string type;
};

struct ScenarioData {
    uint32_t id{0};
    std::string trajectoryModel;
    double altitude{0.0};
    double windX{0.0};
    double windY{0.0};


    std::vector<TargetItem> targets;

    double dropX {0.0};
    double dropY {0.0}; 
    double hitX  {0.0};
    double hitY  {0.0};

    std::string ammoName;
    int destroyedCount {0};
    double valueSum    {0.0};
    double price       {0.0};
    double net         {0.0};

    double blastRadius {0.0};

};