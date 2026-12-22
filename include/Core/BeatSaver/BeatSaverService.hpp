#pragma once
#include <System/Object.hpp>

#include "Core/BeatSaver/BeatSaverModels.hpp"
#include "Features/Live/Cancellation.hpp"

#include <custom-types/shared/macros.hpp>

#include <functional>
#include <string>

DECLARE_CLASS_CODEGEN(ScoreSaber::Core::BeatSaver, BeatSaverService, System::Object) {
    DECLARE_CTOR(ctor);

  public:
    BeatSaverMap GetMapByHash(const std::string& hash);
    BeatSaverMap GetMapById(const std::string& id);
    void DownloadMapByHash(const std::string& hash, const BeatSaverVersion* version);
    void DownloadAndRefresh(const std::string& hash, const BeatSaverVersion* version,
                            const Features::Live::CancellationToken& cancellationToken,
                            std::function<void()> onRefreshing = nullptr);
    void RefreshSongs(const Features::Live::CancellationToken& cancellationToken);
    const BeatSaverVersion* SelectVersion(const BeatSaverMap* map, const std::string& hash);
    const BeatSaverDifficulty* SelectDifficulty(const BeatSaverVersion* version, const std::string& difficulty);
    static bool IsDownloadableHash(const std::string& hash);
};
