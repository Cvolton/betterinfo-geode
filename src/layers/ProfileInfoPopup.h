#include <Geode/Geode.hpp>

using namespace geode::prelude;

class ProfileInfoPopup : public Popup {
protected:
    Ref<GJUserScore> m_score;

    bool init(GJUserScore* score);
    CCNode* createInfoRow(std::string_view label, std::string value);
public:
    static ProfileInfoPopup* create(GJUserScore* score);
};