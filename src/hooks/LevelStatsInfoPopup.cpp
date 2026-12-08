#include <Geode/Geode.hpp>
#include <Geode/modify/LevelStatsInfoPopup.hpp>
#include "../managers/BetterInfoStats.h"
#include "../utils.hpp"

using namespace geode::prelude;

class BI_DLL $modify(LevelStatsInfoPopup) {
    static void onModify(auto& self) {
        (void) self.setHookPriority("LevelInfoLayer::buildStatsText", Priority::Replace);
        (void) self.setHookPriority("LevelInfoLayer::buildInfoText", Priority::Replace);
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
            ret += fmt::format("\n<cp>Best</c>: {}\n<cb>Best Time</c>: {}\n<co>Best Points</c>: {}",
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

            if(!m_level->m_personalBests.empty()) ret += fmt::format("\n\n<co>Progress</c>: {}", LevelStatsInfoPopup::decodeProgress(m_level->m_personalBests));
        }

        return ret;
    }

    std::string buildInfoText() {
        return "deez nuts";
    }
};