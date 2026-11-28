#pragma once
// The six Classmates and the four teachers.
#include "game/Appearance.h"
#include "game/Questions.h"
#include <array>
#include <string>
#include <vector>

enum class Trait { Sporty, Bookish, Artsy, Funny, Shy, Musical };

enum ClassmateId { Maya = 0, Theo, Priya, Jayden, Sofia, Leo, kClassmateCount };

struct Classmate {
    std::string name;
    Trait trait;
    std::string traitLabel;
    Appearance look;
};

struct Reply {
    std::string text;
    int points;            // Friendship points gained
    std::string response;  // what the Classmate says back
};

struct Chat {
    std::string line;
    std::array<Reply, 3> replies;
};

struct Teacher {
    std::string name;
    Appearance look;
};

namespace Cast {
const Classmate& classmate(int id);
const Teacher& teacher(Subject s);
// Lunch chats for a Classmate; the game rotates through them by Day Number.
const std::vector<Chat>& chats(int id);
}  // namespace Cast

// Friendship is stored as points: 100 points = 1 heart, max 5 hearts.
constexpr int kPointsPerHeart = 100;
constexpr int kMaxFriendship = 500;
inline int heartsFor(int points) { return std::clamp(points, 0, kMaxFriendship) / kPointsPerHeart; }
