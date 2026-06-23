#include "data/CsvTaskRepository.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>

#include <QDateTime>

#include "core/TextSearch.h"

using namespace std;

static const vector<string> kColumns = {
    "id",
    "title",
    "description",
    "category",
    "tags",
    "status",
    "priority",
    "due_date",
    "created_at",
    "updated_at",
    "completed_at",
    "estimate_minutes",
    "progress",
    "parent_id"
};

CsvTaskRepository::CsvTaskRepository(string filePath) : path(std::move(filePath)) {}

string CsvTaskRepository::getFilePath() const {
    return path;
}

Result<void> CsvTaskRepository::ensureFileExists() {
    ifstream in(path, ios::binary);
    if (in.good()) return Result<void>::success();

    ofstream out(path, ios::binary);
    if (!out.is_open()) {
        return Result<void>::fail(ErrorCode::IOError, "Không thể tạo file CSV: " + path);
    }

    // Header
    for (size_t i = 0; i < kColumns.size(); i++) {
        out << csvEscape(kColumns[i]);
        if (i + 1 < kColumns.size()) out << ",";
    }
    out << "\n";
    return Result<void>::success();
}

string CsvTaskRepository::csvEscape(const string& s) {
    bool needQuotes = false;
    for (char c : s) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') { needQuotes = true; break; }
    }
    if (!needQuotes) return s;

    string out;
    out.reserve(s.size() + 2);
    out.push_back('"');
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out.push_back(c);
    }
    out.push_back('"');
    return out;
}

string CsvTaskRepository::csvUnescape(const string& s) {
    // Not used by parser (parser already handles quotes), kept for completeness.
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        string inner = s.substr(1, s.size() - 2);
        string out;
        out.reserve(inner.size());
        for (size_t i = 0; i < inner.size(); i++) {
            if (inner[i] == '"' && i + 1 < inner.size() && inner[i + 1] == '"') {
                out.push_back('"');
                i++;
            } else out.push_back(inner[i]);
        }
        return out;
    }
    return s;
}

bool CsvTaskRepository::isRowEmpty(const vector<string>& row) {
    for (auto& f : row) {
        if (!QString::fromUtf8(f.c_str()).trimmed().isEmpty())
            return false;
    }
    return true;
}

vector<vector<string>> CsvTaskRepository::parseCsvContent(const string& content, vector<string>& warnings) {
    vector<vector<string>> rows;
    vector<string> row;
    string field;

    bool inQuotes = false;

    auto flushField = [&]() {
        row.push_back(field);
        field.clear();
    };
    auto flushRow = [&]() {
        if (!row.empty() && !isRowEmpty(row)) rows.push_back(row);
        row.clear();
    };

    for (size_t i = 0; i < content.size(); i++) {
        char c = content[i];

        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < content.size() && content[i + 1] == '"') {
                    field.push_back('"');
                    i++; // skip escaped quote
                } else {
                    inQuotes = false;
                }
            } else {
                field.push_back(c);
            }
            continue;
        }

        // Not in quotes
        if (c == '"') {
            inQuotes = true;
        } else if (c == ',') {
            flushField();
        } else if (c == '\r') {
            // Ignore CR, handle newline on \n
            continue;
        } else if (c == '\n') {
            flushField();
            flushRow();
        } else {
            field.push_back(c);
        }
    }

    if (inQuotes) {
        warnings.push_back("CSV: gặp dấu nháy mở nhưng không đóng (EOF). Vẫn cố gắng parse.");
    }

    // last field/row
    if (!field.empty() || !row.empty()) {
        flushField();
        flushRow();
    }

    return rows;
}

Result<vector<Task>> CsvTaskRepository::loadAll() {
    auto ensured = ensureFileExists();
    if (!ensured.ok) return Result<vector<Task>>::fail(ensured.code, ensured.message);

    ifstream in(path, ios::binary);
    if (!in.is_open()) {
        return Result<vector<Task>>::fail(ErrorCode::IOError, "Không thể mở file CSV: " + path);
    }

    string content((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());

    vector<string> warnings;
    auto rows = parseCsvContent(content, warnings);

    if (rows.empty()) return Result<vector<Task>>::success({});

    // Header
    vector<string> header = rows.front();
    unordered_map<string, int> colIndex;
    for (int i = 0; i < (int)header.size(); i++) {
        string key = TextSearch::normalize(header[i]);
        colIndex[key] = i;
    }

    auto getField = [&](const vector<string>& r, const string& colName) -> optional<string> {
        string key = TextSearch::normalize(colName);
        auto it = colIndex.find(key);
        if (it == colIndex.end()) return nullopt;
        int idx = it->second;
        if (idx < 0 || idx >= (int)r.size()) return nullopt;
        return r[idx];
    };

    vector<Task> tasks;
    tasks.reserve(rows.size() - 1);

    long long now = QDateTime::currentSecsSinceEpoch();

    for (size_t ri = 1; ri < rows.size(); ri++) {
        const auto& r = rows[ri];
        try {
            auto idStr = getField(r, "id");
            if (!idStr.has_value()) { warnings.push_back("CSV: thiếu cột id, bỏ qua 1 dòng."); continue; }

            int id = stoi(QString::fromUtf8(idStr->c_str()).trimmed().toStdString());

            Task t;
            t.id = id;

            // title
            t.title = getField(r, "title").value_or("");

            t.description = getField(r, "description").value_or("");
            t.category = getField(r, "category").value_or("");
            t.tags = Task::splitTags(getField(r, "tags").value_or(""));

            t.status = statusFromString(getField(r, "status").value_or("TODO"), TaskStatus::TODO);

            // priority
            try {
                t.priority = stoi(QString::fromUtf8(getField(r, "priority").value_or("3").c_str()).trimmed().toStdString());
            } catch (...) { t.priority = 3; }

            if (t.priority < 1) t.priority = 1;
            if (t.priority > 5) t.priority = 5;

            // due_date dd/MM/yyyy
            {
                string dueStr = QString::fromUtf8(getField(r, "due_date").value_or("").c_str()).trimmed().toUtf8().toStdString();
                auto d = Date::parseDDMMYYYY(dueStr);
                if (d.has_value()) t.due_date = d;
                else t.due_date = nullopt;
            }

            // created_at / updated_at / completed_at epoch seconds
            auto parseEpoch = [&](const optional<string>& v, long long def) -> long long {
                if (!v.has_value()) return def;
                QString qs = QString::fromUtf8(v->c_str()).trimmed();
                if (qs.isEmpty()) return def;
                bool ok = false;
                long long x = qs.toLongLong(&ok);
                return ok ? x : def;
            };

            t.created_at = parseEpoch(getField(r, "created_at"), now);
            t.updated_at = parseEpoch(getField(r, "updated_at"), t.created_at);

            if (t.updated_at < t.created_at) t.updated_at = t.created_at;

            {
                auto v = getField(r, "completed_at");
                QString qs = QString::fromUtf8(v.value_or("").c_str()).trimmed();
                if (!qs.isEmpty()) {
                    bool ok = false;
                    long long x = qs.toLongLong(&ok);
                    if (ok) t.completed_at = x;
                }
            }

            // estimate_minutes
            try {
                t.estimate_minutes = stoi(QString::fromUtf8(getField(r, "estimate_minutes").value_or("0").c_str()).trimmed().toStdString());
            } catch (...) { t.estimate_minutes = 0; }
            if (t.estimate_minutes < 0) t.estimate_minutes = 0;

            // progress
            try {
                t.progress = stoi(QString::fromUtf8(getField(r, "progress").value_or("0").c_str()).trimmed().toStdString());
            } catch (...) { t.progress = 0; }
            if (t.progress < 0) t.progress = 0;
            if (t.progress > 100) t.progress = 100;

            // parent_id
            {
                auto v = getField(r, "parent_id");
                QString qs = QString::fromUtf8(v.value_or("").c_str()).trimmed();
                if (!qs.isEmpty()) {
                    bool ok = false;
                    int x = qs.toInt(&ok);
                    if (ok) t.parent_id = x;
                }
            }

            // Normalize consistency
            if (t.status == TaskStatus::DONE) {
                t.progress = 100;
                if (!t.completed_at.has_value()) t.completed_at = t.updated_at;
            } else if (t.status == TaskStatus::TODO) {
                t.progress = 0;
                t.completed_at.reset();
            } else { // DOING
                t.completed_at.reset();
                if (t.progress == 100) t.progress = 99; // keep DOING distinct
            }

            tasks.push_back(std::move(t));
        } catch (const exception& e) {
            warnings.push_back(string("CSV: bỏ qua dòng lỗi: ") + e.what());
            continue;
        }
    }

    for (auto& w : warnings) {
        cerr << w << "\n";
    }

    return Result<vector<Task>>::success(std::move(tasks));
}

Result<void> CsvTaskRepository::saveAll(const vector<Task>& tasks) {
    auto ensured = ensureFileExists();
    if (!ensured.ok) return ensured;

    ofstream out(path, ios::binary | ios::trunc);
    if (!out.is_open()) {
        return Result<void>::fail(ErrorCode::IOError, "Không thể ghi file CSV: " + path);
    }

    // Header
    for (size_t i = 0; i < kColumns.size(); i++) {
        out << csvEscape(kColumns[i]);
        if (i + 1 < kColumns.size()) out << ",";
    }
    out << "\n";

    for (const auto& t : tasks) {
        // id
        out << csvEscape(to_string(t.id)) << ",";
        out << csvEscape(t.title) << ",";
        out << csvEscape(t.description) << ",";
        out << csvEscape(t.category) << ",";
        out << csvEscape(t.tagsText(";")) << ",";
        out << csvEscape(toString(t.status)) << ",";
        out << csvEscape(to_string(t.priority)) << ",";
        out << csvEscape(t.dueDateText()) << ",";
        out << csvEscape(to_string(t.created_at)) << ",";
        out << csvEscape(to_string(t.updated_at)) << ",";
        out << csvEscape(t.completed_at.has_value() ? to_string(t.completed_at.value()) : "") << ",";
        out << csvEscape(to_string(t.estimate_minutes)) << ",";
        out << csvEscape(to_string(t.progress)) << ",";
        out << csvEscape(t.parent_id.has_value() ? to_string(t.parent_id.value()) : "");
        out << "\n";
    }

    return Result<void>::success();
}
