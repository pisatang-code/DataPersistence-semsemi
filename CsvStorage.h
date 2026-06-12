#pragma once
#include "IStorage.h"
#include <string>
#include <vector>

// CSV File storage: RFC 4180 compatible (fields containing commas are quoted).
// File format: id,teamName,score,description  (with header row)
class CsvStorage : public IDataStorage {
public:
    explicit CsvStorage(std::string filePath = "teams.csv");

    bool                      Create(const TeamRecord& rec) override;
    std::vector<TeamRecord>   ReadAll()                     override;
    std::optional<TeamRecord> ReadById(int id)              override;
    bool                      Update(const TeamRecord& rec) override;
    bool                      Delete(int id)                override;
    std::string               StorageTypeName() const       override { return "CSV 파일     [teams.csv]"; }

private:
    std::string m_path;

    std::vector<TeamRecord>         LoadAll() const;
    void                            SaveAll(const std::vector<TeamRecord>& records) const;

    static std::string              EscapeCsv(const std::string& s);
    static std::vector<std::string> SplitLine(const std::string& line);
};
