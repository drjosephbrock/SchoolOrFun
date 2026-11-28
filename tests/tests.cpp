// Small self-contained tests for the game rules (no window needed).
// Usage: school_tests <path-to-assets>
#include "game/Appearance.h"
#include "game/Day.h"
#include "game/Questions.h"
#include <cstdio>
#include <fstream>
#include <sstream>

static int failures = 0, checks = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        ++checks;                                                                \
        if (!(cond)) { ++failures; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static void testParser() {
    std::vector<std::string> errs;
    auto qs = parseQuestions(
        "# comment\n"
        "Q: How many legs does a spider have?\nA: 6\nA*: 8\nA: 10\nFACT: Spiders are arachnids.\n\n"
        "Q: Broken, no correct answer\nA: x\nA: y\n\n"
        "Q: Two answers ok?\nA*: yes\nA: no\nFACT: Line one\n  continues here.\n",
        &errs);
    CHECK(qs.size() == 2);
    CHECK(errs.size() == 1);
    CHECK(qs[0].answers.size() == 3);
    CHECK(qs[0].answers[qs[0].correct] == "8");
    CHECK(qs[0].fact == "Spiders are arachnids.");
    CHECK(qs[1].fact == "Line one continues here.");
    CHECK(qs[0].id == fnv1a("How many legs does a spider have?"));
}

static void testShuffleKeepsCorrect() {
    std::mt19937 rng(7);
    for (int i = 0; i < 50; ++i) {
        Question q;
        q.answers = {"right", "a", "b", "c"};
        q.correct = 0;
        shuffleAnswers(q, rng);
        CHECK(q.answers[q.correct] == "right");
    }
}

static void testGenerators() {
    std::mt19937 rng(42);
    for (int d = 0; d <= 6; ++d) {
        for (int i = 0; i < 300; ++i) {
            Question q = generateMath(d, rng);
            size_t n = q.answers.size();
            CHECK(n == 4 || n == 2);  // "which is bigger" questions have two answers
            CHECK(q.correct >= 0 && q.correct < (int)n);
            std::set<std::string> uniq(q.answers.begin(), q.answers.end());
            if (uniq.size() != n) std::printf("  duplicate answers in: %s\n", q.text.c_str());
            CHECK(uniq.size() == n);
            for (auto& a : q.answers) CHECK(a[0] != '-');  // no negative numbers for young players
            CHECK(!q.fact.empty());
        }
    }
    for (int i = 0; i < 200; ++i) {
        Question q = generateListening(rng);
        CHECK(!q.sound.empty());
        CHECK(q.correct >= 0 && q.correct < (int)q.answers.size());
    }
}

static void testScoring() {
    CHECK(classStars(8, false) == 3);
    CHECK(classStars(7, false) == 2);
    CHECK(classStars(6, false) == 1);
    CHECK(classStars(5, false) == 1);
    CHECK(classStars(4, false) == 0);
    CHECK(classStars(8, true) == 2);
    CHECK(classStars(4, true) == 0);
    CHECK(letterGrade(8) == "A+");
    CHECK(letterGrade(3) == "D");
    CHECK(hallwayStars(0.f, 50.f) == 0);
    CHECK(hallwayStars(20.f, 50.f) == 3);
    CHECK(hallwayStars(1.f, 50.f) == 1);
    DayState d;
    d.correct = {8, 7, -1, 5};
    d.tardy = {false, true, false, false};
    d.hallwayStars = {3, 0, -1};
    d.recessStars = 2;
    CHECK(totalStars(d) == 3 + 1 + 1 + 3 + 2);
}

static void testSaveRoundTrip() {
    SaveData s;
    s.dayNumber = 4;
    s.starBank = 37;
    s.look.name = "Quinn";
    s.look[Category::HairStyle] = Catalog::indexOf(Category::HairStyle, "hair.spacebuns");
    s.look[Category::TopColor] = 9;
    s.unlocked = {"hair.spacebuns", "acc.crown"};
    s.friendship = {120, 0, 500, 40, 0, 260};
    s.seen[2] = {123u, 4000000000u};
    s.reports.push_back({3, 19, {"A", "B", "A+", "C"}});
    SaveData r = SaveData::deserialize(s.serialize());
    CHECK(r.dayNumber == 4);
    CHECK(r.starBank == 37);
    CHECK(r.look.name == "Quinn");
    CHECK(r.look[Category::HairStyle] == s.look[Category::HairStyle]);
    CHECK(r.look[Category::TopColor] == 9);
    CHECK(r.unlocked == s.unlocked);
    CHECK(r.friendship == s.friendship);
    CHECK(r.seen[2] == s.seen[2]);
    CHECK(r.reports.size() == 1 && r.reports[0].grades[2] == "A+" && r.reports[0].stars == 19);
    CHECK(heartsFor(260) == 2);
}

static void testQuestionFiles(const std::string& assets) {
    for (int i = 0; i < kSubjectCount; ++i) {
        std::ifstream f(assets + "/questions/" + subjectFile((Subject)i));
        CHECK((bool)f);
        std::stringstream ss;
        ss << f.rdbuf();
        std::vector<std::string> errs;
        auto qs = parseQuestions(ss.str(), &errs);
        for (auto& e : errs) std::printf("  %s: %s\n", subjectFile((Subject)i), e.c_str());
        CHECK(errs.empty());
        for (auto& q : qs) CHECK(!q.fact.empty());
        std::set<uint32_t> ids;
        for (auto& q : qs) ids.insert(q.id);
        CHECK(ids.size() == qs.size());  // no duplicate questions
        std::printf("  %-12s %zu questions\n", subjectFile((Subject)i), qs.size());
    }
    QuestionBank bank;
    bank.load(assets + "/questions");
    std::mt19937 rng(1);
    std::set<uint32_t> seen;
    for (int day = 0; day < 12; ++day) {
        auto qs = bank.buildClass(Subject::Science, kQuestionsPerClass, seen, 0, rng);
        CHECK((int)qs.size() == kQuestionsPerClass);
        std::set<uint32_t> ids;
        for (auto& q : qs) ids.insert(q.id);
        CHECK(ids.size() == qs.size());  // no repeats within a Class
    }
    auto music = bank.buildClass(Subject::Music, kQuestionsPerClass, seen, 0, rng);
    int listening = 0;
    for (auto& q : music) listening += !q.sound.empty();
    CHECK(listening == kQuestionsPerClass / 2);
}

static void testCatalog() {
    std::mt19937 rng(3);
    std::set<std::string> none;
    for (int i = 0; i < 100; ++i) {
        Appearance a = Catalog::randomize(none, rng);
        for (int c = 0; c < (int)Category::Count; ++c) {
            const auto& o = Catalog::options((Category)c)[a.v[c]];
            CHECK(o.price == 0);  // random looks never use Locked Items
        }
    }
    for (int i = 0; i < 8; ++i) CHECK(Catalog::options(Category::Skin)[i].price == 0);  // skin always free
}

int main(int argc, char** argv) {
    std::string assets = argc > 1 ? argv[1] : "assets";
    testParser();
    testShuffleKeepsCorrect();
    testGenerators();
    testScoring();
    testSaveRoundTrip();
    testCatalog();
    testQuestionFiles(assets);
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
