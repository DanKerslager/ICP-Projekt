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
    if (sound) {
        ma_sound_uninit(sound.get());
        sound.reset();
    }

    // streamed: a long song is decoded while playing, not loaded into memory first
    auto new_sound = std::make_unique<ma_sound>();
    if (ma_sound_init_from_file(engine.get(), path.c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, new_sound.get()) != MA_SUCCESS)
        throw std::runtime_error("Can not load song: " + path);
    sound = std::move(new_sound);
    ma_sound_start(sound.get());
}

double Music::position() const
{
    float seconds = 0.0f;
    if (sound)
        ma_sound_get_cursor_in_seconds(sound.get(), &seconds);
    return seconds;
}

bool Music::finished() const
{
    return sound && ma_sound_at_end(sound.get());
}
