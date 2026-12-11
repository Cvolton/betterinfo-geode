#include "utils.hpp"
#include "Geode/Enums.hpp"
#include "Geode/utils/VersionInfo.hpp"

#include <random>
#include <fmt/format.h>
#include <time.h>
#include <chrono>
#include <charconv>

#include <Geode/Geode.hpp>
#include <Geode/cocos/support/base64.h>
#include <Geode/cocos/support/zip_support/ZipUtils.h>
#include <Geode/utils/web.hpp>
#include <Geode/ui/GeodeUI.hpp>

#include <arc/time/Sleep.hpp>
#include <asp/iter.hpp>

#include "managers/BetterInfoCache.h"

#ifdef GEODE_IS_WINDOWS
typedef void (WINAPI* RtlGetNtVersionNumbersFunc)(DWORD* major, DWORD* minor, DWORD* build);
#endif

// https://github.com/geode-sdk/geode/blob/a649cd7cbda18bda3542b3e2350358d0f64d71fc/loader/src/ui/mods/popups/ModPopup.cpp#L851
class comma_numpunct : public std::numpunct<char> {
protected:
    virtual char do_thousands_sep() const
    {
        return ',';
    }

    virtual std::string do_grouping() const
    {
        return "\03";
    }
};
static std::locale commaLocale(std::locale(), new comma_numpunct());

CCSprite* BetterInfo::createWithBISpriteFrameName(const char* name){
    return createBISprite(name);
}

CCSprite* BetterInfo::createBISprite(const char* name){
    auto sprite = CCSprite::create(Mod::get()->expandSpriteName(name).data());
    if(sprite) return sprite;

    return createPlaceholder();
}

CCSprite* BetterInfo::createPlaceholder(){
    auto sprite = CCSprite::create();

    auto subSprite1 = CCSprite::create("square02b_001.png");
    auto subSprite2 = CCSprite::create("square02b_001.png");
    auto subSprite3 = CCSprite::create("square02b_001.png");
    auto subSprite4 = CCSprite::create("square02b_001.png");

    std::array<CCSprite*, 4> sprites = {subSprite1, subSprite2, subSprite3, subSprite4};

    subSprite1->setAnchorPoint({0,0});
    subSprite2->setAnchorPoint({1,0});
    subSprite3->setAnchorPoint({0,1});
    subSprite4->setAnchorPoint({1,1});

    subSprite2->setColor({251,64,249});
    subSprite1->setColor({0,0,0});
    subSprite3->setColor({251,64,249});
    subSprite4->setColor({0,0,0});

    for(auto subSprite : sprites){
        subSprite->setScale(.25f);
        subSprite->setPosition(subSprite->getContentSize() / 2);
        sprite->addChild(subSprite);

    }

    sprite->setContentSize(subSprite1->getContentSize());

    return sprite;
}

CCMenuItemSpriteExtra* BetterInfo::createTextButton(CCLayer* parent, const char* text, cocos2d::SEL_MenuHandler handler, int width, float height, float scale){
    auto buttonSprite = ButtonSprite::create(text, width, true, "bigFont.fnt", "GJ_button_01.png", height, scale);
    auto buttonButton = CCMenuItemSpriteExtra::create(
        buttonSprite,
        parent,
        handler
        );
    buttonButton->setSizeMult(1.2f);

    return buttonButton;
}

CCMenuItemSpriteExtra* BetterInfo::createSearchButton(cocos2d::CCLayer* parent, const char* text, const char* icon, cocos2d::SEL_MenuHandler handler, float scale, float iconScale){
    auto searchTexture = SearchButton::create(
        "GJ_longBtn04_001.png",
        text,
        scale,
        icon,
        1.1f
    );
    if(searchTexture->m_icon) {
        auto ogSize = searchTexture->m_icon->getScaledContentSize();
        searchTexture->m_icon->setScale(iconScale);

        searchTexture->m_icon->setPositionX(searchTexture->m_icon->getPositionX() + (ogSize.width - searchTexture->m_icon->getScaledContentSize().width) / 4);
        searchTexture->m_label->setPositionX(searchTexture->m_label->getPositionX() + (ogSize.width - searchTexture->m_icon->getScaledContentSize().width) / 4);
    }
    
    //auto searchTexture = CCSprite::createWithSpriteFrameName(texture);
    auto searchBtn = CCMenuItemSpriteExtra::create(
        searchTexture,
        parent,
        handler
    );
    return searchBtn;
}

int BetterInfo::randomNumber(int start, int end){
    static thread_local std::random_device os_seed;
    static thread_local std::mt19937 generator(os_seed());

    std::uniform_int_distribution<int> distribute(start, end);

    return distribute(generator);
}

void BetterInfo::strToLower(std::string& str) {
    for(auto& c : str) c = std::tolower(static_cast<unsigned char>(c));
}

const char* BetterInfo::rankIcon(int position){
    if (position <= 0) return "rankIcon_all_001.png";
    if (position == 1) return "rankIcon_1_001.png";
    if (position <= 10) return "rankIcon_top10_001.png";
    if (position <= 50) return "rankIcon_top50_001.png";
    if (position <= 100) return "rankIcon_top100_001.png";
    if (position <= 200) return "rankIcon_top200_001.png";
    if (position <= 500) return "rankIcon_top500_001.png";
    if (position <= 1000) return "rankIcon_top1000_001.png";
    if (position <= 5000) return "rankIcon_top2500_001.png";
    if (position <= 10000) return "rankIcon_top5000_001.png";
    if (position <= 50000) return "rankIcon_top10000_001.png";
    return "rankIcon_all_001.png";
}

int BetterInfo::levelsPerPage(GJSearchObject* searchObject){
    const int levelsPerPageLow = 10;
    const int levelsPerPageHigh = 20;

    return ((isLocal(searchObject) && GameManager::sharedState()->getGameVariable("0093")) ? levelsPerPageHigh : levelsPerPageLow);
}

bool BetterInfo::isLocal(GJSearchObject* searchObject){
    return searchObject->m_searchType == SearchType::MyLevels 
    || searchObject->m_searchType == SearchType::SavedLevels 
    || searchObject->m_searchType == SearchType::FavouriteLevels
    || searchObject->m_searchType == SearchType::SmartTemplates
    || searchObject->m_searchType == SearchType::MyLists
    || searchObject->m_searchType == SearchType::FavouriteLists;
}

bool BetterInfo::isFalseTotal(GJSearchObject* searchObject){
    return searchObject->m_searchType == SearchType::Type19
    || searchObject->m_searchType == SearchType::Featured
    || searchObject->m_searchType == SearchType::HallOfFame;
}

bool BetterInfo::isStarUseless(GJSearchObject* searchObject){
    return searchObject->m_searchType == SearchType::Featured
    || searchObject->m_searchType == SearchType::Magic
    || searchObject->m_searchType == SearchType::MapPack
    || searchObject->m_searchType == SearchType::MapPackOnClick
    || searchObject->m_searchType == SearchType::Awarded
    || searchObject->m_searchType == SearchType::Users
    || searchObject->m_searchType == SearchType::HallOfFame
    || searchObject->m_searchType == SearchType::FeaturedGDW
    || searchObject->m_searchType == SearchType::Similar
    || searchObject->m_searchType == SearchType::DailySafe
    || searchObject->m_searchType == SearchType::WeeklySafe
    || searchObject->m_searchType == SearchType::EventSafe
    || searchObject->m_searchType == SearchType::FeaturedLite
    || searchObject->m_searchType == SearchType::Bonus
    || searchObject->m_searchType == SearchType::Hyped
    || searchObject->m_searchType == SearchType::DailyVault
    || searchObject->m_searchType == SearchType::WeeklyVault
    || searchObject->m_searchType == SearchType::EventVault
    || isLocal(searchObject);
}

bool BetterInfo::isAdvancedEnabled(GJSearchObject* searchObject) {
    return searchObject->m_searchType == SearchType::Search
    || searchObject->m_searchType == SearchType::Downloaded
    || searchObject->m_searchType == SearchType::MostLiked
    || searchObject->m_searchType == SearchType::Trending
    || searchObject->m_searchType == SearchType::Recent
    || searchObject->m_searchType == SearchType::Awarded
    || searchObject->m_searchType == SearchType::Followed
    || searchObject->m_searchType == SearchType::Friends;
}

bool BetterInfo::isVaultType(GJSearchObject* searchObject) {
    if(!searchObject) return false;

    return searchObject->m_searchType == SearchType::DailyVault
    || searchObject->m_searchType == SearchType::WeeklyVault
    || searchObject->m_searchType == SearchType::EventVault;
}

bool BetterInfo::isSavedFiltered() {
    for(unsigned int i = 0; i <= 5; i++){
        if(Mod::get()->getSavedValue<bool>(fmt::format("user_search_len_{:02}", i))) return true;
    }

    if(Mod::get()->getSavedValue<bool>("user_search_diff_auto")) return true;

    for(int i = 0; i <= 6; i++){
        if(Mod::get()->getSavedValue<bool>(fmt::format("user_search_diff_{:02}", i))) return true;
    }

    if(Mod::get()->getSavedValue<bool>("user_search_diff_06")) {
        for(int i = 0; i <= 5; i++){
            if(Mod::get()->getSavedValue<bool>(fmt::format("user_search_demon_{:02}", i))) return true;
        }
    }

    const char* options[] = {
        "user_search_star", "user_search_uncompleted", "user_search_completed",
        "user_search_featured", "user_search_nofeatured", "user_search_original",
        "user_search_epic", "user_search_noepic", "user_search_song",
        "user_search_nostar", "user_search_coins", "user_search_nocoins", "user_search_twoplayer",
        "user_search_copied", "user_search_downloaded", "user_search_ldm",
        "user_search_copy", "user_search_copy_free", "user_search_idrange",
        "user_search_completedorbs", "user_search_completedleaderboard", "user_search_uncompletedorbs",
        "user_search_uncompletedleaderboard", "user_search_percentage", "user_search_percentageorbs",
        "user_search_percentageleaderboard", "user_search_starrange", "user_search_completedcoins",
        "user_search_uncompletedcoins", "user_search_legendary", "user_search_mythic",
        "user_search_gameversion", "user_search_verifiedcoins", "user_search_unverifiedcoins",
        "user_search_ncs", "user_search_locked", "user_search_unlocked"
    };

    for(auto option : options) {
        if(Mod::get()->getSavedValue<bool>(option)) return true;
    }


    return false;
}

std::string BetterInfo::decodeBase64Gzip(const std::string& input) {
    return ZipUtils::decompressString(input, false, 0);
}

std::string BetterInfo::fileSize(size_t bytes) {
    if(bytes > 1024 * 1024) return fmt::format("{:.4g}MB", bytes / (1024.0 * 1024.0));
    else if(bytes > 1024) return fmt::format("{:.4g}KB", bytes / 1024.0);
    return fmt::format("{}B", bytes);
}

std::string BetterInfo::fixColorCrashes(std::string input) {
    int tags = 0;

    std::string openingTag = "<c";
    for(std::string::size_type pos = 0; (pos = input.find(openingTag, pos)) != std::string::npos; tags++) {
        pos += openingTag.length();
    }

    std::string closingTag = "</c>";
    for(std::string::size_type pos = 0; (pos = input.find(closingTag, pos)) != std::string::npos; tags--) {
        pos += closingTag.length();
    }

    for(int i = 0; i < tags; i++) {
        input.append("  </c>");
    }

    return input;
}

std::string BetterInfo::fixNullByteCrash(std::string input) {
    for(auto& character : input) {
        if(character == '\0') character = ' ';
    }
    return input;
}

void BetterInfo::copyToClipboard(const char* text){
    clipboard::write(text);
}

void BetterInfo::copyToClipboard(const char* text, CCNode* parent){
    copyToClipboard(text);

    Notification::create("Copied to clipboard", NotificationIcon::None)->show();
    //parent->addChild(TextAlertPopup::create("Copied to clipboard", 0.5f, 0.6f), 100);
}

std::string BetterInfo::getSongUrl(int audioID) {
    auto songInfo = static_cast<SongInfoObject*>(MusicDownloadManager::sharedState()->m_songObjects->objectForKey(std::to_string(audioID)));
    if(!songInfo) return "";
    return songInfo->m_songUrl;
}

bool BetterInfo::isNewGrounds(int audioID) {
    return BetterInfo::getSongUrl(audioID).find("://audio.ngfiles.com/") != std::string::npos;
}

bool BetterInfo::isNCSSong(int audioID) {
    if(audioID == 0) return false;

    auto songInfo = static_cast<SongInfoObject*>(MusicDownloadManager::sharedState()->m_songObjects->objectForKey(std::to_string(audioID)));
    return songInfo && songInfo->m_nongType == 1;
}

/*
    This is a reimplementation of GameLevelManager::responseToDict
    because I couldn't get it to work. It's not 1:1 with the original
    but it achieves the same purpose.
*/
CCDictionary* BetterInfo::responseToDict(std::string_view response){
    auto dict = CCDictionary::create();

    bool isKey = true;
    std::string keyID;
    for(auto currentKey : asp::iter::split(response, ":")) {
        if(isKey) keyID = currentKey;
        else dict->setObject(CCString::create(std::string(currentKey)),keyID);

        isKey = !isKey;
    }

    return dict;
}

bool BetterInfo::validateRangeItem(const BISearchObject::RangeItem& rangeItem, int value) {
    if(!rangeItem.enabled) return true;
    if(rangeItem.min != 0 && rangeItem.min > value) return false;
    if(rangeItem.max != 0 && rangeItem.max < value) return false;
    return true;
}

bool BetterInfo::levelMatchesObject(GJGameLevel* level, const BISearchObject& searchObj) {

    if(!searchObj.difficulty.empty() && searchObj.difficulty.find(LevelUtils::levelDifficultyAsInt(level)) == searchObj.difficulty.end()) return false;
    if(!searchObj.length.empty() && searchObj.length.find(level->m_levelLength) == searchObj.length.end()) return false;
    if(!searchObj.demonDifficulty.empty() && level->m_demon != 0
        && searchObj.difficulty.find(6) != searchObj.difficulty.end()
        && searchObj.demonDifficulty.find(LevelUtils::levelDemonDifficultyAsInt(level)) == searchObj.demonDifficulty.end()
        ) return false;

    std::string query = searchObj.str;
    std::string name = level->m_levelName;
    strToLower(query);
    strToLower(name);

    if(name.find(query) == std::string::npos) return false;


    if(searchObj.star && level->m_stars == 0) return false;
    if(searchObj.noStar && level->m_stars != 0) return false;
    if(searchObj.featured && level->m_featured <= 0) return false;
    if(searchObj.original && level->m_originalLevel > 0) return false;
    if(searchObj.twoPlayer && !level->m_twoPlayerMode) return false;
    if(!validateRangeItem(searchObj.coins, level->m_coins)) return false;
    if(searchObj.noCoins && level->m_coins != 0) return false;
    if(searchObj.unverifiedCoins && level->m_coinsVerified) return false;
    if(searchObj.verifiedCoins && !level->m_coinsVerified) return false;
    if(searchObj.epic && level->m_isEpic != 1) return false;
    if(searchObj.legendary && level->m_isEpic != 2) return false;
    if(searchObj.mythic && level->m_isEpic != 3) return false;
    if(searchObj.song) {
        if(!searchObj.songCustom && level->m_audioTrack != searchObj.songID) return false;
        if(searchObj.songCustom && level->m_songID != searchObj.songID) return false;
    }
    if(searchObj.ncs && !BetterInfo::isNCSSong(level->m_songID)) return false;
    if(searchObj.copied && level->m_originalLevel <= 0) return false;
        //TODO: searchObj.ldm

        //TODO: searchObj.copyable
        //TODO: searchObj.freeCopy
    if(searchObj.unfeatured && level->m_featured > 0) return false;
    if(searchObj.unepic && level->m_isEpic) return false;
    if(!validateRangeItem(searchObj.starRange, level->m_stars)) return false;
    if(!validateRangeItem(searchObj.gameVersion, level->m_gameVersion)) return false;

    if(!levelProgressMatchesObject(level, searchObj)) return false;

    bool hasAllCoins = LevelUtils::levelHasCollectedCoins(level);
    if(searchObj.completedCoins && (!hasAllCoins || level->m_coins == 0)) return false;
    if(searchObj.uncompletedCoins && (hasAllCoins || level->m_coins == 0)) return false;

    return true;
}

bool BetterInfo::levelProgressMatchesObject(GJGameLevel* level, const BISearchObject& searchObj) {
    if(!validateRangeItem(searchObj.idRange, level->m_levelID)) return false;
    
    auto GLM = GameLevelManager::sharedState();
    auto levelFromSaved = level->m_recallDailyID > 0 ? GLM->getSavedDailyLevel(level->m_recallDailyID) : LevelUtils::getLevelFromSaved(level->m_levelID);
    if(searchObj.uncompleted && (levelFromSaved && levelFromSaved->m_normalPercent == 100)) return false;
    if(searchObj.uncompletedOrbs && (!levelFromSaved || levelFromSaved->m_orbCompletion == 100)) return false;
    if(searchObj.uncompletedLeaderboard && (!levelFromSaved || levelFromSaved->m_newNormalPercent2 == 100)) return false;

    if(searchObj.completed && (!levelFromSaved || levelFromSaved->m_normalPercent != 100)) return false;
    if(searchObj.completedOrbs && (!levelFromSaved || levelFromSaved->m_orbCompletion != 100)) return false;
    if(searchObj.completedLeaderboard && (!levelFromSaved || levelFromSaved->m_newNormalPercent2 != 100)) return false;

    if(!validateRangeItem(searchObj.percentage, (levelFromSaved ? levelFromSaved->m_normalPercent : 0))) return false;
    if(!validateRangeItem(searchObj.percentageOrbs, (levelFromSaved ? levelFromSaved->m_orbCompletion : 0))) return false;
    if(!validateRangeItem(searchObj.percentageLeaderboard, (levelFromSaved ? levelFromSaved->m_newNormalPercent2 : 0))) return false;

    if(searchObj.downloaded && (!levelFromSaved || std::string(levelFromSaved->m_levelString).empty())) return false;
    if(searchObj.favorite && (!levelFromSaved || !levelFromSaved->m_levelFavorited)) return false;
    if(searchObj.folder > 0 && (!levelFromSaved || levelFromSaved->m_levelFolder != searchObj.folder)) return false;

    auto GSM = GameStatsManager::sharedState();
    bool recallLocked = level->m_recallDailyID > 0 && !GSM->hasCompletedDailyStars(level->m_recallDailyID) && !GSM->isDailyRecall(level->m_recallDailyID);
    if(searchObj.locked && !recallLocked) return false;
    if(searchObj.unlocked && recallLocked) return false;

    return true;
}

std::vector<GJGameLevel*> BetterInfo::completedLevelsInStarRange(int min, int max, bool platformer, CCDictionary* dict) {
    std::vector<GJGameLevel*> levels;

    for(auto [key, level] : CCDictionaryExt<std::string, GJGameLevel*>(dict)) {
        if(level->m_normalPercent < 100) continue;
        if(level->m_stars < min || level->m_stars > max) continue;
        if((platformer && !level->isPlatformer()) || (!platformer && level->isPlatformer())) continue;

        levels.push_back(level);
    }

    return levels;
}

inline bool objectIDIsSpeedPortal(int id) {
    return (id == 200 || id == 201 || id == 202 || id == 203 || id == 1334);
}

inline float travelForSpeed(int speed) {
    switch (speed)
    {
    case 1:
        return 251.16008f;
        break;
    case 2:
        return 387.42014f;
        break;
    case 3:
        return 468.00015f;
        break;
    case 4:
        return 576.00018f;
        break;
    default:
        return 311.58011f;
        break;
    }
}

inline float travelForPortalId(int speed) {
    switch (speed)
    {
    case 200:
        return 251.16008f;
        break;
    default:
        return 311.58011f;
        break;
    case 202:
        return 387.42014f;
        break;
    case 203:
        return 468.00015f;
        break;
    case 1334:
        return 576.00018f;
        break;
    }
}

inline int speedToPortalId(int speed) {
    switch(speed) {
    default:
        return 201;
        break;
    case 1:
        return 200;
        break;
    case 2:
        return 202;
        break;
    case 3:
        return 203;
        break;
    case 4:
        return 1334;
        break;
    }
}

uint64_t BetterInfo::timeInMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

float BetterInfo::timeForLevelString(const std::string& levelString) {
    struct SpeedPortalObject {
        int id;
        float xPos;
        bool checked;
    };

    auto a = timeInMs();

    auto decompressString = decodeBase64Gzip(levelString);
    auto c = timeInMs();
    std::string keyID;
    std::vector<SpeedPortalObject> speedPortals;

    float prevPortalX = 0;
    int prevPortalId = 0;

    float timeFull = 0;

    float maxPos = 0;
    for (auto currentObject : asp::iter::split(decompressString, ";")) {
        size_t i = 0;
        int objID = 0;
        float xPos = 0;
        bool checked = false;

        for(auto currentKey : asp::iter::split(currentObject, ",")) {
            if(i % 2 == 0) keyID = currentKey;
            else {
                if(keyID == "1") objID = BetterInfo::stoi(currentKey);
                else if(keyID == "2") xPos = BetterInfo::stof(currentKey);
                else if(keyID == "13") checked = BetterInfo::stoi(currentKey);
                else if(keyID == "kA4") prevPortalId = speedToPortalId(BetterInfo::stoi(currentKey));
            }
            i++;

            if(xPos != 0 && objID != 0 && checked == true) break;
        }

        if(maxPos < xPos) maxPos = xPos;
        if(!checked || !objectIDIsSpeedPortal(objID)) continue;

        speedPortals.push_back({objID, xPos, checked});
    }

    std::sort(speedPortals.begin(), speedPortals.end(), [](const SpeedPortalObject& a, const SpeedPortalObject& b) {
        return a.xPos < b.xPos;
    });

    for(const auto& portal : speedPortals) {
        //log::info("Object ID: {}, X Position: {}, Portal ID: {}", portal.id, portal.xPos, prevPortalId);
        timeFull += (portal.xPos - prevPortalX) / travelForPortalId(prevPortalId);
        prevPortalId = portal.id;
        prevPortalX = portal.xPos;
    }

    //log::info("Last portal ID: {}, Last X Position: {}", prevPortalId, prevPortalX);
    timeFull += (maxPos - prevPortalX) / travelForPortalId(prevPortalId);
    auto b = timeInMs() - a;
    log::trace("Time for levelString: {}ms, decompress: {}ms, parse: {}ms, maxPos {}", b, c - a, timeInMs() - c, maxPos);
    return timeFull;
}

int BetterInfo::maxObjectIDForDecompressedLevelString(std::string_view levelString) {
    std::string keyID;

    int maxID = 0;

    for(auto currentObject : asp::iter::split(levelString, ";")) {
        size_t i = 0;
        int objID = 0;
        float xPos = 0;

        for(auto currentKey : asp::iter::split(currentObject, ",")) {
            if(i % 2 == 0) keyID = currentKey;
            else {
                if(keyID == "1") objID = BetterInfo::stoi(currentKey);
            }
            i++;

            if(objID != 0) break;
        }

        if(objID > maxID) maxID = objID;
    }

    return maxID;
}

std::pair<std::string, std::string> BetterInfo::gameVerForDecompressedLevelString(std::string_view levelString) {
    const std::map<int, std::string> maximums = {
        {43, "1.0"},
        {46, "1.1"},
        {47, "1.2"},
        {84, "1.3"},
        {104, "1.4"},
        {141, "1.5"},
        {199, "1.6"},
        {285, "1.7"},
        {505, "1.8"},
        {744, "1.9"},
        {1329, "2.0"},
        {1911, "2.1"},
        {4539, "2.2"}
    };

    auto maxObjectID = maxObjectIDForDecompressedLevelString(levelString);
    auto gameVerObject = gameVerObjectForLevelStringHeader(levelString);
    
    for(auto [key, value] : maximums) {
        if(maxObjectID <= key) {
            if(gameVerObject > key && maximums.contains(gameVerObject)) return {value, maximums.at(gameVerObject)};

            return {value, value};
        }
    }

    return {"2.3+", "2.3+"};
}

std::string BetterInfo::gameVerStringForDecompressedLevelString(std::string_view levelString) {
    auto [minVer, maxVer] = gameVerForDecompressedLevelString(levelString);
    if(minVer == maxVer) return minVer;
    return fmt::format("{} / {}", minVer, maxVer);
}

int BetterInfo::gameVerObjectForLevelStringHeader(std::string_view levelString) {
    //returning max object id for the first game version
    //where such a header is possible
    static const auto keyToVersion = [] {
        std::unordered_map<std::string_view, int> map;
        for (auto k : {"kS1","kS2","kS3","kS4","kS5","kS6","kA1"}) map[k] = 43;
        for (auto k : {"kS7","kS8","kS9","kS10","kS11","kS12","kS13","kS14","kS15","kS16","kS17","kS18","kS19","kS20","kA2","kA3","kA4","kA5","kA6","kA7"}) map[k] = 285;
        for (auto k : {"kA8","kA9","kA10","kA11"}) map[k] = 505;
        for (auto k : {"kS29","kS30","kS31","kS32","kS33","kS34","kS35","kS36","kS37","kA13","kA14","kA15","kA16"}) map[k] = 744;
        for (auto k : {"kS38","kS39","kA17","kA18"}) map[k] = 1329;
        for (auto k : {"kA19","kA20","kA21","kA22","kA23","kA24","kA25","kA26","kA27","kA28","kA29","kA31","kA32","kA33","kA34","kA35","kA36","kA37","kA38","kA39","kA40","kA41","kA42","kA43","kA44"}) map[k] = 4539;
        return map;
    }();

    auto levelHeader = asp::iter::split(levelString, ";");
    auto firstPart = levelHeader.next();
    if (!firstPart) return 0;

    int maxObject = 0;
    bool isKey = true;
    for (auto currentKey : asp::iter::split(firstPart.value(), ",")) {
        if (isKey) {
            if (auto it = keyToVersion.find(currentKey); it != keyToVersion.end()) {
                maxObject = std::max(maxObject, it->second);
            }
        }
        isKey = !isKey;
    }

    return maxObject;
}

bool BetterInfo::controllerConnected() {
    return PlatformToolbox::isControllerConnected();
}

// https://www.winehq.org/pipermail/wine-devel/2008-September/069387.html
std::string BetterInfo::getWineVersion() {
    #ifdef GEODE_IS_WINDOWS
        static const char * (CDECL *pwine_get_version)(void);
        HMODULE hntdll = GetModuleHandle("ntdll.dll");
        if(!hntdll)
        {
            return "";
        }
        pwine_get_version = (const char *(__cdecl *)(void))GetProcAddress(hntdll, "wine_get_version");
        if(pwine_get_version)
        {
            return fmt::format("Wine%20{}", pwine_get_version());
        }
        
        return "";

    #else
    return "";
    #endif
}

std::string BetterInfo::getOSVersion() {
    #ifdef GEODE_IS_WINDOWS
        DWORD major = 0, minor = 0, build = 0;
        RtlGetNtVersionNumbersFunc rtlGetNtVersionNumbers = (RtlGetNtVersionNumbersFunc)GetProcAddress(GetModuleHandle("ntdll.dll"), "RtlGetNtVersionNumbers");
        if (rtlGetNtVersionNumbers) {
            rtlGetNtVersionNumbers(&major, &minor, &build);
            build &= 0xFFFF;
        }

        return fmt::format("Windows%20{}.{}.{}", major, minor, build);
    #else
        return GEODE_PLATFORM_NAME;
    #endif
}

void BetterInfo::loadImportantNotices(Ref<CCLayer> layer) {
    if(Mod::get()->getSavedValue("first-run", true)) {
        Mod::get()->setSavedValue("first-run", false);
        log::info("First run of BetterInfo detected, delaying important notices");
        return;
    }

    static bool hasBeenCalled = false;
    if(hasBeenCalled) return;
    hasBeenCalled = true;

    if(Mod::get()->getSettingValue<bool>("disable-gdeu")) return;
    ServerUtils::fetchCachableTypes();

    auto url = fmt::format("https://geometrydash.eu/mods/betterinfo/_api/importantNotices/?platform={}&version={}&loader={}&wine={}&os={}&amazon={}&notAlpha7=1", GEODE_PLATFORM_NAME, Mod::get()->getVersion().toVString(true), Loader::get()->getVersion().toVString(true), getWineVersion(), getOSVersion(), (Loader::get()->isPatchless()) ? "1" : "0");
    async::spawn(
        web::WebRequest().get(url),
        [layer](web::WebResponse response) {
            auto biCache = BetterInfoCache::sharedState();

            if(!response.ok() || response.json().isErr()) {
                log::warn("Fetching important notices failed: {} - {}", response.code(), response.string().unwrapOr("No response"));
                return;
            }

            auto info = response.json().unwrap();
            if(auto res = info["notice"].asString()) {
                auto alert = FLAlertLayer::create("BetterInfo", res.unwrap(), "OK");
                alert->m_scene = layer;
                alert->show();
            }

            for(auto& value : info["additional"]["vault5"]) {
                if(!value.isString()) continue;

                biCache->cacheVaultCode(value.getKey().value_or(""), value.asString().unwrap());
            }

            if(auto res = info["additional"]["rated_lists"]["content"].asString()) {
                log::debug("Attempting to cache rated lists from megaresponse");
                biCache->cacheRatedListsFromMegaResponse(res.unwrap());
            }
        }
    );
}

FLAlertLayer* BetterInfo::createUpdateDialog() {
    auto versionResult = VersionInfo::parse(
        Mod::get()->getSavedValue<std::string>(
            "last_dialog_version",
            Mod::get()->getSavedValue<std::string>(
                "last_launch_version",
                Mod::get()->getVersion().toVString()
            )
        )
    );
    //if(versionResult.isOk() && versionResult->getMinor() == Mod::get()->getVersion().getMinor()) return nullptr;
    if(versionResult.isOk() && ComparableVersionInfo::parse(">=4.4.0").unwrap().compare(versionResult.unwrap())) return nullptr;

    auto popup = createQuickPopup(
        "BetterInfo",
        "<cg>BetterInfo has updated!</c>\n"
        "\n"
        "<cy>Changelog:</c> <cg>v4.4.0</c> (2024-12-09)\n"
        "- <cg>Updated</c> for Geode 5.0.0 and GD 2.208\n"
        "- <cg>Added</c> a toggle to <cl>Hide Unlisted Levels</c> in <co>My Levels</c> search\n"
        "- <cg>Added</c> <cl>Exact Dates</c> to <co>Comments</c> (disabled by default, see settings)\n"
        "- <cr>More!</c> Click \"<cy>More Info</c>\" for the <co>whole list</c>!\n"
        "\n",
        "More Info",
        "Ok",
        450,
        [](FLAlertLayer* me, bool btn2) {
            Mod::get()->setSavedValue<std::string>("last_dialog_version", Mod::get()->getVersion().toVString());

            if(!btn2) {
                openChangelogPopup(Mod::get());
            }
        },
        false
    );
    fixOversizedPopup(popup);
    return popup;
}

//from coloride on geode sdk discord
bool BetterInfo::isHoveringNode(CCNode* target) {
    CCPoint touchPos = getMousePos();

    CCPoint targetWorldPos = target->getParent()->convertToWorldSpace(target->getPosition());
    auto targetSize = target->getContentSize();
    auto targetScale = target->getScale();
    auto anchorPoint = target->getAnchorPoint();

    CCRect bounds = CCRect(
        targetWorldPos.x,// - targetSize.width * targetScale * anchorPoint.x,
        targetWorldPos.y,// - targetSize.height * targetScale * anchorPoint.y,
        targetSize.width * targetScale,
        targetSize.height * targetScale
    );

    return bounds.containsPoint(touchPos);
}

bool BetterInfo::isSprite(CCSprite* sprite, const char* name) {
    auto cache = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(name);
    if(!cache) return false;

    return cache->getTexture() == sprite->getTexture() && cache->getRect() == sprite->getTextureRect();
}

CCMenuItemSpriteExtra* BetterInfo::replaceWithButton(Ref<CCNode> node, Ref<CCNode> self, cocos2d::SEL_MenuHandler handler) {

    auto parent = node->getParent();

    auto idx = parent->getChildren()->indexOfObject(node);
    node->removeFromParent();

    for(auto i = idx; i < parent->getChildrenCount(); i++) {
        auto child = static_cast<CCNode*>(parent->getChildren()->objectAtIndex(i));
        child->setZOrder(child->getZOrder() + 1);
    }

    auto button = CCMenuItemSpriteExtra::create(
        node,
        self,
        handler
    );
    button->setLayoutOptions(copyLayoutOptions(node));
    button->setZOrder(node->getZOrder());
    button->setID(node->getID());

    parent->addChild(button);
    parent->updateLayout();

    node->setScale(1.f);

    return button;
}

//https://github.com/geode-sdk/DevTools/blob/0b12d41a6906dd352b50fd363f6dea28121c3a57/src/pages/Tree.cpp#L10
std::string getNodeNameImpl(CCObject* node) {
#ifdef GEODE_IS_WINDOWS
    return typeid(*node).name() + 6;
#else 
    {
        std::string ret;

        int status = 0;
        auto demangle = abi::__cxa_demangle(typeid(*node).name(), 0, 0, &status);
        if (status == 0) {
            ret = demangle;
        }
        free(demangle);

        return ret;
    }
#endif
}

std::string BetterInfo::getNodeName(CCObject* node, bool spr) {
    auto nodeName = getNodeNameImpl(node);

    if(spr) nodeName = Mod::get()->expandSpriteName(nodeName);
    return nodeName;
}

UnlockType BetterInfo::iconTypeToUnlockType(IconType type) {
    //the actual func doesnt work for an unknown reason
    int result = 0;

    switch ((int) type)
    {
        case 0:
            result = 1;
            break;
        case 1:
            result = 4;
            break;
        case 2:
            result = 5;
            break;
        case 3:
            result = 6;
            break;
        case 4:
            result = 7;
            break;
        case 5:
            result = 8;
            break;
        case 6:
            result = 9;
            break;
        case 7:
            result = 13;
            break;
        case 8:
            result = 14;
            break;
        case 9:
            result = 11;
            break;
        case 0xA:
            result = 10;
            break;
        case 0xB:
            result = 12;
            break;
        case 0xC:
            result = 15;
            break;
        default:
            result = 0;
            break;
    }
    return (UnlockType) result;
}

bool BetterInfo::isLevelSearchObject(GJSearchObject* object) {
    if(object->m_searchType == SearchType::UsersLevels) return object->m_searchMode == 0;

    return object->isLevelSearchObject();
}

AxisLayoutOptions* BetterInfo::copyLayoutOptions(CCNode* a) {
    return copyLayoutOptions(typeinfo_cast<AxisLayoutOptions*>(a->getLayoutOptions()));
}

AxisLayoutOptions* BetterInfo::copyLayoutOptions(AxisLayoutOptions* a) {
    if(!a) return nullptr;

    return AxisLayoutOptions::create()
        ->setScaleLimits(a->getMinScale(), a->getMaxScale())
        ->setRelativeScale(a->getRelativeScale())
        ->setLength(a->getLength())
        ->setPrevGap(a->getPrevGap())
        ->setNextGap(a->getNextGap())
        ->setBreakLine(a->getBreakLine())
        ->setSameLine(a->getSameLine())
        ->setScalePriority(a->getScalePriority());
}

int BetterInfo::stoi(std::string_view str) {
    int result = 0;
    std::from_chars(str.data(), str.data() + str.size(), result);
    return result;
}

float BetterInfo::stof(std::string_view str) {
    return utils::numFromString<float>(str).unwrapOr(0);
}

long long BetterInfo::strtol(std::string_view str) {
    long long result = 0;
    std::from_chars(str.data(), str.data() + str.size(), result);
    return result;
}

std::string BetterInfo::numberComma(int number) {
    return fmt::format(commaLocale, "{:L}", number);
}

static std::vector<Ref<Notification>> s_notifications;
void BetterInfo::showUnimportantNotification(const std::string& content, NotificationIcon icon, float time) {
    if(GJBaseGameLayer::get()) return;

    auto notif = Notification::create(content.c_str(), icon, time);
    s_notifications.push_back(notif);
    notif->show();

    //assume up to 4 notifications are scheduled outside of this - if this fails nothing much really happens, they just wont be removed immediately
    //assume notifications are not longer than 5s
    async::spawn(
        arc::sleep(asp::Duration::fromSecs(5 * (s_notifications.size() + 4))), 
        [notif] {
            s_notifications.erase(std::remove(s_notifications.begin(), s_notifications.end(), notif), s_notifications.end());
        }
    );
}

void BetterInfo::cancelUnimportantNotifications() {
    for(auto& notification : s_notifications) {
        notification->cancel();
    }
    s_notifications.clear();
}

/**
 * This function fixes compatibility with AlertLayerTweaks by Erymanthus
 *
 * @param node the popup that is likely broken by AlertLayerTweaks by Erymanthus
 */
void BetterInfo::fixOversizedPopup(FLAlertLayer* node) {
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto backgroundSprite = node->m_mainLayer->getChildByType<CCScale9Sprite>(0);

    if(!backgroundSprite) return;
    auto size = backgroundSprite->getContentSize();

    bool fixApplied = false;

    if(size.width > winSize.width) {
        node->setScale(winSize.width / size.width);
        fixApplied = true;
    }
    if(size.height > winSize.height) {
        node->setScale(winSize.height / size.height);
        fixApplied = true;
    }

    if(fixApplied) {
        node->setOpacity(0.f);

        auto newLayerColor = CCLayerColor::create({0, 0, 0, 150});
        newLayerColor->setContentSize(winSize / node->getScale());
        newLayerColor->ignoreAnchorPointForPosition(false);
        newLayerColor->setPosition(winSize / 2);
        newLayerColor->setID("background-fix"_spr);

        node->addChild(newLayerColor, -1);
    }
}

void BetterInfo::refreshAlertPrio(CCNode* node) {
    size_t i = 0;
    while(auto alert = node->getChildByType<FLAlertLayer>(i++)) {
        alert->onExit();
        alert->onEnter();
    }
}

void BetterInfo::clearSavedValueGroup(std::string_view group) {
    auto& container = Mod::get()->getSaveContainer();
    std::vector<std::string> keysToRemove;
    for(auto& [key, value] : container) {
        if(key.find(group) == 0) {
            keysToRemove.push_back(key);
        }
    }
    for(auto& key : keysToRemove) {
        container.erase(key);
    }
}

std::pair<time_t, time_t> BetterInfo::getLevelDates(GJGameLevel* level) {
    time_t created = level->m_uploadDateUnix, updated = level->m_updateDateUnix;

    if (created == 0 && updated == 0) {
        const auto& dates = BetterInfoCache::sharedState()->getLevelDates(level->m_levelID);
        created = dates.m_uploadDateExact;
        updated = dates.m_updateDateExact;
    }

    return {created, updated};
}

GJUserScore* BetterInfo::createSelfScore() {
    auto GSM = GameStatsManager::sharedState();
    auto GM = GameManager::sharedState();

    auto myScore = GJUserScore::create();
    myScore->m_accountID = GJAccountManager::sharedState()->m_accountID;
    myScore->m_userName = GM->m_playerName;
    myScore->m_userID = GM->m_playerUserID;

    myScore->m_stars = GSM->getStat("6");
    myScore->m_secretCoins = GSM->getStat("8");
    myScore->m_userCoins = GSM->getStat("12");
    myScore->m_demons = GSM->getStat("5");
    myScore->m_moons = GSM->getStat("28");
    myScore->m_diamonds = GSM->getStat("13");

    myScore->m_color1 = GM->m_playerColor;
    myScore->m_color2 = GM->m_playerColor2;
    myScore->m_color3 = GM->m_playerGlowColor;
    myScore->m_iconType = GM->m_playerIconType;
    switch (GM->m_playerIconType)
    {
      case IconType::Ship:
        myScore->m_iconID = GM->m_playerShip;
        break;
      case IconType::Ball:
        myScore->m_iconID = GM->m_playerBall;
        break;
      case IconType::Ufo:
        myScore->m_iconID = GM->m_playerBird;
        break;
      case IconType::Wave:
        myScore->m_iconID = GM->m_playerDart;
        break;
      case IconType::Robot:
        myScore->m_iconID = GM->m_playerRobot;
        break;
      case IconType::Spider:
        myScore->m_iconID = GM->m_playerSpider;
        break;
      case IconType::Swing:
        myScore->m_iconID = GM->m_playerSwing;
        break;
      case IconType::Jetpack:
        myScore->m_iconID = GM->m_playerJetpack;
        break;
      default:
        myScore->m_iconID = GM->m_playerFrame;
        break;
    }
    return myScore;
}

bool BetterInfo::useCompactScoreCells() {
    if(auto mod = Loader::get()->getLoadedMod("cvolton.compact_lists")) {
        return mod->getSettingValue<bool>("enable-compact-scores");
    }
    return false;
}