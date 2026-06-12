#pragma once
#include "IStorage.h"
#include <string>
#include <iosfwd>

// Binary File storage: serializes records to a .dat file.
// File layout: [int count] ( [int id] [int nameLen] [chars...] [int score] [int descLen] [chars...] ) ...
class BinaryStorage : public IDataStorage {
public:
    explicit BinaryStorage(std::string filePath = "teams.dat");

    bool                      Create(const TeamRecord& rec) override;
    std::vector<TeamRecord>   ReadAll()                     override;
    std::optional<TeamRecord> ReadById(int id)              override;
    bool                      Update(const TeamRecord& rec) override;
    bool                      Delete(int id)                override;
    std::string               StorageTypeName() const       override { return "바이너리 파일  [teams.dat]"; }

private:
    std::string m_path;

    std::vector<TeamRecord> LoadAll() const;
    void                    SaveAll(const std::vector<TeamRecord>& records) const;

    static void        WriteStr(std::ostream& os, const std::string& s);
    static std::string ReadStr(std::istream& is);
};
