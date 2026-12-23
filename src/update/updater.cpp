#include "updater.hpp"

#include <utility>

namespace veyron::update {

using gta6mods::State;

Updater::Updater(Host host) : sdk(mod_number, host.version.c_str()), tracker(std::move(host))
{
}

void Updater::start()
{
    if (started)
        return;
    started = true;
    sdk.check();
}

const Status& Updater::poll()
{
    if (!started)
        return tracker.status();
    const auto found = sdk.status();
    tracker.follow(found);
    if (retrying && found.state != State::checking) {
        retrying = false;
        if (found.state == State::available)
            install();
    }
    return tracker.status();
}

void Updater::install()
{
    const auto& status = tracker.status();
    if (status.stage != Stage::available || !status.installable)
        return;
    retrying = sdk.status().state == State::failed;
    if (retrying)
        sdk.check();
    else
        sdk.install();
    tracker.begin(retrying ? State::checking : State::downloading);
}

void Updater::cancel()
{
    retrying = false;
    sdk.cancel();
}

std::string Updater::link() const
{
    const auto found = sdk.status();
    return found.page_url[0] ? found.page_url : mod_page;
}

}
