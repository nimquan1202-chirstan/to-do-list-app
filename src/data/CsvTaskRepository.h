#pragma once

#include <string>
#include <vector>

#include "data/ITaskRepository.h"

class CsvTaskRepository : public ITaskRepository {
public:
    explicit CsvTaskRepository(std::string filePath);

    Result<std::vector<Task>> loadAll() override;
    Result<void> saveAll(const std::vector<Task>& tasks) override;

    std::string getFilePath() const;

private:
    std::string path;

    Result<void> ensureFileExists();

    static std::string csvEscape(const std::string& s);
    static std::string csvUnescape(const std::string& s); // (not strictly needed for parser, kept for completeness)

    static std::vector<std::vector<std::string>> parseCsvContent(
        const std::string& content,
        std::vector<std::string>& warnings);

    static bool isRowEmpty(const std::vector<std::string>& row);
};
