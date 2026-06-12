#define NOMINMAX
#include <windows.h>

#include <iostream>
#include <iomanip>
#include <memory>
#include <limits>
#include <string>

#include "IStorage.h"
#include "BinaryStorage.h"
#include "JsonStorage.h"
#include "CsvStorage.h"

// ---------- display helpers ----------

static void PrintSep(char ch = '-', int len = 58) {
    std::cout << std::string(len, ch) << "\n";
}

// setw counts bytes, but Korean UTF-8 chars are 3 bytes wide yet only 2 display columns.
// This returns the extra bytes to add to setw so the column looks visually correct.
static int ByteOverhead(const std::string& s) {
    int overhead = 0;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = s[i];
        if      (c < 0x80) { i += 1; }                    // ASCII: 1 byte, 1 col
        else if (c < 0xE0) { i += 2; overhead += 1; }     // 2-byte: 2 bytes, ~1 col
        else if (c < 0xF0) { i += 3; overhead += 1; }     // 3-byte (Korean): 3 bytes, 2 cols
        else               { i += 4; overhead += 2; }     // 4-byte: 4 bytes, 2 cols
    }
    return overhead;
}

// setw adjusted for display width instead of byte width
static int W(const std::string& s, int displayCols) {
    return displayCols + ByteOverhead(s);
}

static void PrintRecord(const TeamRecord& r) {
    std::string nameStr = r.teamName;
    std::cout << std::left
        << "  " << std::setw(6)           << r.id
        << std::setw(W(nameStr, 22))       << nameStr
        << std::setw(8)                    << r.score
        << r.description << "\n";
}

static void PrintTable(const std::vector<TeamRecord>& records) {
    if (records.empty()) { std::cout << "  (데이터 없음)\n"; return; }
    std::string h1 = "팀명", h2 = "점수";
    std::cout << std::left
        << "  " << std::setw(6)       << "ID"
        << std::setw(W(h1, 22))       << h1
        << std::setw(W(h2, 8))        << h2
        << "설명\n";
    PrintSep();
    for (const auto& r : records) PrintRecord(r);
}

// ---------- input helpers ----------

static int InputInt(const std::string& prompt) {
    int v = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> v) {
            std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
            return v;
        }
        std::cin.clear();
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
        std::cout << "  [!] 숫자를 입력하세요.\n";
    }
}

static std::string InputLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    return s;
}

// ---------- CRUD actions ----------

static void DoCreate(IDataStorage& st) {
    PrintSep('=');
    std::cout << "  추가 (Create)\n";
    PrintSep();
    TeamRecord r;
    r.id          = InputInt("  ID   : ");
    r.teamName    = InputLine("  팀명 : ");
    r.score       = InputInt("  점수 : ");
    r.description = InputLine("  설명 : ");

    if (st.Create(r))
        std::cout << "  >> 추가 완료.\n";
    else
        std::cout << "  >> 실패: ID " << r.id << " 이(가) 이미 존재합니다.\n";
}

static void DoReadAll(IDataStorage& st) {
    PrintSep('=');
    std::cout << "  전체 조회 (Read All)\n";
    PrintSep();
    PrintTable(st.ReadAll());
}

static void DoReadById(IDataStorage& st) {
    PrintSep('=');
    std::cout << "  ID 조회 (Read by ID)\n";
    PrintSep();
    int id = InputInt("  ID : ");
    auto rec = st.ReadById(id);
    if (rec) PrintRecord(*rec);
    else     std::cout << "  >> 없음 (ID=" << id << ").\n";
}

static void DoUpdate(IDataStorage& st) {
    PrintSep('=');
    std::cout << "  수정 (Update)\n";
    PrintSep();
    int id = InputInt("  수정할 ID : ");
    auto existing = st.ReadById(id);
    if (!existing) { std::cout << "  >> 없음.\n"; return; }

    std::cout << "  현재 값:\n";
    PrintRecord(*existing);
    std::cout << "  (변경할 값 입력, Enter 시 기존 값 유지)\n\n";

    TeamRecord r = *existing;
    std::string input;

    std::cout << "  팀명 [" << r.teamName    << "]: ";
    std::getline(std::cin, input);
    if (!input.empty()) r.teamName = input;

    std::cout << "  점수 [" << r.score       << "]: ";
    std::getline(std::cin, input);
    if (!input.empty()) {
        try { r.score = std::stoi(input); }
        catch (...) { std::cout << "  [!] 숫자 형식 오류, 기존 값 유지.\n"; }
    }

    std::cout << "  설명 [" << r.description << "]: ";
    std::getline(std::cin, input);
    if (!input.empty()) r.description = input;

    if (st.Update(r)) std::cout << "  >> 수정 완료.\n";
    else              std::cout << "  >> 수정 실패.\n";
}

static void DoDelete(IDataStorage& st) {
    PrintSep('=');
    std::cout << "  삭제 (Delete)\n";
    PrintSep();
    PrintTable(st.ReadAll());

    int id = InputInt("\n  삭제할 ID : ");
    if (st.Delete(id)) std::cout << "  >> 삭제 완료 (ID=" << id << ").\n";
    else               std::cout << "  >> 없음 (ID=" << id << ").\n";
}

// ---------- storage selection ----------

static std::unique_ptr<IDataStorage> SelectStorage() {
    PrintSep('=');
    std::cout << "  데이터 영속성 PoC  -  저장소 선택\n";
    PrintSep('=');
    std::cout << "  1. 바이너리 파일  (teams.dat)   - 이진 직렬화\n";
    std::cout << "  2. JSON 파일      (teams.json)  - 사람이 읽을 수 있는 텍스트\n";
    std::cout << "  3. CSV 파일       (teams.csv)   - 스프레드시트 호환\n";
    PrintSep();
    std::cout << "  0. 종료\n";
    PrintSep('=');

    int choice = InputInt("  선택 > ");
    switch (choice) {
    case 1: return std::make_unique<BinaryStorage>();
    case 2: return std::make_unique<JsonStorage>();
    case 3: return std::make_unique<CsvStorage>();
    default: return nullptr;
    }
}

// ---------- main ----------

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    bool appRunning = true;
    while (appRunning) {
        auto storage = SelectStorage();
        if (!storage) break;

        bool changeStorage = false;
        while (!changeStorage && appRunning) {
            std::cout << "\n";
            PrintSep('=');
            std::cout << "  저장소 : " << storage->StorageTypeName() << "\n";
            PrintSep('=');
            std::cout << "  1. 추가       (Create)\n";
            std::cout << "  2. 전체 조회  (Read All)\n";
            std::cout << "  3. ID 조회    (Read by ID)\n";
            std::cout << "  4. 수정       (Update)\n";
            std::cout << "  5. 삭제       (Delete)\n";
            PrintSep();
            std::cout << "  6. 저장소 변경\n";
            std::cout << "  0. 종료\n";
            PrintSep('=');

            int cmd = InputInt("  명령 > ");
            std::cout << "\n";
            switch (cmd) {
            case 1: DoCreate(*storage);   break;
            case 2: DoReadAll(*storage);  break;
            case 3: DoReadById(*storage); break;
            case 4: DoUpdate(*storage);   break;
            case 5: DoDelete(*storage);   break;
            case 6: changeStorage = true; break;
            case 0: appRunning = false;   break;
            default: std::cout << "  [!] 알 수 없는 명령입니다.\n"; break;
            }
        }
    }

    std::cout << "\n  종료합니다.\n";
    return 0;
}
