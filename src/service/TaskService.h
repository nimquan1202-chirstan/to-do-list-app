#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "core/Result.h"
#include "core/Task.h"
#include "core/TaskQuery.h"
#include "data/ITaskRepository.h"

struct CreateTaskRequest {
    std::string title;
    std::string description;
    std::string category;
    std::vector<std::string> tags;

    TaskStatus status = TaskStatus::TODO;

    int priority = 3;
    std::optional<Date> due_date;

    int estimate_minutes = 0;
    int progress = 0;
    std::optional<int> parent_id;
};

struct UpdateTaskRequest {
    bool hasTitle = false;
    std::string title;

    bool hasDescription = false;
    std::string description;

    bool hasCategory = false;
    std::string category;

    bool hasTags = false;
    std::vector<std::string> tags;

    bool hasPriority = false;
    int priority = 3;

    bool hasDueDate = false;
    std::optional<Date> due_date; // empty => clear

    bool hasEstimateMinutes = false;
    int estimate_minutes = 0;

    bool hasProgress = false;
    int progress = 0;

    bool hasParentId = false;
    std::optional<int> parent_id; // empty => clear
};

struct TaskStats {
    int total = 0;
    int todo = 0;
    int doing = 0;
    int done = 0;

    int overdue = 0;
    int dueSoon = 0; // due within N days (default 7), excludes DONE

    std::map<std::string, int> byCategory;
    std::map<int, int> byPriority;
};

class TaskService {
public:
    explicit TaskService(ITaskRepository* repo);

    Result<Task> addTask(const CreateTaskRequest& req);
    Result<void> updateTask(int id, const UpdateTaskRequest& req);
    Result<void> deleteTask(int id);
    Result<void> changeStatus(int id, TaskStatus s);

    std::vector<Task> queryTasks(const TaskQuery& q) const;

    TaskStats getStats(int dueSoonDays = 7) const;

    std::optional<Task> getTaskById(int id) const;
    std::vector<std::string> getAllCategories() const;

private:
    ITaskRepository* repo = nullptr;
    std::vector<Task> tasks;
    int nextId = 1;

    Result<void> persist();

    static std::string trimUtf8(const std::string& s);
    static bool isEmptyUtf8(const std::string& s);

    static bool tagsContain(const Task& t, const std::string& tagNeedle);

    Task* findMutable(int id);
    const Task* findConst(int id) const;

    static bool canTransition(TaskStatus from, TaskStatus to);
};
