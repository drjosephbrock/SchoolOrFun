#include "game/Day.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>

const std::vector<ScheduleStep>& daySchedule() {
    static const std::vector<ScheduleStep> s = {
        {PeriodKind::Creator},
        {PeriodKind::Class, (int)Subject::Music},
        {PeriodKind::Hallway, 0},
        {PeriodKind::Class, (int)Subject::Math},
        {PeriodKind::Hallway, 1},
        {PeriodKind::Recess},
        {PeriodKind::Class, (int)Subject::Science},
        {PeriodKind::Hallway, 2},
        {PeriodKind::Lunch},
        {PeriodKind::Class, (int)Subject::Reading},
        {PeriodKind::ReportCard},
    };
    return s;
}

int classStars(int correct, bool tardy) {
    int s = correct >= 8 ? 3 : correct >= 7 ? 2 : correct >= 5 ? 1 : 0;
    if (tardy) s -= 1;
    return std::max(0, s);
}

std::string letterGrade(int correct) {
    if (correct >= 8) return "A+";
    if (correct == 7) return "A";
    if (correct == 6) return "B";
    if (correct == 5) return "C";
    return "D";
}

int hallwayStars(float timeLeft, float timeLimit) {
    if (timeLeft <= 0) return 0;
    float f = timeLeft / timeLimit;
    return f >= 0.30f ? 3 : f >= 0.12f ? 2 : 1;
}

int totalStars(const DayState& d) {
    int t = 0;
    for (int i = 0; i < kSubjectCount; ++i)
        if (d.correct[i] >= 0) t += classStars(d.correct[i], d.tardy[i]);
    for (int h : d.hallwayStars) t += std::max(0, h);
    t += std::max(0, d.recessStars);
    return t;
}

// --- Save format: one "key=value" per line -----------------------------------

namespace {
std::string joinIds(const std::set<uint32_t>& s) {
    std::string out;
    for (uint32_t v : s) { if (!out.empty()) out += ','; out += std::to_string(v); }
    return out;
}
std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
int toInt(const std::string& s, int fallback = 0) {
    try { return std::stoi(s); } catch (...) { return fallback; }
}
}  // namespace

std::string SaveData::serialize() const {
    std::ostringstream o;
    o << "version=1\n";
    o << "day=" << dayNumber << "\n";
    o << "stars=" << starBank << "\n";
    for (auto& [k, v] : appearanceToFields(look)) o << k << "=" << v << "\n";
    std::string un;
    for (auto& id : unlocked) { if (!un.empty()) un += ','; un += id; }
    o << "unlocked=" << un << "\n";
    for (int i = 0; i < kClassmateCount; ++i) o << "friend." << Cast::classmate(i).name << "=" << friendship[i] << "\n";
    for (int i = 0; i < kSubjectCount; ++i) o << "seen." << subjectName((Subject)i) << "=" << joinIds(seen[i]) << "\n";
    for (auto& r : reports) {
        o << "report=" << r.day << "|" << r.stars;
        for (auto& g : r.grades) o << "|" << g;
        o << "\n";
    }
    return o.str();
}

SaveData SaveData::deserialize(const std::string& text) {
    SaveData s;
    std::map<std::string, std::string> f;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        if (k == "report") {
            auto parts = split(v, '|');
            if (parts.size() >= 2) {
                ReportRecord r;
                r.day = toInt(parts[0]);
                r.stars = toInt(parts[1]);
                for (int i = 0; i < kSubjectCount && i + 2 < (int)parts.size(); ++i) r.grades[i] = parts[i + 2];
                s.reports.push_back(r);
            }
            continue;
        }
        f[k] = v;
    }
    s.dayNumber = std::max(1, toInt(f["day"], 1));
    s.starBank = std::max(0, toInt(f["stars"], 0));
    s.look = appearanceFromFields(f);
    for (auto& id : split(f["unlocked"], ',')) s.unlocked.insert(id);
    for (int i = 0; i < kClassmateCount; ++i)
        s.friendship[i] = std::clamp(toInt(f["friend." + Cast::classmate(i).name], 0), 0, kMaxFriendship);
    for (int i = 0; i < kSubjectCount; ++i)
        for (auto& id : split(f[std::string("seen.") + subjectName((Subject)i)], ','))
            s.seen[i].insert((uint32_t)std::stoul(id));
    return s;
}

namespace SaveFile {
std::string path() {
    static std::string p = [] {
        char* pref = SDL_GetPrefPath("QuinnGames", "SchoolOrFun");
        std::string out = pref ? std::string(pref) + "save.txt" : "save.txt";
        SDL_free(pref);
        return out;
    }();
    return p;
}
bool exists() {
    std::ifstream f(path());
    return (bool)f;
}
bool load(SaveData& out) {
    std::ifstream f(path());
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    try {
        out = SaveData::deserialize(ss.str());
    } catch (...) {
        return false;
    }
    return true;
}
bool write(const SaveData& s) {
    std::string tmp = path() + ".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        if (!f) return false;
        f << s.serialize();
        if (!f) return false;
    }
    std::remove(path().c_str());
    return std::rename(tmp.c_str(), path().c_str()) == 0;
}
void erase() { std::remove(path().c_str()); }
}  // namespace SaveFile
