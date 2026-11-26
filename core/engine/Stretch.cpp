#include "engine/Stretch.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include "signalsmith-stretch/signalsmith-stretch.h"

namespace tracker {

std::shared_ptr<const std::vector<float>> stretchAudio(const std::vector<float>& stereo, double timeRatio, double semitones) {
    const int in = int(stereo.size() / 2);
    const int out = std::max(1, int(std::lround(in * std::clamp(timeRatio, .25, 4.))));
    auto result = std::make_shared<std::vector<float>>(size_t(out) * 2, 0.f);
    if (in < 2) return result;
    std::vector<float> inL(static_cast<size_t>(in)), inR(static_cast<size_t>(in)), outL(static_cast<size_t>(out)), outR(static_cast<size_t>(out));
    for (int i = 0; i < in; i++) { inL[size_t(i)] = stereo[size_t(i) * 2]; inR[size_t(i)] = stereo[size_t(i) * 2 + 1]; }
    signalsmith::stretch::SignalsmithStretch<float> stretch;
    stretch.presetDefault(2, 48000);
    stretch.setTransposeSemitones(float(semitones));
    float* inputs[2] = {inL.data(), inR.data()};
    float* outputs[2] = {outL.data(), outR.data()};
    stretch.exact(inputs, in, outputs, out);
    for (int i = 0; i < out; i++) {
        (*result)[size_t(i) * 2] = std::isfinite(outL[size_t(i)]) ? outL[size_t(i)] : 0.f;
        (*result)[size_t(i) * 2 + 1] = std::isfinite(outR[size_t(i)]) ? outR[size_t(i)] : 0.f;
    }
    return result;
}

int guessBpm10(const std::string& fileName, int frames, int projectBpm) {
    // A number from 60 to 200 standing on its own in the name. Next to "bpm" wins; then one
    // without a leading zero (not a track number like "068"); then one not at the very start;
    // ties go to the later one.
    std::string name = fileName;
    for (auto& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
    int best = 0, bestScore = -1;
    for (size_t i = 0; i < name.size();) {
        if (!std::isdigit(static_cast<unsigned char>(name[i]))) { i++; continue; }
        size_t j = i;
        while (j < name.size() && (std::isdigit(static_cast<unsigned char>(name[j])) || name[j] == '.')) j++;
        const bool nearBpm = name.compare(j, 3, "bpm") == 0 || name.compare(j, 4, " bpm") == 0 || name.compare(j, 4, "_bpm") == 0 ||
                             (i >= 4 && name.compare(i - 4, 3, "bpm") == 0);
        const bool standsAlone = (i == 0 || !std::isalpha(static_cast<unsigned char>(name[i - 1]))) &&
                                 (j == name.size() || !std::isalpha(static_cast<unsigned char>(name[j])) || nearBpm);
        const double value = std::atof(name.substr(i, j - i).c_str());
        if (standsAlone && value >= 60 && value <= 200) {
            const int score = (nearBpm ? 4 : 0) + (name[i] != '0' ? 2 : 0) + (i > 0 ? 1 : 0);
            if (score >= bestScore) { best = int(std::lround(value * 10)); bestScore = score; }
        }
        i = j;
    }
    if (best) return best;
    // Else from the length: 1 to 16 bars of four beats.
    if (frames <= 0) return 0;
    const double seconds = frames / 48000.0;
    double pick = 0;
    for (int bars : {1, 2, 4, 8, 16}) {
        const double bpm = bars * 4 * 60 / seconds;
        if (bpm < 70 || bpm > 180) continue;
        if (pick == 0 || std::fabs(bpm - projectBpm) < std::fabs(pick - projectBpm)) pick = bpm;
    }
    return int(std::lround(pick * 10));
}

} // namespace tracker
