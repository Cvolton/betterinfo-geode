#pragma once

#include <Geode/Geode.hpp>
#include "../utils.hpp"

#include <deque>

using namespace geode::prelude;

namespace LevelUtils {
    BI_DLL GJGameLevel* getLevelFromSaved(int levelID);
    BI_DLL std::deque<GJGameLevel*> completedDeque();
    BI_DLL void resetLevelCaches();

    BI_DLL int levelDifficultyAsInt(GJGameLevel* level);
    BI_DLL int levelDemonDifficultyAsInt(GJGameLevel* level);
    BI_DLL bool levelHasCollectedCoins(GJGameLevel* level, bool skipCacheCall = false);

    BI_DLL time_t vanillaCompletionTime(GJGameLevel* level);
    BI_DLL int percentForSession(std::string_view session);
    BI_DLL time_t timeForSession(std::string_view session);
    BI_DLL time_t firstPlayed(GJGameLevel* level);

    BI_DLL bool isSameArray(cocos2d::CCArray* a, cocos2d::CCArray* b);
}