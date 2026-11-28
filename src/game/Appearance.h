#pragma once
// How a Student (or Classmate/teacher) looks, plus the Character Creator catalog.
#include "engine/Math.h"
#include <map>
#include <set>
#include <string>
#include <vector>

struct Option {
    std::string id;     // stable id stored in the save file, e.g. "hair.ponytail"
    std::string label;  // shown in the Character Creator
    int price = 0;      // 0 = free; otherwise a Locked Item costing this many Stars
};

enum class Category { Skin, HairStyle, HairColor, EyeShape, EyeColor, Blush, Lips, Sparkle, Top, TopColor,
                      Bottom, BottomColor, Shoes, ShoeColor, Accessory, Count };

struct Appearance {
    std::string name = "Sam";
    // Each value is an index into the catalog list for its Category.
    int v[(int)Category::Count] = {};
    float scale = 1.f;  // grown-ups are drawn larger

    int& operator[](Category c) { return v[(int)c]; }
    int operator[](Category c) const { return v[(int)c]; }
};

namespace Catalog {
const std::vector<Option>& options(Category c);
const char* categoryLabel(Category c);
// The palette used for color categories (skin, hair color, eye color, clothes).
Color color(Category c, int index, float time = 0.f);
bool isColorCategory(Category c);

bool isUnlocked(const Option& o, const std::set<std::string>& unlocked);
// Random look using only free / unlocked options.
Appearance randomize(const std::set<std::string>& unlocked, std::mt19937& rng);
// Find option index by id; returns fallback if not found.
int indexOf(Category c, const std::string& id, int fallback = 0);
}  // namespace Catalog

// Save-file helpers.
std::map<std::string, std::string> appearanceToFields(const Appearance& a);
Appearance appearanceFromFields(const std::map<std::string, std::string>& f);
