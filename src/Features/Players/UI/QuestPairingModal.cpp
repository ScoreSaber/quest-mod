#include "Features/Players/UI/QuestPairingModal.hpp"

#include "Core/Api/ScoreSaberUrls.hpp"
#include "Features/Leaderboards/UI/LeaderboardPresentation.hpp"
#include "Features/Leaderboards/UI/UIElements.hpp"
#include "Features/Players/Services/DevicePairingService.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/SafePtr.hpp"
#include "Utils/StrippedMethods.hpp"
#include "assets.hpp"

#include <UnityEngine/GUIUtility.hpp>
#include <UnityEngine/GameObject.hpp>
#include <bsml/shared/BSML.hpp>
#include <fmt/format.h>

DEFINE_TYPE(ScoreSaber::Features::Players::UI, QuestPairingModal);

namespace ScoreSaber::Features::Players::UI
{
    using namespace Features::Leaderboards::UI;

    void QuestPairingModal::ctor()
    {
        INVOKE_CTOR();
    }

    QuestPairingModal* QuestPairingModal::Create(UnityEngine::Transform* parent)
    {
        if (!parent) return nullptr;
        auto* go = UnityEngine::GameObject::New_ctor("ScoreSaberQuestPairingModal");
        go->set_layer(5);
        go->get_transform()->SetParent(parent, false);
        auto* pairingModal = go->AddComponent<QuestPairingModal*>();
        pairingModal->Initialize(parent);
        return pairingModal;
    }

    void QuestPairingModal::Initialize(UnityEngine::Transform* parent)
    {
        _parser = BSML::parse_and_construct(IncludedAssets::QuestPairingModal_bsml, parent, this);

        if (pairingKeyboard && parent)
        {
            pairingKeyboard->get_transform()->SetParent(parent, false);
        }

        RefreshCodeState();
    }

    void QuestPairingModal::Show()
    {
        ++_sessionGen;
        _busy = false;
        SetStatus("", LeaderboardStyle::Muted);
        RefreshCodeState();
        UIElements::ShowModal(modal);
    }

    void QuestPairingModal::Hide(bool animated)
    {
        ++_sessionGen;
        if (pairingKeyboard)
        {
            UIElements::HideModalImmediate(pairingKeyboard->modalView);
        }
        if (animated)
        {
            if (modal) modal->Hide(true, nullptr);
        }
        else
        {
            UIElements::HideModalImmediate(modal);
        }
    }

    StringW QuestPairingModal::get_pairingCode()
    {
        return StringW(_pairingCode);
    }

    void QuestPairingModal::set_pairingCode(StringW value)
    {
        SetCode(value ? static_cast<std::string>(value) : "");
    }

    void QuestPairingModal::OpenKeyboard()
    {
        if (_busy || !pairingKeyboard) return;
        pairingKeyboard->SetText(StringW(_pairingCode));
        UIElements::ShowModal(pairingKeyboard->modalView);
    }

    void QuestPairingModal::CodeEntered(StringW value)
    {
        SetCode(value ? static_cast<std::string>(value) : "");
    }

    void QuestPairingModal::PasteCode()
    {
        if (_busy) return;
        StringW clipboard = UnityEngine::GUIUtility::get_systemCopyBuffer();
        std::string code = clipboard ? static_cast<std::string>(clipboard) : "";
        if (code.empty())
        {
            SetStatus("Clipboard is empty. Copy the 12-character code from the pairing page first", LeaderboardStyle::Negative);
            return;
        }

        SetCode(code);
        auto validation = Services::DevicePairing::ValidateCode(code);
        if (validation.valid)
        {
            SetStatus("Code ready — tap Sign In to connect your headset", LeaderboardStyle::Positive);
        }
        else if (!validation.error.empty())
        {
            SetStatus(validation.error, LeaderboardStyle::Negative);
        }
    }

    void QuestPairingModal::ClearCode()
    {
        if (_busy) return;
        SetCode("");
        SetStatus("", LeaderboardStyle::Muted);
    }

    void QuestPairingModal::OpenPairingPage()
    {
        if (_busy) return;
        StrippedMethods::UnityEngine::Application::OpenURL(Core::Api::ScoreSaberUrls::QuestPairing());
        SetStatus("Opened in Quest Browser. Sign in, copy your code, then return here and tap Paste", LeaderboardStyle::Muted);
    }

    void QuestPairingModal::Close()
    {
        Hide();
    }

    void QuestPairingModal::SubmitCode()
    {
        if (_busy) return;

        auto validation = Services::DevicePairing::ValidateCode(_pairingCode);
        if (!validation.valid)
        {
            SetStatus(validation.error.empty() ? "Enter the 12-character code from scoresaber.com/quest/pair" : validation.error, LeaderboardStyle::Negative);
            return;
        }

        _busy = true;
        uint64_t gen = ++_sessionGen;
        ApplyButtonStates(false);
        SetStatus("Connecting to ScoreSaber...", LeaderboardStyle::Muted);

        SafePtrUnity<QuestPairingModal> self(this);
        Services::DevicePairing::PairWithCode(validation.cleaned, [self, gen](Services::DevicePairing::PairingResult result) {
            if (!self || self->_sessionGen != gen) return;

            self->_busy = false;
            if (!result.success)
            {
                self->SetStatus(result.message, LeaderboardStyle::Negative);
                self->RefreshCodeState();
                return;
            }

            self->SetCode("");
            self->SetStatus(result.message, LeaderboardStyle::Positive);
            if (self->onPaired)
            {
                self->onPaired();
            }

            Utils::Async::After(1.2f, [self, gen]() {
                if (self && self->_sessionGen == gen)
                {
                    self->Hide(true);
                }
            });
        });
    }

    void QuestPairingModal::SetCode(const std::string& value)
    {
        _pairingCode = value;
        RefreshCodeState();
    }

    void QuestPairingModal::SetStatus(const std::string& value, UnityEngine::Color color)
    {
        if (_statusText)
        {
            _statusText->set_text(StringW(value));
            _statusText->set_color(color);
        }
    }

    void QuestPairingModal::RefreshCodeState()
    {
        auto validation = Services::DevicePairing::ValidateCode(_pairingCode);
        if (_codeDisplayText)
        {
            _codeDisplayText->set_text(StringW(Services::DevicePairing::FormatCodeSlots(_pairingCode)));
        }
        if (_countText)
        {
            _countText->set_text(StringW(fmt::format("{} / 12", validation.cleaned.size())));
            _countText->set_color(validation.valid ? LeaderboardStyle::Positive : LeaderboardStyle::Muted);
        }
        if (_hintText)
        {
            if (validation.valid)
            {
                _hintText->set_text("Looks good");
                _hintText->set_color(LeaderboardStyle::Positive);
            }
            else if (!validation.error.empty())
            {
                _hintText->set_text(StringW(validation.error));
                _hintText->set_color(LeaderboardStyle::Negative);
            }
            else
            {
                _hintText->set_text("No 0, 1, I, or O in pairing codes");
                _hintText->set_color(LeaderboardStyle::Muted);
            }
        }
        ApplyButtonStates(validation.valid);
    }

    void QuestPairingModal::ApplyButtonStates(bool codeValid)
    {
        if (_spinner) _spinner->SetActive(_busy);
        if (_clearButton) _clearButton->get_gameObject()->SetActive(!_busy && !_pairingCode.empty());

        auto setInteractive = [](Core::Presentation::BSML::ScoreSaberButton* btn, bool enabled) {
            if (!btn) return;
            if (btn->Background) btn->Background->set_raycastTarget(enabled);
            if (btn->Label) btn->Label->set_color(enabled ? LeaderboardStyle::Foreground : LeaderboardStyle::Disabled);
            if (btn->Icon) btn->Icon->set_color(enabled ? LeaderboardStyle::Foreground : LeaderboardStyle::Disabled);
        };

        setInteractive(_typeButton, !_busy);
        setInteractive(_pasteButton, !_busy);
        setInteractive(_openBrowserButton, !_busy);

        bool canSubmit = !_busy && codeValid;
        if (_signInButton)
        {
            if (_signInButton->Background)
            {
                _signInButton->Background->set_raycastTarget(canSubmit);
                _signInButton->Background->set_defaultColor(canSubmit ? LeaderboardStyle::Primary : LeaderboardStyle::Surface);
                _signInButton->Background->set_highlightColor(canSubmit ? LeaderboardStyle::PrimaryHover : LeaderboardStyle::Surface);
            }
            if (_signInButton->Label)
            {
                _signInButton->Label->set_text(_busy ? "Signing In..." : "Sign In");
                _signInButton->Label->set_color(canSubmit ? LeaderboardStyle::Background : LeaderboardStyle::Muted);
            }
        }
    }

    void QuestPairingModal::OnDestroy()
    {
        ++_sessionGen;
    }
}
