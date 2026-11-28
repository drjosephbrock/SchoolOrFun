#pragma once
// Tiny procedural synthesizer: every sound in the game is generated in code.
// Recorded sounds can be added later under assets/sounds/.
#include <SDL3/SDL.h>
#include <mutex>
#include <vector>

enum class Wave { Sine, Square, Triangle, Saw, Noise };

enum class Sfx {
    Click, Hover, Correct, Wrong, Star, Pop, Whoosh, Bump, Whistle, Bell, Throw, Hit,
    Giggle, Pickup, Unlock, Tick, Slide, Heart, Buzz
};

enum class Music { None, Title, Classroom, Hallway, Playground, Cafeteria, Report };

struct NoteEvent {
    int midi = 60;
    float duration = 0.3f;
    Wave wave = Wave::Triangle;
    float volume = 0.3f;
    float delay = 0.f;      // seconds from now
    float slide = 0.f;      // semitones of pitch change over the note
};

class Audio {
public:
    bool init();
    void shutdown();

    void play(Sfx s);
    void note(const NoteEvent& n);
    void playMusic(Music m);

    void setMuted(bool m) { muted_ = m; }
    bool muted() const { return muted_; }
    void toggleMute() { muted_ = !muted_; }

    static float midiToHz(float midi);

private:
    struct Voice {
        double phase = 0;
        float freq = 440, freqEnd = 440;
        float vol = 0.3f;
        Wave wave = Wave::Sine;
        int startSample = 0;    // samples to wait before starting
        int length = 0;         // total samples including release
        int age = 0;
        uint32_t noise = 22222;
        bool music = false;
    };
    struct Step { int midi; int lenSteps; Wave wave; float vol; };
    struct Track {
        float bpm = 110;
        int steps = 32;  // 16th-note steps in the loop
        std::vector<std::vector<Step>> pattern;  // per step
    };

    static void SDLCALL callback(void* user, SDL_AudioStream* stream, int additional, int total);
    void render(float* out, int frames);
    void addVoice(const NoteEvent& n, bool music, int extraDelaySamples = 0);
    Track buildTrack(Music m) const;

    SDL_AudioStream* stream_ = nullptr;
    std::mutex mutex_;
    std::vector<Voice> voices_;
    std::vector<float> scratch_;
    Track track_;
    Music music_ = Music::None;
    double samplesPerStep_ = 0, stepClock_ = 0;
    int stepIndex_ = 0;
    bool muted_ = false;
    static constexpr int kRate = 44100;
};
