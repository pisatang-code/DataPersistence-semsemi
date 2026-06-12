#include "BinaryStorage.h"
#include <fstream>
#include <algorithm>

BinaryStorage::BinaryStorage(std::string filePath)
    : m_path(std::move(filePath)) {}

// ---------- serialization helpers ----------

static void WriteInt(std::ostream& os, int v) {
    os.write(reinterpret_cast<const char*>(&v), sizeof(v));
}

static int ReadInt(std::istream& is) {
    int v = 0;
    is.read(reinterpret_cast<char*>(&v), sizeof(v));
    return v;
}

void BinaryStorage::WriteStr(std::ostream& os, const std::string& s) {
    int len = static_cast<int>(s.size());
    WriteInt(os, len);
    os.write(s.data(), len);
}

std::string BinaryStorage::ReadStr(std::istream& is) {
    int len = ReadInt(is);
    if (len < 0 || len > 65535) return {};
    std::string s(len, '\0');
    is.read(s.data(), len);
    return s;
}

// ---------- file I/O ----------

std::vector<TeamRecord> BinaryStorage::LoadAll() const {
    std::vector<TeamRecord> records;
    std::ifstream in(m_path, std::ios::binary);
    if (!in) return records;

    int count = ReadInt(in);
    records.reserve(count);
    for (int i = 0; i < count; ++i) {
        TeamRecord r;
        r.id          = ReadInt(in);
        r.teamName    = ReadStr(in);
        r.score       = ReadInt(in);
        r.description = ReadStr(in);
        if (in) records.push_back(std::move(r));
    }
    return records;
}

void BinaryStorage::SaveAll(const std::vector<TeamRecord>& records) const {
    std::ofstream out(m_path, std::ios::binary | std::ios::trunc);
    WriteInt(out, static_cast<int>(records.size()));
    for (const auto& r : records) {
        WriteInt(out, r.id);
        WriteStr(out, r.teamName);
        WriteInt(out, r.score);
        WriteStr(out, r.description);
    }
}

// ---------- CRUD ----------

bool BinaryStorage::Create(const TeamRecord& rec) {
    auto records = LoadAll();
    for (const auto& r : records)
        if (r.id == rec.id) return false;
    records.push_back(rec);
    SaveAll(records);
    return true;
}

std::vector<TeamRecord> BinaryStorage::ReadAll() {
    return LoadAll();
}

std::optional<TeamRecord> BinaryStorage::ReadById(int id) {
    for (const auto& r : LoadAll())
        if (r.id == id) return r;
    return std::nullopt;
}

bool BinaryStorage::Update(const TeamRecord& rec) {
    auto records = LoadAll();
    for (auto& r : records) {
        if (r.id == rec.id) {
            r = rec;
            SaveAll(records);
            return true;
        }
    }
    return false;
}

bool BinaryStorage::Delete(int id) {
    auto records = LoadAll();
    auto it = std::remove_if(records.begin(), records.end(),
        [id](const TeamRecord& r) { return r.id == id; });
    if (it == records.end()) return false;
    records.erase(it, records.end());
    SaveAll(records);
    return true;
}
