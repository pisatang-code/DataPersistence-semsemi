#pragma once
#include <vector>
#include <optional>
#include "Record.h"

// Interface: all storage implementations must fulfill this CRUD contract.
// NOTE: "IStorage" is already taken by Windows SDK (objidl.h), so we use IDataStorage.
class IDataStorage {
public:
    virtual ~IDataStorage() = default;

    virtual bool                      Create(const TeamRecord& rec) = 0;
    virtual std::vector<TeamRecord>   ReadAll()                     = 0;
    virtual std::optional<TeamRecord> ReadById(int id)              = 0;
    virtual bool                      Update(const TeamRecord& rec) = 0;
    virtual bool                      Delete(int id)                = 0;
    virtual std::string               StorageTypeName() const       = 0;
};
