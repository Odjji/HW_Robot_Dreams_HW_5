#pragma once

#include "scenario_record.h"
#include <vector>
#include <utility>

class HistoryBuffer {
public:
    static constexpr std::size_t MAX_CAPACITY = 16;

    void addRecord(const ScenarioRecord& record) {
        if (records_.size() >= MAX_CAPACITY) {
            records_.erase(records_.begin());
        }
        records_.push_back(record);
    }

    std::pair<int, int> getState() const {
        if (records_.empty()) {
            return {0, 0};
        }
        return {records_.front().id, records_.back().id};
    }

    const ScenarioRecord* findRecord(int id) const {
        for (const auto& rec : records_) {
            if (rec.id == id) {
                return &rec;
            }
        }
        return nullptr;
    }

private:
    std::vector<ScenarioRecord> records_;
};
