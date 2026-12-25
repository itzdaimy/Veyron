#include "screens/screen.hpp"

#include "menu/camera_bar/camera_bar.hpp"
#include "menu/speedometer/speedometer.hpp"

#include <algorithm>
#include <cstdio>

namespace {

using namespace screens;

RectF corner(float width, float height, DashSpot spot)
{
    const float w = width * 0.25f;
    const float h = height * 0.2f;
    switch (spot) {
    case DashSpot::bottom_middle: return {width / 2 - w / 2, height - h, w, h};
    case DashSpot::top_right: return {width - w, 0, w, h};
    default: return {width - w, height - h, w, h};
    }
}

void test_speedometer(float width, float height, const Dash& dash, const wchar_t* name)
{
    const auto area = corner(width, height, dash.options.spot);
    Bitmap image(static_cast<int>(area.Width), static_cast<int>(area.Height));
    Graphics graphics(&image);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    LinearGradientBrush scene(Rect(0, 0, static_cast<int>(area.Width), static_cast<int>(area.Height)),
                              Color(30, 36, 70), Color(214, 130, 120), 60.f);
    graphics.FillRectangle(&scene, 0, 0, static_cast<int>(area.Width), static_cast<int>(area.Height));
    graphics.TranslateTransform(-area.X, -area.Y);
    Frame frame{graphics, width, height};
    frame.area = area;
    const auto api = renderer(frame);

    Speedometer speedometer;
    speedometer.hide(api);
    for (int speed = 0; speed < 120; ++speed) {
        auto moving = dash;
        moving.speed = static_cast<float>(speed);
        speedometer.draw(api, moving);
        frame.present(false);
    }
    const int uploads = frame.uploads;
    speedometer.draw(api, dash);
    frame.present();
    check(frame.peak == 1 && frame.uploads == uploads && uploads < 14, "The speedometer keeps drawing new digits");
    check(!frame.fallback_labels, "Speedometer text fell back to the default font");
    speedometer.hide(api);
    check(frame.canvases.empty(), "The speedometer kept its canvas");
    check(image.Save(name, &png) == Ok, "Preview save failed");
}

void test_camera_bar(float width, float height, const BarStyle& style, const wchar_t* name)
{
    const RectF area(0, height * 0.9f, width, height * 0.1f);
    Bitmap image(static_cast<int>(area.Width), static_cast<int>(area.Height));
    Graphics graphics(&image);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    LinearGradientBrush scene(Rect(0, 0, static_cast<int>(area.Width), static_cast<int>(area.Height)),
                              Color(30, 36, 70), Color(214, 130, 120), 0.f);
    graphics.FillRectangle(&scene, 0, 0, static_cast<int>(area.Width), static_cast<int>(area.Height));
    graphics.TranslateTransform(-area.X, -area.Y);
    Frame frame{graphics, width, height};
    frame.area = area;
    const auto api = renderer(frame);

    CameraBar bar;
    bar.hide(api);
    for (int i = 0; i < 20; ++i) {
        bar.draw(api, style, 1);
        frame.present(false);
    }
    frame.fallback_labels = 0;
    const int uploads = frame.uploads;
    for (const float strength : {0.6f, 0.2f}) {
        bar.draw(api, style, strength);
        frame.present(false);
    }
    bar.draw(api, style, 1);
    frame.present();
    check(frame.peak <= 2 && frame.uploads == uploads, "The camera bar keeps drawing its labels");
    check(!frame.fallback_labels, "Camera bar text fell back to the default font");
    bar.hide(api);
    check(frame.canvases.empty(), "The camera bar kept its canvas");
    check(image.Save(name, &png) == Ok, "Preview save failed");
}

}

int main()
{
    GdiplusStartupInput input;
    ULONG_PTR token{};
    check(GdiplusStartup(&token, &input, nullptr) == Ok, "GDI+ failed to start");
    test_speedometer(1920, 1080, {{true, SpeedUnit::kmh, DashSpot::bottom_right}, 52}, L"speedometer.png");
    test_speedometer(2560, 1440, {{true, SpeedUnit::mph, DashSpot::bottom_middle}, 3}, L"speedometer-middle.png");
    test_speedometer(3440, 1440, {{true, SpeedUnit::mph, DashSpot::top_right}, 40, 125}, L"speedometer-top.png");
    test_speedometer(1280, 720, {{true, SpeedUnit::kmh, DashSpot::bottom_right}, 0, 80}, L"speedometer-small.png");
    test_camera_bar(1920, 1080, {}, L"camera-bar.png");
    test_camera_bar(1920, 1080, {Prompts::playstation}, L"camera-bar-playstation.png");
    test_camera_bar(1920, 1080, {Prompts::keyboard, 100, 95, false}, L"noclip-bar.png");
    test_camera_bar(1280, 720, {Prompts::xbox, 80}, L"camera-bar-small.png");
    test_camera_bar(1920, 1440, {Prompts::keyboard, 125}, L"camera-bar-large.png");
    GdiplusShutdown(token);
    std::puts("hud tests passed");
}
