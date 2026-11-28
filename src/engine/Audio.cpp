#include "engine/Audio.h"
#include <algorithm>
#include <cmath>
#include <random>

float Audio::midiToHz(float midi) { return 440.f * std::pow(2.f, (midi - 69.f) / 12.f); }

bool Audio::init() {
    SDL_AudioSpec spec{SDL_AUDIO_F32, 1, kRate};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &Audio::callback, this);
    if (!stream_) {
        SDL_Log("Audio unavailable: %s", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(stream_);
    return true;
}

void Audio::shutdown() {
    if (stream_) SDL_DestroyAudioStream(stream_);
    stream_ = nullptr;
}

void SDLCALL Audio::callback(void* user, SDL_AudioStream* stream, int additional, int) {
    auto* self = static_cast<Audio*>(user);
    int frames = additional / (int)sizeof(float);
    if (frames <= 0) return;
    if ((int)self->scratch_.size() < frames) self->scratch_.resize(frames);
    self->render(self->scratch_.data(), frames);
    SDL_PutAudioStreamData(stream, self->scratch_.data(), frames * (int)sizeof(float));
}

void Audio::addVoice(const NoteEvent& n, bool music, int extraDelaySamples) {
    Voice v;
    v.freq = midiToHz((float)n.midi);
    v.freqEnd = midiToHz(n.midi + n.slide);
    v.vol = n.volume;
    v.wave = n.wave;
    v.startSample = (int)(n.delay * kRate) + extraDelaySamples;
    v.length = std::max(1, (int)(n.duration * kRate));
    v.music = music;
    v.noise = 12345u + (uint32_t)voices_.size() * 7919u;
    if (voices_.size() < 96) voices_.push_back(v);
}

void Audio::note(const NoteEvent& n) {
    std::lock_guard<std::mutex> lock(mutex_);
    addVoice(n, false);
}

void Audio::render(float* out, int frames) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (int i = 0; i < frames; ++i) out[i] = 0.f;

    // Music sequencer: schedule notes as steps come due.
    if (music_ != Music::None && samplesPerStep_ > 0) {
        double remaining = frames;
        double pos = 0;
        while (stepClock_ <= remaining) {
            pos = stepClock_;
            for (const Step& s : track_.pattern[stepIndex_]) {
                NoteEvent n{s.midi, (float)(s.lenSteps * samplesPerStep_ / kRate) * 0.95f, s.wave, s.vol};
                addVoice(n, true, (int)pos);
            }
            stepIndex_ = (stepIndex_ + 1) % track_.steps;
            stepClock_ += samplesPerStep_;
        }
        stepClock_ -= remaining;
    }

    for (Voice& v : voices_) {
        for (int i = 0; i < frames; ++i) {
            if (v.startSample > 0) { --v.startSample; continue; }
            if (v.age >= v.length) break;
            float t = (float)v.age / v.length;
            float freq = v.freq + (v.freqEnd - v.freq) * t;
            v.phase += freq / kRate;
            v.phase -= std::floor(v.phase);
            float p = (float)v.phase, s = 0;
            switch (v.wave) {
                case Wave::Sine: s = std::sin(p * 2 * 3.14159265f); break;
                case Wave::Square: s = p < 0.5f ? 0.6f : -0.6f; break;
                case Wave::Triangle: s = 4.f * std::abs(p - 0.5f) - 1.f; break;
                case Wave::Saw: s = (2.f * p - 1.f) * 0.6f; break;
                case Wave::Noise:
                    v.noise ^= v.noise << 13; v.noise ^= v.noise >> 17; v.noise ^= v.noise << 5;
                    s = (v.noise / 4294967295.f) * 2.f - 1.f;
                    break;
            }
            float attack = std::min(1.f, v.age / (0.006f * kRate));
            float release = std::pow(1.f - t, 1.6f);
            out[i] += s * v.vol * attack * release;
            ++v.age;
        }
    }
    std::erase_if(voices_, [](const Voice& v) { return v.startSample <= 0 && v.age >= v.length; });

    float gain = muted_ ? 0.f : 0.8f;
    for (int i = 0; i < frames; ++i) out[i] = std::tanh(out[i] * gain);
}

void Audio::play(Sfx s) {
    auto n = [this](int midi, float dur, Wave w, float vol, float delay = 0, float slide = 0) {
        note({midi, dur, w, vol, delay, slide});
    };
    switch (s) {
        case Sfx::Click: n(84, 0.05f, Wave::Square, 0.12f); break;
        case Sfx::Hover: n(96, 0.03f, Wave::Sine, 0.05f); break;
        case Sfx::Correct: n(72, 0.12f, Wave::Triangle, 0.35f); n(76, 0.12f, Wave::Triangle, 0.35f, 0.09f); n(79, 0.25f, Wave::Triangle, 0.35f, 0.18f); break;
        case Sfx::Wrong: n(55, 0.18f, Wave::Square, 0.15f); n(52, 0.3f, Wave::Square, 0.15f, 0.15f); break;
        case Sfx::Star: n(88, 0.1f, Wave::Sine, 0.3f); n(91, 0.1f, Wave::Sine, 0.3f, 0.07f); n(96, 0.35f, Wave::Sine, 0.3f, 0.14f); break;
        case Sfx::Pop: n(70, 0.08f, Wave::Sine, 0.4f, 0, 12); break;
        case Sfx::Whoosh: n(60, 0.25f, Wave::Noise, 0.12f); break;
        case Sfx::Bump: n(45, 0.15f, Wave::Triangle, 0.5f, 0, -8); break;
        case Sfx::Whistle: n(91, 0.18f, Wave::Sine, 0.3f); n(91, 0.4f, Wave::Sine, 0.3f, 0.22f, 2); break;
        case Sfx::Bell:
            for (int k = 0; k < 4; ++k) { n(84, 0.6f, Wave::Sine, 0.25f, k * 0.25f); n(96, 0.4f, Wave::Sine, 0.08f, k * 0.25f); }
            break;
        case Sfx::Throw: n(70, 0.15f, Wave::Noise, 0.1f); n(60, 0.12f, Wave::Sine, 0.2f, 0, 12); break;
        case Sfx::Hit: n(40, 0.2f, Wave::Noise, 0.35f); n(50, 0.15f, Wave::Triangle, 0.4f, 0, -10); break;
        case Sfx::Giggle:
            for (int k = 0; k < 4; ++k) n(86 - (k % 2) * 3, 0.07f, Wave::Triangle, 0.18f, k * 0.09f, 1);
            break;
        case Sfx::Pickup: n(81, 0.07f, Wave::Square, 0.15f); n(88, 0.15f, Wave::Square, 0.15f, 0.06f); break;
        case Sfx::Unlock: n(72, 0.1f, Wave::Triangle, 0.3f); n(79, 0.1f, Wave::Triangle, 0.3f, 0.1f); n(84, 0.1f, Wave::Triangle, 0.3f, 0.2f); n(91, 0.4f, Wave::Triangle, 0.3f, 0.3f); break;
        case Sfx::Tick: n(100, 0.02f, Wave::Square, 0.06f); break;
        case Sfx::Slide: n(60, 0.35f, Wave::Sine, 0.2f, 0, 10); break;
        case Sfx::Heart: n(79, 0.1f, Wave::Sine, 0.3f); n(84, 0.25f, Wave::Sine, 0.3f, 0.1f); break;
        case Sfx::Buzz: for (int k = 0; k < 3; ++k) n(38, 0.12f, Wave::Saw, 0.15f, k * 0.18f); break;
    }
}

// --- Background music -------------------------------------------------------

Audio::Track Audio::buildTrack(Music m) const {
    struct Style { float bpm; int root; std::vector<int> prog; Wave lead; float leadVol; float bassVol; bool drums; };
    // Chords are scale degrees (0=I ... 5=vi) in a major key.
    Style st{};
    switch (m) {
        case Music::Title: st = {112, 60, {0, 4, 5, 3}, Wave::Triangle, 0.12f, 0.13f, true}; break;
        case Music::Classroom: st = {84, 65, {0, 5, 3, 4}, Wave::Sine, 0.06f, 0.08f, false}; break;
        case Music::Hallway: st = {148, 67, {0, 3, 4, 0}, Wave::Square, 0.05f, 0.12f, true}; break;
        case Music::Playground: st = {128, 62, {0, 3, 0, 4}, Wave::Triangle, 0.11f, 0.13f, true}; break;
        case Music::Cafeteria: st = {100, 63, {0, 5, 1, 4}, Wave::Triangle, 0.08f, 0.11f, false}; break;
        case Music::Report: st = {96, 60, {3, 4, 0, 0}, Wave::Triangle, 0.1f, 0.12f, false}; break;
        default: break;
    }
    static const int major[] = {0, 2, 4, 5, 7, 9, 11};
    auto degreeToMidi = [&](int deg) {
        int oct = (deg >= 0) ? deg / 7 : -((-deg + 6) / 7);
        int idx = ((deg % 7) + 7) % 7;
        return st.root + oct * 12 + major[idx];
    };

    Track t;
    t.bpm = st.bpm;
    t.steps = 64;
    t.pattern.assign(t.steps, {});
    std::mt19937 rng((unsigned)m * 977u + 13u);
    int prevDeg = 0;
    for (int bar = 0; bar < 4; ++bar) {
        int chord = st.prog[bar];
        int base = bar * 16;
        // Bass on beats 1 and 3.
        t.pattern[base].push_back({degreeToMidi(chord) - 24, 4, Wave::Triangle, st.bassVol});
        t.pattern[base + 8].push_back({degreeToMidi(chord + 4) - 24, 4, Wave::Triangle, st.bassVol});
        // Soft chord pad.
        for (int k : {0, 2, 4}) t.pattern[base].push_back({degreeToMidi(chord + k) - 12, 14, Wave::Sine, st.leadVol * 0.35f});
        // Melody: chord tones and neighbours, steady eighth-note rhythm with rests.
        for (int s = 0; s < 16; s += 2) {
            if (std::uniform_int_distribution<int>(0, 9)(rng) < 3 && s != 0) continue;
            int choices[] = {chord, chord + 2, chord + 4, chord + 7, prevDeg + 1, prevDeg - 1};
            int deg = choices[std::uniform_int_distribution<int>(0, 5)(rng)];
            deg = std::clamp(deg, -2, 9);
            prevDeg = deg;
            int len = (s % 4 == 0 && std::uniform_int_distribution<int>(0, 1)(rng)) ? 4 : 2;
            t.pattern[base + s].push_back({degreeToMidi(deg), len, st.lead, st.leadVol});
        }
        if (st.drums) {
            for (int s = 0; s < 16; s += 4) t.pattern[base + s].push_back({36, 1, Wave::Noise, s % 8 == 0 ? 0.05f : 0.03f});
        }
    }
    return t;
}

void Audio::playMusic(Music m) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (m == music_) return;
    music_ = m;
    std::erase_if(voices_, [](const Voice& v) { return v.music; });
    if (m == Music::None) return;
    track_ = buildTrack(m);
    samplesPerStep_ = kRate * 60.0 / track_.bpm / 4.0;
    stepClock_ = 0;
    stepIndex_ = 0;
}
