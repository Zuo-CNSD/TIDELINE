#pragma once
#include "Client.hpp"
#include "Movie.hpp"
#include "Mixer.hpp"
namespace tide {
// One encoder step per update keeps menus, resize and Escape responsive.
class ClipCapture{
    MovieWriter movie;
    Mixer mix;
    Target output;
    std::vector<float> pcm;
    int total,stalled=0,mixedFrames=0;
public:
    ClipCapture(const std::filesystem::path& file,const Game& game);
    bool advance(Client& client);
    void preview(int width,int height,GLuint drawable=0)const;
};
} // namespace tide
