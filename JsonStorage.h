#pragma once
#include "IStorage.h"
#include <string>

// JSON File storage: hand-rolled parser/serializer, no external library.
// File format: [ { "id": 1, "teamName": "...", "score": 0, "description": "..." }, ... ]
class JsonStorage : public IDataStorage {
public:
    explicit JsonStorage(std::string filePath = "teams.json");

    bool                      Create(const TeamRecord& rec) override;
    std::vector<TeamRecord>   ReadAll()                     override;
    std::optional<TeamRecord> ReadById(int id)              override;
    bool                      Update(const TeamRecord& rec) override;
    bool                      Delete(int id)                override;
    std::string               StorageTypeName() const       override { return "JSON 파일    [teams.json]"; }

private:
    std::string m_path;

    std::vector<TeamRecord> ParseFile() const;
    void                    Serialize(const std::vector<TeamRecord>& records) const;

    static TeamRecord  ParseObject(const std::string& obj);
    static std::string GetValue(const std::string& obj, const std::string& key);
    static std::string EscapeJson(const std::string& s);
};
