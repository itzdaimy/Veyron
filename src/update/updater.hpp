#pragma once

#include "tracker.hpp"

#include <gta6mods.hpp>

#include <cstdint>
#include <string>

namespace veyron::update {

inline constexpr std::uint32_t mod_number = 1;
inline constexpr const char* mod_page = "https://gta6mods.site/mod/1";

class Updater {
public:
    explicit Updater(Host host);

    void start();
    const Status& poll();
    void install();
    void cancel();
    std::string link() const;
    bool take_log(Log& entry) { return tracker.take_log(entry); }

private:
    gta6mods::Updater sdk;
    Tracker tracker;
    bool started = false;
    bool retrying = false;
};

}
