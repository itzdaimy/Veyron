#include "pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView camera_view(const Menu&) noexcept
{
    return {"Camera", 5};
}

Row camera_row(const Menu& menu, int index) noexcept
{
    const auto& options = menu.preferences.camera;
    switch (index) {
    case 0:
        if (menu.filming)
            return {.label = "Stop free camera", .icon = Icon::stop, .tool = Tool::free_camera,
                    .note = "Or close the menu to keep flying."};
        return {.label = "Start free camera", .icon = Icon::play, .tool = Tool::free_camera,
                .note = "Fly around while your character waits."};
    case 1: {
        Row row{.label = "Speed", .icon = Icon::speed, .kind = RowKind::choice, .setting = Setting::camera_speed,
                .note = "Hold Shift or L3 to go faster."};
        format(row, "%s", camera_speed_names[static_cast<std::size_t>(options.speed)].data());
        return row;
    }
    case 2: {
        Row row{.label = "Field of view", .icon = Icon::scale, .kind = RowKind::choice,
                .setting = Setting::camera_fov, .note = "Lower zooms in. Z and X zoom while you fly."};
        format(row, "%d\xC2\xB0", options.fov);
        return row;
    }
    case 3:
        return {.label = "Freeze the world", .icon = Icon::snowflake, .kind = RowKind::toggle,
                .setting = Setting::freeze_world, .note = "Only while you fly. Not saved.",
                .on = menu.freeze_world};
    default:
        return {.label = "Go to camera", .icon = Icon::pin, .tool = Tool::to_camera,
                .note = "Lands you on the ground below it."};
    }
}

}
