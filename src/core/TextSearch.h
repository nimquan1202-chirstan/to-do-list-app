#pragma once

#include <string>
#include <vector>

namespace TextSearch {
    // Normalize Vietnamese text:
    // - Unicode NFD decomposition
    // - Remove combining marks (accents)
    // - Lowercase
    // - Replace Đ/đ -> d
    //
    // Return UTF-8 (mostly ASCII after removing accents)
    std::string normalize(const std::string& utf8);

    bool containsNormalized(const std::string& haystackUtf8, const std::string& needleUtf8);

    std::string join(const std::vector<std::string>& parts, const std::string& sep);
}
