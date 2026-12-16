#include <algorithm>
#include <fstream>
#include <iostream>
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
    level.title = json.value("title", path.stem().string());
    level.song = json.at("song").get<std::string>();
    level.bpm = json.at("bpm").get<double>();
    level.offset = json.value("offset", 0.0);

    for (const nlohmann::json& note : json.at("notes")) {
        std::string name = note.at("pose").get<std::string>();
        const PoseDef* pose = nullptr; // clap
        if (name != "clap") {
            auto found = std::ranges::find(SAMPLE_POSES, name, &PoseDef::name);
            if (found == SAMPLE_POSES.end())
                throw std::runtime_error("Unknown pose '" + name + "' in level " + path.generic_string());
            pose = &*found;
        }
        double beat = note.at("beat").get<double>();
        int count = note.value("count", 1);
        double every = note.value("every", 0.5);
        for (int i = 0; i < count; ++i)
            level.notes.push_back({ level.time_at(beat + i * every), pose });
    }
    std::ranges::sort(level.notes, {}, &Note::time);
    return level;
}

std::vector<Level> load_levels(const std::filesystem::path& dir)
{
    std::vector<std::filesystem::path> paths;
    for (const auto& entry : std::filesystem::directory_iterator(dir))
        if (entry.path().extension() == ".json")
            paths.push_back(entry.path());
    std::ranges::sort(paths);

    std::vector<Level> levels;
    for (const auto& path : paths) {
        try {
            levels.push_back(load_level(path));
        }
        catch (const std::exception& e) {
            std::cerr << "Skipping level " << path.generic_string() << ": " << e.what() << '\n';
        }
    }
    return levels;
}
