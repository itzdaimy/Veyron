#include "update/updater.hpp"

#include <chrono>
#include <cstdio>
#include <thread>

int main(int argc, char** argv)
{
    using namespace veyron::update;
    Updater updater({argc > 1 ? argv[1] : "0.4.3", "1.0.2.1"});
    updater.start();
    auto status = updater.poll();
    for (int i = 0; i < 300 && (status.stage == Stage::off || status.stage == Stage::checking); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        status = updater.poll();
    }
    Log entry;
    bool warned = false;
    while (updater.take_log(entry)) {
        std::printf("%s %s\n", entry.warning ? "WARN" : "INFO", entry.text.c_str());
        warned = warned || entry.warning;
    }
    std::printf("stage %d, latest %s, installable %d, notes \"%s\"\n%s\n", static_cast<int>(status.stage),
                status.version.data(), status.installable, status.notes.data(), updater.link().c_str());
    return warned ? 1 : 0;
}
