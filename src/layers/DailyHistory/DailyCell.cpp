#include "DailyCell.h"
#include "../../utils.hpp"
#include "../../managers/BetterInfoCache.h"

void DailyCell::loadFromData(CCObject* object) {
    auto level = static_cast<GJGameLevel*>(object);
    this->m_level = level;

    auto biCache = BetterInfoCache::sharedState();
    auto GLM = GameLevelManager::sharedState();
    auto GSM = GameStatsManager::sharedState();
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto cacheLevel = biCache->getLevel(level->m_levelID);

    auto diffSprite = CCSprite::createWithSpriteFrameName(level->m_stars == 10 ? 
        LevelMetadata::getDemonDifficultyIcon(cacheLevel.m_demonDifficulty) : 
        LevelMetadata::getDifficultyIcon(level->m_stars)
    );
    diffSprite->setPosition({22.f, 32.f});
    diffSprite->setScale(0.8f);
    diffSprite->setZOrder(1);
    diffSprite->setID("difficulty-sprite"_spr);
    this->m_mainLayer->addChild(diffSprite);

    auto featureSprite = CCSprite::createWithSpriteFrameName("GJ_featuredCoin_001.png");
    featureSprite->setPosition({22.f, 32.f});
    featureSprite->setScale(0.8f);
    featureSprite->setID("featured-sprite"_spr);
    this->m_mainLayer->addChild(featureSprite);
    //infoSprite->setScale(0.7f);

    auto starsLabel = CCLabelBMFont::create(std::to_string(level->m_stars).c_str(), "bigFont.fnt");
    starsLabel->setPosition({22, 8});
    starsLabel->setScale(.34f);
    starsLabel->setAnchorPoint({1, 0.5f});
    starsLabel->setID("stars-label"_spr);
    this->m_mainLayer->addChild(starsLabel);

    auto starsSprite = CCSprite::createWithSpriteFrameName("star_small01_001.png");
    starsSprite->setPosition({23, 8});
    starsSprite->setAnchorPoint({0, 0.5f});
    starsSprite->setScale(0.8f);
    starsSprite->setID("stars-sprite"_spr);
    this->m_mainLayer->addChild(starsSprite);

    auto title = CCLabelBMFont::create(cacheLevel.m_name.c_str(), "bigFont.fnt");
    title->setAnchorPoint({ 0.0f, .5f });
    title->setPosition(43.0f, 42.f);
    title->limitLabelWidth(170, .7f, .4f);
    title->setID("title-label"_spr);
    if(GameStatsManager::sharedState()->hasCompletedOnlineLevel(m_level->m_levelID)) {
        title->setColor({175, 255, 255});
    }
    if(auto level = LevelUtils::getLevelFromSaved(m_level->m_levelID)) {
        if(level->m_newNormalPercent2 >= 100) title->setColor({255,255,100});
    }
    this->m_mainLayer->addChild(title);

    //row 2
    auto numberSprite = CCSprite::createWithSpriteFrameName("GJ_sRecentIcon_001.png");
    numberSprite->setPosition({44, 9});
    numberSprite->setAnchorPoint({0, 0.5f});
    numberSprite->setScale(0.7f);
    numberSprite->setID("number-sprite"_spr);
    this->m_mainLayer->addChild(numberSprite);

    auto number = CCLabelBMFont::create(fmt::format("{}", level->m_dailyID % 100000).c_str(), "bigFont.fnt");
    number->setAnchorPoint({ 0.0f, 0.5f });
    number->setPosition(57.5f, 10.0f);
    number->setScale(.325f);
    number->setID("number-label"_spr);
    this->m_mainLayer->addChild(number);

    auto diamondSprite = CCSprite::createWithSpriteFrameName("diamond_small01_001.png");
    diamondSprite->setPosition({number->getPositionX() + ((number->getContentSize().width) * number->getScaleX()) + 5, 9});
    diamondSprite->setAnchorPoint({0, 0.5f});
    diamondSprite->setScale(0.7f);
    diamondSprite->setID("diamond-sprite"_spr);
    this->m_mainLayer->addChild(diamondSprite);

    auto diamond = CCLabelBMFont::create(fmt::format("{}/{}", getAwardedDiamonds(), getTotalDiamonds()).c_str(), "bigFont.fnt");
    diamond->setAnchorPoint({ 0.0f, 0.5f });
    diamond->setPosition(diamondSprite->getPositionX() + 11.f, 10.0f);
    diamond->setScale(.325f);
    diamond->setID("diamond-label"_spr);
    if(getAwardedDiamonds() == getTotalDiamonds()) diamond->setColor({100,255,255});
    this->m_mainLayer->addChild(diamond);

    auto orbSprite = CCSprite::createWithSpriteFrameName("currencyOrbIcon_001.png");
    orbSprite->setPosition({diamond->getPositionX() + ((diamond->getContentSize().width) * diamond->getScaleX()) + 5, 9});
    orbSprite->setAnchorPoint({0, 0.5f});
    orbSprite->setScale(0.5f);
    orbSprite->setID("orb-sprite"_spr);
    this->m_mainLayer->addChild(orbSprite);

    int orbsMax = (GSM->getBaseCurrencyForLevel(level) * 125) / 100;
    int orbsCollectible = GSM->getAwardedCurrencyForLevel(level);
    auto orb = CCLabelBMFont::create(fmt::format("{}/{}", orbsCollectible, orbsMax).c_str(), "bigFont.fnt");
    if(orbsCollectible == orbsMax){ 
        orb = CCLabelBMFont::create(fmt::format("{}", orbsCollectible).c_str(), "bigFont.fnt");
        orb->setColor({100, 255, 255});
    }
    orb->setAnchorPoint({ 0.0f, 0.5f });
    orb->setPosition(orbSprite->getPositionX() + 11.5f, 10.0f);
    orb->setScale(.325f);
    orb->setID("orb-label"_spr);
    this->m_mainLayer->addChild(orb);

    //row 1
    auto percentSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    percentSprite->setFlipX(true);
    percentSprite->setPosition({44, 23});
    percentSprite->setAnchorPoint({0, 0.5f});
    percentSprite->setScale(0.35f);
    percentSprite->setID("percent-sprite"_spr);
    this->m_mainLayer->addChild(percentSprite);

    auto percent = CCLabelBMFont::create(fmt::format("{}%", level->m_normalPercent.value()).c_str(), "bigFont.fnt");
    percent->setAnchorPoint({ 0.0f, 0.5f });
    percent->setPosition(57.5f, 24.0f);
    percent->setScale(.325f);
    percent->setID("percent-label"_spr);
    if(level->m_normalPercent == 100) percent->setColor({255,255,128});
    this->m_mainLayer->addChild(percent);

    auto practiceSprite = CCSprite::createWithSpriteFrameName("checkpoint_01_001.png");
    practiceSprite->setPosition({percent->getPositionX() + ((percent->getContentSize().width) * percent->getScaleX()) + 5, 23});
    practiceSprite->setAnchorPoint({0, 0.5f});
    practiceSprite->setScale(0.35f);
    practiceSprite->setID("practice-sprite"_spr);
    this->m_mainLayer->addChild(practiceSprite);

    auto practice = CCLabelBMFont::create(fmt::format("{}%", level->m_practicePercent).c_str(), "bigFont.fnt");
    practice->setAnchorPoint({ 0.0f, 0.5f });
    practice->setPosition(practiceSprite->getPositionX() + 8.f, 24.0f);
    practice->setScale(.325f);
    practice->setID("practice-label"_spr);
    if(level->m_practicePercent == 100) practice->setColor({255,255,128});
    this->m_mainLayer->addChild(practice);

    auto coinDict = GameStatsManager::sharedState()->m_verifiedUserCoins;

    float coinX = practice->getPositionX() + ((practice->getContentSize().width) * practice->getScaleX());
    for(int i = 1; i <= cacheLevel.m_coins; i++){
        bool isCollected = coinDict->objectForKey(level->getCoinKey(i)) == nullptr;
        auto coinSprite = CCSprite::createWithSpriteFrameName("usercoin_small01_001.png");
        if(isCollected) coinSprite->setColor({165, 165, 165});
        coinSprite->setPosition({coinX += 6, 23});
        coinSprite->setAnchorPoint({0, 0.5f});
        coinSprite->setScale(0.7f);
        coinSprite->setID(fmt::format("coin-sprite-{}"_spr, i).c_str());
        //coinSprite->setScale(0.35f);
        this->m_mainLayer->addChild(coinSprite);
    }

    //fix level data (deleted from saved)
    if(std::string(level->m_levelName) == "" && level->m_coins == 0 && level->m_coinsVerified == false) {
        level->m_levelName = cacheLevel.m_name;
        level->m_coins = cacheLevel.m_coins;
        level->m_coinsVerified = true;
    }

    //buttons
    auto menu = CCMenu::create();
    menu->setID("menu"_spr);

    constexpr static float buttonScale = 0.8f;
    constexpr static float gap = 41.f;

    auto viewSprite2 = CCSpriteWithHue::createWithSpriteFrameName("GJ_playBtn2_001.png");
    viewSprite2->setHue(90.f);
    viewSprite2->setScale(.5f * buttonScale);
    auto viewBtn2 = CCMenuItemSpriteExtra::create(
        viewSprite2,
        this,
        menu_selector(DailyCell::onView)
    );
    //viewBtn->setPosition({42, -132});
    viewBtn2->setPosition(CCPoint(332, 28) - (winSize / 2));
    viewBtn2->setID("view-daily-button"_spr);
    menu->addChild(viewBtn2);

    auto viewSprite = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
    viewSprite->setScale(.5f * buttonScale);
    auto viewBtn = CCMenuItemSpriteExtra::create(
        viewSprite,
        this,
        menu_selector(DailyCell::onViewNormal)
    );
    //viewBtn->setPosition({42, -132});
    viewBtn->setPosition(viewBtn2->getPosition() - CCPoint(gap * buttonScale, 0));
    viewBtn->setID("view-button"_spr);
    menu->addChild(viewBtn);

    auto leaderboardSprite = CCSprite::createWithSpriteFrameName("GJ_levelLeaderboardBtn_001.png");
    leaderboardSprite->setScale(.85f * buttonScale);
    auto leaderboardBtn = CCMenuItemSpriteExtra::create(
        leaderboardSprite,
        this,
        menu_selector(DailyCell::onLeaderboards)
    );
    leaderboardBtn->setPosition(viewBtn->getPosition() - CCPoint(gap * buttonScale, 0));
    leaderboardBtn->setID("leaderboard-button"_spr);
    menu->addChild(leaderboardBtn);

    auto infoSprite = CCSprite::createWithSpriteFrameName("GJ_infoBtn_001.png");
    infoSprite->setScale(.85f * buttonScale);
    auto infoBtn = CCMenuItemSpriteExtra::create(
        infoSprite,
        this,
        menu_selector(DailyCell::onInfo)
    );
    infoBtn->setPosition(leaderboardBtn->getPosition() - CCPoint(gap * buttonScale, 0));
    infoBtn->setID("info-button"_spr);
    menu->addChild(infoBtn);

    this->m_mainLayer->addChild(menu);


    this->m_mainLayer->setVisible(true);
    this->m_backgroundLayer->setOpacity(255);
}

void DailyCell::draw() {
    reinterpret_cast<StatsCell*>(this)->StatsCell::draw();
}

DailyCell::DailyCell(const char* name, CCSize size) :
    GenericListCell(name, size) {}

DailyCell* DailyCell::create(const char* key, CCSize size) {
    auto ret = new DailyCell(key, size);
    if (ret && ret->init()) {
        ret->autorelease();
    } else {
        delete ret;
        ret = nullptr;
    }
    return ret;
}

inline int normalizeDailyID(int dailyID) {
    auto GLM = GameLevelManager::sharedState();
    if(dailyID > 200000) {
        if(dailyID >= GLM->m_eventID) dailyID--;
        return dailyID;
    }

    if(dailyID > 100000) {
        if(dailyID >= 100077) dailyID--;
        if(dailyID >= GLM->m_weeklyID) dailyID--;
    } else {
        std::vector<int> removedIDs = {246, 269, 464, 680, 718, 762, 894, 925/*, 2252 (unlisted so still has the slot) */};
        int offset = 0;

        for(auto id : removedIDs) {
            if(dailyID >= id) offset++;
        }
        if(dailyID >= GLM->m_dailyID) offset++;

        dailyID -= offset;
    }

    return dailyID;
}

void DailyCell::onView(CCObject* sender){
    auto GLM = GameLevelManager::sharedState();
    auto GM = GameManager::sharedState();

    auto currentDaily = m_level->m_dailyID > 200000 ? std::max(GLM->m_eventID, GLM->m_currentEventID) :
        m_level->m_dailyID > 100000 ? std::max(GLM->m_weeklyID, GLM->m_currentWeeklyID) :
        std::max(GLM->m_dailyID, GLM->m_currentDailyID);

    auto targetPage = std::max(0, (normalizeDailyID(currentDaily) - normalizeDailyID(m_level->m_dailyID)) / 10);

    GM->m_currentLevelID = m_level->m_levelID;

    auto searchObject = GJSearchObject::create(SearchType::DailyVault);
    searchObject->m_page = targetPage;

    auto browserLayer = LevelBrowserLayer::scene(searchObject);
    auto transitionFade = CCTransitionFade::create(0.5, browserLayer);

    CCDirector::sharedDirector()->pushScene(transitionFade);
}

void DailyCell::onViewNormal(CCObject* sender){
    auto searchObject = GJSearchObject::create(SearchType::Search, std::to_string(m_level->m_levelID));
    auto browserLayer = LevelBrowserLayer::scene(searchObject);

    auto transitionFade = CCTransitionFade::create(0.5, browserLayer);

    CCDirector::sharedDirector()->pushScene(transitionFade);
}

void DailyCell::onLeaderboards(CCObject* sender){
    auto GM = GameManager::sharedState();
    auto newLeaderboard = LevelLeaderboard::create(m_level, (LevelLeaderboardType) GM->getIntGameVariable("0098"), (LevelLeaderboardMode) GM->getIntGameVariable("0164"));
    newLeaderboard->show();
}

void DailyCell::onInfo(CCObject* sender){
    LevelStatsInfoPopup::create(m_level)->show();
}

int DailyCell::getTotalDiamonds(){
    if(m_level->m_stars > 10) return 0;
    return m_level->m_stars + 2;
}

int DailyCell::getAwardedDiamonds(){
    return (getTotalDiamonds() * m_level->m_normalPercent) / 100;
}