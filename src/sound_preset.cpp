#include "sound_preset.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <stdexcept>

void SoundPreset::validate() const {
    const auto range = [](float value, float minimum, float maximum) {
        if(!std::isfinite(value) || value < minimum || value > maximum)
            throw std::runtime_error("Preset contains an invalid EQ or compressor value");
    };
    for(float gain : eqGainsDb) range(gain,-18,18);
    range(thresholdDb,-60,0); range(ratio,1,20); range(attackMs,0.1f,200);
    range(releaseMs,10,2000); range(makeupDb,0,24);
}

PresetStore::PresetStore(std::filesystem::path directory) : directory_(std::move(directory)) {}

std::filesystem::path PresetStore::path_for(const std::string& name) const {
    if(name.empty() || name.size() > 80 || name == "." || name == ".." ||
       name.front() == ' ' || name.back() == ' ')
        throw std::runtime_error("Use a preset name of 1–80 UTF-8 bytes without leading or trailing spaces");
    std::string filename;
    const char* hex = "0123456789abcdef";
    for(unsigned char c : name) {
        if(c < 32 || c == 127 || c == '/' || c == '\\')
            throw std::runtime_error("Preset names cannot contain slashes or control characters");
        filename += hex[c >> 4]; filename += hex[c & 15];
    }
    return directory_/(filename+".preset");
}

void PresetStore::save(const std::string& name, const SoundPreset& preset) const {
    const auto destination = path_for(name);
    preset.validate();
    std::filesystem::create_directories(directory_);
    if(std::filesystem::exists(destination) || std::filesystem::is_symlink(destination))
        throw std::runtime_error("A preset with that name already exists; choose another name");
    static std::atomic<unsigned> serial{0};
    const auto temporary = directory_/ (".saving-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
        "-" + std::to_string(serial++) + ".tmp");
    try {
        std::ofstream file(temporary,std::ios::binary);
        file.imbue(std::locale::classic());
        file << std::setprecision(std::numeric_limits<float>::max_digits10)
             << "PI_AUDIO_PRESET 1\n" << std::quoted(name) << "\neq";
        for(float gain : preset.eqGainsDb) file << ' ' << gain;
        file << "\ncompressor " << preset.thresholdDb << ' ' << preset.ratio << ' '
             << preset.attackMs << ' ' << preset.releaseMs << ' ' << preset.makeupDb << '\n';
        file.flush();
        if(!file) throw std::runtime_error("Cannot write preset; check directory permissions and disk space");
        file.close();
        if(!file) throw std::runtime_error("Cannot close preset file");
        std::filesystem::rename(temporary,destination);
    } catch(...) {
        std::error_code ignored;
        std::filesystem::remove(temporary,ignored);
        throw;
    }
}

SoundPreset PresetStore::read(const std::filesystem::path& path, std::string& name) const {
    if(std::filesystem::is_symlink(path) || !std::filesystem::is_regular_file(path) ||
       std::filesystem::file_size(path) > 4096)
        throw std::runtime_error("Invalid preset file");
    std::ifstream file(path,std::ios::binary);
    file.imbue(std::locale::classic());
    std::string tag; unsigned version = 0;
    SoundPreset preset;
    if(!(file >> tag >> version) || tag != "PI_AUDIO_PRESET" || version != 1 ||
       !(file >> std::quoted(name) >> tag) || tag != "eq")
        throw std::runtime_error("Invalid or unsupported preset file");
    for(auto& gain : preset.eqGainsDb)
        if(!(file >> gain)) throw std::runtime_error("Invalid preset EQ data");
    if(!(file >> tag >> preset.thresholdDb >> preset.ratio >> preset.attackMs >>
         preset.releaseMs >> preset.makeupDb) || tag != "compressor" || (file >> tag))
        throw std::runtime_error("Invalid preset compressor data");
    if(path_for(name).filename() != path.filename()) throw std::runtime_error("Preset name does not match file");
    preset.validate();
    return preset;
}

SoundPreset PresetStore::load(const std::string& name) const {
    std::string storedName;
    return read(path_for(name),storedName);
}

std::vector<std::string> PresetStore::names() const {
    std::vector<std::string> result;
    if(!std::filesystem::exists(directory_)) return result;
    for(const auto& entry : std::filesystem::directory_iterator(directory_)) {
        if(entry.path().extension() != ".preset") continue;
        try {
            std::string name;
            read(entry.path(),name);
            result.push_back(std::move(name));
        } catch(const std::exception&) { /* Do not offer incomplete or invalid files. */ }
    }
    std::sort(result.begin(),result.end());
    return result;
}
