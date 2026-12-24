#pragma once

#include <cstdint>
#include <string_view>

namespace veyron::parts {

struct PartName {
    std::string_view label;
    std::uint16_t number = 0;
};

PartName name_of(std::uint32_t part) noexcept;

}
