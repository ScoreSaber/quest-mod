#pragma once

#include <GlobalNamespace/BeatmapLevelLoader.hpp>
#include <GlobalNamespace/BeatmapLevel.hpp>
#include <GlobalNamespace/BeatmapKey.hpp>
#include <GlobalNamespace/BeatmapDataLoader.hpp>
#include <GlobalNamespace/BeatmapLevelsEntitlementModel.hpp>
#include <GlobalNamespace/BeatmapLevelsModel.hpp>
#include <System/String.hpp>
#include <functional>
#include <System/Collections/Generic/Dictionary_2.hpp>
#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>
#include <mutex>
#include <unordered_map>
#include "Utils/SafePtr.hpp"

// create std::hash and std::equal_to for BeatmapKey so we can use it as a key in std::unordered_map
namespace std {
    template<>
    struct hash<SafeValueType<GlobalNamespace::BeatmapKey>> {
        size_t operator()(const SafeValueType<GlobalNamespace::BeatmapKey> &key) const {
            auto hashA = static_cast<int>(key->characteristic);
            auto hashB = static_cast<int>(key->difficulty);
            auto hashC = key->levelId ? key->levelId->GetHashCode() : 0;
            auto hashD = static_cast<int>(key->gameplayType);
            std::size_t combinedHash = 0;
            combinedHash ^= static_cast<std::size_t>(hashA) + 0x9e3779b97f4a7c15ULL + (combinedHash << 6) + (combinedHash >> 2);
            combinedHash ^= static_cast<std::size_t>(hashB) + 0x9e3779b97f4a7c15ULL + (combinedHash << 6) + (combinedHash >> 2);
            combinedHash ^= static_cast<std::size_t>(hashC) + 0x9e3779b97f4a7c15ULL + (combinedHash << 6) + (combinedHash >> 2);
            combinedHash ^= static_cast<std::size_t>(hashD) + 0x9e3779b97f4a7c15ULL + (combinedHash << 6) + (combinedHash >> 2);
            return combinedHash;
        }
    };

    template<>
    struct equal_to<SafeValueType<GlobalNamespace::BeatmapKey>> {
        bool operator()(const SafeValueType<GlobalNamespace::BeatmapKey> &lhs, const SafeValueType<GlobalNamespace::BeatmapKey> &rhs) const {
            return GlobalNamespace::BeatmapKey::op_Equality(*lhs, *rhs);
        }
    };
}

DECLARE_CLASS_CODEGEN(ScoreSaber::Utils, MaxScoreCache, Il2CppObject) {
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::BeatmapDataLoader*, _beatmapDataLoader);
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::BeatmapLevelsModel*, _beatmapLevelsModel);;
    DECLARE_INSTANCE_FIELD_PRIVATE(GlobalNamespace::BeatmapLevelsEntitlementModel*, _beatmapLevelsEntitlementModel);

    DECLARE_CTOR(ctor, GlobalNamespace::BeatmapDataLoader* beatmapDataLoader, GlobalNamespace::BeatmapLevelsModel* beatmapLevelsModel, GlobalNamespace::BeatmapLevelsEntitlementModel* beatmapLevelsEntitlementModel);

    // the cache needs to store BeatmapKeys as SafeValueType so GC cannot collect any of its members.
    std::unordered_map<SafeValueType<GlobalNamespace::BeatmapKey>, int> cache;
    std::mutex cacheLock;
public:
    void GetMaxScore(GlobalNamespace::BeatmapLevel* beatmapLevel, GlobalNamespace::BeatmapKey beatmapKey, const std::function<void(int)> &callback);
};
