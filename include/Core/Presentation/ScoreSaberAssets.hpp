#pragma once

#include <HMUI/ImageView.hpp>
#include <UnityEngine/Sprite.hpp>
#include <string_view>

namespace ScoreSaber::Core::Presentation::ScoreSaberAssets
{
    void RegisterAll();
    void OnSoftRestart();
    UnityEngine::Sprite* LoadSprite(std::string_view resourceName);
    void SetImageResource(HMUI::ImageView* image, std::string_view resourceName);
}
