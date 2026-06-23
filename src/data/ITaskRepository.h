#pragma once

#include <vector>

#include "core/Result.h"
#include "core/Task.h"

class ITaskRepository {
public:
    virtual ~ITaskRepository() = default;

    virtual Result<std::vector<Task>> loadAll() = 0;
    virtual Result<void> saveAll(const std::vector<Task>& tasks) = 0;
};
