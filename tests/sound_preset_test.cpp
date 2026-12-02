#include "sound_preset.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>

void rejected(const std::function<void()>& action) {
    bool failed=false;
    try { action(); } catch(const std::exception&) { failed=true; }
    assert(failed);
}
void equal(const SoundPreset& a, const SoundPreset& b) {
    assert(a.eqGainsDb==b.eqGainsDb && a.thresholdDb==b.thresholdDb && a.ratio==b.ratio &&
           a.attackMs==b.attackMs && a.releaseMs==b.releaseMs && a.makeupDb==b.makeupDb);
}
int main() {
    const auto root=std::filesystem::temp_directory_path()/
        ("pi-presets-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto directory=root/"data"/"presets";
    PresetStore store(directory);
    assert(store.names().empty());
    SoundPreset preset{{-18,-3.1f,0,2.2f,5.7f,9,18},-23.5f,4.7f,0.1f,1234,6.3f};
    store.save("Warm vocals",preset);
    equal(store.load("Warm vocals"),preset);
    // A new store represents an application restart: values and display names persist.
    PresetStore restarted(directory);
    assert(restarted.names()==std::vector<std::string>{"Warm vocals"});
    equal(restarted.load("Warm vocals"),preset);
    restarted.save("Quoted \"voice\" & + %",SoundPreset{});
    restarted.save("Voice \xe9\x9f\xb3",preset);
    equal(restarted.load("Voice \xe9\x9f\xb3"),preset);
    assert(restarted.names().size()==3);
    rejected([&]{store.save("Warm vocals",SoundPreset{});});
    equal(store.load("Warm vocals"),preset); // Duplicate save cannot replace the original.
    for(const std::string name : {"", "../outside", "a/b", "a\\b", ".", "..", " name", "name "})
        rejected([&]{store.save(name,preset);});
    rejected([&]{store.save(std::string(81,'x'),preset);});
    rejected([&]{store.load("missing");});
    SoundPreset bad=preset; bad.eqGainsDb[3]=19;
    rejected([&]{store.save("Out of range",bad);});
    bad=preset; bad.ratio=0;
    rejected([&]{store.save("Bad compressor",bad);});
    bad=preset; bad.attackMs=std::numeric_limits<float>::quiet_NaN();
    rejected([&]{store.save("Nonfinite",bad);});
    const auto broken=directory/"62726f6b656e.preset"; // "broken"
    { std::ofstream file(broken); file << "PI_AUDIO_PRESET 1\n\"broken\"\neq 0 0"; }
    rejected([&]{store.load("broken");});
    assert(store.names().size()==3); // Incomplete files aren't offered by the selector.
    { std::ofstream file(broken); file << "PI_AUDIO_PRESET 2\n"; }
    rejected([&]{store.load("broken");});
    assert(store.names().size()==3);
    { std::ofstream file(broken); file << "PI_AUDIO_PRESET 1\n\"broken\"\neq 0 0 0 0 0 0 0\ncompressor -18 1 10 100 0\nextra"; }
    rejected([&]{store.load("broken");});
    // No temporary save artifacts survive a successful write.
    for(const auto& entry : std::filesystem::directory_iterator(directory))
        assert(entry.path().extension()==".preset");
    std::filesystem::remove_all(root);
    std::cout << "Sound preset tests passed\n";
}
