#include "image.hpp"

#include <vise_natives.hpp>
#include <windows.h>

#include <cstring>

namespace veyron::memory {

static constexpr std::uint32_t known_timestamp = 0x6AF783D4;
static constexpr std::uint64_t original_size = 184995840;

std::optional<vise_target_image_info_v1> known_image(vise::Host host) noexcept
{
    vise_target_image_info_v1 image{};
    if (host.target_image(&image) != VISE_OK || vise::view(image.build) != vise::natives::kBuild ||
        image.coff_timestamp != known_timestamp || image.image_size < original_size)
        return std::nullopt;
    return image;
}

static bool same(std::uintptr_t address, const std::uint8_t* expected, std::size_t size) noexcept
{
    __try {
        return std::memcmp(reinterpret_cast<const void*>(address), expected, size) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

const Opening* first_difference(std::uintptr_t base, std::span<const Opening> openings) noexcept
{
    for (const auto& opening : openings) {
        if (!same(base + opening.offset, opening.bytes.data(), opening.bytes.size()))
            return &opening;
    }
    return nullptr;
}

}
