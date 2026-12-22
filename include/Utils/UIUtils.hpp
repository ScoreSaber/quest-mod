#pragma once

#include <UnityEngine/Transform.hpp>
#include <UnityEngine/UI/HorizontalLayoutGroup.hpp>
#include "Utils/TeamUtils.hpp"

namespace UIUtils
{
    UnityEngine::UI::HorizontalLayoutGroup* CreateTeamMemberLayout(UnityEngine::Transform* parent, TeamUtils::TeamMember& member);
} // namespace UIUtils
