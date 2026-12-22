#pragma once
#include <System/Object.hpp>

#include "Features/Leaderboards/Domain/Score.hpp"

#include <HMUI/ImageView.hpp>
#include <custom-types/shared/macros.hpp>

#include <optional>
#include <string>
#include <string_view>

DECLARE_CLASS_CODEGEN(ScoreSaber::Features::Leaderboards::UI, LeaderboardDeviceIconService, System::Object) {
    DECLARE_CTOR(ctor);

  public:
    void ShowDevices(HMUI::ImageView* headsetImage, HMUI::ImageView* leftControllerImage, HMUI::ImageView* rightControllerImage, const Data::Score& score, bool visible = true);
    void ShowHeadset(HMUI::ImageView* image, const std::optional<std::string>& headset);
    void ShowController(HMUI::ImageView* image, const std::optional<std::string>& controller, const std::optional<std::string>& headset, bool left);

    static float MeasureRow(HMUI::ImageView* headsetImage, HMUI::ImageView* leftControllerImage, HMUI::ImageView* rightControllerImage, float spacing);
    static void LayOutRow(HMUI::ImageView* headsetImage, HMUI::ImageView* leftControllerImage, HMUI::ImageView* rightControllerImage, float leftX, float y, float spacing);

  private:
    void Show(HMUI::ImageView* image, std::string_view icon, std::string_view name);
};
