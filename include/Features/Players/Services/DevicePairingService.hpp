#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace ScoreSaber::Features::Players::Services::DevicePairing
{
    struct PairingResult
    {
        bool success = false;
        std::string message;
    };

    struct CodeValidation
    {
        bool valid = false;
        std::string cleaned;
        std::string error;
    };

    CodeValidation ValidateCode(std::string_view rawCode);
    std::string FormatCodeSlots(std::string_view rawCode);

    // claims a one-time code from scoresaber.com/quest/pair, persists the quest credential,
    // then signs in through the normal auth flow; finished is invoked on the main thread
    void PairWithCode(const std::string& rawCode, std::function<void(PairingResult)> finished);

    void SignOut();
}
