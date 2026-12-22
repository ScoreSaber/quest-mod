#include "Features/Replays/UI/ReplayUISprites.hpp"

#include "Core/Presentation/ScoreSaberAssets.hpp"

#include <string>

DEFINE_TYPE(ScoreSaber::ReplaySystem::UI, ReplayUISprites);

namespace ScoreSaber::ReplaySystem::UI
{
    void ReplayUISprites::ctor()
    {
        INVOKE_CTOR();
    }

    UnityEngine::Sprite* ReplayUISprites::Load(std::string_view name)
    {
        std::string key = "ScoreSaber.Resources.icons.";
        key.append(name);
        key += ".png";
        return Core::Presentation::ScoreSaberAssets::LoadSprite(key);
    }

    UnityEngine::Sprite* ReplayUISprites::Play() const { return Load("play"); }
    UnityEngine::Sprite* ReplayUISprites::Pause() const { return Load("pause"); }
    UnityEngine::Sprite* ReplayUISprites::Miss() const { return Load("marker-miss"); }
    UnityEngine::Sprite* ReplayUISprites::BadCut() const { return Load("marker-bad-cut"); }
    UnityEngine::Sprite* ReplayUISprites::PauseMarker() const { return Load("marker-pause"); }
}
