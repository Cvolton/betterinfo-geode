#include <Geode/Geode.hpp>
#include <Geode/modify/RewardsPage.hpp>

#include "../utils.hpp"
#include "../layers/RewardHistory/RewardTypeSelectLayer.h"

using namespace geode::prelude;

class BI_DLL $modify(BIRewardsPage, RewardsPage) {
    struct Fields {
        CCLabelBMFont* m_timeLabel = nullptr;
    };

    /*
     * Callbacks
     */
    void onRewardsPageHistory(CCObject* sender){
        RewardTypeSelectLayer::create()->show();
    }

    /*
     * Hooks
     */

    bool init(){
        if(!RewardsPage::init()) return false;

        auto historySprite = BetterInfo::createWithBISpriteFrameName("BI_historyBtn_001.png");
        historySprite->setScale(0.8f);
        auto historyBtn = CCMenuItemSpriteExtra::create(
            historySprite,
            this,
            menu_selector(BIRewardsPage::onRewardsPageHistory)
        );
        historyBtn->setPosition({-147,-87});
        historyBtn->setID("history-button"_spr);
        m_buttonMenu->addChild(historyBtn);

        return true;
    }
};