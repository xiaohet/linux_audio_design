#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>

struct SoundPreset {
    std::array<float, 7> eqGainsDb{};
    float thresholdDb = -18;
    float ratio = 1;
    float attackMs = 10;
    float releaseMs = 100;
    float makeupDb = 0;
    void validate() const;
};

// Presets always live in the project's data/presets, independently of WAV settings.
class PresetStore {
public:
    explicit PresetStore(std::filesystem::path directory);
    void save(const std::string& name, const SoundPreset& preset) const;
    SoundPreset load(const std::string& name) const;
    std::vector<std::string> names() const;
private:
    std::filesystem::path path_for(const std::string& name) const;
    SoundPreset read(const std::filesystem::path& path, std::string& name) const;
    std::filesystem::path directory_;
};
