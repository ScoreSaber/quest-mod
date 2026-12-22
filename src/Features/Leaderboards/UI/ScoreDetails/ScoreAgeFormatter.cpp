#include "Features/Leaderboards/UI/ScoreDetails/ScoreAgeFormatter.hpp"

#include <fmt/format.h>

#include <chrono>
#include <ctime>
#include <vector>

namespace ScoreSaber::Features::Leaderboards::UI::ScoreDetails::ScoreAgeFormatter
{
    namespace
    {
        int64_t DaysFromCivil(int y, unsigned m, unsigned d)
        {
            y -= m <= 2;
            const int era = (y >= 0 ? y : y - 399) / 400;
            const unsigned yoe = static_cast<unsigned>(y - era * 400);
            const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
            const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
            return static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
        }

        bool ParseIsoUtcSeconds(std::string_view ts, int64_t& outSeconds)
        {
            if (ts.size() < 19)
            {
                return false;
            }
            int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
            if (std::sscanf(std::string(ts.substr(0, 19)).c_str(), "%d-%d-%dT%d:%d:%d", &year, &month, &day, &hour, &minute, &second) != 6)
            {
                return false;
            }
            int64_t days = DaysFromCivil(year, static_cast<unsigned>(month), static_cast<unsigned>(day));
            outSeconds = days * 86400LL + hour * 3600LL + minute * 60LL + second;
            return true;
        }
    }

    std::string FormatAgo(std::string_view isoTimestamp)
    {
        int64_t createdSec = 0;
        if (!ParseIsoUtcSeconds(isoTimestamp, createdSec))
        {
            return "just now";
        }

        int64_t nowSec = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        int64_t age = nowSec - createdSec;
        if (age < 1)
        {
            return "just now";
        }

        std::vector<std::string> parts;
        parts.reserve(2);
        auto add = [&](int64_t value, const char* unit) {
            if (parts.size() < 2 && value > 0)
            {
                parts.push_back(fmt::format("{} {}{}", value, unit, value > 1 ? "s" : ""));
            }
        };

        auto reduce = [&](int64_t unitSec, const char* unit) {
            if (age >= unitSec)
            {
                int64_t count = age / unitSec;
                add(count, unit);
                age -= count * unitSec;
            }
        };

        reduce(365LL * 86400LL, "year");
        reduce(30LL * 86400LL, "month");
        reduce(7LL * 86400LL, "week");
        reduce(86400LL, "day");
        reduce(3600LL, "hour");
        reduce(60LL, "minute");
        reduce(1LL, "second");

        if (parts.empty())
        {
            return "just now";
        }
        return parts.size() == 1 ? fmt::format("{} ago", parts[0]) : fmt::format("{} and {} ago", parts[0], parts[1]);
    }

    std::string FormatShortAgo(std::string_view isoTimestamp)
    {
        int64_t createdSec = 0;
        if (!ParseIsoUtcSeconds(isoTimestamp, createdSec))
        {
            return "\xE2\x80\x93";
        }

        int64_t nowSec = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        int64_t age = nowSec - createdSec;
        if (age < 60) return "just now";
        if (age < 3600) return fmt::format("{}m ago", age / 60);
        if (age < 86400) return fmt::format("{}h ago", age / 3600);
        int64_t ageDays = age / 86400;
        if (ageDays < 30) return fmt::format("{}d ago", ageDays);
        if (ageDays < 365) return fmt::format("{}mo ago", ageDays / 30);
        return fmt::format("{}y ago", ageDays / 365);
    }

    std::string FormatCompactAge(std::string_view isoTimestamp)
    {
        int64_t createdSec = 0;
        if (!ParseIsoUtcSeconds(isoTimestamp, createdSec))
        {
            return "\xE2\x80\x93";
        }

        int64_t nowSec = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        int64_t age = nowSec - createdSec;
        if (age < 60) return "now";
        if (age < 3600) return fmt::format("{}m", age / 60);
        if (age < 86400) return fmt::format("{}h", age / 3600);
        int64_t ageDays = age / 86400;
        if (ageDays < 30) return fmt::format("{}d", ageDays);
        if (ageDays < 365) return fmt::format("{}mo", ageDays / 30);
        return fmt::format("{}y", ageDays / 365);
    }
}
