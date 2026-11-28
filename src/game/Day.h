#pragma once
// The School Day: its schedule, what happened today, scoring and the save file.
#include "game/Appearance.h"
#include "game/Cast.h"
#include "game/Questions.h"
#include <array>
#include <set>
#include <string>
#include <vector>

enum class PeriodKind { Creator, Class, Hallway, Recess, Lunch, ReportCard };

struct ScheduleStep {
    PeriodKind kind;
    int index = 0;  // Subject for a Class, run number (0-2) for a Hallway Run
};

// Character Creator -> Music -> Hallway -> Math -> Hallway -> Recess -> Science
// -> Hallway -> Lunch -> Reading -> Report Card
const std::vector<ScheduleStep>& daySchedule();

enum class TrayEffect { Normal, Balanced, SugarCrash };

constexpr int kQuestionsPerClass = 8;

struct DayState {
    int step = 0;
    std::array<int, kSubjectCount> correct{{-1, -1, -1, -1}};  // -1 = not taken yet
    std::array<bool, kSubjectCount> tardy{};                    // arrived Tardy to this Class
    std::array<int, 3> hallwayStars{{-1, -1, -1}};
    int recessStars = -1;
    std::string recessGame;
    TrayEffect tray = TrayEffect::Normal;
    std::array<int, kClassmateCount> friendshipGained{};
    bool pendingTardy = false;  // set by a Hallway Run, consumed by the next Class
};

// --- Scoring rules -----------------------------------------------------------
int classStars(int correct, bool tardy);           // 5+ = 1, 7 = 2, 8 = 3; Tardy costs one
std::string letterGrade(int correct);               // A+ / A / B / C / D
int hallwayStars(float timeLeft, float timeLimit);  // 0 if Tardy
int totalStars(const DayState& d);

struct ReportRecord {
    int day = 0;
    int stars = 0;
    std::array<std::string, kSubjectCount> grades;
};

struct SaveData {
    int dayNumber = 1;
    int starBank = 0;
    Appearance look;
    std::set<std::string> unlocked;
    std::array<int, kClassmateCount> friendship{};
    std::array<std::set<uint32_t>, kSubjectCount> seen;
    std::vector<ReportRecord> reports;

    int difficulty() const { return std::min(dayNumber - 1, 6); }

    std::string serialize() const;
    static SaveData deserialize(const std::string& text);
};

// Reads/writes the save in the user's app-data folder.
namespace SaveFile {
std::string path();
bool exists();
bool load(SaveData& out);
bool write(const SaveData& s);
void erase();
}  // namespace SaveFile
