#include <Geode/Geode.hpp>
#include <Geode/modify/LevelStatsInfoPopup.hpp>
#include <asp/iter.hpp>
#include <ranges>
#include "../managers/BetterInfoStats.h"
#include "../utils.hpp"

using namespace geode::prelude;

class BI_DLL $modify(LevelStatsInfoPopup) {
    struct Fields {
        std::string m_minGameVersion = "NA";
        std::string m_maxGameVersion = "NA";
        size_t m_objectsEstimated = 0;
        async::TaskHolder<> m_extraInfoHolder;
    };

    static void onModify(auto& self) {
        (void) self.setHookPriority("LevelInfoLayer::buildStatsText", Priority::Replace);
        (void) self.setHookPriority("LevelInfoLayer::buildInfoText", Priority::Replace);
    }

    bool init(GJGameLevel* level) {
        if(!LevelStatsInfoPopup::init(level)) return false;

        m_fields->m_extraInfoHolder.spawn(
            "BetterInfo LevelStatsInfoPopup",
            [this, level]() -> arc::Future<> {
                auto levelString = BetterInfo::decodeBase64Gzip(level->m_levelString);
                auto levelStringView = std::string_view(levelString);
                co_await arc::yield();
                
                auto objectsEstimated = std::count(levelStringView.begin(), levelStringView.end(), ';');
                co_await arc::yield();

                auto [minVer, maxVer] = BetterInfo::gameVerForDecompressedLevelString(levelString);
                co_await arc::yield();

                co_await waitForMainThread([this, objectsEstimated = std::move(objectsEstimated), minVer = std::move(minVer), maxVer = std::move(maxVer)]() mutable {
                    m_fields->m_objectsEstimated = std::move(objectsEstimated);
                    m_fields->m_minGameVersion = std::move(minVer);
                    m_fields->m_maxGameVersion = std::move(maxVer);
                });
            },
            [self = Ref(this)] {
                self->m_statsText->setString(self->buildStatsText().c_str());
                self->m_infoText->setString(self->buildInfoText().c_str());
            }
        );

        return true;
    }

    std::string buildStatsText() {
        auto stats = BetterInfoStats::sharedState();

        auto ret = fmt::format("<cg>Total Attempts</c>: {}", m_level->m_attempts);
        auto normalAttempts = stats->getAttempts(m_level, false);
        auto practiceAttempts = stats->getAttempts(m_level, true) + m_level->m_practiceAttempts;
        log::info("normal: {}, practice: {} ({}, {}), total: {}", normalAttempts, practiceAttempts, m_level->m_practiceAttempts, stats->getAttempts(m_level, true), m_level->m_attempts);
        int lostAttempts = - (m_level->m_attempts - practiceAttempts - normalAttempts);
        if(lostAttempts > 0) {
            ret += fmt::format(" (+ {} lost)", lostAttempts);
        }

        if(practiceAttempts > 0) {
            ret += fmt::format("\n<co>Practice attempts</c>: {}", practiceAttempts);
        }

        ret += fmt::format("\n<cl>Total Jumps</c>: {}", m_level->m_jumps);
        if(m_level->isPlatformer()) {
            ret += fmt::format("\n<cp>Best</c>: {}%\n<cb>Best Time</c>: {}\n<co>Best Points</c>: {}",
                m_level->m_normalPercent,
                TimeUtils::platformerTime(m_level->m_bestTime),
                m_level->m_bestPoints
            );
        } else {
            ret += fmt::format("\n<cp>Normal</c>: {}%\n<co>Practice</c>: {}%",
                m_level->m_normalPercent,
                m_level->m_practicePercent
            );
            if(m_level->m_orbCompletion != m_level->m_normalPercent) ret += fmt::format("\n<cj>Orbs</c>: {}%", m_level->m_orbCompletion);
            if(m_level->m_newNormalPercent2 != m_level->m_orbCompletion) ret += fmt::format("\n<cj>Leaderboard</c>: {}%", m_level->m_newNormalPercent2);
            ret += fmt::format("\n<cy>Clicks (best att.)</c>: {}\n<cr>Time (best att.)</c>: {}",
                m_level->m_clicks,
                TimeUtils::workingTime(m_level->m_attemptTime)
            );

            if(!m_level->m_personalBests.empty()) ret += fmt::format("\n\n<co>Progress</c>: {}", this->biDecodeProgress(m_level->m_personalBests));
        }

        return ret;
    }

    std::string buildInfoText() {
        auto stats = BetterInfoStats::sharedState();

        std::string ret;
        if(m_level->m_levelType == GJLevelType::Editor) {
            ret += fmt::format("<cp>Objects</c>: {}\n<cr>In Editor</c>: {}\n",
                m_fields->m_objectsEstimated > 0 ? m_fields->m_objectsEstimated : m_level->m_objectCount,
                TimeUtils::workingTime(m_level->m_workingTime)
            );
            if(m_level->m_workingTime2) ret += fmt::format("<cr>Editor (C)</c>: {}\n", TimeUtils::workingTime(m_level->m_workingTime2));
        } else {
            auto gameVersionName = LevelMetadata::getGameVersionName(m_level->m_gameVersion);
            ret += fmt::format("<cg>Game Version</c>: {}", gameVersionName);
            if(m_fields->m_maxGameVersion != "NA" && m_fields->m_minGameVersion != "NA" && gameVersionName != m_fields->m_maxGameVersion) {
                if(m_fields->m_minGameVersion == m_fields->m_maxGameVersion) {
                    ret += fmt::format(" (using {} objects)", m_fields->m_maxGameVersion);
                } else {
                    ret += fmt::format(" ({} objects, saved in {})", m_fields->m_minGameVersion, m_fields->m_maxGameVersion);
                }
            }
            
            ret += fmt::format("\n<cl>Objects</c>: {}\n<cy>Uploaded</c>: {}\n<cy>Updated</c>: {}\n",
                m_fields->m_objectsEstimated > 0 ? m_fields->m_objectsEstimated : m_level->m_objectCount,
                TimeUtils::timeToString(m_level->m_uploadDateUnix),
                TimeUtils::timeToString(m_level->m_updateDateUnix)
            );
        }

        if(m_level->m_workingTime > 0) {
            ret += fmt::format("<cp>In Editor</c>: {}\n", TimeUtils::workingTime(m_level->m_workingTime));
        }
        if(m_level->m_workingTime2 > 0) {
            ret += fmt::format("<cp>Editor (C)</c>: {}\n", TimeUtils::workingTime(m_level->m_workingTime2));
        }
        ret += "\n";

        auto firstPlayed = stats->getPlay(m_level, false);
        auto lastPlayed = stats->getPlay(m_level, true);
        auto normalCompletion = stats->getCompletion(m_level, false);
        auto practiceCompletion = stats->getCompletion(m_level, true);

        ret += fmt::format("<cg>First played</c>: {}", firstPlayed ? TimeUtils::timeToString(firstPlayed) : m_level->m_attempts ? "Unknown" :"Never");
        ret += fmt::format("\n<cl>Last played</c>: {}", lastPlayed ? TimeUtils::timeToString(lastPlayed) : m_level->m_attempts ? "Unknown" :"Never");
        if(m_level->m_normalPercent > 100) ret += fmt::format("\n<cp>Completed</c>: {}", normalCompletion ? TimeUtils::timeToString(normalCompletion) : "Unknown");
        if(practiceCompletion > 0) ret += fmt::format("\n<co>Completed (practice)</c>: {}", TimeUtils::timeToString(practiceCompletion));
        //secondStream << "<co>Common fail:</c> " << commonFail.first << "% (" << commonFail.second << "x)\n";

        return ret;
    }

    // not a hook because m_level is invalid in the real func
    std::string biDecodeProgress(std::string const& personalBests) {
        int percentage = m_level->m_normalPercent;
        auto progresses = asp::iter::split(personalBests, ",").map([](std::string_view currentBest) {
            return BetterInfo::stoi(currentBest);
        }).collect<std::vector<int>>();

        bool uncompleted = false;
        bool bugged = false;
        std::string printable;
        for(auto progress : std::views::reverse(progresses)){
            printable = std::to_string(percentage) + "% " + printable;
            percentage -= progress;
            if(progress < 0) bugged = true;
            if(percentage < 0 && !bugged) {
                uncompleted = true;
                printable += "\n<cl>(level uncompleter was likely used)</c>";
                break;
            }
        }

        return printable;
    }
};