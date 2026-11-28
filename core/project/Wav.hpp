#pragma once
// Portable WAV reading and writing. The Mac decodes samples with AudioToolbox;
// the handheld uses this. Reads PCM 8/16/24/32-bit and float 32/64-bit WAV,
// mono or stereo (extra channels are dropped), converts to 48 kHz stereo float.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "engine/Engine.hpp"

namespace tracker {

namespace wav_detail {
inline uint32_t u32(const unsigned char* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
inline uint16_t u16(const unsigned char* p) { return uint16_t(p[0] | p[1] << 8); }
}

// Decodes a WAV file into `sample.pcm` (48 kHz, interleaved stereo). Samples must
// be 1 frame to 60 seconds long, as on the Mac.
inline bool loadWav(const std::string& path, Sample& sample, std::string& error) {
    using namespace wav_detail;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { error = "The file could not be opened."; return false; }
    std::vector<unsigned char> data;
    unsigned char buffer[65536];
    size_t n;
    while ((n = fread(buffer, 1, sizeof buffer, f)) > 0) {
        data.insert(data.end(), buffer, buffer + n);
        if (data.size() > (size_t(1) << 30)) { fclose(f); error = "The file is too large."; return false; }
    }
    fclose(f);
    if (data.size() < 12 || data[0] != 'R' || data[1] != 'I' || data[2] != 'F' || data[3] != 'F' || data[8] != 'W' || data[9] != 'A' || data[10] != 'V' || data[11] != 'E') {
        error = "Only WAV files can be loaded on this device.";
        return false;
    }
    int format = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    const unsigned char* pcm = nullptr;
    size_t pcmBytes = 0;
    for (size_t at = 12; at + 8 <= data.size();) {
        uint32_t size = u32(&data[at + 4]);
        const unsigned char* body = &data[at + 8];
        size_t available = std::min<size_t>(size, data.size() - at - 8);
        if (!memcmp(&data[at], "fmt ", 4) && available >= 16) {
            format = u16(body); channels = u16(body + 2); rate = u32(body + 4); bits = u16(body + 14);
            if (format == 0xFFFE && available >= 26) format = u16(body + 24);   // WAVE_FORMAT_EXTENSIBLE sub-format
        } else if (!memcmp(&data[at], "data", 4)) {
            pcm = body; pcmBytes = available;
        }
        at += 8 + size + (size & 1);
    }
    bool integer = format == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
    bool floating = format == 3 && (bits == 32 || bits == 64);
    if (!pcm || channels < 1 || rate < 1000 || rate > 768000 || !(integer || floating)) {
        error = "That WAV format isn't supported. Use 16-bit, 24-bit or float PCM.";
        return false;
    }
    const int bytes = bits / 8, stride = bytes * channels;
    const size_t frames = pcmBytes / size_t(stride);
    if (!frames || frames / double(rate) > 60) { error = "Choose an audio sample between 1 frame and 60 seconds long."; return false; }

    auto read = [&](size_t frame, int channel) -> float {
        const unsigned char* p = pcm + frame * size_t(stride) + size_t(std::min(channel, channels - 1) * bytes);
        if (floating) {
            if (bits == 32) { uint32_t v = u32(p); float x; memcpy(&x, &v, 4); return x; }
            uint64_t v = uint64_t(u32(p)) | uint64_t(u32(p + 4)) << 32; double x; memcpy(&x, &v, 8); return float(x);
        }
        switch (bits) {
        case 8: return (int(p[0]) - 128) / 128.f;
        case 16: return int16_t(u16(p)) / 32768.f;
        case 24: return int32_t(uint32_t(p[0]) << 8 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 24) / 2147483648.f;
        default: return int32_t(u32(p)) / 2147483648.f;
        }
    };

    // Linear-interpolation sample-rate conversion to 48 kHz.
    const double step = rate / Rate;
    const size_t outFrames = std::max<size_t>(1, size_t(std::llround(frames / step)));
    std::vector<float> out(outFrames * 2);
    for (size_t i = 0; i < outFrames; i++) {
        double pos = i * step;
        size_t a = std::min(size_t(pos), frames - 1), b = std::min(a + 1, frames - 1);
        float t = float(pos - double(a));
        for (int c = 0; c < 2; c++) {
            float v = read(a, c) * (1 - t) + read(b, c) * t;
            out[i * 2 + size_t(c)] = std::isfinite(v) ? v : 0.f;
        }
    }
    sample.pcm = std::move(out);
    return true;
}

// Writes interleaved stereo float audio as a 32-bit float WAV at 48 kHz.
inline bool writeWav(const std::string& path, const std::vector<float>& stereo) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    auto put32 = [&](uint32_t v) { unsigned char b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}; fwrite(b, 1, 4, f); };
    auto put16 = [&](uint16_t v) { unsigned char b[2] = {uint8_t(v), uint8_t(v >> 8)}; fwrite(b, 1, 2, f); };
    uint32_t bytes = uint32_t(stereo.size() * 4);
    fwrite("RIFF", 1, 4, f); put32(36 + bytes); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); put32(16); put16(3); put16(2); put32(uint32_t(Rate)); put32(uint32_t(Rate) * 8); put16(8); put16(32);
    fwrite("data", 1, 4, f); put32(bytes);
    for (float x : stereo) { uint32_t v; memcpy(&v, &x, 4); put32(v); }
    return fclose(f) == 0;
}

// Writes interleaved stereo float audio as a 24-bit WAV at 48 kHz, as most music software
// expects an export. Samples are clipped to -1..1 and rounded.
inline bool writeWav24(const std::string& path, const std::vector<float>& stereo) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    auto put32 = [&](uint32_t v) { unsigned char b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}; fwrite(b, 1, 4, f); };
    auto put16 = [&](uint16_t v) { unsigned char b[2] = {uint8_t(v), uint8_t(v >> 8)}; fwrite(b, 1, 2, f); };
    const uint32_t bytes = uint32_t(stereo.size() * 3);
    fwrite("RIFF", 1, 4, f); put32(36 + bytes + (bytes & 1)); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); put32(16); put16(1); put16(2); put32(uint32_t(Rate)); put32(uint32_t(Rate) * 6); put16(6); put16(24);
    fwrite("data", 1, 4, f); put32(bytes);
    std::vector<unsigned char> out(stereo.size() * 3);
    for (size_t i = 0; i < stereo.size(); i++) {
        const int32_t v = int32_t(std::lround(double(std::clamp(stereo[i], -1.f, 1.f)) * 8388607.0));
        out[i * 3] = uint8_t(v); out[i * 3 + 1] = uint8_t(v >> 8); out[i * 3 + 2] = uint8_t(v >> 16);
    }
    fwrite(out.data(), 1, out.size(), f);
    if (bytes & 1) fputc(0, f);
    return fclose(f) == 0;
}

} // namespace tracker
