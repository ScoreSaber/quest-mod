#pragma once

#include "Features/Live/Compete/Packets/LudusServerCommandDispatcher.hpp"

namespace ScoreSaber::Features::Live::Compete::Packets::Handlers
{
    class FollowPlayerCommandHandler final : public ILudusServerCommandHandler
    {
      public:
        ::ScoreSaber::Live::V1::LudusCommandType Type() const override;
        void Handle(ILudusServerCommandSession& session, const ::ScoreSaber::Live::V1::ServerCommand& command) override;
    };
}
