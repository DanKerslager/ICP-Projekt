#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

#include <stdexcept>

#include "Music.h"

Music::Music() : engine(std::make_unique<ma_engine>())
{
    if (ma_engine_init(nullptr, engine.get()) != MA_SUCCESS)
        throw std::runtime_error("Can not open audio output device.");
}

Music::~Music()
{
    if (sound)
        ma_sound_uninit(sound.get());
    ma_engine_uninit(engine.get());
}

void Music::play(const std::string& path)
{
    stop();

    // streamed: a long song is decoded while playing, not loaded into memory first
    sound = std::make_unique<ma_sound>();
    if (ma_sound_init_from_file(engine.get(), path.c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, sound.get()) != MA_SUCCESS) {
        sound.reset();
        throw std::runtime_error("Can not load song: " + path);
    }
    ma_sound_start(sound.get());
}

void Music::stop()
{
    if (sound) {
        ma_sound_uninit(sound.get());
        sound.reset();
    }
}

double Music::position() const
{
    float seconds = 0.0f;
    if (sound)
        ma_sound_get_cursor_in_seconds(sound.get(), &seconds);
    return seconds;
}

double Music::position_at(std::chrono::steady_clock::time_point moment) const
{
    return position() - std::chrono::duration<double>(std::chrono::steady_clock::now() - moment).count();
}
