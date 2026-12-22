#pragma once
#include <beatsaber-hook/shared/utils/typedefs.h>

namespace ScoreSaber::Services::PlayerService
{
    enum LoginStatus
    {
        None = 0,
        InProgress = 1,
        Error = 2,
        Success = 3,
        Unpaired = 4,
    };

    void OnSoftRestart();
    StringW GetLocalPlayerName();

} // namespace ScoreSaber::Services::PlayerService
