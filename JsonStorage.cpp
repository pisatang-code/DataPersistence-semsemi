#include "JsonStorage.h"
#include <fstream>
#include <algorithm>
#include <stdexcept>

JsonStorage::JsonStorage(std::string filePath)
    : m_path(std::move(filePath)) {}

// ---------- JSON parsing ----------

// Extract value for a given key: handles both "key":"string" and "key":number
std::string JsonStorage::GetValue(const std::string& obj, const std::string& key) {
    std::string needle = "\"" + key + "\"";
    size_t pos = obj.find(needle);
    if (pos == std::string::npos) return {};

    pos += needle.size();
    while (pos < obj.size() &&
           (obj[pos] == ' ' || obj[pos] == ':' || obj[pos] == '\t' ||
            obj[pos] == '\r' || obj[pos] == '\n'))
        ++pos;
    if (pos >= obj.size()) return {};

    if (obj[pos] == '"') {
        // string value with escape handling
        ++pos;
        std::string val;
        while (pos < obj.size() && obj[pos] != '"') {
            if (obj[pos] == '\\' && pos + 1 < obj.size()) {
                ++pos;
                switch (obj[pos]) {
                case '"':  val += '"';  break;
                case '\\': val += '\\'; break;
                case 'n':  val += '\n'; break;
                case 't':  val += '\t'; break;
                case 'r':  val += '\r'; break;
                default:   val += obj[pos]; break;
                }
            } else {
                val += obj[pos];
            }
            ++pos;
        }
        return val;
    } else {
        // numeric value
        size_t numEnd = pos;
        while (numEnd < obj.size() &&
               (std::isdigit(static_cast<unsigned char>(obj[numEnd])) || obj[numEnd] == '-'))
            ++numEnd;
        return obj.substr(pos, numEnd - pos);
    }
}

TeamRecord JsonStorage::ParseObject(const std::string& obj) {
    TeamRecord r;
    std::string idStr = GetValue(obj, "id");
    std::string scStr = GetValue(obj, "score");
    r.id          = idStr.empty() ? 0 : std::stoi(idStr);
    r.teamName    = GetValue(obj, "teamName");
    r.score       = scStr.empty() ? 0 : std::stoi(scStr);
    r.description = GetValue(obj, "description");
    return r;
}

std::vector<TeamRecord> JsonStorage::ParseFile() const {
    std::ifstream f(m_path);
    if (!f) return {};
    // Extra parens around first arg prevent "most vexing parse"
    // (without them the compiler reads this line as a function declaration)
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());

    std::vector<TeamRecord> records;
    size_t pos = 0;
    while (pos < content.size()) {
        size_t startPos = content.find('{', pos);
        if (startPos == std::string::npos) break;

        // Track brace depth to find the matching closing brace
        int depth = 0;
        size_t endPos = startPos;
        for (; endPos < content.size(); ++endPos) {
            if      (content[endPos] == '{') ++depth;
            else if (content[endPos] == '}') { if (--depth == 0) break; }
        }
        if (depth != 0) break;

        try {
            records.push_back(ParseObject(content.substr(startPos, endPos - startPos + 1)));
        } catch (...) {}
        pos = endPos + 1;
    }
    return records;
}

// ---------- JSON serialization ----------

std::string JsonStorage::EscapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n";  break;
        case '\t': out += "\\t";  break;
        case '\r': out += "\\r";  break;
        default:   out += static_cast<char>(c); break;
        }
    }
    return out;
}

void JsonStorage::Serialize(const std::vector<TeamRecord>& records) const {
    std::ofstream f(m_path);
    f << "[\n";
    for (size_t i = 0; i < records.size(); ++i) {
        const auto& r = records[i];
        f << "  {\n"
          << "    \"id\": "            << r.id                        << ",\n"
          << "    \"teamName\": \""    << EscapeJson(r.teamName)      << "\",\n"
          << "    \"score\": "         << r.score                     << ",\n"
          << "    \"description\": \"" << EscapeJson(r.description)   << "\"\n"
          << "  }";
        if (i + 1 < records.size()) f << ",";
        f << "\n";
    }
    f << "]\n";
}

// ---------- CRUD ----------

bool JsonStorage::Create(const TeamRecord& rec) {
    auto records = ParseFile();
    for (const auto& r : records)
        if (r.id == rec.id) return false;
    records.push_back(rec);
    Serialize(records);
    return true;
}

std::vector<TeamRecord> JsonStorage::ReadAll() { return ParseFile(); }

std::optional<TeamRecord> JsonStorage::ReadById(int id) {
    for (const auto& r : ParseFile())
        if (r.id == id) return r;
    return std::nullopt;
}

bool JsonStorage::Update(const TeamRecord& rec) {
    auto records = ParseFile();
    for (auto& r : records) {
        if (r.id == rec.id) { r = rec; Serialize(records); return true; }
    }
    return false;
}

bool JsonStorage::Delete(int id) {
    auto records = ParseFile();
    auto it = std::remove_if(records.begin(), records.end(),
        [id](const TeamRecord& r) { return r.id == id; });
    if (it == records.end()) return false;
    records.erase(it, records.end());
    Serialize(records);
    return true;
}
