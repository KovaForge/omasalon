#pragma once
#include <chrono>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

// Plays the rendered sounds: one-shot sounds with their variations, and loops that go round without a gap.
// No Qt and no sound system, so that it can be tested without either. The sound thread calls render().
class Mixer {
public:
    static constexpr int Rate = 48000;

    // Reads every NAME.wav and NAME-<n>.wav (16 bit, mono, 48 kHz) in the folder. NAME-1, NAME-2 and so on
    // are the variations of one sound. Returns the number of files that it took.
    int load(const std::string &folder);

    void play(const std::string &name, float gain = 1);  // once, never the same variation twice in a row
    void loop(const std::string &name, float gain = 1);  // goes on until stop(); again only sets the loudness
    void stop(const std::string &name);                  // fades a loop out
    void stopAll(bool butVoice = false);                 // a sentence may go on as its visitor leaves
    // A spoken sentence, 48 kHz mono. It takes the place of the one before: never two voices at once.
    void say(std::vector<int16_t> sentence);
    void setMuted(bool muted);
    void duck(bool on); // everything but the voice to a fifth, while somebody is listened to

    void render(int16_t *out, size_t frames);
    bool idle() const; // nothing is playing

    const std::map<std::string, std::vector<std::vector<int16_t>>> &sounds() const { return sounds_; }
    struct Playing { std::string name; size_t variation; bool looping; float gain; };
    std::vector<Playing> playing() const; // for the tests

private:
    struct Voice {
        const std::vector<int16_t> *samples;
        std::string name;
        size_t variation, at = 0;
        float gain, now, fade = 0; // `now` moves towards `gain`, so that a change does not click
        bool looping;
        std::chrono::steady_clock::time_point heard; // when it was asked for, or last sent to the speakers
    };
    std::map<std::string, std::vector<std::vector<int16_t>>> sounds_; // not changed after load()
    std::map<std::string, size_t> last_;
    std::vector<int16_t> sentence_; // what say() was given, while it is heard
    std::vector<Voice> voices_;
    mutable std::mutex lock_;
    uint32_t dice_ = 2463534242u;
    bool muted_ = false;
    float ducked_ = 1, duckTo_ = 1;
};
