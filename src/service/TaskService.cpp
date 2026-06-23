#include "service/TaskService.h"

#include <algorithm>
#include <iostream>

#include <QDateTime>
#include <QString>

#include "core/TextSearch.h"

using namespace std;

static long long nowSecs() {
    return QDateTime::currentSecsSinceEpoch();
}

static string statusNameVi(TaskStatus s) {
    switch (s) {
        case TaskStatus::TODO:  return "TODO";
        case TaskStatus::DOING: return "DOING";
        case TaskStatus::DONE:  return "DONE";
    }
    return "TODO";
}

TaskService::TaskService(ITaskRepository* repo) : repo(repo) {
    if (!repo) return;

    auto loaded = repo->loadAll();
    if (!loaded.ok) {
        cerr << "Load CSV failed: " << loaded.message << "\n";
        tasks.clear();
        nextId = 1;
        return;
    }

    tasks = std::move(loaded.value);

    int maxId = 0;
    for (auto& t : tasks) maxId = std::max(maxId, t.id);
    nextId = maxId + 1;
}

Result<void> TaskService::persist() {
    if (!repo) return Result<void>::fail(ErrorCode::IOError, "Repository null");
    return repo->saveAll(tasks);
}

string TaskService::trimUtf8(const string& s) {
    QString qs = QString::fromUtf8(s.c_str()).trimmed();
    return qs.toUtf8().toStdString();
}

bool TaskService::isEmptyUtf8(const string& s) {
    return trimUtf8(s).empty();
}

bool TaskService::tagsContain(const Task& t, const string& tagNeedle) {
    if (tagNeedle.empty()) return true;

    string n = TextSearch::normalize(tagNeedle);
    for (auto& tag : t.tags) {
        if (TextSearch::normalize(tag) == n) return true;
    }
    return false;
}

Task* TaskService::findMutable(int id) {
    for (auto& t : tasks) if (t.id == id) return &t;
    return nullptr;
}

const Task* TaskService::findConst(int id) const {
    for (auto& t : tasks) if (t.id == id) return &t;
    return nullptr;
}

bool TaskService::canTransition(TaskStatus from, TaskStatus to) {
    if (from == to) return true;

    // Main workflow: TODO -> DOING -> DONE
    if (from == TaskStatus::TODO && to == TaskStatus::DOING) return true;
    if (from == TaskStatus::DOING && to == TaskStatus::DONE) return true;

    // Optional reopen (nice for real apps)
    if (from == TaskStatus::DONE && (to == TaskStatus::DOING || to == TaskStatus::TODO)) return true;
    if (from == TaskStatus::DOING && to == TaskStatus::TODO) return true;

    // Disallow skipping TODO -> DONE directly to keep workflow "thật"
    return false;
}

Result<Task> TaskService::addTask(const CreateTaskRequest& req) {
    if (isEmptyUtf8(req.title)) {
        return Result<Task>::fail(ErrorCode::ValidationError, "Title không được để trống.");
    }

    Task t;
    t.id = nextId++;
    t.title = trimUtf8(req.title);
    t.description = req.description;
    t.category = trimUtf8(req.category);
    t.tags = req.tags;

    t.priority = req.priority;
    if (t.priority < 1) t.priority = 1;
    if (t.priority > 5) t.priority = 5;

    t.due_date = req.due_date;

    t.created_at = nowSecs();
    t.updated_at = t.created_at;

    t.estimate_minutes = std::max(0, req.estimate_minutes);
    t.parent_id = req.parent_id;

    // Status + progress rules
    t.status = req.status;
    if (t.status == TaskStatus::TODO) {
        t.progress = 0;
        t.completed_at.reset();
    } else if (t.status == TaskStatus::DOING) {
        t.progress = std::min(100, std::max(0, req.progress));
        if (t.progress == 100) t.progress = 99;
        t.completed_at.reset();
    } else { // DONE at creation: enforce rules
        if (isEmptyUtf8(t.title)) {
            return Result<Task>::fail(ErrorCode::ValidationError, "Không thể DONE nếu thiếu title.");
        }
        t.progress = 100;
        t.completed_at = t.updated_at;
    }

    tasks.push_back(t);

    auto p = persist();
    if (!p.ok) return Result<Task>::fail(p.code, p.message);

    return Result<Task>::success(t);
}

Result<void> TaskService::updateTask(int id, const UpdateTaskRequest& req) {
    Task* t = findMutable(id);
    if (!t) return Result<void>::fail(ErrorCode::NotFound, "Không tìm thấy task.");

    // Apply updates
    if (req.hasTitle) t->title = trimUtf8(req.title);
    if (req.hasDescription) t->description = req.description;
    if (req.hasCategory) t->category = trimUtf8(req.category);
    if (req.hasTags) t->tags = req.tags;
    if (req.hasPriority) {
        t->priority = req.priority;
        if (t->priority < 1) t->priority = 1;
        if (t->priority > 5) t->priority = 5;
    }
    if (req.hasDueDate) {
        t->due_date = req.due_date; // may clear
    }
    if (req.hasEstimateMinutes) {
        t->estimate_minutes = std::max(0, req.estimate_minutes);
    }
    if (req.hasParentId) {
        t->parent_id = req.parent_id;
    }

    if (req.hasProgress) {
        int p = std::min(100, std::max(0, req.progress));
        if (t->status == TaskStatus::DOING) {
            if (p == 100) p = 99;
            t->progress = p;
        } else if (t->status == TaskStatus::DONE) {
            t->progress = 100;
        } else {
            t->progress = 0;
        }
    }

    // Validate DONE rule
    if (t->status == TaskStatus::DONE && isEmptyUtf8(t->title)) {
        return Result<void>::fail(ErrorCode::ValidationError, "Task đang DONE nên title không được rỗng.");
    }

    t->updated_at = nowSecs();

    auto p = persist();
    if (!p.ok) return p;

    return Result<void>::success();
}

Result<void> TaskService::deleteTask(int id) {
    auto it = remove_if(tasks.begin(), tasks.end(), [&](const Task& t){ return t.id == id; });
    if (it == tasks.end()) return Result<void>::fail(ErrorCode::NotFound, "Không tìm thấy task.");

    tasks.erase(it, tasks.end());

    auto p = persist();
    if (!p.ok) return p;

    return Result<void>::success();
}

Result<void> TaskService::changeStatus(int id, TaskStatus s) {
    Task* t = findMutable(id);
    if (!t) return Result<void>::fail(ErrorCode::NotFound, "Không tìm thấy task.");

    if (!canTransition(t->status, s)) {
        return Result<void>::fail(ErrorCode::ValidationError,
                                  "Không cho phép chuyển trạng thái " + statusNameVi(t->status) + " -> " + statusNameVi(s));
    }

    // DONE rule
    if (s == TaskStatus::DONE) {
        if (isEmptyUtf8(t->title)) {
            return Result<void>::fail(ErrorCode::ValidationError, "Không thể DONE nếu thiếu title.");
        }
        t->progress = 100;
        t->completed_at = nowSecs();
    } else if (s == TaskStatus::DOING) {
        if (t->progress == 0) t->progress = 1; // a tiny nudge to show it's in progress
        if (t->progress == 100) t->progress = 99;
        t->completed_at.reset();
    } else { // TODO
        t->progress = 0;
        t->completed_at.reset();
    }

    t->status = s;
    t->updated_at = nowSecs();

    auto p = persist();
    if (!p.ok) return p;

    return Result<void>::success();
}

optional<Task> TaskService::getTaskById(int id) const {
    const Task* t = findConst(id);
    if (!t) return nullopt;
    return *t;
}

vector<string> TaskService::getAllCategories() const {
    vector<string> cats;
    for (auto& t : tasks) {
        string c = trimUtf8(t.category);
        if (c.empty()) continue;
        bool exists = false;
        for (auto& x : cats) if (TextSearch::normalize(x) == TextSearch::normalize(c)) { exists = true; break; }
        if (!exists) cats.push_back(c);
    }
    sort(cats.begin(), cats.end(), [&](const string& a, const string& b){
        return TextSearch::normalize(a) < TextSearch::normalize(b);
    });
    return cats;
}

vector<Task> TaskService::queryTasks(const TaskQuery& q) const {
    vector<Task> out;
    out.reserve(tasks.size());

    Date today = Date::todayLocal();

    // Validate due range
    if (q.dueMode == DueFilterMode::DueRange &&
        q.dueFrom.has_value() && q.dueTo.has_value() &&
        q.dueFrom.value() > q.dueTo.value()) {
        // invalid, return empty
        return {};
    }

    for (const auto& t : tasks) {
        // status
        if (q.status.has_value() && t.status != q.status.value()) continue;

        // category
        if (q.category.has_value()) {
            if (TextSearch::normalize(t.category) != TextSearch::normalize(q.category.value()))
                continue;
        }

        // priority
        if (q.priority.has_value() && t.priority != q.priority.value()) continue;

        // tag
        if (q.tag.has_value()) {
            if (!tagsContain(t, q.tag.value())) continue;
        }

        // due filters
        if (q.dueMode == DueFilterMode::Overdue) {
            if (!t.isOverdue(today)) continue;
        } else if (q.dueMode == DueFilterMode::DueToday) {
            if (!t.isDueToday(today)) continue;
        } else if (q.dueMode == DueFilterMode::DueRange) {
            if (!t.hasDueDate()) continue;
            if (q.dueFrom.has_value() && t.due_date.value() < q.dueFrom.value()) continue;
            if (q.dueTo.has_value() && t.due_date.value() > q.dueTo.value()) continue;
        } else if (q.dueMode == DueFilterMode::DueInDays) {
            int n = q.dueInDays.value_or(0);
            if (n < 0) n = 0;
            if (!t.hasDueDate()) continue;
            if (t.status == TaskStatus::DONE) continue;

            Date to = today.addDays(n);
            if (t.due_date.value() < today) continue;
            if (t.due_date.value() > to) continue;
        }

        // search
        if (!q.searchText.empty()) {
            string blob = t.title + " " + t.description + " " + t.category + " " + TextSearch::join(t.tags, " ");
            if (!TextSearch::containsNormalized(blob, q.searchText)) continue;
        }

        out.push_back(t);
    }

    auto cmp = [&](const Task& a, const Task& b) -> bool {
        auto tieBreak = [&]() -> bool {
            // secondary sort: updated_at desc
            if (a.updated_at != b.updated_at) return a.updated_at > b.updated_at;
            return a.id < b.id;
        };

        switch (q.sortField) {
            case SortField::DueDate: {
                bool ah = a.hasDueDate();
                bool bh = b.hasDueDate();
                if (ah != bh) return ah; // has due date first, no-due last (always)
                if (!ah && !bh) return tieBreak();
                if (a.due_date.value() == b.due_date.value()) return tieBreak();
                return (q.sortOrder == SortOrder::Asc) ? (a.due_date.value() < b.due_date.value())
                                                      : (a.due_date.value() > b.due_date.value());
            }
            case SortField::Priority: {
                if (a.priority == b.priority) return tieBreak();
                return (q.sortOrder == SortOrder::Asc) ? (a.priority < b.priority)
                                                      : (a.priority > b.priority);
            }
            case SortField::CreatedAt: {
                if (a.created_at == b.created_at) return tieBreak();
                return (q.sortOrder == SortOrder::Asc) ? (a.created_at < b.created_at)
                                                      : (a.created_at > b.created_at);
            }
            case SortField::UpdatedAt: {
                if (a.updated_at == b.updated_at) return tieBreak();
                return (q.sortOrder == SortOrder::Asc) ? (a.updated_at < b.updated_at)
                                                      : (a.updated_at > b.updated_at);
            }
            case SortField::Title: {
                string an = TextSearch::normalize(a.title);
                string bn = TextSearch::normalize(b.title);
                if (an == bn) return tieBreak();
                return (q.sortOrder == SortOrder::Asc) ? (an < bn) : (an > bn);
            }
        }
        return tieBreak();
    };

    stable_sort(out.begin(), out.end(), cmp);
    return out;
}

TaskStats TaskService::getStats(int dueSoonDays) const {
    TaskStats st;
    Date today = Date::todayLocal();
    Date soon = today.addDays(std::max(0, dueSoonDays));

    for (const auto& t : tasks) {
        st.total++;

        if (t.status == TaskStatus::TODO) st.todo++;
        else if (t.status == TaskStatus::DOING) st.doing++;
        else st.done++;

        if (t.isOverdue(today)) st.overdue++;

        if (t.hasDueDate() && t.status != TaskStatus::DONE) {
            if (t.due_date.value() >= today && t.due_date.value() <= soon) st.dueSoon++;
        }

        // category
        string c = trimUtf8(t.category);
        if (c.empty()) c = "(Không có)";
        st.byCategory[c]++;

        // priority
        st.byPriority[t.priority]++;
    }

    return st;
}
