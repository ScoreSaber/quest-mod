#include "Features/Replays/Stats/ReplayStatsCalculator.hpp"

#include "Features/Replays/Format/ReplayScoringTypes.hpp"
#include "Utils/Versions.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace ScoreSaber::ReplaySystem::Stats
{
    using namespace ScoreSaber::Core::Api::Generated;
    using namespace ScoreSaber::Data::Private;

    namespace
    {
        constexpr int NormalMaxBeforeCutScore = 70;
        constexpr int NormalMaxAfterCutScore = 30;
        constexpr double SaberLength = 0.995;
        constexpr int AccTimelineResolution = 100;
        constexpr double SmoothPeriodPct = 0.02;
        constexpr double WeightSteepness = 3.0;
        constexpr double Pi = 3.14159265358979323846;

        constexpr int SummaryMidlanes = 0;
        constexpr int SummaryOuterlanes = 1;
        constexpr int SummaryCrossovers = 2;
        constexpr int SummaryForehands = 3;
        constexpr int SummaryBackhands = 4;
        constexpr const char* SummaryLabels[5] = {"midlanes", "outerlanes", "crossovers", "forehands", "backhands"};

        int MapCutDirectionToGrid(int cutDirection)
        {
            switch (cutDirection)
            {
                case 4: return 0;
                case 0: return 1;
                case 5: return 2;
                case 2: return 3;
                case 8: return 4;
                case 3: return 5;
                case 6: return 6;
                case 1: return 7;
                case 7: return 8;
                default: return 4;
            }
        }

        bool EqualsIgnoreCase(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i)
            {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                {
                    return false;
                }
            }
            return true;
        }

        double LerpUnclamped(double a, double b, double t)
        {
            return a + (b - a) * t;
        }

        int RoundJs(double value)
        {
            return static_cast<int>(std::floor(value + 0.5));
        }

        int ClampInt(int value, int minVal, int maxVal)
        {
            return value < minVal ? minVal : (value > maxVal ? maxVal : value);
        }

        struct MultiplierCounter
        {
            int multiplier = 1;
            int progress = 0;
            int maxProgress = 2;

            void Increase()
            {
                if (multiplier >= 8) return;
                progress++;
                if (progress >= maxProgress)
                {
                    multiplier *= 2;
                    progress = 0;
                    maxProgress = multiplier * 2;
                }
            }

            void Decrease()
            {
                progress = 0;
                if (multiplier > 1)
                {
                    multiplier /= 2;
                    maxProgress = multiplier * 2;
                }
            }
        };

        struct NoteScoreDefinition
        {
            int maxCenterDistanceCutScore = 0;
            int minBeforeCutScore = 0;
            int maxBeforeCutScore = 0;
            int minAfterCutScore = 0;
            int maxAfterCutScore = 0;
            int fixedCutScore = 0;
            int maxPossibleScore = 0;

            NoteScoreDefinition(int maxCenter, int minBefore, int maxBefore, int minAfter, int maxAfter, int fixedScore)
                : maxCenterDistanceCutScore(maxCenter),
                  minBeforeCutScore(minBefore),
                  maxBeforeCutScore(maxBefore),
                  minAfterCutScore(minAfter),
                  maxAfterCutScore(maxAfter),
                  fixedCutScore(fixedScore),
                  maxPossibleScore(fixedScore + maxCenter + maxBefore + maxAfter)
            {
            }
        };

        struct CutScoreComponents
        {
            int before = 0;
            int after = 0;
            int acc = 0;
            int total = 0;

            CutScoreComponents(int b, int a, int c)
                : before(b), after(a), acc(c), total(b + a + c)
            {
            }
        };

        struct NoteStruct
        {
            int score = 0;
            float time = 0.0f;
            bool isBlock = false;
            int scoringType = 0;
            double accuracy = 0.0;
            int totalScore = 0;
            int maxScore = 0;
            int combo = 0;
            double energy = 0.5;
        };

        struct SimulationResult
        {
            std::vector<NoteStruct> structs;
            int maxCombo = 0;
            std::optional<double> max115Streak;
            double fcAcc = 1.0;
        };

        struct DirectionalGridCutAccumulator
        {
            int count = 0;
            double score = 0.0;
            double before = 0.0;
            double after = 0.0;
            double accuracy = 0.0;
            double angleX = 0.0;
            double angleY = 0.0;
            double offset = 0.0;
        };

        struct GridCellAccumulator
        {
            int count = 0;
            double score = 0.0;
            std::array<DirectionalGridCutAccumulator, 9> left{};
            std::array<DirectionalGridCutAccumulator, 9> right{};
        };

        NoteScoreDefinition GetScoreDefinition(const std::optional<int>& scoringType, bool pre140)
        {
            int value = scoringType.value_or(static_cast<int>(ScoringType_1_40::Normal));
            if (pre140)
            {
                switch (static_cast<ScoringType_pre1_40>(value))
                {
                    case ScoringType_pre1_40::Ignore:
                    case ScoringType_pre1_40::NoScore:
                        return {0, 0, 0, 0, 0, 0};
                    case ScoringType_pre1_40::SliderHead:
                        return {15, 0, 70, 30, 30, 0};
                    case ScoringType_pre1_40::SliderTail:
                        return {15, 70, 70, 0, 30, 0};
                    case ScoringType_pre1_40::BurstSliderHead:
                        return {15, 0, 70, 0, 0, 0};
                    case ScoringType_pre1_40::BurstSliderElement:
                        return {0, 0, 0, 0, 0, 20};
                    default:
                        return {15, 0, 70, 0, 30, 0};
                }
            }

            switch (static_cast<ScoringType_1_40>(value))
            {
                case ScoringType_1_40::Ignore:
                case ScoringType_1_40::NoScore:
                    return {0, 0, 0, 0, 0, 0};
                case ScoringType_1_40::ArcHead:
                case ScoringType_1_40::ChainHeadArcHead:
                    return {15, 0, 70, 30, 30, 0};
                case ScoringType_1_40::ArcTail:
                    return {15, 70, 70, 0, 30, 0};
                case ScoringType_1_40::ChainHead:
                    return {15, 0, 70, 0, 0, 0};
                case ScoringType_1_40::ChainLink:
                case ScoringType_1_40::ChainLinkArcHead:
                    return {0, 0, 0, 0, 0, 20};
                case ScoringType_1_40::ArcHeadArcTail:
                case ScoringType_1_40::ChainHeadArcTail:
                case ScoringType_1_40::ChainHeadArcHeadArcTail:
                    return {15, 70, 70, 30, 30, 0};
                default:
                    return {15, 0, 70, 0, 30, 0};
            }
        }

        bool IsChainLink(int scoringType, bool pre140)
        {
            return pre140
                ? scoringType == static_cast<int>(ScoringType_pre1_40::BurstSliderElement)
                : (scoringType == static_cast<int>(ScoringType_1_40::ChainLink) || scoringType == static_cast<int>(ScoringType_1_40::ChainLinkArcHead));
        }

        bool IsCenterAccuracyScored(const NoteScoreDefinition& def) { return def.maxCenterDistanceCutScore > 0 && def.fixedCutScore == 0; }
        bool IsBeforeCutScored(const NoteScoreDefinition& def) { return def.minBeforeCutScore < def.maxBeforeCutScore; }
        bool IsAfterCutScored(const NoteScoreDefinition& def) { return def.minAfterCutScore < def.maxAfterCutScore; }

        int CalculateCenterAccuracyScore(const NoteEvent& note, const NoteScoreDefinition& def)
        {
            double ratio = std::max(0.0, std::min(1.0, static_cast<double>(note.CutDistanceToCenter) / 0.3));
            return RoundJs(def.maxCenterDistanceCutScore * (1.0 - ratio));
        }

        CutScoreComponents CalculateGoodCutScore(const NoteEvent& note, const NoteScoreDefinition& def)
        {
            int before = ClampInt(
                RoundJs(LerpUnclamped(def.minBeforeCutScore, def.maxBeforeCutScore, note.BeforeCutRating)),
                def.minBeforeCutScore,
                def.maxBeforeCutScore);
            int after = ClampInt(
                RoundJs(LerpUnclamped(def.minAfterCutScore, def.maxAfterCutScore, note.AfterCutRating)),
                def.minAfterCutScore,
                def.maxAfterCutScore);
            int acc = def.fixedCutScore > 0
                ? def.fixedCutScore
                : CalculateCenterAccuracyScore(note, def);
            return {before, after, acc};
        }

        int CalculateNoteScore(const NoteEvent& note, bool pre140)
        {
            switch (note.EventType)
            {
                case NoteEventType::GoodCut:
                    return CalculateGoodCutScore(note, GetScoreDefinition(note.TheNoteID.ScoringType, pre140)).total;
                case NoteEventType::BadCut:
                    return -2;
                case NoteEventType::Miss:
                    return -3;
                case NoteEventType::Bomb:
                    return -4;
                default:
                    return -1;
            }
        }

        bool DetectPoodle(const std::vector<NoteEvent>& notes, bool pre140)
        {
            std::map<std::tuple<int, int, int, int, int>, float> seen;
            for (const auto& n : notes)
            {
                int st = n.TheNoteID.ScoringType.value_or(static_cast<int>(ScoringType_1_40::Normal));
                if (IsChainLink(st, pre140)) continue;

                auto key = std::make_tuple(n.TheNoteID.LineLayer, n.TheNoteID.LineIndex, n.TheNoteID.ColorType, n.TheNoteID.CutDirection, st);
                auto it = seen.find(key);
                if (it != seen.end() && std::abs(n.Time - it->second) < 0.01f)
                {
                    return true;
                }
                seen[key] = n.Time;
            }
            return false;
        }

        bool ReplayPassed(const Metadata& metadata)
        {
            bool hasNoFail = false;
            for (const auto& mod : metadata.Modifiers)
            {
                if (EqualsIgnoreCase(mod, "NF"))
                {
                    hasNoFail = true;
                    break;
                }
            }
            return metadata.FailTime < 0.01f || hasNoFail;
        }

        const VRPoseGroup* NearestPose(const std::vector<VRPoseGroup>& poses, float time)
        {
            if (poses.empty()) return nullptr;
            size_t lo = 0;
            size_t hi = poses.size() - 1;
            while (lo < hi)
            {
                size_t mid = (lo + hi) >> 1;
                if (poses[mid].Time < time) lo = mid + 1;
                else hi = mid;
            }
            if (lo > 0 && std::abs(poses[lo - 1].Time - time) < std::abs(poses[lo].Time - time))
            {
                lo--;
            }
            return &poses[lo];
        }

        int GetLaneSummaryGroup(int lineIndex, int saberType)
        {
            if (saberType == 0 && lineIndex >= 2) return SummaryCrossovers;
            if (saberType == 1 && lineIndex <= 1) return SummaryCrossovers;
            if (lineIndex == 1 || lineIndex == 2) return SummaryMidlanes;
            return SummaryOuterlanes;
        }

        int GetParitySummaryGroup(const NoteEvent& note, const std::vector<VRPoseGroup>& poses)
        {
            const VRPoseGroup* pose = NearestPose(poses, note.Time);
            if (!pose)
            {
                return note.CutNormal.X < 0.0f ? SummaryForehands : SummaryBackhands;
            }

            const VRPose& controller = note.SaberType == 0 ? pose->Left : pose->Right;
            const VRRotation& q = controller.Rotation;
            double upX = 2.0 * (q.X * q.Y - q.W * q.Z);
            double upY = 1.0 - 2.0 * (q.X * q.X + q.Z * q.Z);
            double upZ = 2.0 * (q.Y * q.Z + q.W * q.X);

            double dot = upX * note.CutNormal.X + upY * note.CutNormal.Y + upZ * note.CutNormal.Z;
            return dot > 0.0 ? SummaryForehands : SummaryBackhands;
        }

        double SaberHitOffset(const NoteEvent& note, const VRPoseGroup& pose)
        {
            const VRPose& controller = note.SaberType == 0 ? pose.Left : pose.Right;
            const VRRotation& q = controller.Rotation;
            double fwdX = 2.0 * (q.X * q.Z + q.W * q.Y);
            double fwdY = 2.0 * (q.Y * q.Z - q.W * q.X);
            double fwdZ = 1.0 - 2.0 * (q.X * q.X + q.Y * q.Y);

            double dx = note.CutPoint.X - controller.Position.X;
            double dy = note.CutPoint.Y - controller.Position.Y;
            double dz = note.CutPoint.Z - controller.Position.Z;
            double projection = dx * fwdX + dy * fwdY + dz * fwdZ;
            return std::max(0.0, std::min(1.0, projection / SaberLength));
        }

        int MainGridIndex(int lineLayer, int lineIndex)
        {
            return std::max(0, std::min(11, (2 - lineLayer) * 4 + lineIndex));
        }

        double CutAngleRadians(const NoteEvent& note)
        {
            return std::atan2(static_cast<double>(note.CutNormal.X), -static_cast<double>(note.CutNormal.Y)) + Pi;
        }

        double SignedCutOffset(const NoteEvent& note)
        {
            if (!note.NotePosition.has_value())
            {
                return note.CutDistanceToCenter;
            }

            const VRPosition& pos = *note.NotePosition;
            double cutSide =
                static_cast<double>(note.CutNormal.X) * (note.CutPoint.X - pos.X) +
                static_cast<double>(note.CutNormal.Y) * (note.CutPoint.Y - pos.Y) +
                static_cast<double>(note.CutNormal.Z) * (note.CutPoint.Z - pos.Z);
            return cutSide > 0.0 ? -static_cast<double>(note.CutDistanceToCenter) : static_cast<double>(note.CutDistanceToCenter);
        }

        ScoreStatsResponseGridCutDetailsGridItemLeftItem FinishLeftDirectional(const DirectionalGridCutAccumulator& acc)
        {
            ScoreStatsResponseGridCutDetailsGridItemLeftItem item;
            if (acc.count == 0)
            {
                item.AvgCutScore = {0.0, 0.0, 0.0};
                return item;
            }
            double angle = std::atan2(acc.angleY, acc.angleX) * 180.0 / Pi;
            item.Count = acc.count;
            item.AvgScore = acc.score / acc.count;
            item.AvgCutAngle = std::fmod(angle + 360.0, 360.0);
            item.AvgCutOffset = acc.offset / acc.count;
            item.AvgCutScore = {acc.before / acc.count, acc.after / acc.count, acc.accuracy / acc.count};
            return item;
        }

        ScoreStatsResponseGridCutDetailsGridItemRightItem FinishRightDirectional(const DirectionalGridCutAccumulator& acc)
        {
            ScoreStatsResponseGridCutDetailsGridItemRightItem item;
            if (acc.count == 0)
            {
                item.AvgCutScore = {0.0, 0.0, 0.0};
                return item;
            }
            double angle = std::atan2(acc.angleY, acc.angleX) * 180.0 / Pi;
            item.Count = acc.count;
            item.AvgScore = acc.score / acc.count;
            item.AvgCutAngle = std::fmod(angle + 360.0, 360.0);
            item.AvgCutOffset = acc.offset / acc.count;
            item.AvgCutScore = {acc.before / acc.count, acc.after / acc.count, acc.accuracy / acc.count};
            return item;
        }

        double DistanceWeight(double distance, double bellWidth)
        {
            double divider = -(2.0 * std::pow(bellWidth, WeightSteepness));
            double sqr = distance * distance;
            return std::exp(std::pow(sqr, WeightSteepness / 2.0) / divider);
        }

        std::optional<double> StandardDeviation(const std::vector<double>& values, double mean)
        {
            if (values.empty()) return std::nullopt;
            double sqrSum = 0.0;
            for (double v : values)
            {
                double d = v - mean;
                sqrSum += d * d;
            }
            return std::sqrt(sqrSum / static_cast<double>(values.size()));
        }

        SimulationResult Simulate(const std::vector<NoteEvent>& notes, bool pre140)
        {
            std::vector<NoteStruct> structs;
            structs.reserve(notes.size());
            for (const auto& note : notes)
            {
                int scoringType = note.TheNoteID.ScoringType.value_or(static_cast<int>(ScoringType_1_40::Normal));
                NoteStruct ns;
                ns.score = CalculateNoteScore(note, pre140);
                ns.time = note.Time;
                ns.isBlock = note.EventType != NoteEventType::Bomb;
                ns.scoringType = scoringType;
                structs.push_back(ns);
            }

            std::stable_sort(structs.begin(), structs.end(), [](const NoteStruct& a, const NoteStruct& b) {
                return a.time < b.time;
            });

            bool potentiallyPoodle = DetectPoodle(notes, pre140);
            MultiplierCounter normal;
            MultiplierCounter maxCounter;
            int score = 0;
            int maxScore = 0;
            int fcScore = 0;
            int combo = 0;
            int maxCombo = 0;
            int streak = 0;
            int max115Streak = 0;
            double energy = 0.5;
            double currentFcAcc = 1.0;

            for (auto& note : structs)
            {
                NoteScoreDefinition def = GetScoreDefinition(note.scoringType, pre140);
                int maxForNote = def.maxPossibleScore;
                bool isChainLink = IsChainLink(note.scoringType, pre140);

                if (note.isBlock)
                {
                    maxCounter.Increase();
                    maxScore += maxCounter.multiplier * maxForNote;
                }

                if (note.score < 0)
                {
                    normal.Decrease();
                    combo = 0;
                    if (note.isBlock)
                    {
                        fcScore += RoundJs(maxCounter.multiplier * maxForNote * currentFcAcc);
                    }

                    switch (note.score)
                    {
                        case -2:
                            energy -= isChainLink ? 0.025 : 0.1;
                            break;
                        case -3:
                        case -4:
                            energy -= isChainLink ? 0.03 : 0.15;
                            break;
                        default:
                            break;
                    }
                }
                else
                {
                    normal.Increase();
                    combo++;
                    score += normal.multiplier * note.score;
                    fcScore += maxCounter.multiplier * note.score;
                    energy += isChainLink ? (1.0 / 500.0) : 0.01;
                    if (energy > 1.0) energy = 1.0;
                }

                if (energy < 0.0) energy = 0.0;

                if (!potentiallyPoodle && !isChainLink)
                {
                    if (note.score == 115)
                    {
                        streak++;
                    }
                    else if (note.isBlock)
                    {
                        if (streak > max115Streak) max115Streak = streak;
                        streak = 0;
                    }
                }

                if (combo > maxCombo) maxCombo = combo;

                note.totalScore = score;
                note.maxScore = maxScore;
                note.combo = combo;
                note.energy = energy;
                note.accuracy = (note.isBlock && maxScore > 0) ? static_cast<double>(score) / static_cast<double>(maxScore) : 0.0;

                currentFcAcc = maxScore > 0 ? static_cast<double>(fcScore) / static_cast<double>(maxScore) : 1.0;
            }

            if (streak > max115Streak) max115Streak = streak;

            SimulationResult result;
            result.structs = std::move(structs);
            result.maxCombo = maxCombo;
            result.max115Streak = potentiallyPoodle ? std::nullopt : std::make_optional(static_cast<double>(max115Streak));
            result.fcAcc = currentFcAcc;
            return result;
        }

        void ApplyPerHand(ScoreStatsResponse& stats, const std::vector<NoteEvent>& notes, const std::vector<VRPoseGroup>& poses, bool pre140)
        {
            double leftAvg[3] = {0.0, 0.0, 0.0};
            int leftCount[3] = {0, 0, 0};
            double rightAvg[3] = {0.0, 0.0, 0.0};
            int rightCount[3] = {0, 0, 0};

            double accLeft = 0.0, accRight = 0.0, leftTd = 0.0, rightTd = 0.0;
            double leftPre = 0.0, rightPre = 0.0, leftPost = 0.0, rightPost = 0.0;
            double leftTimingSum = 0.0, rightTimingSum = 0.0;
            int leftGoodCuts = 0, rightGoodCuts = 0;
            int leftMiss = 0, rightMiss = 0, leftBadCuts = 0, rightBadCuts = 0, leftBombs = 0, rightBombs = 0;
            double leftHitOffsetSum = 0.0, rightHitOffsetSum = 0.0;
            int leftHitOffsetCount = 0, rightHitOffsetCount = 0;

            for (const auto& note : notes)
            {
                bool left = note.TheNoteID.ColorType == 0;
                switch (note.EventType)
                {
                    case NoteEventType::BadCut:
                        if (note.SaberType == 0) leftBadCuts++;
                        else rightBadCuts++;
                        break;
                    case NoteEventType::Miss:
                        if (left) leftMiss++;
                        else rightMiss++;
                        break;
                    case NoteEventType::Bomb:
                        if (left) leftBombs++;
                        else rightBombs++;
                        break;
                    case NoteEventType::GoodCut:
                    {
                        if (note.TimeDeviation.has_value())
                        {
                            if (left)
                            {
                                leftGoodCuts++;
                                leftTimingSum += *note.TimeDeviation;
                            }
                            else
                            {
                                rightGoodCuts++;
                                rightTimingSum += *note.TimeDeviation;
                            }
                        }

                        NoteScoreDefinition def = GetScoreDefinition(note.TheNoteID.ScoringType, pre140);
                        int score = CalculateNoteScore(note, pre140);
                        if (score <= 0) break;

                        CutScoreComponents cut = CalculateGoodCutScore(note, def);
                        if (left)
                        {
                            if (IsBeforeCutScored(def) && note.BeforeCutRating < 5.0f)
                            {
                                leftAvg[0] += cut.before;
                                leftPre += note.BeforeCutRating;
                                leftCount[0]++;
                            }
                            if (IsCenterAccuracyScored(def))
                            {
                                leftAvg[1] += cut.acc;
                                accLeft += score;
                                if (def.maxAfterCutScore == 0) accLeft += NormalMaxAfterCutScore;
                                if (def.maxBeforeCutScore == 0) accLeft += NormalMaxBeforeCutScore;
                                leftTd += std::abs(note.CutNormal.Z);
                                leftCount[1]++;
                            }
                            if (IsAfterCutScored(def) && note.AfterCutRating < 5.0f)
                            {
                                leftAvg[2] += cut.after;
                                leftPost += note.AfterCutRating;
                                leftCount[2]++;
                            }
                        }
                        else
                        {
                            if (IsBeforeCutScored(def) && note.BeforeCutRating < 5.0f)
                            {
                                rightAvg[0] += cut.before;
                                rightPre += note.BeforeCutRating;
                                rightCount[0]++;
                            }
                            if (IsCenterAccuracyScored(def))
                            {
                                rightAvg[1] += cut.acc;
                                accRight += score;
                                if (def.maxAfterCutScore == 0) accRight += NormalMaxAfterCutScore;
                                if (def.maxBeforeCutScore == 0) accRight += NormalMaxBeforeCutScore;
                                rightTd += std::abs(note.CutNormal.Z);
                                rightCount[1]++;
                            }
                            if (IsAfterCutScored(def) && note.AfterCutRating < 5.0f)
                            {
                                rightAvg[2] += cut.after;
                                rightPost += note.AfterCutRating;
                                rightCount[2]++;
                            }
                        }

                        if (const VRPoseGroup* pose = NearestPose(poses, note.Time))
                        {
                            double offset = SaberHitOffset(note, *pose);
                            if (left)
                            {
                                leftHitOffsetSum += offset;
                                leftHitOffsetCount++;
                            }
                            else
                            {
                                rightHitOffsetSum += offset;
                                rightHitOffsetCount++;
                            }
                        }
                        break;
                    }
                    default:
                        break;
                }
            }

            for (int i = 0; i < 3; ++i)
            {
                if (leftCount[i] > 0) leftAvg[i] /= leftCount[i];
                if (rightCount[i] > 0) rightAvg[i] /= rightCount[i];
            }

            if (leftCount[0] > 0) leftPre /= leftCount[0];
            if (rightCount[0] > 0) rightPre /= rightCount[0];
            if (leftCount[1] > 0)
            {
                accLeft /= leftCount[1];
                leftTd /= leftCount[1];
            }
            if (rightCount[1] > 0)
            {
                accRight /= rightCount[1];
                rightTd /= rightCount[1];
            }
            if (leftCount[2] > 0) leftPost /= leftCount[2];
            if (rightCount[2] > 0) rightPost /= rightCount[2];

            stats.AccLeft = accLeft;
            stats.AccRight = accRight;
            stats.LeftPreswing = leftPre;
            stats.RightPreswing = rightPre;
            stats.LeftPostswing = leftPost;
            stats.RightPostswing = rightPost;
            stats.LeftTimeDependence = leftTd;
            stats.RightTimeDependence = rightTd;
            stats.LeftTiming = leftGoodCuts > 0 ? leftTimingSum / leftGoodCuts : 0.0;
            stats.RightTiming = rightGoodCuts > 0 ? rightTimingSum / rightGoodCuts : 0.0;
            stats.LeftAverageCut = {leftAvg[0], leftAvg[1], leftAvg[2]};
            stats.RightAverageCut = {rightAvg[0], rightAvg[1], rightAvg[2]};
            stats.LeftMiss = leftMiss;
            stats.RightMiss = rightMiss;
            stats.LeftBadCuts = leftBadCuts;
            stats.RightBadCuts = rightBadCuts;
            stats.LeftBombs = leftBombs;
            stats.RightBombs = rightBombs;
            stats.LeftSaberHitOffset = leftHitOffsetCount > 0 ? leftHitOffsetSum / leftHitOffsetCount : 0.0;
            stats.RightSaberHitOffset = rightHitOffsetCount > 0 ? rightHitOffsetSum / rightHitOffsetCount : 0.0;
        }

        std::vector<double> CalcScoreGraph(const std::vector<NoteStruct>& structs, int replayLength)
        {
            std::vector<double> graph;
            if (replayLength <= 0) return graph;
            graph.reserve(static_cast<size_t>(replayLength));

            size_t si = 0;
            for (int i = 0; i < replayLength; ++i)
            {
                double sum = 0.0;
                int count = 0;
                while (si < structs.size() && structs[si].time < static_cast<float>(i + 1))
                {
                    sum += structs[si].accuracy;
                    si++;
                    count++;
                }

                double value = count > 0 ? sum / count : (i == 0 ? 1.0 : graph[static_cast<size_t>(i - 1)]);
                graph.push_back(value);
            }
            return graph;
        }

        ScoreStatsResponseGridCutDetails CalcGridCutDetails(const std::vector<NoteEvent>& notes, const std::vector<VRPoseGroup>& poses, bool pre140)
        {
            std::array<GridCellAccumulator, 12> gridAccumulators{};
            std::vector<std::vector<ScoreStatsResponseGridCutDetailsSummaryGridsItemItem>> summaryGrids(
                5, std::vector<ScoreStatsResponseGridCutDetailsSummaryGridsItemItem>(12));

            for (const auto& note : notes)
            {
                if (note.EventType != NoteEventType::GoodCut) continue;
                NoteScoreDefinition def = GetScoreDefinition(note.TheNoteID.ScoringType, pre140);
                if (!IsCenterAccuracyScored(def)) continue;

                CutScoreComponents cutScore = CalculateGoodCutScore(note, def);
                int gi = MainGridIndex(note.TheNoteID.LineLayer, note.TheNoteID.LineIndex);
                int ci = MapCutDirectionToGrid(note.TheNoteID.CutDirection);
                bool isLeft = note.SaberType == 0;

                GridCellAccumulator& cell = gridAccumulators[static_cast<size_t>(gi)];
                cell.count++;
                cell.score += cutScore.total;

                DirectionalGridCutAccumulator& secondary = isLeft ? cell.left[static_cast<size_t>(ci)] : cell.right[static_cast<size_t>(ci)];
                secondary.count++;
                secondary.score += cutScore.total;
                secondary.before += cutScore.before;
                secondary.after += cutScore.after;
                secondary.accuracy += cutScore.acc;
                double cutAngle = CutAngleRadians(note);
                secondary.angleX += std::cos(cutAngle);
                secondary.angleY += std::sin(cutAngle);
                secondary.offset += SignedCutOffset(note);

                int laneGroup = GetLaneSummaryGroup(note.TheNoteID.LineIndex, note.SaberType);
                summaryGrids[static_cast<size_t>(laneGroup)][static_cast<size_t>(gi)].Count++;
                summaryGrids[static_cast<size_t>(laneGroup)][static_cast<size_t>(gi)].AvgScore += cutScore.total;

                int parityGroup = GetParitySummaryGroup(note, poses);
                summaryGrids[static_cast<size_t>(parityGroup)][static_cast<size_t>(gi)].Count++;
                summaryGrids[static_cast<size_t>(parityGroup)][static_cast<size_t>(gi)].AvgScore += cutScore.total;
            }

            ScoreStatsResponseGridCutDetails details;
            details.Grid.reserve(12);
            for (size_t i = 0; i < 12; ++i)
            {
                const GridCellAccumulator& cell = gridAccumulators[i];
                ScoreStatsResponseGridCutDetailsGridItem item;
                item.Count = cell.count;
                item.AvgScore = cell.count > 0 ? cell.score / cell.count : 0.0;
                item.Left.reserve(9);
                item.Right.reserve(9);
                for (size_t d = 0; d < 9; ++d)
                {
                    item.Left.push_back(FinishLeftDirectional(cell.left[d]));
                    item.Right.push_back(FinishRightDirectional(cell.right[d]));
                }
                details.Grid.push_back(std::move(item));
            }

            for (auto& sg : summaryGrids)
            {
                for (auto& cell : sg)
                {
                    if (cell.Count > 0.0)
                    {
                        cell.AvgScore /= cell.Count;
                    }
                }
            }
            details.SummaryGrids = std::move(summaryGrids);
            return details;
        }

        std::vector<ScoreStatsResponseHandSummaryItem> CalcHandSummary(const std::vector<NoteEvent>& notes, const std::vector<VRPoseGroup>& poses, bool pre140)
        {
            std::vector<ScoreStatsResponseHandSummaryItem> groups(5);
            for (size_t i = 0; i < 5; ++i)
            {
                groups[i].Label = SummaryLabels[i];
            }

            auto addToSummary = [](ScoreStatsResponseHandSummaryItem& group, bool isLeft, int score, double td) {
                if (isLeft)
                {
                    group.Left.Count++;
                    group.Left.AvgScore += score;
                    group.Left.AvgTd += td;
                }
                else
                {
                    group.Right.Count++;
                    group.Right.AvgScore += score;
                    group.Right.AvgTd += td;
                }
            };

            for (const auto& note : notes)
            {
                if (note.EventType != NoteEventType::GoodCut) continue;
                NoteScoreDefinition def = GetScoreDefinition(note.TheNoteID.ScoringType, pre140);
                if (!IsCenterAccuracyScored(def)) continue;

                int score = CalculateGoodCutScore(note, def).total;
                double td = std::abs(note.CutNormal.Z);
                bool isLeft = note.SaberType == 0;

                addToSummary(groups[static_cast<size_t>(GetLaneSummaryGroup(note.TheNoteID.LineIndex, note.SaberType))], isLeft, score, td);
                addToSummary(groups[static_cast<size_t>(GetParitySummaryGroup(note, poses))], isLeft, score, td);
            }

            for (auto& g : groups)
            {
                if (g.Left.Count > 0.0)
                {
                    g.Left.AvgScore /= g.Left.Count;
                    g.Left.AvgTd /= g.Left.Count;
                }
                if (g.Right.Count > 0.0)
                {
                    g.Right.AvgScore /= g.Right.Count;
                    g.Right.AvgTd /= g.Right.Count;
                }
            }
            return groups;
        }

        ScoreStatsResponseAccuracyDistribution CalcAccuracyDistribution(const std::vector<NoteEvent>& notes, bool pre140)
        {
            std::array<double, 16> leftCount{};
            std::array<double, 16> rightCount{};
            std::array<double, 16> leftTdAcc{};
            std::array<double, 16> rightTdAcc{};
            int leftTotal = 0;
            int rightTotal = 0;

            std::array<double, 16> timingMeans{};
            std::array<std::vector<double>, 16> timingBuckets{};

            for (const auto& note : notes)
            {
                if (note.EventType != NoteEventType::GoodCut) continue;
                NoteScoreDefinition def = GetScoreDefinition(note.TheNoteID.ScoringType, pre140);
                if (!IsCenterAccuracyScored(def)) continue;

                size_t accBucket = static_cast<size_t>(ClampInt(CalculateCenterAccuracyScore(note, def), 0, 15));
                double td = std::abs(note.CutNormal.Z);
                bool isLeft = note.SaberType == 0;

                if (isLeft)
                {
                    leftTotal++;
                    leftCount[accBucket]++;
                    leftTdAcc[accBucket] += td;
                }
                else
                {
                    rightTotal++;
                    rightCount[accBucket]++;
                    rightTdAcc[accBucket] += td;
                }

                if (note.TimeDeviation.has_value())
                {
                    timingMeans[accBucket] += *note.TimeDeviation;
                    timingBuckets[accBucket].push_back(*note.TimeDeviation);
                }
            }

            ScoreStatsResponseAccuracyDistribution dist;
            dist.LeftTotal = leftTotal;
            dist.RightTotal = rightTotal;
            dist.LeftCount.resize(16);
            dist.RightCount.resize(16);
            dist.LeftTd.resize(16);
            dist.RightTd.resize(16);
            dist.TimingStdDev.resize(16);

            for (size_t i = 0; i < 16; ++i)
            {
                double totalInBucket = leftCount[i] + rightCount[i];
                dist.LeftTd[i] = leftCount[i] > 0.0 ? std::make_optional(leftTdAcc[i] / leftCount[i]) : std::nullopt;
                dist.RightTd[i] = rightCount[i] > 0.0 ? std::make_optional(rightTdAcc[i] / rightCount[i]) : std::nullopt;

                double mean = totalInBucket > 0.0 ? timingMeans[i] / totalInBucket : 0.0;
                dist.TimingStdDev[i] = StandardDeviation(timingBuckets[i], mean);

                dist.LeftCount[i] = leftTotal > 0 ? leftCount[i] / leftTotal : leftCount[i];
                dist.RightCount[i] = rightTotal > 0 ? rightCount[i] / rightTotal : rightCount[i];
            }
            return dist;
        }

        ScoreStatsResponseAccuracyTimeline CalcAccuracyTimeline(const std::vector<NoteEvent>& notes, bool pre140)
        {
            ScoreStatsResponseAccuracyTimeline result;
            std::vector<std::pair<const NoteEvent*, CutScoreComponents>> goodNotes;
            goodNotes.reserve(notes.size());

            double lastTime = 0.0;
            for (const auto& note : notes)
            {
                if (note.EventType != NoteEventType::GoodCut) continue;
                NoteScoreDefinition def = GetScoreDefinition(note.TheNoteID.ScoringType, pre140);
                if (!IsCenterAccuracyScored(def)) continue;

                goodNotes.emplace_back(&note, CalculateGoodCutScore(note, def));
                if (note.Time > lastTime) lastTime = note.Time;
            }

            if (goodNotes.empty() || lastTime <= 0.0) return result;

            double bellWidth = lastTime * SmoothPeriodPct;
            for (int i = 0; i < AccTimelineResolution; ++i)
            {
                double time = lastTime * (static_cast<double>(i) / (AccTimelineResolution - 1));
                double leftFull = 0.0, leftActual = 0.0, leftWeight = 0.0;
                double rightFull = 0.0, rightActual = 0.0, rightWeight = 0.0;
                double totalFull = 0.0, totalActual = 0.0, totalWeight = 0.0;

                for (const auto& [notePtr, cut] : goodNotes)
                {
                    double w = DistanceWeight(static_cast<double>(notePtr->Time) - time, bellWidth);
                    double fullSwing = cut.acc + NormalMaxBeforeCutScore + NormalMaxAfterCutScore;
                    double actual = cut.acc + cut.before + cut.after;

                    totalFull += fullSwing * w;
                    totalActual += actual * w;
                    totalWeight += w;

                    if (notePtr->SaberType == 0)
                    {
                        leftFull += fullSwing * w;
                        leftActual += actual * w;
                        leftWeight += w;
                    }
                    else
                    {
                        rightFull += fullSwing * w;
                        rightActual += actual * w;
                        rightWeight += w;
                    }
                }

                bool hasData = false;
                if (leftWeight > 0.0)
                {
                    result.Left.FullSwing.push_back(leftFull / leftWeight);
                    result.Left.Actual.push_back(leftActual / leftWeight);
                    hasData = true;
                }
                if (rightWeight > 0.0)
                {
                    result.Right.FullSwing.push_back(rightFull / rightWeight);
                    result.Right.Actual.push_back(rightActual / rightWeight);
                    hasData = true;
                }
                if (totalWeight > 0.0)
                {
                    result.Total.FullSwing.push_back(totalFull / totalWeight);
                    result.Total.Actual.push_back(totalActual / totalWeight);
                    hasData = true;
                }
                if (hasData)
                {
                    result.Times.push_back(time);
                }
            }
            return result;
        }

        ScoreStatsResponseUnderswingStats CalcUnderswingStats(const std::vector<NoteEvent>& notes, bool pre140)
        {
            MultiplierCounter normal;
            MultiplierCounter fc;

            int count = 0;
            int fcScore = 0;
            int fullSwingScore = 0;
            int fullSwingFcScore = 0;
            int maxCutScore = 0;
            int maxSongScore = 0;

            for (const auto& note : notes)
            {
                if (note.EventType == NoteEventType::Bomb)
                {
                    normal.Decrease();
                    continue;
                }

                NoteScoreDefinition def = GetScoreDefinition(note.TheNoteID.ScoringType, pre140);
                int maxForNote = def.maxPossibleScore;
                if (maxForNote == 0) continue;

                fc.Increase();

                switch (note.EventType)
                {
                    case NoteEventType::GoodCut:
                    {
                        CutScoreComponents cut = CalculateGoodCutScore(note, def);
                        int actual = cut.before + cut.after + cut.acc;
                        int full = cut.acc + def.maxBeforeCutScore + def.maxAfterCutScore + def.fixedCutScore;

                        count++;
                        normal.Increase();

                        fullSwingScore += full * normal.multiplier;
                        fcScore += actual * fc.multiplier;
                        fullSwingFcScore += full * fc.multiplier;
                        maxCutScore += maxForNote * fc.multiplier;
                        break;
                    }
                    case NoteEventType::BadCut:
                    case NoteEventType::Miss:
                        normal.Decrease();
                        break;
                    default:
                        break;
                }

                maxSongScore += maxForNote * fc.multiplier;
            }

            ScoreStatsResponseUnderswingStats result;
            result.Count = count;
            result.FcScore = fcScore;
            result.FullSwingScore = fullSwingScore;
            result.FullSwingFcScore = fullSwingFcScore;
            result.MaxCutScore = maxCutScore;
            result.FcAcc = maxCutScore > 0 ? (static_cast<double>(fcScore) / maxCutScore) * 100.0 : 0.0;
            result.FullSwingAcc = maxSongScore > 0 ? (static_cast<double>(fullSwingScore) / maxSongScore) * 100.0 : 0.0;
            result.FullSwingFcAcc = maxCutScore > 0 ? (static_cast<double>(fullSwingFcScore) / maxCutScore) * 100.0 : 0.0;
            return result;
        }
    }

    ScoreStatsResponse ReplayStatsCalculator::Calculate(const ReplayFile& replay)
    {
        const auto& notes = replay.noteKeyframes;
        const auto& poses = replay.poseKeyframes;
        const auto& heights = replay.heightKeyframes;
        const auto& pauses = replay.pauseKeyframes;
        Metadata metadata = replay.metadata ? *replay.metadata : Metadata{};

        bool pre140 = ReplayScoringTypes::EraOf(metadata.GameVersion) == ScoringTypeEra::Pre1_40;
        SimulationResult simulation = Simulate(notes, pre140);

        int replayLength = !poses.empty() ? static_cast<int>(std::floor(poses.back().Time)) : 0;
        const NoteStruct* last = !simulation.structs.empty() ? &simulation.structs.back() : nullptr;

        double pauseDurationMs = 0.0;
        for (const auto& pause : pauses)
        {
            pauseDurationMs += static_cast<double>(pause.Duration);
        }

        double avgHeight = metadata.InitialHeight;
        if (!heights.empty())
        {
            double sum = 0.0;
            for (const auto& h : heights) sum += h.Height;
            avgHeight = sum / static_cast<double>(heights.size());
        }

        ScoreStatsResponseAverageHeadPosition avgHead{};
        if (!poses.empty())
        {
            double sx = 0.0, sy = 0.0, sz = 0.0;
            for (const auto& p : poses)
            {
                sx += p.Head.Position.X;
                sy += p.Head.Position.Y;
                sz += p.Head.Position.Z;
            }
            double inv = 1.0 / static_cast<double>(poses.size());
            avgHead.X = sx * inv;
            avgHead.Y = sy * inv;
            avgHead.Z = sz * inv;
        }

        ScoreStatsResponse stats;
        stats.TotalScore = last ? last->totalScore : 0.0;
        stats.MaxScore = last ? last->maxScore : 0.0;
        stats.Passed = ReplayPassed(metadata);
        stats.FailTime = metadata.FailTime;
        stats.EndTime = !poses.empty() ? poses.back().Time : 0.0;
        stats.MaxCombo = simulation.maxCombo;
        stats.Max115Streak = simulation.max115Streak;
        stats.FcAcc = simulation.fcAcc;

        stats.NoteSpawnOffset = metadata.NoteSpawnOffset;
        stats.JumpDistance = metadata.JumpDistance;
        stats.PauseCount = static_cast<double>(pauses.size());
        stats.PauseTotalDurationSeconds = pauseDurationMs / 1000.0;
        stats.AverageHeight = avgHeight;
        stats.AverageHeadPosition = avgHead;

        stats.ScoreGraph = CalcScoreGraph(simulation.structs, replayLength);
        stats.GridCutDetails = CalcGridCutDetails(notes, poses, pre140);
        stats.HandSummary = CalcHandSummary(notes, poses, pre140);
        stats.AccuracyDistribution = CalcAccuracyDistribution(notes, pre140);
        stats.AccuracyTimeline = CalcAccuracyTimeline(notes, pre140);
        stats.UnderswingStats = CalcUnderswingStats(notes, pre140);

        ApplyPerHand(stats, notes, poses, pre140);
        return stats;
    }
}
