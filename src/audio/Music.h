#pragma once

#include <memory>
#include <string>

// miniaudio types; the big miniaudio.h is included only in Music.cpp
struct ma_engine;
struct ma_sound;

// Plays one song file (wav, mp3, flac) on the default output device.
// Its playback position is the game clock: notes are timed against the music, not the frames.
class Music {
public:
    Music(); // opens the output device; throws std::runtime_error on failure
    ~Music();

    void play(const std::string& path); // replaces the previous song; throws when the file can not be loaded
    double position() const;            // seconds from the song start, 0 when no song
    bool finished() const;              // song played to the end

private:
    std::unique_ptr<ma_engine> engine;
    std::unique_ptr<ma_sound> sound; // null = no song
};
