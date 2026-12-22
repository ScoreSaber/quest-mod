#pragma once
#include "Utils/SafePtr.hpp"
#include <System/Object.hpp>

#include <GlobalNamespace/EaseType.hpp>
#include <System/IDisposable.hpp>
#include <Tweening/TimeTweeningManager.hpp>
#include <Tweening/Tween.hpp>
#include <UnityEngine/Color.hpp>
#include <UnityEngine/Component.hpp>
#include <UnityEngine/Object.hpp>
#include <UnityEngine/RectTransform.hpp>
#include <UnityEngine/Transform.hpp>
#include <UnityEngine/UI/Graphic.hpp>
#include <UnityEngine/Vector2.hpp>
#include <beatsaber-hook/shared/safeptr.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

DECLARE_CLASS_CODEGEN_INTERFACES(
        ScoreSaber::Core::Presentation,
        UIAnimator,
        System::Object,
        System::IDisposable*) {
    DECLARE_INSTANCE_FIELD_PRIVATE(UnityW<Tweening::TimeTweeningManager>, _tweeningManager);
    DECLARE_CTOR(ctor, Tweening::TimeTweeningManager* tweeningManager);
    DECLARE_OVERRIDE_METHOD_MATCH(void, Dispose, &::System::IDisposable::Dispose);

  public:
    static constexpr float Quick = 0.16f;
    static constexpr float Standard = 0.3f;
    static constexpr float Slow = 0.65f;
    static constexpr float Step = 0.028f;

    void Tween(UnityEngine::Object* target, const std::string& channel, float from, float to, float duration,
               std::function<void(float)> update, GlobalNamespace::EaseType ease = GlobalNamespace::EaseType::OutCubic,
               float delay = 0.0f, std::function<void()> completed = nullptr, bool startNow = true);
    void Kill(UnityEngine::Object* target, const std::string& channel);
    void ResetAppear(UnityEngine::RectTransform* target);
    void Fade(UnityEngine::Component* target, float from, float to, float duration = Standard, float delay = 0.0f, std::function<void()> completed = nullptr);
    void Appear(UnityEngine::RectTransform* target, UnityEngine::Vector2 offset, float duration = Standard, float delay = 0.0f);
    void Settle(UnityEngine::Component* target, float delay = 0.0f);
    void SettleAll(const std::vector<UnityEngine::Component*>& targets, float delay = 0.0f, float step = Step);
    void Pop(UnityEngine::Transform* target, float from = 0.88f, float duration = Standard);
    void FadeColor(UnityEngine::UI::Graphic* target, UnityEngine::Color to, float duration = Quick);
    void Count(UnityEngine::Object* target, const std::string& channel, double from, double to,
               std::function<void(double)> update, float duration = Slow, float delay = 0.0f);

  private:
    using ChannelKey = std::pair<UnityEngine::Object*, std::string>;

    void StartTween(UnityEngine::Object* target, const std::string& channel, float from, float to, float duration,
                    std::function<void(float)> update, GlobalNamespace::EaseType ease, float delay,
                    std::function<void()> completed, bool startNow,
                    std::function<void(Tweening::Tween*)> beforeAdd = nullptr);
    void Forget(const ChannelKey& key, Tweening::Tween* tween);
    void ForgetAppear(UnityEngine::RectTransform* target, Tweening::Tween* tween);

    std::map<ChannelKey, SafePtr<Tweening::Tween>> _active;
    std::map<UnityEngine::RectTransform*, std::pair<UnityEngine::Vector2, SafePtr<Tweening::Tween>>> _appearRest;
};
