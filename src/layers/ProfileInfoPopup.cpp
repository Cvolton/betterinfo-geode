#include "ProfileInfoPopup.h"
#include "CreatorInfoPopup.h"
#include "../utils.hpp"

namespace StaticStringHelper {
    std::string getFriendRequestType(int type){
        switch(type){
            case 0: return "Enabled";
            case 1: return "Disabled";
            case 2: return "Messages";
            default: return "Unknown";
        }
    }

    std::string getMessageType(int type){
        switch(type){
            case 0: return "Enabled";
            case 1: return "Friends";
            case 2: return "Disabled";
            default: return "Unknown";
        }
    }

    std::string getIconType(int type){
        switch(type){
            case 0: return "Cube";
            case 1: return "Ship";
            case 2: return "Ball";
            case 3: return "UFO";
            case 4: return "Wave";
            case 5: return "Robot";
            case 6: return "Spider";
            case 7: return "Swingcopter";
            default: return "None";
        }
    }
};

bool ProfileInfoPopup::init(GJUserScore* score) {
    if(!Popup::init(330.f, 254.f, "square01_001.png")) return false;
    this->m_score = score;
    this->setID(BetterInfo::getNodeName(this, true));

    auto GM = GameManager::sharedState();
    auto offset = (m_mainLayer->getContentWidth() - 24) / 4;

    auto separator = CCSprite::createWithSpriteFrameName("floorLine_001.png");
    separator->setScaleX(0.3f);
    separator->setScaleY(1);
    separator->setOpacity(100);
    separator->setRotation(90);
    separator->setID("separator-sprite"_spr);
    m_mainLayer->addChildAtPosition(separator, Anchor::Center);
    
    auto leftMenu = CCMenu::create();
    leftMenu->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setGap(2.f)
    );
    leftMenu->setContentSize({170,148});
    leftMenu->setID("left-menu"_spr);
    m_mainLayer->addChildAtPosition(leftMenu, Anchor::Center, {-offset, 0});

    leftMenu->addChild(createInfoRow("<cy>Stars:</c>", GameToolbox::pointsToString(m_score->m_stars)));
    leftMenu->addChild(createInfoRow("<cb>Moons:</c>", GameToolbox::pointsToString(m_score->m_moons)));
    leftMenu->addChild(createInfoRow("<cf>Diamonds:</c>", GameToolbox::pointsToString(m_score->m_diamonds)));
    leftMenu->addChild(createInfoRow("<co>Secret Coins:</c>", GameToolbox::pointsToString(m_score->m_secretCoins)));
    leftMenu->addChild(createInfoRow("<cc>User Coins:</c>", GameToolbox::pointsToString(m_score->m_userCoins)));
    leftMenu->addChild(createInfoRow("<cr>Demons:</c>", GameToolbox::pointsToString(m_score->m_demons)));
    if(m_score->m_creatorPoints > 0) {
        leftMenu->addChild(createInfoRow("<cg>Creator Points:</c>", GameToolbox::pointsToString(m_score->m_creatorPoints)));
    }
    if(!m_score->m_discordUsername.empty()) {
        leftMenu->addChild(createInfoRow("<cl>Discord:</c>", m_score->m_discordUsername));
    }
    leftMenu->updateLayout();
    leftMenu->setScale(.95f);

    auto rightMenu = CCMenu::create();
    rightMenu->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setGap(2.f)
    );
    rightMenu->setContentSize({170,148});
    rightMenu->setID("right-menu"_spr);
    m_mainLayer->addChildAtPosition(rightMenu, Anchor::Center, {offset, 0});

    rightMenu->addChild(createInfoRow("<cy>User ID:</c>", fmt::to_string(score->m_userID)));
    rightMenu->addChild(createInfoRow("<cr>Account ID:</c>", fmt::to_string(score->m_accountID)));
    rightMenu->addChild(createInfoRow("", ""));
    rightMenu->addChild(createInfoRow("<cg>Friend Req.:</c>", StaticStringHelper::getFriendRequestType(score->m_friendStatus)));
    rightMenu->addChild(createInfoRow("<cl>Messages:</c>", StaticStringHelper::getMessageType(score->m_messageState)));
    rightMenu->addChild(createInfoRow("<cl>Group Invites:</c>", StaticStringHelper::getMessageType(score->m_groupStatus)));
    rightMenu->addChild(createInfoRow("<cp>Comment History:</c>", StaticStringHelper::getMessageType(score->m_commentHistoryStatus)));
    rightMenu->addChild(createInfoRow("", ""));
    if(score->m_userID == GM->m_playerUserID) {
        rightMenu->addChild(createInfoRow("<co>Bootups:</c>", fmt::to_string(GM->m_bootups)));
    }
    rightMenu->updateLayout();

    float maxWidth = 0;
    for(auto node : rightMenu->getChildrenExt()) {
        maxWidth = std::max(maxWidth, node->getScaledContentSize().width);
    }
    rightMenu->setScale(135.f / maxWidth);

    auto ok = Button::createWithNode(ButtonSprite::create("OK"), [this](Button* btn) {
        this->onClose(btn);
    });
    ok->setID("ok-button"_spr);
    m_mainLayer->addChildAtPosition(ok, Anchor::Bottom, {0, 30});

    auto title = Label::create(m_score->m_userName, "goldFont.fnt");
    title->setScale(.9f);
    m_mainLayer->addChildAtPosition(title, Anchor::Top, {0, -27});

    auto hint = Label::create(GEODE_DESKTOP("Click") GEODE_MOBILE("Tap") " any value to copy it...", "chatFont.fnt");
    hint->setScale(.6f);
    hint->setOpacity(150);
    m_mainLayer->addChildAtPosition(hint, Anchor::Top, {0, -43});

    auto levels = CCSprite::createWithSpriteFrameName("accountBtn_myLevels_001.png");
    levels->setScale(.7f);
    auto levelsBtn = Button::createWithNode(levels, [this](Button* btn) {
        CreatorInfoPopup::create(m_score->m_userID, 0)->show();
    });
    m_mainLayer->addChildAtPosition(levelsBtn, Anchor::BottomRight, {-30, 30});
;
    m_closeBtn->setVisible(false);
    
    return true;
}

CCNode* ProfileInfoPopup::createInfoRow(std::string_view label, std::string value) {
    auto labelNode = Label::create(fmt::format("{} {}", label, value), "chatFont.fnt");
    labelNode->setRichTextEnabled(true);
    auto btn = Button::createWithNode(labelNode, [value = std::move(value), this](Button*){
        BetterInfo::copyToClipboard(value.c_str(), this);
    });

    return btn;
}

ProfileInfoPopup* ProfileInfoPopup::create(GJUserScore* score) {
    auto ret = new ProfileInfoPopup();
    if (ret && ret->init(score)) {
        ret->autorelease();
    } else {
        delete ret;
        ret = nullptr;
    }
    return ret;
}