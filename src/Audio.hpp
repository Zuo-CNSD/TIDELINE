#pragma once
#include "Game.hpp"
namespace tide {
class Speaker {
    class Device;
    std::unique_ptr<Device> device;
public:
    Speaker();
    ~Speaker();
    bool start(const std::string& root);
    void feed(const Game& game,bool audible=true);
    void stop();
};
}
