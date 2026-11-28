#include "game/Appearance.h"
#include <cmath>

namespace {
struct Entry { Option opt; Color color; };
using List = std::vector<Entry>;

const List& entries(Category c) {
    static const std::map<Category, List> all = [] {
        std::map<Category, List> m;
        Color none{0, 0, 0, 0};
        m[Category::Skin] = {
            {{"skin.1", "Porcelain"}, Color::hex(0xFCE3D3)}, {{"skin.2", "Peach"}, Color::hex(0xF6CFB0)},
            {{"skin.3", "Sand"}, Color::hex(0xE8B48F)},      {{"skin.4", "Honey"}, Color::hex(0xD49A6A)},
            {{"skin.5", "Caramel"}, Color::hex(0xB87A4B)},   {{"skin.6", "Bronze"}, Color::hex(0x9A6038)},
            {{"skin.7", "Cocoa"}, Color::hex(0x7A4627)},     {{"skin.8", "Espresso"}, Color::hex(0x5A321C)},
        };
        m[Category::HairStyle] = {
            {{"hair.short", "Short"}, none},   {{"hair.bob", "Bob"}, none},
            {{"hair.long", "Long"}, none},     {{"hair.ponytail", "Ponytail"}, none},
            {{"hair.curly", "Curly"}, none},   {{"hair.braids", "Braids"}, none},
            {{"hair.spacebuns", "Space Buns", 20}, none}, {{"hair.mohawk", "Mohawk", 20}, none},
        };
        m[Category::HairColor] = {
            {{"haircolor.black", "Black"}, Color::hex(0x1E1A1D)},      {{"haircolor.darkbrown", "Dark Brown"}, Color::hex(0x3B2418)},
            {{"haircolor.brown", "Brown"}, Color::hex(0x6B4226)},       {{"haircolor.auburn", "Auburn"}, Color::hex(0x8E3B1F)},
            {{"haircolor.red", "Red"}, Color::hex(0xC0522B)},           {{"haircolor.strawberry", "Strawberry"}, Color::hex(0xD9895B)},
            {{"haircolor.blonde", "Blonde"}, Color::hex(0xE8C873)},     {{"haircolor.platinum", "Platinum"}, Color::hex(0xF1E6C8)},
            {{"haircolor.pink", "Pink", 15}, Color::hex(0xFF8FC8)},     {{"haircolor.blue", "Blue", 15}, Color::hex(0x5BA8FF)},
            {{"haircolor.rainbow", "Rainbow", 35}, Color::hex(0xFF6B6B)},
        };
        m[Category::EyeShape] = {
            {{"eyes.round", "Round"}, none}, {{"eyes.almond", "Almond"}, none},
            {{"eyes.happy", "Smiley"}, none}, {{"eyes.wide", "Wide"}, none},
            {{"eyes.sparkle", "Sparkle", 20}, none},
        };
        m[Category::EyeColor] = {
            {{"eyecolor.brown", "Brown"}, Color::hex(0x6B3F1F)}, {{"eyecolor.dark", "Dark Brown"}, Color::hex(0x2E1B10)},
            {{"eyecolor.hazel", "Hazel"}, Color::hex(0x8A7A35)}, {{"eyecolor.green", "Green"}, Color::hex(0x3E8E4E)},
            {{"eyecolor.blue", "Blue"}, Color::hex(0x3C7DD9)},   {{"eyecolor.gray", "Gray"}, Color::hex(0x7D8A96)},
        };
        m[Category::Blush] = {
            {{"blush.none", "None"}, none}, {{"blush.pink", "Pink"}, Color::hex(0xFF8FA3, 0.45f)},
            {{"blush.peach", "Peach"}, Color::hex(0xFFA07A, 0.45f)},
        };
        m[Category::Lips] = {
            {{"lips.none", "Natural"}, none},        {{"lips.pink", "Pink"}, Color::hex(0xE86A92)},
            {{"lips.berry", "Berry"}, Color::hex(0xA8325E)}, {{"lips.coral", "Coral"}, Color::hex(0xF27B62)},
        };
        m[Category::Sparkle] = {
            {{"sparkle.none", "None"}, none},
            {{"sparkle.glitter", "Glitter Shadow", 25}, Color::hex(0xC9A0FF)},
            {{"sparkle.gems", "Face Gems", 25}, Color::hex(0x7FE7FF)},
        };
        m[Category::Top] = {
            {{"top.tshirt", "T-shirt"}, none},   {{"top.hoodie", "Hoodie"}, none},
            {{"top.sweater", "Sweater"}, none},  {{"top.dress", "Dress"}, none},
            {{"top.buttonup", "Button-up"}, none},
            {{"top.starhoodie", "Star Hoodie", 30}, none}, {{"top.sequin", "Sequin Top", 30}, none},
        };
        List clothes = {
            {{"c.red", "Red"}, Color::hex(0xE5484D)},     {{"c.orange", "Orange"}, Color::hex(0xF5913E)},
            {{"c.yellow", "Yellow"}, Color::hex(0xF7D154)}, {{"c.green", "Green"}, Color::hex(0x5BBE6A)},
            {{"c.teal", "Teal"}, Color::hex(0x35B5A8)},   {{"c.sky", "Sky"}, Color::hex(0x6CC4F2)},
            {{"c.blue", "Blue"}, Color::hex(0x3F6FD8)},   {{"c.denim", "Denim"}, Color::hex(0x4A6A9C)},
            {{"c.purple", "Purple"}, Color::hex(0x9B6BDB)}, {{"c.pink", "Pink"}, Color::hex(0xF486B8)},
            {{"c.white", "White"}, Color::hex(0xF4F1EA)}, {{"c.black", "Black"}, Color::hex(0x2E2B33)},
        };
        m[Category::TopColor] = clothes;
        m[Category::BottomColor] = clothes;
        m[Category::ShoeColor] = clothes;
        m[Category::Bottom] = {
            {{"bottom.jeans", "Jeans"}, none},   {{"bottom.skirt", "Skirt"}, none},
            {{"bottom.shorts", "Shorts"}, none}, {{"bottom.leggings", "Leggings"}, none},
            {{"bottom.rainbowskirt", "Rainbow Skirt", 30}, none},
        };
        m[Category::Shoes] = {
            {{"shoes.sneakers", "Sneakers"}, none}, {{"shoes.boots", "Boots"}, none},
            {{"shoes.flats", "Flats"}, none},       {{"shoes.sandals", "Sandals"}, none},
            {{"shoes.lightup", "Light-up Sneakers", 30}, none},
        };
        m[Category::Accessory] = {
            {{"acc.none", "None"}, none},          {{"acc.glasses", "Glasses"}, none},
            {{"acc.headband", "Headband"}, none},  {{"acc.catears", "Cat Ears", 20}, none},
            {{"acc.crown", "Crown", 40}, none},    {{"acc.backpack", "Backpack", 20}, none},
        };
        return m;
    }();
    return all.at(c);
}

const char* kKeys[] = {"skin", "hairstyle", "haircolor", "eyeshape", "eyecolor", "blush", "lips", "sparkle",
                       "top", "topcolor", "bottom", "bottomcolor", "shoes", "shoecolor", "accessory"};

Color hsv(float h, float s, float v) {
    h = std::fmod(h, 1.f) * 6.f;
    int i = (int)h;
    float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    switch (i) {
        case 0: return {v, t, p};
        case 1: return {q, v, p};
        case 2: return {p, v, t};
        case 3: return {p, q, v};
        case 4: return {t, p, v};
        default: return {v, p, q};
    }
}
}  // namespace

namespace Catalog {

const std::vector<Option>& options(Category c) {
    static std::map<Category, std::vector<Option>> cache;
    auto it = cache.find(c);
    if (it != cache.end()) return it->second;
    std::vector<Option> out;
    for (auto& e : entries(c)) out.push_back(e.opt);
    return cache[c] = out;
}

const char* categoryLabel(Category c) {
    static const char* labels[] = {"Skin",   "Hair",      "Hair Color", "Eyes",   "Eye Color",
                                   "Blush",  "Lips",      "Sparkle",    "Top",    "Top Color",
                                   "Bottom", "Bottom Color", "Shoes",   "Shoe Color", "Extras"};
    return labels[(int)c];
}

bool isColorCategory(Category c) {
    switch (c) {
        case Category::Skin: case Category::HairColor: case Category::EyeColor: case Category::Blush:
        case Category::Lips: case Category::TopColor: case Category::BottomColor: case Category::ShoeColor:
            return true;
        default: return false;
    }
}

Color color(Category c, int index, float time) {
    const List& l = entries(c);
    if (index < 0 || index >= (int)l.size()) index = 0;
    if (c == Category::HairColor && l[index].opt.id == "haircolor.rainbow") return hsv(time * 0.15f, 0.55f, 1.f);
    return l[index].color;
}

bool isUnlocked(const Option& o, const std::set<std::string>& unlocked) {
    return o.price == 0 || unlocked.count(o.id) > 0;
}

int indexOf(Category c, const std::string& id, int fallback) {
    const auto& opts = options(c);
    for (size_t i = 0; i < opts.size(); ++i)
        if (opts[i].id == id) return (int)i;
    return fallback;
}

Appearance randomize(const std::set<std::string>& unlocked, std::mt19937& rng) {
    Appearance a;
    for (int ci = 0; ci < (int)Category::Count; ++ci) {
        Category c = (Category)ci;
        std::vector<int> allowed;
        const auto& opts = options(c);
        for (size_t i = 0; i < opts.size(); ++i)
            if (isUnlocked(opts[i], unlocked)) allowed.push_back((int)i);
        // Keep makeup subtle in random looks: "none" is twice as likely.
        if (c == Category::Blush || c == Category::Lips || c == Category::Sparkle) allowed.push_back(0);
        a[c] = allowed[std::uniform_int_distribution<int>(0, (int)allowed.size() - 1)(rng)];
    }
    return a;
}
}  // namespace Catalog

std::map<std::string, std::string> appearanceToFields(const Appearance& a) {
    std::map<std::string, std::string> f;
    f["look.name"] = a.name;
    for (int ci = 0; ci < (int)Category::Count; ++ci) {
        const auto& opts = Catalog::options((Category)ci);
        int idx = std::clamp(a.v[ci], 0, (int)opts.size() - 1);
        f[std::string("look.") + kKeys[ci]] = opts[idx].id;
    }
    return f;
}

Appearance appearanceFromFields(const std::map<std::string, std::string>& f) {
    Appearance a;
    auto it = f.find("look.name");
    if (it != f.end() && !it->second.empty()) a.name = it->second;
    for (int ci = 0; ci < (int)Category::Count; ++ci) {
        auto k = f.find(std::string("look.") + kKeys[ci]);
        if (k != f.end()) a.v[ci] = Catalog::indexOf((Category)ci, k->second, 0);
    }
    return a;
}
