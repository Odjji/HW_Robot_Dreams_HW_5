#pragma once

#include "ScenarioData.h"
#include <string>
#include <vector>
#include <optional>
#include <iostream>
#include <sstream>

class ScenarioParser {
public:
    static std::optional<ScenarioData> parse(uint32_t id, const std::vector<std::string>& lines) {
        if (lines.size() < 4) {
            std::cerr << "Недостатньо рядків для розбору сценарію." << std::endl;
            return std::nullopt;
        }

        int count = 0;
        std::istringstream iss(lines[3]);

        if (!(iss >> count) || count < 0) {
            std::cerr << "Невірний формат або недостатньо рядків для сценарію." << std::endl;
            return std::nullopt;
        }

        if (lines.size() != static_cast<size_t>(count + 9)) {
            std::cerr << "Невірна кількість рядків для сценарію." << std::endl;
            return std::nullopt;
        }

        ScenarioData data;
        data.id = id;

        // Тут ти допишеш розбір решти полів з lines
        data.trajectoryModel = lines[0];

        // 2. Висота (рядок 1)
        std::istringstream altStream(lines[1]);
        if (!(altStream >> data.altitude)) {
            std::cerr << "Невірний формат висоти." << std::endl;
            return std::nullopt;
        }

        // 3. Вітер (рядок 2)
        std::istringstream windStream(lines[2]);
        if (!(windStream >> data.windX >> data.windY)) {
            std::cerr << "Невірний формат вітру." << std::endl;
            return std::nullopt;
        }

        // 4. Цілі (рядки від 4 до 3 + count)
        for (int i = 0; i < count; ++i) {
            std::istringstream targetStream(lines[4 + i]);
            TargetItem target;
            if (!(targetStream >> target.x >> target.y >> target.hp >> target.type)) {
                std::cerr << "Невірний формат цілі." << std::endl;
                return std::nullopt;
            }
            data.targets.push_back(target);
        }

        // 5. Точка влучання (рядок 4 + count)
        std::istringstream hitStream(lines[4 + count]);
        if (!(hitStream >> data.hitX >> data.hitY)) {
            std::cerr << "Невірний формат точки влучання." << std::endl;
            return std::nullopt;
        }

        // 6. Точка скиду (рядок 5 + count)
        std::istringstream dropStream(lines[5 + count]);
        if (!(dropStream >> data.dropX >> data.dropY)) {
            std::cerr << "Невірний формат точки скиду." << std::endl;
            return std::nullopt;
        }

        // 7. Назва боєприпасу (рядок 6 + count)
        data.ammoName = lines[6 + count];

        // 8. Підсумок (рядок 7 + count)
        std::istringstream summaryStream(lines[7 + count]);
        if (!(summaryStream >> data.destroyedCount >> data.valueSum >> data.price >> data.net)) {
            std::cerr << "Невірний формат підсумку." << std::endl;
            return std::nullopt;
        }

        // 9. Радіус ураження (рядок 8 + count)
        std::istringstream blastStream(lines[8 + count]);
        if (!(blastStream >> data.blastRadius)) {
            std::cerr << "Невірний формат радіусу ураження." << std::endl;
            return std::nullopt;
        }

        return data;
    }
};

