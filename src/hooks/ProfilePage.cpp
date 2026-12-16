#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>

#include "../utils.hpp"
#include "../managers/BetterInfoOnline.h"
#include "../layers/LeaderboardViewLayer.h"
#include "../layers/CreatorInfoPopup.h"
#include "../layers/ProfileInfoPopup.h"
#include "../ui/CopyableLabel.h"

using namespace geode::prelude;

class BI_DLL $modify(BIProfilePage, ProfilePage) {
    static void onModify(auto& self) {
        (void) self.setHookPriority("ProfilePage::onInfo", Priority::Replace);
    }

    /*
     * Callbacks
     */
    void onProfilePageLeaderboard(CCObject* sender){
        auto score = this->m_score;

        auto scene = LeaderboardViewLayer::scene(BILeaderboardMode::Account, score->m_accountID);
        auto transitionFade = CCTransitionFade::create(0.5, scene);
        CCDirector::sharedDirector()->pushScene(transitionFade);
    }

    void onProfilePageCreator(CCObject* sender){
        CreatorInfoPopup::create(m_score->m_userID)->show();
    }

    void onProfilePageCopyUserID(CCObject* sender){
        BetterInfo::copyToClipboard(std::to_string(this->m_score->m_userID).c_str(), this);
    }

    void onProfilePageCopyAccountID(CCObject* sender){
        BetterInfo::copyToClipboard(std::to_string(this->m_score->m_accountID).c_str(), this);
    }

    /*
     * Hooks
     */
    void onInfo(CCObject* sender) {
        if(!this->m_score) return;
        ProfileInfoPopup::create(this->m_score)->show();
    }

    void loadPageFromUserInfo(GJUserScore* a2){
        GameLevelManager::sharedState()->storeUserName(a2->m_userID, a2->m_accountID, a2->m_userName);

        ProfilePage::loadPageFromUserInfo(a2);

        auto GM = GameManager::sharedState();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        if(auto playerStats = m_mainLayer->getChildByID("stats-menu")) {
            if(auto creatorIcon = playerStats->getChildByID("creator-points-icon")) {
                m_buttons->removeObject(creatorIcon);
                m_buttons->addObject(BetterInfo::replaceWithButton(creatorIcon, this, menu_selector(BIProfilePage::onProfilePageCreator)));
            }
        }

        if(a2->m_userID != GameManager::sharedState()->m_playerUserID){
            if(auto rankIcon = m_mainLayer->getChildByID("global-rank-icon")) {
                rankIcon->setVisible(false);
            }

            auto leaderboardButtonSprite = CCSprite::createWithSpriteFrameName("GJ_plainBtn_001.png");
            auto leaderboardSprite = CCSprite::createWithSpriteFrameName(BetterInfo::rankIcon(a2->m_globalRank));
            leaderboardSprite->setZOrder(1);
            leaderboardSprite->setScale(1 / 0.6f);
            if(a2->m_globalRank > 0) {
                if(a2->m_globalRank <= 10) leaderboardSprite->setScale(1.1f);
                else if(a2->m_globalRank <= 50) leaderboardSprite->setScale(1.25f);
                else if(a2->m_globalRank <= 200) leaderboardSprite->setScale(1.3f);
                else if(a2->m_globalRank <= 1000) leaderboardSprite->setScale(1 / 0.7f);
            }
            leaderboardSprite->setPosition({22.5f, 23});
            leaderboardButtonSprite->addChild(leaderboardSprite);
            leaderboardButtonSprite->setScale( (a2->m_globalRank <= 1000 && a2->m_globalRank > 0) ? 0.7f : 0.6f);
            auto leaderboardButton = CCMenuItemSpriteExtra::create(
                leaderboardButtonSprite,
                this,
                menu_selector(BIProfilePage::onProfilePageLeaderboard)
            );
            leaderboardButton->setID("leaderboard-button"_spr);
            leaderboardButton->setPosition({46, -12});
            m_buttonMenu->addChild(leaderboardButton);
            this->m_buttons->addObject(leaderboardButton);

            auto userIDNode = CCLabelBMFont::create(fmt::format("User ID: {}", a2->m_userID).c_str(), "chatFont.fnt");
            userIDNode->setScale(0.6f);
            userIDNode->setColor({255,255,255});
            userIDNode->setOpacity(220);
            auto userIDBtn = CCMenuItemSpriteExtra::create(
                userIDNode,
                this,
                menu_selector(BIProfilePage::onProfilePageCopyUserID)
            );
            userIDBtn->setPosition(CCPoint(38  + (userIDNode->getScaledContentSize().width / 2),-254));
            userIDBtn->setID("userid-button"_spr);
            m_buttonMenu->addChild(userIDBtn);
            this->m_buttons->addObject(userIDBtn);

            auto accountIDNode = CCLabelBMFont::create(fmt::format("Account ID: {}", a2->m_accountID).c_str(), "chatFont.fnt");
            accountIDNode->setScale(0.6f);
            accountIDNode->setColor({255,255,255});
            accountIDNode->setOpacity(220);
            auto accountIDBtn = CCMenuItemSpriteExtra::create(
                accountIDNode,
                this,
                menu_selector(BIProfilePage::onProfilePageCopyAccountID)
            );
            accountIDBtn->setPosition(CCPoint(38  + (accountIDBtn->getScaledContentSize().width / 2),-264));
            accountIDBtn->setID("accountid-button"_spr);
            m_buttonMenu->addChild(accountIDBtn);
            this->m_buttons->addObject(accountIDBtn);
        }

        if(auto followHint = m_mainLayer->getChildByID("follow-hint")) {
            followHint->setVisible(false);
        }

    }

    bool init(int id, bool a2){
        if(!ProfilePage::init(id, a2)) return false;

        if(auto followBtn = m_buttonMenu->getChildByID("follow-button")) {
            followBtn->setPosition({16, -224});
        }

        if(auto followHint = m_mainLayer->getChildByID("follow-hint")) {
            followHint->setVisible(false);
        }

        return true;
    }

    void getUserInfoFailed(int id){
        ProfilePage::getUserInfoFailed(id);

        BetterInfoOnline::sharedState()->loadScores(id, false, this);
    }
};