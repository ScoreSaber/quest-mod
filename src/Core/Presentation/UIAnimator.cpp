#include "Core/Presentation/UIAnimator.hpp"

#include <System/Action.hpp>
#include <System/Action_1.hpp>
#include <Tweening/FloatTween.hpp>
#include <UnityEngine/CanvasGroup.hpp>
#include <UnityEngine/GameObject.hpp>
#include <UnityEngine/Vector3.hpp>
#include <custom-types/shared/delegate.hpp>

#include <utility>

DEFINE_TYPE(ScoreSaber::Core::Presentation, UIAnimator);

using namespace UnityEngine;
using namespace Tweening;
using UnityObject = UnityEngine::Object;

namespace ScoreSaber::Core::Presentation
{
    namespace
    {
        CanvasGroup* EnsureCanvasGroup(Component* target)
        {
            if (auto existing = target->GetComponent<CanvasGroup*>())
                return existing;
            return target->gameObject->AddComponent<CanvasGroup*>();
        }
    }

    void UIAnimator::ctor(TimeTweeningManager* tweeningManager)
    {
        INVOKE_CTOR();
        _tweeningManager = tweeningManager;
    }

    void UIAnimator::Tween(UnityObject* target, const std::string& channel, float from, float to, float duration,
                           std::function<void(float)> update, GlobalNamespace::EaseType ease, float delay,
                           std::function<void()> completed, bool startNow)
    {
        StartTween(target, channel, from, to, duration, std::move(update), ease, delay, std::move(completed), startNow);
    }

    void UIAnimator::Kill(UnityObject* target, const std::string& channel)
    {
        if (!target)
            return;

        auto key = ChannelKey(target, channel);
        auto it = _active.find(key);
        if (it == _active.end())
            return;

        SafePtr<Tweening::Tween> tween = std::move(it->second);
        _active.erase(it);
        if (tween)
            tween->Kill();
    }

    void UIAnimator::ResetAppear(RectTransform* target)
    {
        if (!target)
            return;

        auto it = _appearRest.find(target);
        if (it != _appearRest.end())
        {
            Vector2 rest = it->second.first;
            _appearRest.erase(it);
            Kill(target, "appear");
            target->anchoredPosition = rest;
        }

        if (auto group = target->GetComponent<CanvasGroup*>())
            group->alpha = 1.0f;
    }

    void UIAnimator::Fade(Component* target, float from, float to, float duration, float delay, std::function<void()> completed)
    {
        if (!target)
            return;

        if (auto rect = il2cpp_utils::try_cast<RectTransform>(target).value_or(nullptr))
            Kill(rect, "appear");
        else if (auto transformRect = il2cpp_utils::try_cast<RectTransform>(target->get_transform().ptr()).value_or(nullptr))
            Kill(transformRect, "appear");
        Kill(target, "settle");

        SafePtrUnity<CanvasGroup> group = EnsureCanvasGroup(target);
        StartTween(target->gameObject, "fade", from, to, duration, [group](float value) {
            if (group.isAlive())
                group->alpha = value;
        }, GlobalNamespace::EaseType::OutCubic, delay, std::move(completed), true);
    }

    void UIAnimator::Appear(RectTransform* target, Vector2 offset, float duration, float delay)
    {
        if (!target)
            return;

        auto it = _appearRest.find(target);
        Vector2 rest = it != _appearRest.end() ? it->second.first : target->anchoredPosition;
        Kill(target->gameObject, "fade");
        Kill(target, "settle");

        SafePtrUnity<CanvasGroup> group = EnsureCanvasGroup(target);
        SafePtrUnity<RectTransform> safeTarget = target;
        SafePtr<UIAnimator> self = this;

        StartTween(target, "appear", 0.0f, 1.0f, duration, [group, safeTarget, rest, offset](float value) {
            if (group.isAlive())
                group->alpha = value;
            if (safeTarget.isAlive())
                safeTarget->anchoredPosition = Vector2(rest.x + offset.x * (1.0f - value), rest.y + offset.y * (1.0f - value));
        }, GlobalNamespace::EaseType::OutQuart, delay, nullptr, true, [self, target, rest](Tweening::Tween* tween) {
            if (!self)
                return;
            self->_appearRest.erase(target);
            self->_appearRest.emplace(target, std::make_pair(rest, SafePtr<Tweening::Tween>(tween)));
            SafePtr<Tweening::Tween> safeTween = tween;
            auto forget = custom_types::MakeDelegate<System::Action*>(std::function<void()>([self, target, safeTween]() {
                if (self && safeTween)
                    self->ForgetAppear(target, safeTween.ptr());
            }));
            tween->onCompleted = static_cast<System::Action*>(System::Delegate::Combine(tween->onCompleted, forget));
            tween->onKilled = static_cast<System::Action*>(System::Delegate::Combine(tween->onKilled, forget));
        });
    }

    void UIAnimator::Settle(Component* target, float delay)
    {
        if (!target)
            return;

        Kill(target->gameObject, "fade");
        if (auto rect = il2cpp_utils::try_cast<RectTransform>(target).value_or(nullptr))
            Kill(rect, "appear");

        SafePtrUnity<CanvasGroup> group = EnsureCanvasGroup(target);
        SafePtrUnity<Transform> transform(target->get_transform().ptr());
        StartTween(target, "settle", 0.0f, 1.0f, Standard, [group, transform](float value) {
            if (group.isAlive())
                group->alpha = value;
            if (transform.isAlive())
            {
                float s = 0.96f + 0.04f * value;
                transform->localScale = Vector3(s, s, s);
            }
        }, GlobalNamespace::EaseType::OutQuart, delay, nullptr, true);
    }

    void UIAnimator::SettleAll(const std::vector<Component*>& targets, float delay, float step)
    {
        for (std::size_t i = 0; i < targets.size(); ++i)
            Settle(targets[i], delay + static_cast<float>(i) * step);
    }

    void UIAnimator::Pop(Transform* target, float from, float duration)
    {
        if (!target)
            return;

        SafePtrUnity<Transform> safeTarget = target;
        StartTween(target, "pop", from, 1.0f, duration, [safeTarget](float value) {
            if (safeTarget.isAlive())
                safeTarget->localScale = Vector3(value, value, value);
        }, GlobalNamespace::EaseType::OutBack, 0.0f, nullptr, true);
    }

    void UIAnimator::FadeColor(UI::Graphic* target, Color to, float duration)
    {
        if (!target)
            return;

        Color from = target->color;
        SafePtrUnity<UI::Graphic> safeTarget = target;
        StartTween(target, "color", 0.0f, 1.0f, duration, [safeTarget, from, to](float value) {
            if (safeTarget.isAlive())
            {
                safeTarget->color = Color(
                    from.r + (to.r - from.r) * value,
                    from.g + (to.g - from.g) * value,
                    from.b + (to.b - from.b) * value,
                    from.a + (to.a - from.a) * value);
            }
        }, GlobalNamespace::EaseType::OutCubic, 0.0f, nullptr, true);
    }

    void UIAnimator::Count(UnityObject* target, const std::string& channel, double from, double to,
                           std::function<void(double)> update, float duration, float delay)
    {
        StartTween(target, channel, 0.0f, 1.0f, duration, [from, to, update = std::move(update)](float value) {
            if (update)
                update(from + (to - from) * value);
        }, GlobalNamespace::EaseType::OutQuart, delay, nullptr, true);
    }

    void UIAnimator::Dispose()
    {
        std::vector<SafePtr<Tweening::Tween>> tweens;
        tweens.reserve(_active.size());
        for (auto& [key, tween] : _active)
            tweens.push_back(std::move(tween));
        _active.clear();
        _appearRest.clear();
        for (auto& tween : tweens)
        {
            if (tween)
                tween->Kill();
        }
    }

    void UIAnimator::StartTween(UnityObject* target, const std::string& channel, float from, float to, float duration,
                                std::function<void(float)> update, GlobalNamespace::EaseType ease, float delay,
                                std::function<void()> completed, bool startNow,
                                std::function<void(Tweening::Tween*)> beforeAdd)
    {
        if (!target || !_tweeningManager)
            return;

        Kill(target, channel);
        if (startNow && update)
            update(from);

        auto key = ChannelKey(target, channel);
        SafePtrUnity<UnityObject> safeTarget = target;
        SafePtr<UIAnimator> self = this;

        auto onUpdate = custom_types::MakeDelegate<System::Action_1<float>*>(std::function<void(float)>([safeTarget, update = std::move(update)](float value) {
            if (safeTarget.isAlive() && update)
                update(value);
        }));

        auto tween = FloatTween::New_ctor(from, to, onUpdate, duration, ease, delay);
        SafePtr<Tweening::Tween> safeTween = tween;

        tween->onCompleted = custom_types::MakeDelegate<System::Action*>(std::function<void()>([self, key, safeTween, safeTarget, completed = std::move(completed)]() {
            if (self && safeTween)
                self->Forget(key, safeTween.ptr());
            if (safeTarget.isAlive() && completed)
                completed();
        }));
        tween->onKilled = custom_types::MakeDelegate<System::Action*>(std::function<void()>([self, key, safeTween]() {
            if (self && safeTween)
                self->Forget(key, safeTween.ptr());
        }));

        _active[key] = tween;
        if (beforeAdd)
            beforeAdd(tween);
        _tweeningManager->AddTween(tween, target, false);
    }

    void UIAnimator::Forget(const ChannelKey& key, Tweening::Tween* tween)
    {
        auto it = _active.find(key);
        if (it != _active.end() && it->second.ptr() == tween)
            _active.erase(it);
    }

    void UIAnimator::ForgetAppear(RectTransform* target, Tweening::Tween* tween)
    {
        auto it = _appearRest.find(target);
        if (it != _appearRest.end() && it->second.second.ptr() == tween)
            _appearRest.erase(it);
    }
}
