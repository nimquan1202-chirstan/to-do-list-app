#include "core/Task.h"

#include <QString>
#include <QDate>
#include <algorithm>

using namespace std;

static string trimCopy(const string& s) {
    QString qs = QString::fromUtf8(s.c_str()).trimmed();
    return qs.toUtf8().toStdString();
}

bool Task::hasDueDate() const {
    return due_date.has_value() && due_date->isValid();
}

bool Task::isOverdue(const Date& today) const {
    if (!hasDueDate()) return false;
    if (status == TaskStatus::DONE) return false;
    return due_date.value() < today;
}

bool Task::isDueToday(const Date& today) const {
    if (!hasDueDate()) return false;
    if (status == TaskStatus::DONE) return false;
    return due_date.value() == today;
}

optional<int> Task::daysLeft(const Date& today) const {
    if (!hasDueDate()) return nullopt;
    int d = today.toQDate().daysTo(due_date->toQDate());
    return d;
}

string Task::dueDateText() const {
    if (!hasDueDate()) return "";
    return due_date->toDDMMYYYY();
}

string Task::tagsText(const string& sep) const {
    string out;
    for (size_t i = 0; i < tags.size(); i++) {
        out += tags[i];
        if (i + 1 < tags.size()) out += sep;
    }
    return out;
}

vector<string> Task::splitTags(const string& s) {
    // Tolerant: accept ';' or '|' as separator
    vector<string> out;
    string cur;
    for (char c : s) {
        if (c == ';' || c == '|') {
            string t = trimCopy(cur);
            if (!t.empty()) out.push_back(t);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    string t = trimCopy(cur);
    if (!t.empty()) out.push_back(t);

    // Remove duplicates (case-insensitive normalized later in search)
    // Keep original order for UI; only de-dup exact matches.
    vector<string> dedup;
    for (auto& item : out) {
        bool exists = false;
        for (auto& d : dedup) {
            if (d == item) { exists = true; break; }
        }
        if (!exists) dedup.push_back(item);
    }
    return dedup;
}
