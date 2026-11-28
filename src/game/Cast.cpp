#include "game/Cast.h"

namespace {
// Order: skin, hairStyle, hairColor, eyeShape, eyeColor, blush, lips, sparkle,
//        top, topColor, bottom, bottomColor, shoes, shoeColor, accessory
Appearance look(const std::string& name, std::array<int, 15> v, float scale = 1.f) {
    Appearance a;
    a.name = name;
    for (int i = 0; i < 15; ++i) a.v[i] = v[i];
    a.scale = scale;
    return a;
}
}  // namespace

namespace Cast {

const Classmate& classmate(int id) {
    static const std::array<Classmate, kClassmateCount> all = {{
        {"Maya", Trait::Sporty, "Sporty", look("Maya", {5, 3, 0, 1, 1, 0, 0, 0, 0, 0, 2, 6, 0, 10, 2})},
        {"Theo", Trait::Bookish, "Bookish", look("Theo", {1, 0, 2, 0, 4, 0, 0, 0, 4, 5, 0, 7, 0, 11, 1})},
        {"Priya", Trait::Artsy, "Artsy", look("Priya", {4, 2, 0, 1, 0, 2, 0, 0, 2, 2, 1, 8, 2, 9, 0})},
        {"Jayden", Trait::Funny, "Funny", look("Jayden", {7, 4, 0, 2, 1, 0, 0, 0, 1, 1, 0, 7, 0, 0, 0})},
        {"Sofia", Trait::Shy, "Shy", look("Sofia", {2, 5, 4, 0, 3, 1, 0, 0, 3, 4, 0, 4, 2, 10, 2})},
        {"Leo", Trait::Musical, "Musical", look("Leo", {3, 1, 1, 3, 2, 0, 0, 0, 0, 11, 0, 7, 1, 11, 0})},
    }};
    return all[std::clamp(id, 0, kClassmateCount - 1)];
}

const Teacher& teacher(Subject s) {
    static const std::array<Teacher, kSubjectCount> all = {{
        {"Ms. Harmon", look("Ms. Harmon", {1, 2, 3, 1, 3, 0, 2, 0, 3, 8, 0, 11, 2, 11, 0}, 1.25f)},
        {"Mr. Patel", look("Mr. Patel", {4, 0, 0, 0, 1, 0, 0, 0, 4, 6, 0, 11, 1, 11, 1}, 1.25f)},
        {"Dr. Okafor", look("Dr. Okafor", {7, 0, 0, 3, 1, 0, 0, 0, 4, 10, 0, 4, 0, 4, 1}, 1.25f)},
        {"Mrs. Lin", look("Mrs. Lin", {0, 1, 0, 1, 1, 0, 1, 0, 2, 3, 1, 11, 2, 11, 0}, 1.25f)},
    }};
    return all[(int)s];
}

const std::vector<Chat>& chats(int id) {
    static const std::array<std::vector<Chat>, kClassmateCount> all = {{
        // Maya - sporty
        {{
            {"I ran the whole track at practice without stopping! My legs are jelly now.",
             {{{"That's amazing! How long did it take you?", 50, "Almost twelve minutes! Next time I want to beat ten."},
               {"Cool.", 20, "Yeah! ...Anyway, want some of my orange slices?"},
               {"I'd rather sit on the couch.", 5, "Ha! Fair. Couches ARE pretty great."}}}},
            {"Our team lost the soccer game 3 to 2. I almost scored at the very end...",
             {{{"Almost scoring is still awesome. You'll get the next one!", 50, "Thanks. Yeah... next time that ball is going IN."},
               {"Losing happens.", 20, "I know. Still stings a little."},
               {"Soccer is kind of boring to watch.", 5, "Wow. Okay. I'll pretend I didn't hear that."}}}},
            {"If you could be amazing at any sport, which one would you pick?",
             {{{"Gymnastics - flips look like flying!", 50, "YES. I can do a cartwheel. Wanna learn at recess?"},
               {"Maybe swimming?", 20, "Swimming's good! Very splashy."},
               {"I don't really like sports.", 10, "That's okay. Not everybody does. More dodgeballs for me!"}}}},
        }},
        // Theo - bookish
        {{
            {"Did you know octopuses have three hearts? I read it last night.",
             {{{"Whoa, three?! What does each one do?", 50, "Two pump blood to the gills, one to the body. Isn't that wild?"},
               {"Huh, neat.", 20, "Yeah. I have a lot of octopus facts if you ever want them."},
               {"You read too much.", 5, "...Is that possible? I don't think that's possible."}}}},
            {"I'm reading a book about a kid who finds a door to another world in a library.",
             {{{"That sounds awesome! Can I borrow it when you're done?", 50, "Definitely! I'll even give you my bookmark."},
               {"Is it any good?", 20, "So far it's great. Chapter twelve was a big surprise."},
               {"I'd rather watch the movie.", 10, "The movie's not out yet. The book wins!"}}}},
            {"What's the best book you've ever read?",
             {{{"I'm still looking. What would you recommend?", 50, "Oh, I have a LIST. I'll write it down for you!"},
               {"Probably something from last year.", 20, "Good books stick with you. I hope you find another."},
               {"Books are boring.", 5, "Maybe you just haven't met the right one yet."}}}},
        }},
        // Priya - artsy
        {{
            {"I'm drawing a comic about a cat who's secretly a detective. Wanna see?",
             {{{"Yes! What's the cat's name?", 50, "Inspector Whiskers! He solves mysteries with his nose."},
               {"Sure, maybe later.", 20, "Okay! It's in my sketchbook whenever you want."},
               {"Cats can't be detectives.", 5, "That's why it's called IMAGINATION."}}}},
            {"I mixed blue and yellow paint today and got the prettiest green.",
             {{{"Color mixing is like magic! What else have you made?", 50, "Red and white makes pink! And a tiny bit of black makes it moody."},
               {"Green's a nice color.", 20, "Right? It's the color of leaves and frogs."},
               {"My favorite color isn't green.", 10, "That's okay. What is it? I'll mix it for you."}}}},
            {"If you could paint anything on the school wall, what would it be?",
             {{{"A giant galaxy with planets and a rocket!", 50, "OOH. With glow-in-the-dark stars! Let's ask the principal."},
               {"Maybe some flowers.", 20, "Flowers would brighten up the hallway for sure."},
               {"I'd leave it blank.", 5, "Blank walls are so sad, though!"}}}},
        }},
        // Jayden - funny
        {{
            {"Why did the math book look sad? It had too many problems! Ha!",
             {{{"Hahaha! Okay, that was good. Got another?", 50, "Why can't a bicycle stand up? It's TWO tired!"},
               {"Heh. Cute.", 20, "Tough crowd. I'll get you next time."},
               {"I've heard that one before.", 10, "Classic jokes are classic for a reason!"}}}},
            {"I tried to juggle three oranges this morning. Now there's orange juice on the ceiling.",
             {{{"Oh no! How did it even GET on the ceiling?", 50, "I believed in myself too much. Way too much."},
               {"That sounds messy.", 20, "Very messy. My mom wasn't laughing."},
               {"That's kind of silly.", 10, "Silly is my middle name. Actually it's Marcus."}}}},
            {"Sometimes I'm goofy in class 'cause I get nervous when it's quiet.",
             {{{"That makes sense. Being funny is cool, but you're cool when you're quiet too.", 50, "...Thanks. That's actually really nice."},
               {"Oh, I didn't know that.", 20, "Yeah. Most people don't."},
               {"It IS kind of distracting.", 10, "Yeah... I'll try to tone it down a little."}}}},
        }},
        // Sofia - shy
        {{
            {"Um... hi. Is this seat okay? I like your shoes.",
             {{{"Of course! Thanks - I like your braids!", 50, "Oh! Thanks... my grandma taught me how to do them."},
               {"Sure, sit wherever.", 20, "Okay. Thanks."},
               {"I was saving it, but fine.", 5, "Oh... sorry."}}}},
            {"I have a pet turtle named Pebble. He's really slow but really nice.",
             {{{"Pebble is the best turtle name ever! What does he eat?", 50, "Lettuce and strawberries! He does a little happy face."},
               {"Turtles are cool.", 20, "He's very cool. He has a tiny castle."},
               {"Turtles seem boring.", 5, "He's... not boring to me."}}}},
            {"I wrote a poem, but I've never shown anyone...",
             {{{"I'd love to hear it, if you want. No pressure!", 50, "Maybe tomorrow. It's nice that you asked, though."},
               {"Poems are nice.", 20, "Yeah. Maybe I'll show someone someday."},
               {"You should just show everyone.", 10, "That's... kind of scary."}}}},
        }},
        // Leo - musical
        {{
            {"I've been learning a song on guitar. My fingertips hurt, but it's worth it!",
             {{{"That's so cool! What song is it?", 50, "It's a secret... but I'll play it for you at recess sometime."},
               {"Ouch, sore fingers.", 20, "They get tougher! That's what my teacher says."},
               {"I don't really like guitar music.", 10, "I'll find a song you DO like. Challenge accepted."}}}},
            {"Hey, did you know the drum is one of the oldest instruments ever?",
             {{{"No way! How old?", 50, "Thousands and thousands of years! People made them from wood and animal skin."},
               {"Makes sense, they're simple.", 20, "Simple, but SO fun to play loud."},
               {"Drums are just noise.", 5, "Organized noise! That's called rhythm."}}}},
            {"If you were in a band, what would you play?",
             {{{"Keyboard! Then we could jam together.", 50, "Deal! We'll call our band... The Lunch Trays!"},
               {"Maybe the tambourine.", 20, "Tambourine is underrated, honestly."},
               {"I'd just be the manager.", 10, "Ha, someone's gotta run the merch table."}}}},
        }},
    }};
    return all[std::clamp(id, 0, kClassmateCount - 1)];
}
}  // namespace Cast
