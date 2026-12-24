#include "fitter.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

void swap_part(vise::Host host, NativeHandle car, std::uint32_t current, std::uint32_t wanted) noexcept
{
    const NativeInvoker game(host);
    if (current)
        game.invoke_void(VEHICLE::_REMOVE_MOD_ITEM_FROM_VEHICLE, car, current);
    if (wanted)
        game.invoke_void(VEHICLE::_ADD_MOD_ITEM_TO_VEHICLE, car, wanted, false);
}

void Fitter::begin(NativeHandle target, const PartSet& parts) noexcept
{
    car = target;
    count = 0;
    for (const auto part : parts.view())
        jobs[count++] = {part};
    next = 0;
    check_at = 0;
    attempt = 1;
}

void Fitter::fit(vise::Host host, CarParts& parts, Originals* originals, Job& job) noexcept
{
    const auto current = parts.fitted(host, car, job.goal.slot);
    if (!current)
        return;
    if (!job.known) {
        job.known = true;
        job.before = *current;
        if (originals && *current != job.goal.part)
            originals->remember(car, {job.goal.slot, *current});
    }
    if (*current != job.goal.part)
        swap_part(host, car, *current, job.goal.part);
}

void Fitter::check(vise::Host host, CarParts& parts) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        jobs[i].done = jobs[i].known && parts.fitted(host, car, jobs[i].goal.slot) == jobs[i].goal.part;
}

bool Fitter::update(vise::Host host, CarParts& parts, Originals* originals, std::uint64_t now) noexcept
{
    if (!busy())
        return false;
    if (!NativeInvoker(host).call<bool>(ENTITY::DOES_ENTITY_EXIST, car)) {
        attempt = 0;
        return true;
    }
    if (next < count) {
        for (std::size_t fitted = 0; next < count && fitted < parts_per_tick; ++next) {
            if (jobs[next].done)
                continue;
            fit(host, parts, originals, jobs[next]);
            ++fitted;
        }
        check_at = now + settle_time;
        return false;
    }
    if (now < check_at)
        return false;
    check(host, parts);
    if (!all_taken() && attempt < most_attempts) {
        ++attempt;
        next = 0;
        return false;
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (!jobs[i].done && jobs[i].known)
            swap_part(host, car, parts.fitted(host, car, jobs[i].goal.slot).value_or(0), jobs[i].before);
    }
    attempt = 0;
    return true;
}

int Fitter::wanted() const noexcept
{
    return static_cast<int>(std::count_if(jobs.begin(), jobs.begin() + count,
                                          [](const Job& job) { return job.goal.part != 0; }));
}

int Fitter::taken() const noexcept
{
    return static_cast<int>(std::count_if(jobs.begin(), jobs.begin() + count,
                                          [](const Job& job) { return job.goal.part != 0 && job.done; }));
}

bool Fitter::all_taken() const noexcept
{
    return std::all_of(jobs.begin(), jobs.begin() + count, [](const Job& job) { return job.done; });
}

unsigned Fitter::progress() const noexcept
{
    return busy() && count ? static_cast<unsigned>(next * 90 / count) : 0;
}

}
