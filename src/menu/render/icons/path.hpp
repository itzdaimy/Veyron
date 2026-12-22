#pragma once

#include <d2d1.h>

#include <string_view>

namespace veyron::ui {

bool trace(std::string_view path, ID2D1GeometrySink& sink) noexcept;

}
