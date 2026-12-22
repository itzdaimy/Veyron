#include "path.hpp"

#include <array>
#include <charconv>

namespace veyron::ui {

static int argument_count(char command) noexcept
{
    switch (command) {
    case 'M':
    case 'L': return 2;
    case 'C': return 6;
    case 'A': return 7;
    case 'Z': return 0;
    default: return -1;
    }
}

static void skip_spaces(std::string_view& path) noexcept
{
    while (!path.empty() && path.front() == ' ')
        path.remove_prefix(1);
}

static bool read_number(std::string_view& path, float& value) noexcept
{
    skip_spaces(path);
    const auto result = std::from_chars(path.data(), path.data() + path.size(), value);
    if (result.ec != std::errc{})
        return false;
    path.remove_prefix(static_cast<std::size_t>(result.ptr - path.data()));
    return true;
}

bool trace(std::string_view path, ID2D1GeometrySink& sink) noexcept
{
    bool open = false;
    const auto finish = [&](D2D1_FIGURE_END end) {
        if (open)
            sink.EndFigure(end);
        open = false;
    };
    for (skip_spaces(path); !path.empty(); skip_spaces(path)) {
        const char command = path.front();
        path.remove_prefix(1);
        const int count = argument_count(command);
        std::array<float, 7> v{};
        bool valid = count >= 0 && (open || command == 'M');
        for (int i = 0; valid && i < count; ++i)
            valid = read_number(path, v[i]);
        if (!valid) {
            finish(D2D1_FIGURE_END_OPEN);
            return false;
        }
        switch (command) {
        case 'M':
            finish(D2D1_FIGURE_END_OPEN);
            sink.BeginFigure({v[0], v[1]}, D2D1_FIGURE_BEGIN_FILLED);
            open = true;
            break;
        case 'L':
            sink.AddLine({v[0], v[1]});
            break;
        case 'C':
            sink.AddBezier({{v[0], v[1]}, {v[2], v[3]}, {v[4], v[5]}});
            break;
        case 'A':
            sink.AddArc({{v[5], v[6]}, {v[0], v[1]}, v[2],
                         v[4] != 0 ? D2D1_SWEEP_DIRECTION_CLOCKWISE : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE,
                         v[3] != 0 ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL});
            break;
        default:
            finish(D2D1_FIGURE_END_CLOSED);
            break;
        }
    }
    finish(D2D1_FIGURE_END_OPEN);
    return true;
}

}
