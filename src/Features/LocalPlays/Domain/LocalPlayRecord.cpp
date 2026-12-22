#include "Features/LocalPlays/Domain/LocalPlayRecord.hpp"

#include <beatsaber-hook/shared/config/rapidjson-utils.hpp>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/document.h>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/prettywriter.h>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/stringbuffer.h>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/writer.h>
#include <fmt/format.h>
#include <paper2_scotland2/shared/string_convert.hpp>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>

namespace ScoreSaber::Features::LocalPlays::Domain
{
    namespace
    {
        std::string JoinMods(const std::vector<std::string>& mods)
        {
            std::string joined;
            for (size_t i = 0; i < mods.size(); ++i)
            {
                if (i > 0) joined += ",";
                joined += mods[i];
            }
            return joined;
        }

        double SafeDouble(double value)
        {
            return std::isfinite(value) ? value : 0.0;
        }

        template <typename TWriter>
        void WriteDoubleArray(TWriter& writer, const char* key, const std::vector<double>& values)
        {
            writer.Key(key);
            writer.StartArray();
            for (double v : values) writer.Double(SafeDouble(v));
            writer.EndArray();
        }

        template <typename TWriter>
        void WriteOptionalDoubleArray(TWriter& writer, const char* key, const std::vector<std::optional<double>>& values)
        {
            writer.Key(key);
            writer.StartArray();
            for (const auto& v : values)
            {
                if (v.has_value() && std::isfinite(*v)) writer.Double(*v);
                else writer.Null();
            }
            writer.EndArray();
        }

        std::string ReadStringField(const rapidjson::Value& obj, const char* name)
        {
            auto it = obj.FindMember(name);
            if (it != obj.MemberEnd() && it->value.IsString())
            {
                return std::string(it->value.GetString(), it->value.GetStringLength());
            }
            return "";
        }

        int ReadIntField(const rapidjson::Value& obj, const char* name, int fallback = 0)
        {
            auto it = obj.FindMember(name);
            if (it != obj.MemberEnd() && it->value.IsNumber())
            {
                return it->value.GetInt();
            }
            return fallback;
        }

        double ReadDoubleField(const rapidjson::Value& obj, const char* name, double fallback = 0.0)
        {
            auto it = obj.FindMember(name);
            if (it != obj.MemberEnd() && it->value.IsNumber())
            {
                return it->value.GetDouble();
            }
            return fallback;
        }

        bool ReadBoolField(const rapidjson::Value& obj, const char* name, bool fallback = false)
        {
            auto it = obj.FindMember(name);
            if (it != obj.MemberEnd() && it->value.IsBool())
            {
                return it->value.GetBool();
            }
            return fallback;
        }

        int64_t DaysFromCivil(int y, unsigned m, unsigned d)
        {
            y -= m <= 2;
            const int era = (y >= 0 ? y : y - 399) / 400;
            const unsigned yoe = static_cast<unsigned>(y - era * 400);
            const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
            const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
            return static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
        }
    }

    double LocalPlayRecord::DisplayAccuracy() const
    {
        if (playOutcome != Core::Gameplay::ScoreSaberPlayOutcome::Clear && partialAccuracy.has_value())
        {
            return *partialAccuracy;
        }
        return fullMapAccuracy;
    }

    Data::Score LocalPlayRecord::ToLeaderboardScore(const Data::LeaderboardPlayer* playerFallback, bool hasReplayFile) const
    {
        Data::LeaderboardPlayer player;
        if (playerFallback)
        {
            player.id = !playerId.empty() ? playerId : playerFallback->id;
            if (playerFallback->name.has_value() && !playerFallback->name->empty())
            {
                player.name = playerFallback->name;
            }
            else
            {
                player.name = Paper::StringConvert::from_utf8(playerName);
            }
            player.country = playerFallback->country;
            player.role = playerFallback->role;
            player.profilePicture = playerFallback->profilePicture;
            player.permissions = playerFallback->permissions;
        }
        else
        {
            player.id = playerId;
            player.name = Paper::StringConvert::from_utf8(playerName);
        }

        Data::Score score;
        score.id = serverScoreId.value_or(0);
        score.leaderboardPlayerInfo = std::move(player);
        score.rank = 0;
        score.baseScore = unmodifiedScore;
        score.modifiedScore = modifiedScore;
        score.pp = 0.0;
        score.weight = 0.0;
        score.modifiers = JoinMods(mods);
        score.multiplier = unmodifiedScore > 0 ? static_cast<double>(modifiedScore) / static_cast<double>(unmodifiedScore) : 1.0;
        score.badCuts = badCuts;
        score.missedNotes = missedNotes;
        score.maxCombo = maxCombo;
        score.fullCombo = fullCombo;
        score.hmd = 0;
        score.deviceHmd = deviceHmd;
        score.deviceControllerLeft = deviceControllerLeft;
        score.deviceControllerRight = deviceControllerRight;
        score.personalBest = false;
        score.playOutcome = Core::Gameplay::ToString(playOutcome);
        score.playOutcomeTime = playOutcomeTime;
        score.hasReplay = hasReplayFile;
        score.timeSet = createdAtUtc;
        return score;
    }

    std::string LocalLeaderboardPlaysFile::ToJson() const
    {
        rapidjson::StringBuffer buffer;
        rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);

        writer.StartObject();
        writer.Key("version"); writer.Int(version);
        writer.Key("songHash"); writer.String(songHash.c_str(), static_cast<rapidjson::SizeType>(songHash.size()));
        writer.Key("difficulty"); writer.Int(difficulty);
        writer.Key("gameMode"); writer.String(gameMode.c_str(), static_cast<rapidjson::SizeType>(gameMode.size()));
        writer.Key("plays");
        writer.StartArray();
        for (const auto& p : plays)
        {
            writer.StartObject();
            writer.Key("playId"); writer.String(p.playId.c_str(), static_cast<rapidjson::SizeType>(p.playId.size()));
            if (p.serverScoreId.has_value())
            {
                writer.Key("serverScoreId"); writer.Int(*p.serverScoreId);
            }
            writer.Key("playerId"); writer.String(p.playerId.c_str(), static_cast<rapidjson::SizeType>(p.playerId.size()));
            writer.Key("playerName"); writer.String(p.playerName.c_str(), static_cast<rapidjson::SizeType>(p.playerName.size()));
            writer.Key("createdAtUtc"); writer.String(p.createdAtUtc.c_str(), static_cast<rapidjson::SizeType>(p.createdAtUtc.size()));
            writer.Key("songHash"); writer.String(p.songHash.c_str(), static_cast<rapidjson::SizeType>(p.songHash.size()));
            writer.Key("difficulty"); writer.Int(p.difficulty);
            writer.Key("gameMode"); writer.String(p.gameMode.c_str(), static_cast<rapidjson::SizeType>(p.gameMode.size()));
            writer.Key("songName"); writer.String(p.songName.c_str(), static_cast<rapidjson::SizeType>(p.songName.size()));
            writer.Key("songSubName"); writer.String(p.songSubName.c_str(), static_cast<rapidjson::SizeType>(p.songSubName.size()));
            writer.Key("songAuthorName"); writer.String(p.songAuthorName.c_str(), static_cast<rapidjson::SizeType>(p.songAuthorName.size()));
            writer.Key("levelAuthorName"); writer.String(p.levelAuthorName.c_str(), static_cast<rapidjson::SizeType>(p.levelAuthorName.size()));
            writer.Key("bpm"); writer.Int(p.bpm);
            writer.Key("unmodifiedScore"); writer.Int(p.unmodifiedScore);
            writer.Key("modifiedScore"); writer.Int(p.modifiedScore);
            writer.Key("fullMapMaxScore"); writer.Int(p.fullMapMaxScore);
            writer.Key("maxScoreAtOutcome"); writer.Int(p.maxScoreAtOutcome);
            writer.Key("fullMapAccuracy"); writer.Double(SafeDouble(p.fullMapAccuracy));
            if (p.partialAccuracy.has_value())
            {
                writer.Key("partialAccuracy"); writer.Double(SafeDouble(*p.partialAccuracy));
            }
            writer.Key("mods");
            writer.StartArray();
            for (const auto& m : p.mods) writer.String(m.c_str(), static_cast<rapidjson::SizeType>(m.size()));
            writer.EndArray();
            writer.Key("badCuts"); writer.Int(p.badCuts);
            writer.Key("missedNotes"); writer.Int(p.missedNotes);
            writer.Key("maxCombo"); writer.Int(p.maxCombo);
            writer.Key("fullCombo"); writer.Bool(p.fullCombo);
            std::string outcomeStr = Core::Gameplay::ToString(p.playOutcome);
            writer.Key("playOutcome"); writer.String(outcomeStr.c_str(), static_cast<rapidjson::SizeType>(outcomeStr.size()));
            writer.Key("playOutcomeTime"); writer.Double(SafeDouble(p.playOutcomeTime));
            writer.Key("deviceHmd"); writer.String(p.deviceHmd.c_str(), static_cast<rapidjson::SizeType>(p.deviceHmd.size()));
            writer.Key("deviceControllerLeft"); writer.String(p.deviceControllerLeft.c_str(), static_cast<rapidjson::SizeType>(p.deviceControllerLeft.size()));
            writer.Key("deviceControllerRight"); writer.String(p.deviceControllerRight.c_str(), static_cast<rapidjson::SizeType>(p.deviceControllerRight.size()));
            if (!p.replayFileName.empty())
            {
                writer.Key("replayFileName"); writer.String(p.replayFileName.c_str(), static_cast<rapidjson::SizeType>(p.replayFileName.size()));
            }
            if (!p.statsFileName.empty())
            {
                writer.Key("statsFileName"); writer.String(p.statsFileName.c_str(), static_cast<rapidjson::SizeType>(p.statsFileName.size()));
            }
            writer.Key("uploaded"); writer.Bool(p.uploaded);
            writer.EndObject();
        }
        writer.EndArray();
        writer.EndObject();

        return std::string(buffer.GetString(), buffer.GetSize());
    }

    std::optional<LocalLeaderboardPlaysFile> LocalLeaderboardPlaysFile::FromJson(std::string_view json)
    {
        rapidjson::Document doc;
        doc.Parse(json.data(), json.size());
        if (doc.HasParseError() || !doc.IsObject()) return std::nullopt;

        LocalLeaderboardPlaysFile file;
        file.version = ReadIntField(doc, "version", 1);
        file.songHash = ReadStringField(doc, "songHash");
        file.difficulty = ReadIntField(doc, "difficulty", 0);
        file.gameMode = ReadStringField(doc, "gameMode");

        auto playsIt = doc.FindMember("plays");
        if (playsIt != doc.MemberEnd() && playsIt->value.IsArray())
        {
            for (const auto& item : playsIt->value.GetArray())
            {
                if (!item.IsObject()) continue;
                LocalPlayRecord p;
                p.playId = ReadStringField(item, "playId");
                if (auto it = item.FindMember("serverScoreId"); it != item.MemberEnd() && it->value.IsInt())
                {
                    p.serverScoreId = it->value.GetInt();
                }
                p.playerId = ReadStringField(item, "playerId");
                p.playerName = ReadStringField(item, "playerName");
                p.createdAtUtc = ReadStringField(item, "createdAtUtc");
                p.songHash = ReadStringField(item, "songHash");
                p.difficulty = ReadIntField(item, "difficulty", 0);
                p.gameMode = ReadStringField(item, "gameMode");
                p.songName = ReadStringField(item, "songName");
                p.songSubName = ReadStringField(item, "songSubName");
                p.songAuthorName = ReadStringField(item, "songAuthorName");
                p.levelAuthorName = ReadStringField(item, "levelAuthorName");
                p.bpm = ReadIntField(item, "bpm", 0);
                p.unmodifiedScore = ReadIntField(item, "unmodifiedScore", 0);
                p.modifiedScore = ReadIntField(item, "modifiedScore", 0);
                p.fullMapMaxScore = ReadIntField(item, "fullMapMaxScore", 0);
                p.maxScoreAtOutcome = ReadIntField(item, "maxScoreAtOutcome", 0);
                p.fullMapAccuracy = ReadDoubleField(item, "fullMapAccuracy", 0.0);
                if (auto it = item.FindMember("partialAccuracy"); it != item.MemberEnd() && it->value.IsNumber())
                {
                    p.partialAccuracy = it->value.GetDouble();
                }
                if (auto it = item.FindMember("mods"); it != item.MemberEnd() && it->value.IsArray())
                {
                    for (const auto& modVal : it->value.GetArray())
                    {
                        if (modVal.IsString())
                        {
                            p.mods.emplace_back(modVal.GetString(), modVal.GetStringLength());
                        }
                    }
                }
                p.badCuts = ReadIntField(item, "badCuts", 0);
                p.missedNotes = ReadIntField(item, "missedNotes", 0);
                p.maxCombo = ReadIntField(item, "maxCombo", 0);
                p.fullCombo = ReadBoolField(item, "fullCombo", false);
                p.playOutcome = Core::Gameplay::FromString(ReadStringField(item, "playOutcome"));
                p.playOutcomeTime = ReadDoubleField(item, "playOutcomeTime", 0.0);
                p.deviceHmd = ReadStringField(item, "deviceHmd");
                p.deviceControllerLeft = ReadStringField(item, "deviceControllerLeft");
                p.deviceControllerRight = ReadStringField(item, "deviceControllerRight");
                p.replayFileName = ReadStringField(item, "replayFileName");
                p.statsFileName = ReadStringField(item, "statsFileName");
                p.uploaded = ReadBoolField(item, "uploaded", false);
                file.plays.push_back(std::move(p));
            }
        }
        return file;
    }

    std::string ScoreStatsToJson(const Core::Api::Generated::ScoreStatsResponse& stats)
    {
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);

        writer.StartObject();
        writer.Key("totalScore"); writer.Double(SafeDouble(stats.TotalScore));
        writer.Key("maxScore"); writer.Double(SafeDouble(stats.MaxScore));
        writer.Key("passed"); writer.Bool(stats.Passed);
        writer.Key("failTime"); writer.Double(SafeDouble(stats.FailTime));
        writer.Key("endTime"); writer.Double(SafeDouble(stats.EndTime));
        writer.Key("maxCombo"); writer.Double(SafeDouble(stats.MaxCombo));
        if (stats.Max115Streak.has_value())
        {
            writer.Key("max115Streak"); writer.Double(SafeDouble(*stats.Max115Streak));
        }
        writer.Key("fcAcc"); writer.Double(SafeDouble(stats.FcAcc));
        writer.Key("accLeft"); writer.Double(SafeDouble(stats.AccLeft));
        writer.Key("accRight"); writer.Double(SafeDouble(stats.AccRight));
        writer.Key("leftPreswing"); writer.Double(SafeDouble(stats.LeftPreswing));
        writer.Key("rightPreswing"); writer.Double(SafeDouble(stats.RightPreswing));
        writer.Key("leftPostswing"); writer.Double(SafeDouble(stats.LeftPostswing));
        writer.Key("rightPostswing"); writer.Double(SafeDouble(stats.RightPostswing));
        writer.Key("leftTimeDependence"); writer.Double(SafeDouble(stats.LeftTimeDependence));
        writer.Key("rightTimeDependence"); writer.Double(SafeDouble(stats.RightTimeDependence));
        writer.Key("leftTiming"); writer.Double(SafeDouble(stats.LeftTiming));
        writer.Key("rightTiming"); writer.Double(SafeDouble(stats.RightTiming));
        WriteDoubleArray(writer, "leftAverageCut", stats.LeftAverageCut);
        WriteDoubleArray(writer, "rightAverageCut", stats.RightAverageCut);
        writer.Key("leftMiss"); writer.Double(SafeDouble(stats.LeftMiss));
        writer.Key("rightMiss"); writer.Double(SafeDouble(stats.RightMiss));
        writer.Key("leftBadCuts"); writer.Double(SafeDouble(stats.LeftBadCuts));
        writer.Key("rightBadCuts"); writer.Double(SafeDouble(stats.RightBadCuts));
        writer.Key("leftBombs"); writer.Double(SafeDouble(stats.LeftBombs));
        writer.Key("rightBombs"); writer.Double(SafeDouble(stats.RightBombs));
        writer.Key("leftSaberHitOffset"); writer.Double(SafeDouble(stats.LeftSaberHitOffset));
        writer.Key("rightSaberHitOffset"); writer.Double(SafeDouble(stats.RightSaberHitOffset));
        writer.Key("noteSpawnOffset"); writer.Double(SafeDouble(stats.NoteSpawnOffset));
        writer.Key("jumpDistance"); writer.Double(SafeDouble(stats.JumpDistance));
        writer.Key("pauseCount"); writer.Double(SafeDouble(stats.PauseCount));
        writer.Key("pauseTotalDurationSeconds"); writer.Double(SafeDouble(stats.PauseTotalDurationSeconds));
        writer.Key("averageHeight"); writer.Double(SafeDouble(stats.AverageHeight));

        writer.Key("averageHeadPosition");
        writer.StartObject();
        writer.Key("x"); writer.Double(SafeDouble(stats.AverageHeadPosition.X));
        writer.Key("y"); writer.Double(SafeDouble(stats.AverageHeadPosition.Y));
        writer.Key("z"); writer.Double(SafeDouble(stats.AverageHeadPosition.Z));
        writer.EndObject();

        WriteDoubleArray(writer, "scoreGraph", stats.ScoreGraph);

        writer.Key("gridCutDetails");
        writer.StartObject();
        writer.Key("grid");
        writer.StartArray();
        for (const auto& cell : stats.GridCutDetails.Grid)
        {
            writer.StartObject();
            writer.Key("count"); writer.Double(SafeDouble(cell.Count));
            writer.Key("avgScore"); writer.Double(SafeDouble(cell.AvgScore));
            writer.Key("left");
            writer.StartArray();
            for (const auto& d : cell.Left)
            {
                writer.StartObject();
                writer.Key("count"); writer.Double(SafeDouble(d.Count));
                writer.Key("avgScore"); writer.Double(SafeDouble(d.AvgScore));
                writer.Key("avgCutAngle"); writer.Double(SafeDouble(d.AvgCutAngle));
                writer.Key("avgCutOffset"); writer.Double(SafeDouble(d.AvgCutOffset));
                WriteDoubleArray(writer, "avgCutScore", d.AvgCutScore);
                writer.EndObject();
            }
            writer.EndArray();
            writer.Key("right");
            writer.StartArray();
            for (const auto& d : cell.Right)
            {
                writer.StartObject();
                writer.Key("count"); writer.Double(SafeDouble(d.Count));
                writer.Key("avgScore"); writer.Double(SafeDouble(d.AvgScore));
                writer.Key("avgCutAngle"); writer.Double(SafeDouble(d.AvgCutAngle));
                writer.Key("avgCutOffset"); writer.Double(SafeDouble(d.AvgCutOffset));
                WriteDoubleArray(writer, "avgCutScore", d.AvgCutScore);
                writer.EndObject();
            }
            writer.EndArray();
            writer.EndObject();
        }
        writer.EndArray();
        writer.Key("summaryGrids");
        writer.StartArray();
        for (const auto& sg : stats.GridCutDetails.SummaryGrids)
        {
            writer.StartArray();
            for (const auto& cell : sg)
            {
                writer.StartObject();
                writer.Key("count"); writer.Double(SafeDouble(cell.Count));
                writer.Key("avgScore"); writer.Double(SafeDouble(cell.AvgScore));
                writer.EndObject();
            }
            writer.EndArray();
        }
        writer.EndArray();
        writer.EndObject();

        writer.Key("handSummary");
        writer.StartArray();
        for (const auto& item : stats.HandSummary)
        {
            writer.StartObject();
            writer.Key("label"); writer.String(item.Label.c_str(), static_cast<rapidjson::SizeType>(item.Label.size()));
            writer.Key("left");
            writer.StartObject();
            writer.Key("count"); writer.Double(SafeDouble(item.Left.Count));
            writer.Key("avgScore"); writer.Double(SafeDouble(item.Left.AvgScore));
            writer.Key("avgTd"); writer.Double(SafeDouble(item.Left.AvgTd));
            writer.EndObject();
            writer.Key("right");
            writer.StartObject();
            writer.Key("count"); writer.Double(SafeDouble(item.Right.Count));
            writer.Key("avgScore"); writer.Double(SafeDouble(item.Right.AvgScore));
            writer.Key("avgTd"); writer.Double(SafeDouble(item.Right.AvgTd));
            writer.EndObject();
            writer.EndObject();
        }
        writer.EndArray();

        writer.Key("accuracyDistribution");
        writer.StartObject();
        writer.Key("leftTotal"); writer.Double(SafeDouble(stats.AccuracyDistribution.LeftTotal));
        writer.Key("rightTotal"); writer.Double(SafeDouble(stats.AccuracyDistribution.RightTotal));
        WriteDoubleArray(writer, "leftCount", stats.AccuracyDistribution.LeftCount);
        WriteDoubleArray(writer, "rightCount", stats.AccuracyDistribution.RightCount);
        WriteOptionalDoubleArray(writer, "leftTd", stats.AccuracyDistribution.LeftTd);
        WriteOptionalDoubleArray(writer, "rightTd", stats.AccuracyDistribution.RightTd);
        WriteOptionalDoubleArray(writer, "timingStdDev", stats.AccuracyDistribution.TimingStdDev);
        writer.EndObject();

        writer.Key("accuracyTimeline");
        writer.StartObject();
        WriteDoubleArray(writer, "times", stats.AccuracyTimeline.Times);
        writer.Key("left");
        writer.StartObject();
        WriteDoubleArray(writer, "fullSwing", stats.AccuracyTimeline.Left.FullSwing);
        WriteDoubleArray(writer, "actual", stats.AccuracyTimeline.Left.Actual);
        writer.EndObject();
        writer.Key("right");
        writer.StartObject();
        WriteDoubleArray(writer, "fullSwing", stats.AccuracyTimeline.Right.FullSwing);
        WriteDoubleArray(writer, "actual", stats.AccuracyTimeline.Right.Actual);
        writer.EndObject();
        writer.Key("total");
        writer.StartObject();
        WriteDoubleArray(writer, "fullSwing", stats.AccuracyTimeline.Total.FullSwing);
        WriteDoubleArray(writer, "actual", stats.AccuracyTimeline.Total.Actual);
        writer.EndObject();
        writer.EndObject();

        writer.Key("underswingStats");
        writer.StartObject();
        writer.Key("count"); writer.Double(SafeDouble(stats.UnderswingStats.Count));
        writer.Key("fcScore"); writer.Double(SafeDouble(stats.UnderswingStats.FcScore));
        writer.Key("fullSwingScore"); writer.Double(SafeDouble(stats.UnderswingStats.FullSwingScore));
        writer.Key("fullSwingFcScore"); writer.Double(SafeDouble(stats.UnderswingStats.FullSwingFcScore));
        writer.Key("maxCutScore"); writer.Double(SafeDouble(stats.UnderswingStats.MaxCutScore));
        writer.Key("fcAcc"); writer.Double(SafeDouble(stats.UnderswingStats.FcAcc));
        writer.Key("fullSwingAcc"); writer.Double(SafeDouble(stats.UnderswingStats.FullSwingAcc));
        writer.Key("fullSwingFcAcc"); writer.Double(SafeDouble(stats.UnderswingStats.FullSwingFcAcc));
        writer.EndObject();

        writer.EndObject();
        return std::string(buffer.GetString(), buffer.GetSize());
    }

    int64_t ParseIsoTimestampSeconds(std::string_view isoUtc)
    {
        if (isoUtc.size() < 19) return 0;
        int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
        if (std::sscanf(std::string(isoUtc).c_str(), "%d-%d-%dT%d:%d:%d", &year, &month, &day, &hour, &minute, &second) != 6)
        {
            return 0;
        }
        int64_t days = DaysFromCivil(year, static_cast<unsigned>(month), static_cast<unsigned>(day));
        return days * 86400 + hour * 3600 + minute * 60 + second;
    }

    std::string FormatUtcIsoNow()
    {
        auto now = std::chrono::system_clock::now();
        auto secs = std::chrono::time_point_cast<std::chrono::seconds>(now);
        auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now - secs).count();
        std::time_t tt = std::chrono::system_clock::to_time_t(now);
        std::tm utc{};
        gmtime_r(&tt, &utc);
        return fmt::format("{:04d}-{:02d}-{:02d}T{:02d}:{:02d}:{:02d}.{:03d}Z",
            utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
            utc.tm_hour, utc.tm_min, utc.tm_sec, static_cast<int>(millis));
    }

    std::string FormatUtcCompactNow()
    {
        auto now = std::chrono::system_clock::now();
        std::time_t tt = std::chrono::system_clock::to_time_t(now);
        std::tm utc{};
        gmtime_r(&tt, &utc);
        return fmt::format("{:04d}{:02d}{:02d}T{:02d}{:02d}{:02d}Z",
            utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
            utc.tm_hour, utc.tm_min, utc.tm_sec);
    }
}
