#include "core/TaskStatus.h"

#include <algorithm>
#include <cctype>

using namespace std;

static string lowerCopy(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return (char)tolower(c); });
    return s;
}

string toString(TaskStatus s) {
    switch (s) {
        case TaskStatus::TODO:  return "TODO";
        case TaskStatus::DOING: return "DOING";
        case TaskStatus::DONE:  return "DONE";
    }
    return "TODO";
}

TaskStatus statusFromString(const string& s, TaskStatus fallback) {
    string v = lowerCopy(s);
    if (v == "todo")  return TaskStatus::TODO;
    if (v == "doing") return TaskStatus::DOING;
    if (v == "done")  return TaskStatus::DONE;
    return fallback;
}
