#pragma once

#include <string>
#include <utility>

namespace ScoreSaber::Core::Api
{
    struct ScoreSaberApiError
    {
        long statusCode = 0;
        bool networkError = false;
        std::string code;
        std::string message;
        std::string rawBody;

        static ScoreSaberApiError FromMessage(std::string message)
        {
            ScoreSaberApiError error;
            error.message = std::move(message);
            return error;
        }
    };
}
