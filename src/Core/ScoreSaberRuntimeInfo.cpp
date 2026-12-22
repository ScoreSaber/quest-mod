#include "Core/ScoreSaberRuntimeInfo.hpp"

#include "Utils/md5.h"

#include <UnityEngine/Application.hpp>

DEFINE_TYPE(ScoreSaber::Core, ScoreSaberRuntimeInfo);

namespace ScoreSaber::Core
{
    namespace
    {
        std::string gameVersion;

        std::string NormalizeGameVersion(std::string value)
        {
            size_t packageSuffix = value.find('_');
            if (packageSuffix != std::string::npos)
            {
                value.resize(packageSuffix);
            }

            return value;
        }
    }

    void ScoreSaberRuntimeInfo::ctor()
    {
        INVOKE_CTOR();
    }

    void ScoreSaberRuntimeInfo::InitializeGameVersion()
    {
        gameVersion = NormalizeGameVersion((std::string)UnityEngine::Application::get_version());
    }

    std::string ScoreSaberRuntimeInfo::PluginVersion()
    {
        return VERSION;
    }

    std::string ScoreSaberRuntimeInfo::GameVersion()
    {
        return gameVersion;
    }

    std::string ScoreSaberRuntimeInfo::BuildUploadVersionHash()
    {
        return md5(std::string("Quest") + PluginVersion() + GameVersion());
    }

    std::string ScoreSaberRuntimeInfo::UploadVersionHash() const
    {
        return BuildUploadVersionHash();
    }
}
