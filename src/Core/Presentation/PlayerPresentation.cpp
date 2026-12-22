#include "Core/Presentation/PlayerPresentation.hpp"

namespace ScoreSaber::Core::Presentation::PlayerPresentation
{
    namespace
    {
        constexpr std::string_view Denyah = "76561198064659288";
        constexpr std::string_view Umbranox = "76561198283584459";
        constexpr std::string_view Woops = "76561198077062414";
        constexpr std::string_view Jones = "76561198066901156";
        constexpr std::string_view Rain = "76561198066644109";
    }

    std::string GetLoginSuccessText(std::string_view playerId)
    {
        if (playerId == Denyah)
        {
            return "Wagwan piffting wots ur bbm pin?";
        }

        return "Successfully signed into ScoreSaber!";
    }

    CrownDetails GetCrownDetails(std::string_view playerId)
    {
        if (playerId == Woops)
        {
            return { "ScoreSaber.Resources.crown-bronze.png", "Beat Saber Invitational 3rd place" };
        }
        if (playerId == Jones)
        {
            return { "ScoreSaber.Resources.crown-silver.png", "Beat Saber Invitational 2nd place" };
        }
        if (playerId == Umbranox)
        {
            return { "ScoreSaber.Resources.crown-umby.png", "Owner of ScoreSaber" };
        }
        if (playerId == Rain)
        {
            return { "ScoreSaber.Resources.crown-rain.png", "Owner of Umbranox's heart" };
        }
        return {};
    }
}
