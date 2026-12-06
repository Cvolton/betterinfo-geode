#include "LevelUtils.h"
#include "ServerUtils.h"
#include "../managers/BetterInfoCache.h"
#include <asp/iter/Split.hpp>
#include <ranges>

GJGameLevel* LevelUtils::getLevelFromSaved(int levelID) {
    return static_cast<GJGameLevel*>(GameLevelManager::sharedState()->m_onlineLevels->objectForKey(std::to_string(levelID)));
}

std::deque<GJGameLevel*> LevelUtils::completedDeque() {
    std::deque<GJGameLevel*> levelsDeque;
    auto levels = GameLevelManager::sharedState()->m_onlineLevels;
    for(auto [key, currentLvl] : CCDictionaryExt<std::string, GJGameLevel*>(levels)) {
        levelsDeque.push_back(currentLvl);
    }
    return levelsDeque;
}

void LevelUtils::resetLevelCaches() {
    GameLevelManager::sharedState()->m_timerDict->removeAllObjects();
    ServerUtils::resetCache();
}

int LevelUtils::levelDifficultyAsInt(GJGameLevel* level) {
    if(level->m_demon != 0) return 6;
    if(level->m_autoLevel) return -1;
    return (level->m_ratings == 0) ? 0 : (level->m_ratingsSum / level->m_ratings);
}

int LevelUtils::levelDemonDifficultyAsInt(GJGameLevel* level) {
    int demonDifficulty = 2;
    if(level->m_demonDifficulty >= 5) demonDifficulty = level->m_demonDifficulty - 2;
    else if(level->m_demonDifficulty >= 3) demonDifficulty = level->m_demonDifficulty - 3;
    return demonDifficulty;
}

bool LevelUtils::levelHasCollectedCoins(GJGameLevel* level, bool skipCacheCall) {
    auto GSM = GameStatsManager::sharedState();
    auto coinDict = GSM->m_verifiedUserCoins;
    auto coinDict2 = GSM->m_pendingUserCoins;
    
    auto coins = level->m_coins ? 
        level->m_coins : 
        skipCacheCall ? 0 : BetterInfoCache::sharedState()->getLevel(level->m_levelID).m_coins;

    for(int i = 1; i <= coins; i++){
        auto key = level->m_recallDailyID > 0 ? level->getCoinKey(i, level->m_recallDailyID) : level->getCoinKey(i);
        if(coinDict->objectForKey(key) == nullptr && coinDict2->objectForKey(key) == nullptr) return false;
    }
    return true;
}

time_t LevelUtils::vanillaCompletionTime(GJGameLevel* level) {
    level->ensureSessionLog();
    
    for(auto session : string::splitView(level->m_sessionLog, "|") | std::views::reverse) {
        if(percentForSession(session) == 100) {
            return timeForSession(session);
        }
    }

    if(!level->m_currentSessionAttempts.empty()) {
        for(auto percentStr : asp::iter::split(level->m_currentSessionAttempts, ',')) {
            if(percentStr.starts_with("100")) {
                return level->m_sessionStartUnix;
            }
        }
    }

    return 0;
}

int LevelUtils::percentForSession(std::string_view session) {
    auto parts = string::splitView(session, ':');
    if(parts.size() < 5) return 0;

    auto percentStr = parts[4];
    if(percentStr.contains('x')) percentStr = percentStr.substr(0, percentStr.find('x'));

    return BetterInfo::stoi(percentStr);
}

time_t LevelUtils::timeForSession(std::string_view session) {
    auto parts = string::splitView(session, ':');
    if(parts.size() < 5) return 0;

    auto timeStr = parts[0];

    return BetterInfo::strtol(timeStr);
}

time_t LevelUtils::firstPlayed(GJGameLevel* level) {
    level->ensureSessionLog();

    auto sessions = string::splitView(level->m_sessionLog, "|");
    if(sessions.empty()) return level->m_sessionStartUnix;

    auto firstSession = sessions.back();
    auto ret = timeForSession(firstSession);
    if(ret <= 0) return level->m_sessionStartUnix;
    return ret;
}

bool LevelUtils::isSameArray(cocos2d::CCArray* a, cocos2d::CCArray* b) {
    if(a == nullptr && b == nullptr) return true;
    if(a == nullptr || b == nullptr) return false;
    if(a->count() != b->count()) return false;

    for(size_t i = 0; i < a->count(); i++) {
        auto x = typeinfo_cast<GJGameLevel*>(a->objectAtIndex(i));
        auto y = typeinfo_cast<GJGameLevel*>(b->objectAtIndex(i));

        if(x == nullptr && y == nullptr) continue;
        if(x == nullptr || y == nullptr) return false;
        if(x->m_levelID != y->m_levelID) return false;
    }

    return true;
}