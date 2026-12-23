#pragma once

#include "status.hpp"

#include <gta6mods.hpp>

#include <deque>
#include <string>

namespace veyron::update {

struct Host {
    std::string version;
    std::string game_build;
};

struct Log {
    bool warning = false;
    std::string text;
};

class Tracker {
public:
    explicit Tracker(Host host);

    void begin(gta6mods::State wanted);
    void follow(const gta6mods::Status& found);
    bool take_log(Log& entry);
    const Status& status() const noexcept { return shown; }

private:
    void offer(const gta6mods::Status& found);
    void fail(const gta6mods::Status& found);
    void describe(const gta6mods::Status& found);
    void show(Stage stage, Problem problem = Problem::none, int percent = 0);
    void log(bool warning, const std::string& text);

    Host host;
    Status shown;
    std::deque<Log> logs;
    gta6mods::State state = gta6mods::State::idle;
    int progress = 0;
};

}
