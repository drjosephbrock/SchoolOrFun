#pragma once
// Questions asked in Class: loaded from assets/questions/*.txt, or generated
// (Math problems and Music listening questions).
#include "engine/Audio.h"
#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <vector>

enum class Subject { Music = 0, Math = 1, Science = 2, Reading = 3 };
constexpr int kSubjectCount = 4;
const char* subjectName(Subject s);
const char* subjectFile(Subject s);

struct Question {
    std::string text;
    std::vector<std::string> answers;  // 2-4 answers
    int correct = 0;
    std::string fact;
    uint32_t id = 0;                   // stable hash of the text (0 for generated questions)
    std::vector<NoteEvent> sound;      // non-empty for Music listening questions
};

uint32_t fnv1a(const std::string& s);

// Parses the plain-text question format. Malformed blocks are skipped and
// described in `errors` (if given).
std::vector<Question> parseQuestions(const std::string& text, std::vector<std::string>* errors = nullptr);

// Shuffles answer order, keeping `correct` pointing at the right answer.
void shuffleAnswers(Question& q, std::mt19937& rng);

Question generateMath(int difficulty, std::mt19937& rng);
Question generateListening(std::mt19937& rng);

class QuestionBank {
public:
    // Loads every subject file from dir (e.g. ".../assets/questions"). Returns number loaded.
    int load(const std::string& dir);
    const std::vector<Question>& all(Subject s) const { return byS_[(int)s]; }

    // Builds the 8 Questions for a Class. Prefers questions not in `seen`, records
    // the ones chosen, and resets `seen` once a subject's pool is used up.
    std::vector<Question> buildClass(Subject s, int count, std::set<uint32_t>& seen, int difficulty,
                                     std::mt19937& rng) const;

private:
    std::vector<Question> byS_[kSubjectCount];
};
