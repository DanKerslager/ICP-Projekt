#include <algorithm>
#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "Level.h"

Level load_level(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Can not open level: " + path.generic_string());
    nlohmann::json json = nlohmann::json::parse(file);

    Level level;
    level.song = json.at("song").get<std::string>();
    level.bpm = json.at("bpm").get<double>();
    level.offset = json.value("offset", 0.0);

    for (const nlohmann::json& note : json.at("notes")) {
        std::string name = note.at("pose").get<std::string>();
        auto pose = std::ranges::find(SAMPLE_POSES, name, &PoseDef::name);
        if (pose == SAMPLE_POSES.end())
            throw std::runtime_error("Unknown pose '" + name + "' in level " + path.generic_string());
        double beat = note.at("beat").get<double>();
        level.notes.push_back({ level.offset + beat * 60.0 / level.bpm, &*pose });
    }
    std::ranges::sort(level.notes, {}, &Note::time);
    return level;
}
