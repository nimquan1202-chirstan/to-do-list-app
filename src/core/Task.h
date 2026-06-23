#pragma once

#include <optional>
#include <string>
#include <vector>

#include "core/Date.h"
#include "core/TaskStatus.h"

struct Task {
    int id = 0;

    std::string title;
    std::string description;
    std::string category;
    std::vector<std::string> tags;

    TaskStatus status = TaskStatus::TODO;
    int priority = 3; // 1..5 (1 = lowest, 5 = highest)

    std::optional<Date> due_date; // empty = no due date

    long long created_at = 0;     // unix epoch seconds
    long long updated_at = 0;     // unix epoch seconds
    std::optional<long long> completed_at; // set when DONE

    int estimate_minutes = 0;
    int progress = 0; // 0..100 (meaningful when DOING)

    std::optional<int> parent_id; // for subtask

    bool hasDueDate() const;

    // Time status (auto-computed, depends on today)
    bool isOverdue(const Date& today = Date::todayLocal()) const;
    bool isDueToday(const Date& today = Date::todayLocal()) const;
    std::optional<int> daysLeft(const Date& today = Date::todayLocal()) const;

    std::string dueDateText() const; // dd/MM/yyyy or empty
    // Join tags using a separator (default: ';').
    std::string tagsText(const std::string& sep = ";") const;

    static std::vector<std::string> splitTags(const std::string& s);
};
