#include "Features/Players/Services/DevicePairingService.hpp"

#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"
#include "Features/Players/Services/GameSessionService.hpp"
#include "Features/Players/Services/LocalPlayerPanelSession.hpp"
#include "Utils/AsyncUtils.hpp"
#include "logging.hpp"
#include "static.hpp"

#include <beatsaber-hook/shared/utils/utils-functions.h>
#include <bsml/shared/Helpers/getters.hpp>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <cctype>
#include <filesystem>

namespace ScoreSaber::Features::Players::Services::DevicePairing
{
    namespace
    {
        constexpr std::string_view CodeAlphabet = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
        constexpr std::string_view DisallowedAmbiguous = "01IO";
        constexpr size_t CodeLength = 12;
        constexpr int DeviceCodeAuthType = 4;

        constexpr auto InvalidCodeMessage = "Invalid or expired code. Generate a new one at scoresaber.com/quest/pair";
        constexpr auto RateLimitedMessage = "Too many attempts. Wait a moment and try again";
        constexpr auto NetworkErrorMessage = "Couldn't reach ScoreSaber. Check your connection and try again";
        constexpr auto PersistFailedMessage = "Paired, but saving your sign-in failed. Please try again";
        constexpr auto SignInFailedMessage = "Paired, but signing in failed. Tap Retry on the leaderboard";
    }

    CodeValidation ValidateCode(std::string_view rawCode)
    {
        CodeValidation result;
        result.cleaned.reserve(rawCode.size());
        bool hasAmbiguous = false;
        bool hasInvalid = false;

        for (char ch : rawCode)
        {
            if (std::isspace(static_cast<unsigned char>(ch)) || ch == '-')
            {
                continue;
            }
            char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            if (CodeAlphabet.find(upper) != std::string_view::npos)
            {
                result.cleaned.push_back(upper);
            }
            else if (DisallowedAmbiguous.find(upper) != std::string_view::npos)
            {
                hasAmbiguous = true;
                result.cleaned.push_back(upper);
            }
            else
            {
                hasInvalid = true;
            }
        }

        if (hasAmbiguous)
        {
            result.error = "Pairing codes never use 0, 1, I, or O";
            return result;
        }
        if (hasInvalid)
        {
            result.error = "Only letters (A-Z) and digits (2-9) are allowed";
            return result;
        }
        if (result.cleaned.empty())
        {
            return result;
        }
        if (result.cleaned.size() < CodeLength)
        {
            result.error = fmt::format("Enter all 12 characters ({}/12)", result.cleaned.size());
            return result;
        }
        if (result.cleaned.size() > CodeLength)
        {
            result.error = fmt::format("Code is too long ({}/12)", result.cleaned.size());
            return result;
        }

        result.valid = true;
        return result;
    }

    std::string FormatCodeSlots(std::string_view rawCode)
    {
        std::string stripped;
        stripped.reserve(CodeLength);
        for (char ch : rawCode)
        {
            if (std::isspace(static_cast<unsigned char>(ch)) || ch == '-') continue;
            stripped.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            if (stripped.size() == CodeLength) break;
        }

        std::string out;
        out.reserve(32);
        for (size_t i = 0; i < CodeLength; ++i)
        {
            if (i == 4 || i == 8)
            {
                out += " <color=#4A5568>-</color> ";
            }
            if (i < stripped.size())
            {
                char c = stripped[i];
                bool bad = CodeAlphabet.find(c) == std::string_view::npos;
                if (bad)
                {
                    out += "<color=#FC8181>";
                    out.push_back(c);
                    out += "</color>";
                }
                else
                {
                    out += "<color=#FFDE1A>";
                    out.push_back(c);
                    out += "</color>";
                }
            }
            else
            {
                out += "<color=#4A5568>\xE2\x80\xA2</color>";
            }
        }
        return out;
    }

    void PairWithCode(const std::string& rawCode, std::function<void(PairingResult)> finished)
    {
        auto finish = [finished = std::move(finished)](bool success, std::string message) {
            ScoreSaber::Utils::Async::Main([finished, success, message = std::move(message)] {
                if (finished)
                {
                    finished(PairingResult{success, message});
                }
            });
        };

        auto validation = ValidateCode(rawCode);
        if (!validation.valid)
        {
            finish(false, validation.error.empty() ? "Enter the 12-character code from scoresaber.com/quest/pair" : validation.error);
            return;
        }

        ScoreSaber::Utils::Async::Run([code = validation.cleaned, finish] {
            Core::Api::Generated::GameAuthenticateResponse response;
            try
            {
                Core::Api::Generated::ScoreSaberApiGeneratedClient apiClient(ScoreSaber::Static::BASE_URL);
                Core::Api::Generated::GameAuthenticateRequest request;
                request.At = DeviceCodeAuthType;
                request.PlayerId = "0";
                request.Nonce = code;
                response = apiClient.AuthenticateGame(request);
            }
            catch (const Core::Api::Generated::ApiException& exception)
            {
                ERROR("Device pairing claim failed ({:d}): {:s}", exception.statusCode, exception.message.c_str());
                if (exception.statusCode == 429)
                {
                    finish(false, RateLimitedMessage);
                }
                else if (exception.statusCode == 400 || exception.statusCode == 401 || exception.statusCode == 403 ||
                         exception.statusCode == 404 || exception.statusCode == 422)
                {
                    finish(false, InvalidCodeMessage);
                }
                else
                {
                    finish(false, NetworkErrorMessage);
                }
                return;
            }
            catch (const std::exception& exception)
            {
                ERROR("Device pairing claim failed: {:s}", exception.what());
                finish(false, NetworkErrorMessage);
                return;
            }

            if (response.QuestKey.empty() || response.PlayerId.empty())
            {
                ERROR("Device pairing claim succeeded but no quest credential was returned");
                finish(false, SignInFailedMessage);
                return;
            }

            std::string credential = response.QuestKey + ":" + response.PlayerId;
            std::error_code directoryError;
            std::filesystem::create_directories(ScoreSaber::Static::DATA_DIR, directoryError);
            if (!writefile(ScoreSaber::Static::STEAM_KEY_PATH, credential) || readfile(ScoreSaber::Static::STEAM_KEY_PATH) != credential)
            {
                ERROR("Failed to persist quest credential to {:s}", ScoreSaber::Static::STEAM_KEY_PATH.c_str());
                finish(false, PersistFailedMessage);
                return;
            }

            INFO("Device pairing claimed, signing in with stored credential");
            ScoreSaber::Utils::Async::Main([finish] {
                auto* container = BSML::Helpers::GetDiContainer();
                auto* gameSessionService = container ? container->TryResolve<GameSessionService*>() : nullptr;
                if (!gameSessionService)
                {
                    finish(false, SignInFailedMessage);
                    return;
                }

                gameSessionService->EnsureAuthenticated(true, [finish](GameSessionService::LoginStatus loginStatus) {
                    if (loginStatus == GameSessionService::LoginStatus::Success)
                    {
                        auto* c = BSML::Helpers::GetDiContainer();
                        auto* gs = c ? c->TryResolve<GameSessionService*>() : nullptr;
                        std::string name;
                        if (gs)
                        {
                            if (auto nameW = gs->GetLocalPlayerName())
                            {
                                name = static_cast<std::string>(nameW);
                            }
                        }
                        std::string msg = name.empty() ? "Signed in to ScoreSaber!" : fmt::format("Signed in as {}!", name);
                        finish(true, std::move(msg));
                    }
                    else
                    {
                        finish(false, SignInFailedMessage);
                    }
                });
            });
        });
    }

    void SignOut()
    {
        std::error_code removeError;
        std::filesystem::remove(ScoreSaber::Static::STEAM_KEY_PATH, removeError);
        if (removeError)
        {
            ERROR("Failed to delete quest credential: {:s}", removeError.message());
        }

        auto* container = BSML::Helpers::GetDiContainer();
        if (auto* gameSessionService = container ? container->TryResolve<GameSessionService*>() : nullptr)
        {
            gameSessionService->MarkSignedOut();
        }
        if (auto* panelSession = container ? container->TryResolve<LocalPlayerPanelSession*>() : nullptr)
        {
            panelSession->Clear();
        }

        INFO("Signed out; quest credential removed");
    }
}
