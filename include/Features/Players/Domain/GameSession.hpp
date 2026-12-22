#pragma once

#include "Core/Api/UploadTrust/UploadTrustSession.hpp"

#include <optional>
#include <string>

namespace ScoreSaber::Data
{
    struct GameSession
    {
        std::string playerId;
        std::string playerName;
        std::string sessionId;
        std::string sessionKey;
        std::optional<ScoreSaber::Core::Api::UploadTrust::UploadTrustSession> uploadTrust;

        bool IsAuthenticated() const;
        bool UsesUploadProtocolV2() const;
    };
}
