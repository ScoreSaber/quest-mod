#include "Features/Leaderboards/Services/LeaderboardPlayerScoreCache.hpp"

#include "Features/Leaderboards/Domain/ScoreSaberBeatmapKey.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <GlobalNamespace/BeatmapDifficultyMethods.hpp>

using namespace GlobalNamespace;

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::Services, LeaderboardPlayerScoreCache);

namespace ScoreSaber::Features::Leaderboards::Services
{
    namespace
    {
        std::string CreateKey(const std::string& songHash, const std::string& gameMode, int difficulty, const std::optional<int>& realmId, const std::string& playerId)
        {
            std::string realm = realmId.has_value() ? std::to_string(realmId.value()) : "";
            return playerId + "|" + realm + "|" + songHash + "|" + gameMode + "|" + std::to_string(difficulty);
        }
    }

    void LeaderboardPlayerScoreCache::ctor(ScoreSaber::Features::Realms::RealmSelection* realms)
    {
        INVOKE_CTOR();
        _realms = realms;
    }

    void LeaderboardPlayerScoreCache::Remember(const ScoreSaber::Data::LeaderboardQuery& query, const std::string& playerId, const std::optional<ScoreSaber::Data::Score>& score, std::optional<int> realmId)
    {
        if (playerId.empty())
        {
            return;
        }

        std::optional<int> resolvedRealmId = realmId.has_value() ? realmId : (_realms ? _realms->Id() : std::nullopt);
        std::string key = CreateKey(query.songHash, query.gameMode, query.difficulty, resolvedRealmId, playerId);
        std::lock_guard lock(_mutex);
        if (!score.has_value())
        {
            _scores.erase(key);
            return;
        }

        _scores[key] = score.value();
    }

    bool LeaderboardPlayerScoreCache::TryGet(BeatmapKey beatmapKey, const std::string& playerId, ScoreSaber::Data::Score& score) const
    {
        std::optional<std::string> songHash = ScoreSaber::Utils::ScoreSaberBeatmapKey::TryGetSongHash(beatmapKey);
        if (playerId.empty() || !songHash.has_value())
        {
            return false;
        }

        std::optional<int> realmId = _realms ? _realms->Id() : std::nullopt;
        std::string key = CreateKey(songHash.value(),
                                    "Solo" + std::string(beatmapKey.beatmapCharacteristic->serializedName),
                                    BeatmapDifficultyMethods::DefaultRating(beatmapKey.difficulty),
                                    realmId,
                                    playerId);
        std::lock_guard lock(_mutex);
        auto itr = _scores.find(key);
        if (itr == _scores.end())
        {
            return false;
        }

        score = itr->second;
        return true;
    }
}
