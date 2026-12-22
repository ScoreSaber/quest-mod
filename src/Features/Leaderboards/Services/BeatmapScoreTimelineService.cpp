#include "Features/Leaderboards/Services/BeatmapScoreTimelineService.hpp"

#include "Core/Gameplay/ScoreSaberGameplayModifiers.hpp"
#include "Core/Gameplay/ScoreSaberPlayOutcome.hpp"
#include "Utils/AsyncUtils.hpp"
#include "Utils/DelegateUtils.hpp"
#include "Utils/GCUtil.hpp"
#include "Utils/SafePtr.hpp"
#include "logging.hpp"

#include <GlobalNamespace/BeatmapCharacteristicSO.hpp>
#include <GlobalNamespace/BeatmapLevelDataVersion.hpp>
#include <GlobalNamespace/IBeatmapLevelData.hpp>
#include <GlobalNamespace/LoadBeatmapLevelDataResult.hpp>
#include <GlobalNamespace/NoteData.hpp>
#include <GlobalNamespace/ScoreModel.hpp>
#include <GlobalNamespace/SliderData.hpp>
#include <System/Collections/Generic/Dictionary_2.hpp>
#include <System/Collections/Generic/IEnumerable_1.hpp>
#include <System/Collections/Generic/IEnumerator_1.hpp>
#include <System/Collections/IEnumerator.hpp>
#include <System/IDisposable.hpp>
#include <System/Threading/CancellationToken.hpp>
#include <UnityEngine/Mathf.hpp>
#include <songcore/shared/SongCore.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <future>

DEFINE_TYPE(ScoreSaber::Features::Leaderboards::Services, BeatmapScoreTimelineService);

namespace ScoreSaber::Features::Leaderboards::Services
{
    namespace
    {
        struct ScoreElement
        {
            float time = 0.0f;
            int maxCutScore = 0;
            int executionOrder = 0;
        };

        std::string ToLower(std::string value)
        {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return value;
        }

        std::string ToUpper(std::string value)
        {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            return value;
        }

        bool EqualsIgnoreCase(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size())
            {
                return false;
            }
            for (size_t i = 0; i < a.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                {
                    return false;
                }
            }
            return true;
        }

        bool StartsWithIgnoreCase(std::string_view value, std::string_view prefix)
        {
            return value.size() >= prefix.size() && EqualsIgnoreCase(value.substr(0, prefix.size()), prefix);
        }

        std::string Trim(std::string value)
        {
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.erase(value.begin());
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.pop_back();
            return value;
        }

        std::vector<std::string> SplitModifiers(const std::string& modifiers)
        {
            std::vector<std::string> result;
            size_t start = 0;
            while (start < modifiers.size())
            {
                size_t comma = modifiers.find(',', start);
                std::string token = comma == std::string::npos ? modifiers.substr(start) : modifiers.substr(start, comma - start);
                token = Trim(std::move(token));
                if (!token.empty())
                {
                    result.push_back(std::move(token));
                }
                if (comma == std::string::npos)
                {
                    break;
                }
                start = comma + 1;
            }
            return result;
        }

        int ResolveRawScore(const Data::Score& score)
        {
            if (score.baseScore > 0)
            {
                return score.baseScore;
            }

            if (score.modifiedScore <= 0)
            {
                return 0;
            }

            auto mods = SplitModifiers(score.modifiers);
            double multiplier = !mods.empty()
                ? Core::Gameplay::ScoreSaberGameplayModifiers::TotalMultiplierForCodes(mods, false)
                : 1.0;
            return multiplier > 0.0
                ? static_cast<int>(std::llround(static_cast<double>(score.modifiedScore) / multiplier))
                : score.modifiedScore;
        }
    }

    BeatmapScoreTimeline::BeatmapScoreTimeline(std::vector<float> times, std::vector<int> cumulativeMaxScore)
        : _times(std::move(times)), _cumulativeMaxScore(std::move(cumulativeMaxScore))
    {
    }

    int BeatmapScoreTimeline::FullMapMaxScore() const
    {
        return _cumulativeMaxScore.empty() ? 0 : _cumulativeMaxScore.back();
    }

    int BeatmapScoreTimeline::GetMaxScoreAtTime(float songTime, int observedRawScore) const
    {
        if (_times.empty() || songTime <= 0.0f)
        {
            return 0;
        }

        int idx = UpperBound(_times, songTime);
        int maxAtTime = idx > 0 ? _cumulativeMaxScore[idx - 1] : 0;

        if (observedRawScore > maxAtTime)
        {
            int windowEnd = UpperBound(_times, songTime + EarlyCutWindowSeconds);
            while (idx < windowEnd && _cumulativeMaxScore[idx] < observedRawScore)
            {
                idx++;
            }

            if (idx < windowEnd)
            {
                maxAtTime = _cumulativeMaxScore[idx];
            }
            else if (windowEnd > 0)
            {
                maxAtTime = _cumulativeMaxScore[windowEnd - 1];
            }
        }

        return maxAtTime;
    }

    std::shared_ptr<BeatmapScoreTimeline> BeatmapScoreTimeline::FromBeatmapData(GlobalNamespace::IReadonlyBeatmapData* beatmapData)
    {
        if (!beatmapData)
        {
            return std::make_shared<BeatmapScoreTimeline>();
        }

        std::vector<ScoreElement> elements;
        elements.reserve(1024);

        if (auto* notes = beatmapData->GetBeatmapDataItems<GlobalNamespace::NoteData*>(0))
        {
            if (auto* enumerator = notes->GetEnumerator())
            {
                auto* nonGeneric = reinterpret_cast<System::Collections::IEnumerator*>(enumerator);
                while (nonGeneric->MoveNext())
                {
                    auto* note = enumerator->get_Current();
                    if (!note)
                    {
                        continue;
                    }
                    auto scoringType = note->scoringType;
                    if (scoringType == GlobalNamespace::NoteData::ScoringType::Ignore ||
                        scoringType == GlobalNamespace::NoteData::ScoringType::NoScore)
                    {
                        continue;
                    }
                    auto* def = GlobalNamespace::ScoreModel::GetNoteScoreDefinition(scoringType);
                    if (!def || def->get_maxCutScore() <= 0)
                    {
                        continue;
                    }
                    elements.push_back(ScoreElement{note->time, def->get_maxCutScore(), def->get_executionOrder()});
                }
                if (auto* disposable = il2cpp_utils::try_cast<System::IDisposable>(enumerator).value_or(nullptr))
                {
                    disposable->Dispose();
                }
            }
        }

        if (auto* sliders = beatmapData->GetBeatmapDataItems<GlobalNamespace::SliderData*>(0))
        {
            if (auto* enumerator = sliders->GetEnumerator())
            {
                auto* nonGeneric = reinterpret_cast<System::Collections::IEnumerator*>(enumerator);
                auto* chainDef = GlobalNamespace::ScoreModel::GetNoteScoreDefinition(GlobalNamespace::NoteData::ScoringType::ChainLink);
                while (nonGeneric->MoveNext())
                {
                    auto* slider = enumerator->get_Current();
                    if (!slider ||
                        slider->get_sliderType() != GlobalNamespace::SliderData::Type::Burst ||
                        slider->get_sliceCount() <= 1 ||
                        !chainDef ||
                        chainDef->get_maxCutScore() <= 0)
                    {
                        continue;
                    }

                    int sliceCount = slider->get_sliceCount();
                    for (int i = 1; i < sliceCount; ++i)
                    {
                        float t = static_cast<float>(i) / static_cast<float>(sliceCount - 1);
                        float time = UnityEngine::Mathf::LerpUnclamped(slider->time, slider->get_tailTime(), t);
                        elements.push_back(ScoreElement{time, chainDef->get_maxCutScore(), chainDef->get_executionOrder()});
                    }
                }
                if (auto* disposable = il2cpp_utils::try_cast<System::IDisposable>(enumerator).value_or(nullptr))
                {
                    disposable->Dispose();
                }
            }
        }

        std::sort(elements.begin(), elements.end(), [](const ScoreElement& a, const ScoreElement& b) {
            if (a.time != b.time)
            {
                return a.time < b.time;
            }
            return a.executionOrder < b.executionOrder;
        });

        std::vector<float> times;
        std::vector<int> cumulative;
        times.reserve(elements.size());
        cumulative.reserve(elements.size());

        int multiplier = 1;
        int increaseProgress = 0;
        int maxProgress = 2;
        int total = 0;
        for (const auto& el : elements)
        {
            if (multiplier < 8)
            {
                increaseProgress++;
                if (increaseProgress >= maxProgress)
                {
                    multiplier *= 2;
                    increaseProgress = 0;
                    maxProgress = multiplier * 2;
                }
            }
            total += el.maxCutScore * multiplier;
            times.push_back(el.time);
            cumulative.push_back(total);
        }

        return std::make_shared<BeatmapScoreTimeline>(std::move(times), std::move(cumulative));
    }

    int BeatmapScoreTimeline::UpperBound(const std::vector<float>& values, float target)
    {
        int lo = 0;
        int hi = static_cast<int>(values.size());
        while (lo < hi)
        {
            int mid = lo + ((hi - lo) >> 1);
            if (values[mid] <= target)
            {
                lo = mid + 1;
            }
            else
            {
                hi = mid;
            }
        }
        return lo;
    }

    void BeatmapScoreTimelineService::ctor(
        GlobalNamespace::BeatmapLevelsModel* beatmapLevelsModel,
        GlobalNamespace::BeatmapDataLoader* beatmapDataLoader,
        GlobalNamespace::BeatmapLevelsEntitlementModel* beatmapLevelsEntitlementModel)
    {
        INVOKE_CTOR();
        _beatmapLevelsModel = beatmapLevelsModel;
        _beatmapDataLoader = beatmapDataLoader;
        _beatmapLevelsEntitlementModel = beatmapLevelsEntitlementModel;
    }

    void BeatmapScoreTimelineService::GetTimeline(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey,
        std::function<void(std::shared_ptr<BeatmapScoreTimeline>)> callback)
    {
        if (!beatmapLevel ||
            !beatmapKey.beatmapCharacteristic ||
            !beatmapKey.levelId ||
            !_beatmapLevelsModel ||
            !_beatmapDataLoader ||
            !_beatmapLevelsEntitlementModel)
        {
            callback(nullptr);
            return;
        }

        std::string charName = beatmapKey.beatmapCharacteristic->serializedName
            ? static_cast<std::string>(beatmapKey.beatmapCharacteristic->serializedName)
            : "";
        std::string cacheKey = ToLower("level:" + static_cast<std::string>(beatmapKey.levelId) + "|" +
                                       std::to_string(static_cast<int>(beatmapKey.difficulty)) + "|" + charName);
        {
            std::lock_guard lock(_cacheLock);
            auto it = _cache.find(cacheKey);
            if (it != _cache.end())
            {
                callback(it->second);
                return;
            }
        }

        SafePtr<BeatmapScoreTimelineService> self(this);
        SafePtr<GlobalNamespace::BeatmapLevel> levelSafe(beatmapLevel);
        SafeValueType<GlobalNamespace::BeatmapKey> keySafe(beatmapKey);

        Utils::Async::Main([self, levelSafe, keySafe, cacheKey, callback]() {
            if (!self)
            {
                callback(nullptr);
                return;
            }

            DelegateHelper::ContinueWith(
                self->_beatmapLevelsEntitlementModel->GetLevelDataVersionAsync(keySafe->levelId, System::Threading::CancellationToken::get_None()),
                std::function(gc_aware_function(
                    [self, levelSafe, keySafe, cacheKey, callback](GlobalNamespace::BeatmapLevelDataVersion version) {
                        if (!self)
                        {
                            callback(nullptr);
                            return;
                        }

                        DelegateHelper::ContinueWith(
                            self->_beatmapLevelsModel->LoadBeatmapLevelDataAsync(keySafe->levelId, version, System::Threading::CancellationToken::get_None()),
                            std::function(gc_aware_function(
                                [self, levelSafe, keySafe, cacheKey, callback, version](GlobalNamespace::LoadBeatmapLevelDataResult levelDataResult) {
                                    Utils::Async::Main([self, levelSafe, keySafe, cacheKey, callback, version, levelDataResult]() {
                                        if (!self || !levelDataResult.beatmapLevelData)
                                        {
                                            callback(nullptr);
                                            return;
                                        }

                                        DelegateHelper::ContinueWith(
                                            self->_beatmapDataLoader->LoadBeatmapDataAsync(
                                                levelDataResult.beatmapLevelData,
                                                *keySafe,
                                                levelSafe->beatsPerMinute,
                                                false,
                                                nullptr,
                                                nullptr,
                                                version,
                                                nullptr,
                                                nullptr,
                                                false),
                                            std::function(gc_aware_function(
                                                [self, cacheKey, callback](GlobalNamespace::IReadonlyBeatmapData* beatmapData) {
                                                    if (!self || !beatmapData)
                                                    {
                                                        callback(nullptr);
                                                        return;
                                                    }

                                                    auto timeline = BeatmapScoreTimeline::FromBeatmapData(beatmapData);
                                                    {
                                                        std::lock_guard lock(self->_cacheLock);
                                                        self->_cache[cacheKey] = timeline;
                                                    }
                                                    callback(timeline);
                                                })));
                                    });
                                })));
                    })));
        });
    }

    std::shared_ptr<BeatmapScoreTimeline> BeatmapScoreTimelineService::GetTimelineBlocking(
        GlobalNamespace::BeatmapLevel* beatmapLevel,
        GlobalNamespace::BeatmapKey beatmapKey)
    {
        if (!beatmapLevel || !beatmapKey.levelId || !beatmapKey.beatmapCharacteristic)
        {
            return nullptr;
        }

        auto promise = std::make_shared<std::promise<std::shared_ptr<BeatmapScoreTimeline>>>();
        auto future = promise->get_future();
        GetTimeline(beatmapLevel, beatmapKey, [promise](std::shared_ptr<BeatmapScoreTimeline> timeline) {
            promise->set_value(std::move(timeline));
        });
        return future.get();
    }

    std::shared_ptr<BeatmapScoreTimeline> BeatmapScoreTimelineService::GetTimelineBlocking(
        const std::string& songHash,
        GlobalNamespace::BeatmapDifficulty difficulty,
        const std::string& characteristic)
    {
        if (songHash.empty() || characteristic.empty())
        {
            return nullptr;
        }

        std::string hashKey = ToLower("hash:" + songHash + "|" + std::to_string(static_cast<int>(difficulty)) + "|" + characteristic);
        {
            std::lock_guard lock(_cacheLock);
            auto it = _cache.find(hashKey);
            if (it != _cache.end())
            {
                return it->second;
            }
        }

        SafePtr<BeatmapScoreTimelineService> self(this);
        auto resolvePromise = std::make_shared<std::promise<std::optional<ResolvedBeatmapMap>>>();
        auto resolveFuture = resolvePromise->get_future();
        Utils::Async::Main([self, songHash, difficulty, characteristic, resolvePromise]() {
            resolvePromise->set_value(self ? self->ResolveMap(songHash, difficulty, characteristic) : std::nullopt);
        });
        auto resolved = resolveFuture.get();
        if (!resolved.has_value())
        {
            return nullptr;
        }

        auto timeline = GetTimelineBlocking(resolved->level, resolved->key);
        if (timeline)
        {
            std::lock_guard lock(_cacheLock);
            _cache[hashKey] = timeline;
        }
        return timeline;
    }

    std::optional<double> BeatmapScoreTimelineService::ComputePartialAccuracy(
        const Data::Score& score,
        const Data::LeaderboardDetails& leaderboard)
    {
        if (!NeedsPartialAccuracy(score))
        {
            return std::nullopt;
        }

        auto timeline = GetTimelineBlocking(leaderboard.songHash, leaderboard.BeatmapDifficulty(), leaderboard.CharacteristicName());
        return ComputePartialAccuracy(score, timeline);
    }

    std::optional<double> BeatmapScoreTimelineService::ComputePartialAccuracy(
        const Data::Score& score,
        const std::shared_ptr<BeatmapScoreTimeline>& timeline)
    {
        if (!NeedsPartialAccuracy(score) || !timeline || !score.playOutcomeTime.has_value())
        {
            return std::nullopt;
        }

        float outcomeTime = static_cast<float>(*score.playOutcomeTime);
        int rawScore = ResolveRawScore(score);
        int maxScoreAtOutcome = timeline->GetMaxScoreAtTime(outcomeTime, rawScore);
        if (maxScoreAtOutcome <= 0)
        {
            return std::nullopt;
        }

        double ratio = static_cast<double>(rawScore) / static_cast<double>(maxScoreAtOutcome);
        return std::clamp(ratio, 0.0, 1.0);
    }

    bool BeatmapScoreTimelineService::NeedsPartialAccuracy(const Data::Score& score)
    {
        auto outcome = Core::Gameplay::FromString(score.playOutcome);
        return outcome != Core::Gameplay::ScoreSaberPlayOutcome::Clear &&
               score.playOutcomeTime.has_value() &&
               *score.playOutcomeTime > 0.0;
    }

    std::optional<ResolvedBeatmapMap> BeatmapScoreTimelineService::ResolveMap(
        const std::string& songHash,
        GlobalNamespace::BeatmapDifficulty difficulty,
        const std::string& characteristic) const
    {
        std::string hash = Trim(songHash);
        if (hash.empty())
        {
            return std::nullopt;
        }

        GlobalNamespace::BeatmapLevel* level = nullptr;
        if (StartsWithIgnoreCase(hash, "ost_"))
        {
            if (_beatmapLevelsModel)
            {
                level = _beatmapLevelsModel->GetBeatmapLevel(StringW(hash.substr(4)));
            }
        }
        else
        {
            level = SongCore::API::Loading::GetLevelByHash(ToUpper(hash));
            if (!level && _beatmapLevelsModel)
            {
                level = _beatmapLevelsModel->GetBeatmapLevel(StringW("custom_level_" + ToUpper(hash)));
            }
        }

        if (!level)
        {
            return std::nullopt;
        }

        auto* datas = level->_beatmapBasicDatas;
        if (!datas)
        {
            return std::nullopt;
        }

        auto enumerator = datas->GetEnumerator();
        while (enumerator.MoveNext())
        {
            auto entry = enumerator.get_Current();
            auto charSo = entry.get_Key().Item1;
            auto diff = entry.get_Key().Item2;
            if (diff != difficulty)
            {
                continue;
            }
            std::string charName = charSo && charSo->serializedName
                ? static_cast<std::string>(charSo->serializedName)
                : "";
            if (EqualsIgnoreCase(charName, characteristic))
            {
                GlobalNamespace::BeatmapKey key(charSo.ptr(), diff, level->levelID);
                return ResolvedBeatmapMap{level, key};
            }
        }
        return std::nullopt;
    }
}
