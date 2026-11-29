#include "CulledScoreCell.h"
#include "CulledScoreListView.h"
#include "../utils.hpp"

void CulledScoreCell::loadFromData(CCObject* object) {
    m_score = static_cast<GJUserScore*>(object);
}

template<typename T>
static TableViewCell* createCell(float width, float height, GJUserScore* score) {
    auto cell = new T("g", width, height);
    cell->autorelease();
    cell->loadFromScore(score);
    return cell;
}

void CulledScoreCell::draw() {
    if(!m_scoreCell && m_score) {
        if(BetterInfo::useCompactScoreCells()) {
            m_scoreCell = createCell<GJCompactUserCell>(m_width, m_height, m_score);
        } else {
            m_scoreCell = createCell<GJScoreCell>(m_width, m_height, m_score);
        }
        m_mainLayer->addChild(m_scoreCell);
    }

    if(!m_colorChecked) {
        if(auto listView = BetterInfo::getParentOfType<CulledScoreListView>(this)) {
            if(listView->m_accountID == m_score->m_accountID) {
                m_backgroundLayer->setColor({230, 150, 10});
            }
        }
        m_colorChecked = true;
    }

    reinterpret_cast<StatsCell*>(this)->StatsCell::draw();
}

void CulledScoreCell::setVisible(bool visible) {
    GenericListCell::setVisible(visible);

    // this breaks better touch prio
    /*if(m_scoreCell && !visible) {
        m_scoreCell->removeFromParent();
        m_scoreCell = nullptr;
    }*/
}

CulledScoreCell::CulledScoreCell(const char* name, CCSize size) :
    GenericListCell(name, size) {}

CulledScoreCell* CulledScoreCell::create(const char* key, CCSize size) {
    auto ret = new CulledScoreCell(key, size);
    if (ret && ret->init()) {
        ret->autorelease();
    } else {
        delete ret;
        ret = nullptr;
    }
    return ret;
}