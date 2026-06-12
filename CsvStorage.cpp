#include "CsvStorage.h"
#include <fstream>
#include <algorithm>
#include <stdexcept>

CsvStorage::CsvStorage(std::string filePath)
    : m_path(std::move(filePath)) {}

// ---------- CSV parsing / serialization ----------

// Wrap field in quotes if it contains comma, quote, or newline; escape inner quotes as ""
std::string CsvStorage::EscapeCsv(const std::string& s) {
    bool needsQuote = s.find_first_of(",\"\n\r") != std::string::npos;
    if (!needsQuote) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else          out += c;
    }
    out += '"';
    return out;
}

std::vector<std::string> CsvStorage::SplitLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"'; ++i;      // escaped quote: ""
                } else {
                    inQuotes = false;       // closing quote
                }
            } else {
                field += c;
            }
        } else {
            if      (c == '"') inQuotes = true;
            else if (c == ',') { fields.push_back(field); field.clear(); }
            else               field += c;
        }
    }
    fields.push_back(field);
    return fields;
}

// ---------- file I/O ----------

std::vector<TeamRecord> CsvStorage::LoadAll() const {
    std::vector<TeamRecord> records;
    std::ifstream f(m_path);
    if (!f) return records;

    std::string line;
    std::getline(f, line); // skip header row

    while (std::getline(f, line)) {
        if (line.empty() || line == "\r") continue;
        if (!line.empty() && line.back() == '\r') line.pop_back(); // CRLF

        auto fields = SplitLine(line);
        if (fields.size() < 4) continue;
        try {
            TeamRecord r;
            r.id          = std::stoi(fields[0]);
            r.teamName    = fields[1];
            r.score       = std::stoi(fields[2]);
            r.description = fields[3];
            records.push_back(r);
        } catch (...) {}
    }
    return records;
}

void CsvStorage::SaveAll(const std::vector<TeamRecord>& records) const {
    std::ofstream f(m_path);
    f << "id,teamName,score,description\n";
    for (const auto& r : records) {
        f << r.id                       << ","
          << EscapeCsv(r.teamName)      << ","
          << r.score                    << ","
          << EscapeCsv(r.description)   << "\n";
    }
}

// ---------- CRUD ----------

bool CsvStorage::Create(const TeamRecord& rec) {
    auto records = LoadAll();
    for (const auto& r : records)
        if (r.id == rec.id) return false;
    records.push_back(rec);
    SaveAll(records);
    return true;
}

std::vector<TeamRecord> CsvStorage::ReadAll() { return LoadAll(); }

std::optional<TeamRecord> CsvStorage::ReadById(int id) {
    for (const auto& r : LoadAll())
        if (r.id == id) return r;
    return std::nullopt;
}

bool CsvStorage::Update(const TeamRecord& rec) {
    auto records = LoadAll();
    for (auto& r : records) {
        if (r.id == rec.id) { r = rec; SaveAll(records); return true; }
    }
    return false;
}

bool CsvStorage::Delete(int id) {
    auto records = LoadAll();
    auto it = std::remove_if(records.begin(), records.end(),
        [id](const TeamRecord& r) { return r.id == id; });
    if (it == records.end()) return false;
    records.erase(it, records.end());
    SaveAll(records);
    return true;
}
