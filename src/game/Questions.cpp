#include "game/Questions.h"
#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>

const char* subjectName(Subject s) {
    static const char* n[] = {"Music", "Math", "Science", "Reading"};
    return n[(int)s];
}
const char* subjectFile(Subject s) {
    static const char* n[] = {"music.txt", "math.txt", "science.txt", "reading.txt"};
    return n[(int)s];
}

uint32_t fnv1a(const std::string& s) {
    uint32_t h = 2166136261u;
    for (unsigned char c : s) { h ^= c; h *= 16777619u; }
    return h ? h : 1;
}

namespace {
std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
int ri(std::mt19937& rng, int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); }
}  // namespace

std::vector<Question> parseQuestions(const std::string& text, std::vector<std::string>* errors) {
    std::vector<Question> out;
    Question cur;
    bool active = false;
    int correctCount = 0, lineNo = 0, startLine = 0;

    auto finish = [&]() {
        if (!active) return;
        std::string why;
        if (cur.text.empty()) why = "missing Q:";
        else if (cur.answers.size() < 2 || cur.answers.size() > 4) why = "needs 2-4 answers";
        else if (correctCount != 1) why = "needs exactly one A*: answer";
        if (why.empty()) {
            cur.id = fnv1a(cur.text);
            out.push_back(cur);
        } else if (errors) {
            errors->push_back("line " + std::to_string(startLine) + ": " + why);
        }
        cur = Question{};
        active = false;
        correctCount = 0;
    };

    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        ++lineNo;
        std::string t = trim(line);
        if (t.empty()) { finish(); continue; }
        if (t[0] == '#') continue;
        auto value = [&](size_t n) { return trim(t.substr(n)); };
        if (t.rfind("Q:", 0) == 0) {
            finish();
            active = true;
            startLine = lineNo;
            cur.text = value(2);
        } else if (t.rfind("A*:", 0) == 0) {
            cur.correct = (int)cur.answers.size();
            cur.answers.push_back(value(3));
            ++correctCount;
        } else if (t.rfind("A:", 0) == 0) {
            cur.answers.push_back(value(2));
        } else if (t.rfind("FACT:", 0) == 0) {
            cur.fact = value(5);
        } else if (active && !cur.fact.empty()) {
            cur.fact += " " + t;  // continuation line
        } else if (errors) {
            errors->push_back("line " + std::to_string(lineNo) + ": unrecognized line");
        }
    }
    finish();
    return out;
}

void shuffleAnswers(Question& q, std::mt19937& rng) {
    if (q.answers.size() < 2) return;
    // Keep "First/Second" and "Same/Different" style answers in natural order.
    if (q.answers.size() == 2) return;
    std::string right = q.answers[q.correct];
    std::shuffle(q.answers.begin(), q.answers.end(), rng);
    for (size_t i = 0; i < q.answers.size(); ++i)
        if (q.answers[i] == right) q.correct = (int)i;
}

// ---------------------------------------------------------------------------
// Math generator

namespace {
const std::vector<std::string>& mathFacts() {
    static const std::vector<std::string> f = {
        "Zero means none at all. If you have 0 cookies, you have no cookies!",
        "You can count by 2s really fast: 2, 4, 6, 8, 10!",
        "Your two hands have 10 fingers. That's why people love counting by 10s!",
        "The equals sign (=) means 'the same as'. 2 + 3 is the same as 5.",
        "A dozen is 12. Eggs and donuts often come in a dozen!",
        "When you add 0 to a number, the number stays the same. 7 + 0 = 7!",
        "You can add numbers in any order: 3 + 5 is the same as 5 + 3!",
        "Doubles are fun facts to know: 5 + 5 = 10, and 6 + 6 = 12!",
        "A number line helps you count: hop right to add and hop left to take away.",
        "Every number that ends in 0, 2, 4, 6, or 8 is an even number.",
        "Even numbers can be split into two equal groups. Odd numbers always have one left over!",
        "The opposite sides of a dice always add up to 7.",
        "100 is ten groups of 10. Some schools have a party on the 100th day of school!",
        "Counting by 5s is like counting nickels: 5, 10, 15, 20 cents!",
    };
    return f;
}

std::string str(int v) { return std::to_string(v); }

// Builds a question with the correct integer answer and plausible wrong ones.
// Wrong answers never go below zero (young players haven't met negative numbers).
Question intQuestion(const std::string& text, int answer, std::vector<int> nearMisses, std::mt19937& rng,
                     const std::string& suffix = "") {
    Question q;
    q.text = text;
    std::vector<int> vals{answer};
    for (int m : nearMisses)
        if (m >= 0 && m != answer && std::find(vals.begin(), vals.end(), m) == vals.end() && vals.size() < 4) vals.push_back(m);
    int spread = std::max(2, std::abs(answer) / 8);
    while (vals.size() < 4) {
        int m = answer + ri(rng, -spread * 2, spread * 2 + 2);
        if (m >= 0 && m != answer && std::find(vals.begin(), vals.end(), m) == vals.end()) vals.push_back(m);
    }
    for (int v : vals) q.answers.push_back(str(v) + suffix);
    q.correct = 0;
    q.fact = mathFacts()[ri(rng, 0, (int)mathFacts().size() - 1)];
    return q;
}
}  // namespace

Question generateMath(int difficulty, std::mt19937& rng) {
    // Grades 1-2. Harder kinds unlock over the first few days.
    int kinds = std::min(14, 9 + difficulty);
    int kind = ri(rng, 0, kinds - 1);
    static const char* names[] = {"Maya", "Theo", "Priya", "Jayden", "Sofia", "Leo"};
    static const char* things[] = {"apples", "stickers", "crayons", "marbles", "cookies", "shells"};
    std::string who = names[ri(rng, 0, 5)];
    std::string what = things[ri(rng, 0, 5)];
    Question q;
    switch (kind) {
        case 0: {  // add within 10
            int a = ri(rng, 1, 8), b = ri(rng, 1, 10 - a);
            q = intQuestion("What is " + str(a) + " + " + str(b) + "?", a + b, {a + b + 1, a + b - 1, a + b + 2}, rng);
            break;
        }
        case 1: {  // take away within 10
            int a = ri(rng, 3, 10), b = ri(rng, 1, a - 1);
            q = intQuestion("What is " + str(a) + " - " + str(b) + "?", a - b, {a - b + 1, a - b - 1, a + b}, rng);
            break;
        }
        case 2: {  // story problem, adding
            int a = ri(rng, 2, 9), b = ri(rng, 2, 9);
            q = intQuestion(who + " has " + str(a) + " " + what + ". A friend gives " + str(b) + " more. How many now?",
                            a + b, {a + b + 1, a + b - 1, a > b ? a - b : b - a}, rng);
            break;
        }
        case 3: {  // what comes next
            int n = ri(rng, 5, 98);
            if (ri(rng, 0, 1))
                q = intQuestion("What number comes right AFTER " + str(n) + "?", n + 1, {n - 1, n + 2, n + 10}, rng);
            else
                q = intQuestion("What number comes right BEFORE " + str(n) + "?", n - 1, {n + 1, n - 2, n - 10}, rng);
            break;
        }
        case 4: {  // doubles
            int a = ri(rng, 2, 10);
            q = intQuestion("What is " + str(a) + " + " + str(a) + "?", 2 * a, {2 * a + 1, 2 * a - 1, a + 1}, rng);
            q.fact = "Adding a number to itself is called a double. Doubles are always even!";
            break;
        }
        case 5: {  // skip counting
            static const int steps[] = {2, 5, 10};
            int s = steps[ri(rng, 0, 2)], start = s * ri(rng, 1, 6);
            q = intQuestion("Count by " + str(s) + "s: " + str(start) + ", " + str(start + s) + ", " + str(start + 2 * s) +
                                ", ... What comes next?",
                            start + 3 * s, {start + 3 * s + 1, start + 2 * s + 1, start + 4 * s}, rng);
            break;
        }
        case 6: {  // bigger number
            int a = ri(rng, 10, 99), b = ri(rng, 10, 99);
            while (b == a) b = ri(rng, 10, 99);
            q.text = "Which number is BIGGER: " + str(a) + " or " + str(b) + "?";
            q.answers = {str(a), str(b)};
            q.correct = a > b ? 0 : 1;
            q.fact = "Look at the tens first! The number with more tens is bigger.";
            return q;  // two answers keep their order
        }
        case 7: {  // add within 20
            int a = ri(rng, 5, 12), b = ri(rng, 3, 20 - a);
            q = intQuestion("What is " + str(a) + " + " + str(b) + "?", a + b, {a + b + 1, a + b - 1, a + b + 10}, rng);
            break;
        }
        case 8: {  // story problem, taking away
            int a = ri(rng, 6, 15), b = ri(rng, 2, a - 2);
            q = intQuestion(who + " had " + str(a) + " " + what + " and gave away " + str(b) + ". How many are left?",
                            a - b, {a + b, a - b + 1, a - b - 1}, rng);
            break;
        }
        case 9: {  // subtract within 20
            int a = ri(rng, 11, 20), b = ri(rng, 2, 9);
            q = intQuestion("What is " + str(a) + " - " + str(b) + "?", a - b, {a - b + 1, a - b - 1, a - b + 10}, rng);
            break;
        }
        case 10: {  // missing number
            int a = ri(rng, 1, 9), b = ri(rng, 1, 9);
            q = intQuestion(str(a) + " + ? = " + str(a + b) + ". What is the missing number?", b, {b + 1, b - 1, a + b}, rng);
            q.fact = "You can find a missing number by counting up from the first number!";
            break;
        }
        case 11: {  // tens and ones
            int t = ri(rng, 1, 9), o = ri(rng, 0, 9);
            if (ri(rng, 0, 1))
                q = intQuestion("How many TENS are in " + str(t * 10 + o) + "?", t, {o, t + 1, t * 10}, rng);
            else
                q = intQuestion("How many ONES are in " + str(t * 10 + o) + "?", o, {t, o + 1, o + 10}, rng);
            q.fact = "In 47, the 4 means 4 tens (40) and the 7 means 7 ones. 40 + 7 = 47!";
            break;
        }
        case 12: {  // adding tens
            int a = ri(rng, 1, 6) * 10, b = ri(rng, 1, 3) * 10;
            q = intQuestion("What is " + str(a) + " + " + str(b) + "?", a + b, {a + b + 10, a + b - 10, a + b + 1}, rng);
            q.fact = "Adding tens is easy: 30 + 20 is just 3 tens + 2 tens = 5 tens, or 50!";
            break;
        }
        default: {  // coins
            int dimes = ri(rng, 1, 4), nickels = ri(rng, 0, 2), pennies = ri(rng, 0, 4);
            int total = dimes * 10 + nickels * 5 + pennies;
            std::string text = "How many cents? " + str(dimes) + (dimes == 1 ? " dime" : " dimes");
            if (nickels) text += ", " + str(nickels) + (nickels == 1 ? " nickel" : " nickels");
            if (pennies) text += ", " + str(pennies) + (pennies == 1 ? " penny" : " pennies");
            q = intQuestion(text, total, {total + 1, total - 5, dimes + nickels + pennies}, rng, " cents");
            q.fact = "A penny is 1 cent, a nickel is 5 cents, and a dime is 10 cents!";
            break;
        }
    }
    shuffleAnswers(q, rng);
    return q;
}

// ---------------------------------------------------------------------------
// Music listening generator

Question generateListening(std::mt19937& rng) {
    Question q;
    int kind = ri(rng, 0, 4);
    auto tone = [](int midi, float delay, float dur = 0.45f) { return NoteEvent{midi, dur, Wave::Triangle, 0.4f, delay}; };
    switch (kind) {
        case 0: {  // which note is higher
            int a = ri(rng, 57, 72), gap = ri(rng, 5, 10) * (ri(rng, 0, 1) ? 1 : -1);
            q.text = "Listen! Which note is HIGHER?";
            q.sound = {tone(a, 0.f), tone(a + gap, 0.7f)};
            q.answers = {"The first note", "The second note"};
            q.correct = gap > 0 ? 1 : 0;
            q.fact = "High notes are squeaky like a mouse. Low notes are deep like a bear!";
            break;
        }
        case 1: {  // count beats
            int n = ri(rng, 2, 6);
            q.text = "Listen! How many drum beats do you hear?";
            for (int i = 0; i < n; ++i) {
                q.sound.push_back({40, 0.15f, Wave::Noise, 0.5f, i * 0.38f});
                q.sound.push_back({45, 0.15f, Wave::Triangle, 0.5f, i * 0.38f, -6});
            }
            int lo = std::max(1, n - ri(rng, 0, 3));
            for (int v = lo; v < lo + 4; ++v) q.answers.push_back(std::to_string(v));
            q.correct = n - lo;
            q.fact = "The beat is the steady pulse of music. Try tapping your foot to a song!";
            break;
        }
        case 2: {  // melody direction
            static const int major[] = {0, 2, 4, 5, 7, 9, 11, 12};
            int root = ri(rng, 57, 65), shape = ri(rng, 0, 3);
            std::vector<int> idx;
            switch (shape) {
                case 0: idx = {0, 2, 4, 5, 7}; break;
                case 1: idx = {7, 5, 4, 2, 0}; break;
                case 2: idx = {0, 2, 4, 2, 0}; break;
                default: idx = {7, 4, 2, 4, 7}; break;
            }
            for (size_t i = 0; i < idx.size(); ++i) q.sound.push_back(tone(root + major[idx[i]], i * 0.32f, 0.3f));
            q.text = "Listen! Which way does the melody move?";
            q.answers = {"Up", "Down", "Up, then down", "Down, then up"};
            q.correct = shape;
            q.fact = "A melody is a tune you can hum. Notes can walk up like stairs, or walk back down!";
            break;
        }
        case 3: {  // major or minor
            int root = ri(rng, 55, 64);
            bool major = ri(rng, 0, 1);
            int third = root + (major ? 4 : 3);
            q.sound = {tone(root, 0), tone(third, 0.35f), tone(root + 7, 0.7f),
                       tone(root, 1.15f, 0.9f), tone(third, 1.15f, 0.9f), tone(root + 7, 1.15f, 0.9f)};
            q.text = "Listen! Does this sound HAPPY or SAD?";
            q.answers = {"Happy", "Sad"};
            q.correct = major ? 0 : 1;
            q.fact = "Musicians call happy-sounding music 'major' and sad-sounding music 'minor'.";
            break;
        }
        default: {  // same or different
            static const int scale[] = {0, 2, 4, 5, 7, 9};
            int root = ri(rng, 57, 65);
            std::vector<int> mel;
            for (int i = 0; i < 4; ++i) mel.push_back(root + scale[ri(rng, 0, 5)]);
            bool same = ri(rng, 0, 1);
            std::vector<int> mel2 = mel;
            if (!same) {
                int k = ri(rng, 1, 3);
                mel2[k] += (mel2[k] > root + 4) ? -3 : 3;
            }
            for (int i = 0; i < 4; ++i) q.sound.push_back(tone(mel[i], i * 0.3f, 0.28f));
            for (int i = 0; i < 4; ++i) q.sound.push_back(tone(mel2[i], 1.6f + i * 0.3f, 0.28f));
            q.text = "Listen to two melodies. Are they the SAME or DIFFERENT?";
            q.answers = {"Same", "Different"};
            q.correct = same ? 0 : 1;
            q.fact = "Good listeners hear little changes. The more you listen, the better your ears get!";
            break;
        }
    }
    return q;
}

// ---------------------------------------------------------------------------

int QuestionBank::load(const std::string& dir) {
    int total = 0;
    for (int i = 0; i < kSubjectCount; ++i) {
        std::ifstream f(dir + "/" + subjectFile((Subject)i));
        if (!f) continue;
        std::stringstream ss;
        ss << f.rdbuf();
        byS_[i] = parseQuestions(ss.str());
        total += (int)byS_[i].size();
    }
    return total;
}

std::vector<Question> QuestionBank::buildClass(Subject s, int count, std::set<uint32_t>& seen, int difficulty,
                                               std::mt19937& rng) const {
    int generated = 0;
    if (s == Subject::Math) generated = count - 2;   // mostly generated problems
    if (s == Subject::Music) generated = count / 2;  // half listening questions
    int fromFile = count - generated;

    const auto& pool = byS_[(int)s];
    std::vector<const Question*> fresh;
    for (auto& q : pool)
        if (!seen.count(q.id)) fresh.push_back(&q);
    if ((int)fresh.size() < fromFile) {  // pool used up: start over
        for (auto& q : pool) seen.erase(q.id);
        fresh.clear();
        for (auto& q : pool) fresh.push_back(&q);
    }
    std::shuffle(fresh.begin(), fresh.end(), rng);

    std::vector<Question> out;
    for (int i = 0; i < fromFile && i < (int)fresh.size(); ++i) {
        Question q = *fresh[i];
        seen.insert(q.id);
        shuffleAnswers(q, rng);
        out.push_back(q);
    }
    while ((int)out.size() < count) {
        out.push_back(s == Subject::Music ? generateListening(rng) : generateMath(difficulty, rng));
    }
    std::shuffle(out.begin(), out.end(), rng);
    return out;
}
