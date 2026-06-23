#pragma once

#include <optional>
#include <string>

#include "core/Date.h"
#include "core/TaskStatus.h"

enum class DueFilterMode {
    All = 0,
    Overdue,
    DueToday,
    DueRange,
    DueInDays
};

enum class SortField {
    DueDate = 0,
    Priority,
    CreatedAt,
    UpdatedAt,
    Title
};

enum class SortOrder {
    Asc = 0,
    Desc
};

struct TaskQuery {
    // Search
    std::string searchText;

    // Filters
    std::optional<TaskStatus> status;
    std::optional<std::string> category; // exact match (case-insensitive handled by service)
    std::optional<int> priority;         // 1..5
    std::optional<std::string> tag;      // contains tag (case-insensitive handled by service)

    DueFilterMode dueMode = DueFilterMode::All;
    std::optional<Date> dueFrom;
    std::optional<Date> dueTo;
    std::optional<int> dueInDays; // used when dueMode == DueInDays

    // Sorting
    SortField sortField = SortField::DueDate;
    SortOrder sortOrder = SortOrder::Asc;
};
