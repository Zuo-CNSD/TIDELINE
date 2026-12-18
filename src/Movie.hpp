#pragma once
#include "Graphics.hpp"
#include <filesystem>
#include <memory>
#include <span>

namespace tide {
// The encoder receives only our render target and the game's own stereo mix.
// Audio and video advance from one integer clock, never from the display rate.
class MovieWriter {
    class Impl;
    std::unique_ptr<Impl> state;
public:
    MovieWriter(const std::filesystem::path& path,int w,int h,int fps,int bitrate=16000000);
    ~MovieWriter();
    bool ready()const;
    // Supply all 48 kHz samples once, before the first image.
    void soundtrack(std::span<const float> mixed);
    void append(GLuint target);
    int frames()const;
    void close();
    bool finished();
};
} // namespace tide
