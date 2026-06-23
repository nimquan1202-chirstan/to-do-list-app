#pragma once

#include <string>

enum class TaskStatus {
    TODO = 0,
    DOING = 1,
    DONE = 2
};

std::string toString(TaskStatus s);
TaskStatus statusFromString(const std::string& s, TaskStatus fallback = TaskStatus::TODO);
