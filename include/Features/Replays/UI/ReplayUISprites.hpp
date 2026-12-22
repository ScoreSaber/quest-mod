#pragma once
#include <System/Object.hpp>

#include <UnityEngine/Sprite.hpp>
#include <custom-types/shared/macros.hpp>

#include <string_view>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem::UI, ReplayUISprites, System::Object) {
    DECLARE_CTOR(ctor);

  public:
    UnityEngine::Sprite* Play() const;
    UnityEngine::Sprite* Pause() const;
    UnityEngine::Sprite* Miss() const;
    UnityEngine::Sprite* BadCut() const;
    UnityEngine::Sprite* PauseMarker() const;

  private:
    static UnityEngine::Sprite* Load(std::string_view name);
};
