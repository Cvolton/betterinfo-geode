#include "BetterInfoStats.h"
#include "../utils.hpp"

#include <fmt/format.h>
#include <asp/fs.hpp>
#include <cvolton.level-id-api/EditorIDs.hpp>
#include <Geode/ui/PopupManager.hpp>

bool BetterInfoStats::init(){
    bool init = CCNode::init();
    if(!init) return false;

    m_fileName = fmt::format("geode/mods/{}/CCBetterInfoStats.dat", Mod::get()->getID());
    
    this->migrateSaveData();
    this->setup();

    if(asp::fs::exists(Mod::get()->getSaveDir() / "stats_diffs.json")) {
        m_diffJson = utils::file::readJson(Mod::get()->getSaveDir() / "stats_diffs.json").unwrapOrDefault();
    }
    this->importJsonData();
    this->save();

    this->checkShouldMigrate();

    return true;
}

void BetterInfoStats::importJsonToDict(CCDictionary* dict, matjson::Value& json) {
    for(auto [key, value] : json) {
        if(auto num = value.asString()) {
            dict->setObject(CCString::create(num.unwrap().c_str()), key);
        } else if(auto num = value.asInt()) {
            dict->setObject(CCString::create(std::to_string(num.unwrap()).c_str()), key);
        } else if(auto num = value.asDouble()) {
            dict->setObject(CCString::create(std::to_string(num.unwrap()).c_str()), key);
        } else {
            log::error("Failed to import json value to dict: {}", key);
        }
    }
}

void BetterInfoStats::importJsonData() {

    importJsonToDict(m_lastPlayedDict, m_diffJson["lastPlayed"]);
    importJsonToDict(m_firstPlayedDict, m_diffJson["firstPlayed"]);
    importJsonToDict(m_normalAttemptDict, m_diffJson["normalAttempt"]);
    importJsonToDict(m_practiceAttemptDict, m_diffJson["practiceAttempt"]);
    importJsonToDict(m_normalDict, m_diffJson["normalCompletions"]);
    importJsonToDict(m_practiceDict, m_diffJson["practiceCompletions"]);
}

void BetterInfoStats::save() {
    GManager::save(true);

    m_diffJson.clear();
    
    this->saveTemp();
}

void BetterInfoStats::saveTemp() {
    if(m_diffJson.isObject()) {
        auto jsonDump = m_diffJson.dump(matjson::NO_INDENTATION);
        if(!utils::file::writeString(Mod::get()->getSaveDir() / "stats_diffs.json", jsonDump)) {
            log::error("Failed to save stats_diffs.json");
        }
    }
}

void BetterInfoStats::migrateSaveData() {
    auto oldPath = dirs::getSaveDir() / "CCBetterInfoStats.dat";
    auto newPath = dirs::getSaveDir() / std::string(this->m_fileName); //it would be better to utilize Mod::get()->getSaveDir, however that can result in future issues

    if(asp::fs::exists(oldPath) && !asp::fs::exists(newPath)) {
        log::info("CCBetterInfoStats exists in main GD folder but not in mod folder, migrating");;
        if(auto err = asp::fs::rename(oldPath, newPath).err()) {
            log::error("Failed to migrate CCBetterInfoStats: {}", err->message());
        }
        
        this->getScheduler()->scheduleSelector(schedule_selector(BetterInfoStats::migrationPopup), this, 1, 0, 3, false);
    }
}

void BetterInfoStats::migrationPopup(float dt){
    FLAlertLayer::create("BetterInfo", "<cg>Succesfully</c> loaded stats from a previous installation of <c_>Better</c><cj>Info</c>.\n\nPlease note that if you choose to remove your data while uninstalling this version of BI, you will lose these stats permanently.", "OK")->show();
}

BetterInfoStats::BetterInfoStats(){}

void BetterInfoStats::encodeDataTo(DS_Dictionary* data) {
    data->setDictForKey("normalCompletions", m_normalDict);
    data->setDictForKey("practiceCompletions", m_practiceDict);
    data->setDictForKey("firstPlayed", m_firstPlayedDict);
    data->setDictForKey("lastPlayed", m_lastPlayedDict);
    data->setDictForKey("normalAttempt", m_normalAttemptDict);
    data->setDictForKey("practiceAttempt", m_practiceAttemptDict);
    data->setDictForKey("listFolderAssignments", m_listFolderAssignmentsDict);
    data->setBoolForKey("refusedMigration", m_refusedMigration);
}

void BetterInfoStats::dataLoaded(DS_Dictionary* data) {
    auto normalDict = static_cast<CCDictionary*>(data->getObjectForKey("normalCompletions"));
    if(normalDict) m_normalDict = normalDict;

    auto practiceDict = static_cast<CCDictionary*>(data->getObjectForKey("practiceCompletions"));
    if(practiceDict) m_practiceDict = practiceDict;

    auto firstPlayedDict = static_cast<CCDictionary*>(data->getObjectForKey("firstPlayed"));
    if(firstPlayedDict) m_firstPlayedDict = firstPlayedDict;

    auto lastPlayedDict = static_cast<CCDictionary*>(data->getObjectForKey("lastPlayed"));
    if(lastPlayedDict) m_lastPlayedDict = lastPlayedDict;

    auto normalAttemptDict = static_cast<CCDictionary*>(data->getObjectForKey("normalAttempt"));
    if(normalAttemptDict) m_normalAttemptDict = normalAttemptDict;

    auto practiceAttemptDict = static_cast<CCDictionary*>(data->getObjectForKey("practiceAttempt"));
    if(practiceAttemptDict) m_practiceAttemptDict = practiceAttemptDict;

    auto listFolderAssignmentsDict = static_cast<CCDictionary*>(data->getObjectForKey("listFolderAssignments"));
    if(listFolderAssignmentsDict) m_listFolderAssignmentsDict = listFolderAssignmentsDict;

    m_refusedMigration = data->getBoolForKey("refusedMigration");
}

void BetterInfoStats::firstLoad() {
    this->save();
}

void BetterInfoStats::establishListFolders() {
    for(auto list : CCArrayExt<GJLevelList*>(LocalLevelManager::sharedState()->m_localLists)) {
        list->m_folder = this->getListFolder(list);
    }
    
    for(auto [key, list] : CCDictionaryExt<std::string, GJLevelList*>(GameLevelManager::sharedState()->m_favoriteLists)) {
        list->m_folder = this->getListFolder(list);
    }
}

void BetterInfoStats::logCompletion(GJGameLevel* level, bool practice) {
    if(getCompletion(level, practice, false) != 0) return;

    logCompletion(level, practice, std::time(nullptr));
}

void BetterInfoStats::logCompletion(GJGameLevel* level, bool practice, time_t timestamp) {
    auto dict = practice ? m_practiceDict : m_normalDict;
    dict->setObject(CCString::create(std::to_string(timestamp).c_str()), keyForLevel(level));

    m_diffJson[practice ? "practiceCompletions" : "normalCompletions"][keyForLevel(level)] = timestamp;
    
    this->saveTemp();
}

time_t BetterInfoStats::getCompletion(GJGameLevel* level, bool practice, bool allowVanilla) {
    auto dict = practice ? m_practiceDict : m_normalDict;

    auto val = dict->valueForKey(keyForLevel(level));

    time_t ret = BetterInfo::strtol(val->getCString());
    if(allowVanilla && !practice) {
        time_t vanilla = LevelUtils::vanillaCompletionTime(level);
        if(ret <= 0) ret = vanilla;
        else if(vanilla > 0 && std::abs(vanilla - ret) > 86400) {
            ret = std::min(ret, vanilla);
        }
    }

    return ret;
}

void BetterInfoStats::logPlay(GJGameLevel* level) {

    auto idString = keyForLevel(level);
    auto timeString = CCString::create(std::to_string(std::time(nullptr)).c_str());

    m_lastPlayedDict->setObject(timeString, idString);
    m_diffJson["lastPlayed"][idString] = timeString->getCString();

    if(getPlay(level, false) == 0 && level->m_normalPercent <= 0) {
        m_firstPlayedDict->setObject(timeString, idString);
        m_diffJson["firstPlayed"][idString] = timeString->getCString();
    }


    if(level->m_normalPercent == 100 && getCompletion(level, false) == 0) logCompletion(level, false, -1);
    if(level->m_practicePercent == 100 && getCompletion(level, true) == 0) logCompletion(level, true, -1);
    
    this->saveTemp();
}

time_t BetterInfoStats::getPlay(GJGameLevel* level, bool last) {
    auto dict = last ? m_lastPlayedDict : m_firstPlayedDict;
    auto ret = dict->valueForKey(keyForLevel(level));

    time_t dictTime = BetterInfo::strtol(ret->getCString());
    time_t levelTime = last ? level->m_lastExitedUnix : LevelUtils::firstPlayed(level);
    if(levelTime <= 0) return dictTime;
    if(dictTime <= 0) return levelTime;

    return last ? std::max(dictTime, levelTime) : std::min(dictTime, levelTime);
}

std::string BetterInfoStats::keyForLevel(GJGameLevel* level) {
    auto type = static_cast<int>(level->m_levelType);
    if(!type) type = 3;

    return fmt::format("{}_{}_{}_{}", EditorIDs::getID(level), type, level->m_dailyID.value(), level->m_gauntletLevel);
}

GJGameLevel* BetterInfoStats::levelForKey(std::string_view key) {
    auto parts = utils::string::splitView(key, "_");
    if(parts.size() != 4) return nullptr;

    auto levelID = BetterInfo::stoi(parts[0]);
    auto type = static_cast<GJLevelType>(BetterInfo::stoi(parts[1]));
    auto dailyID = BetterInfo::stoi(parts[2]);
    auto gauntlet = BetterInfo::stoi(parts[3]);

    auto GLM = GameLevelManager::sharedState();

    if(gauntlet) {
        return typeinfo_cast<GJGameLevel*>(GLM->m_gauntletLevels->objectForKey(fmt::to_string(levelID)));
    } else if(dailyID > 0) {
        return typeinfo_cast<GJGameLevel*>(GLM->m_dailyLevels->objectForKey(fmt::to_string(dailyID)));
    } else if(type == GJLevelType::Main) {
        return typeinfo_cast<GJGameLevel*>(GLM->m_mainLevels->objectForKey(fmt::to_string(levelID)));
    } else if(type == GJLevelType::Saved) {
        return typeinfo_cast<GJGameLevel*>(GLM->m_onlineLevels->objectForKey(fmt::to_string(levelID)));
    } else if(type == GJLevelType::Editor) {
        return EditorIDs::getLevelByID(levelID);
    }

    return nullptr;
}

void BetterInfoStats::logAttempt(GJGameLevel* level, bool practice) {
    if(practice) return; //delegated to vanilla

    auto dict = practice ? m_practiceAttemptDict : m_normalAttemptDict;
    auto attempts = getAttempts(level, practice) + 1;
    dict->setObject(CCString::create(std::to_string(attempts).c_str()), keyForLevel(level));

    m_diffJson[practice ? "practiceAttempt" : "normalAttempt"][keyForLevel(level)] = attempts;
}

int BetterInfoStats::getAttempts(GJGameLevel* level, bool practice) {
    auto dict = practice ? m_practiceAttemptDict : m_normalAttemptDict;

    auto ret = dict->valueForKey(keyForLevel(level));
    if(std::string_view(ret->getCString()).empty()) return 0;

    return BetterInfo::stoi(ret->getCString());
}

std::string BetterInfoStats::keyForList(GJLevelList* list) {
    return fmt::format("{}_{}", (int) list->m_listType, EditorIDs::getID(list));
}

void BetterInfoStats::setListFolder(GJLevelList* list, int folder) {
    m_listFolderAssignmentsDict->setObject(CCString::create(std::to_string(folder)), keyForList(list));
    
    this->save();
}

int BetterInfoStats::getListFolder(GJLevelList* list) {
    auto ret = m_listFolderAssignmentsDict->valueForKey(keyForList(list));
    if(std::string_view(ret->getCString()).empty()) return 0;

    return BetterInfo::stoi(ret->getCString());
}

$on_mod(DataSaved) {
    BetterInfoStats::sharedState()->save();
}

void BetterInfoStats::finishLoading() {
    this->establishListFolders();
    this->offerMigration();
}

void BetterInfoStats::checkShouldMigrate() {
    if(m_refusedMigration) return;
    // frame delay so saves are established
    Loader::get()->queueInMainThread([this]() {
        ButtonSettingPressedEventV3(Mod::get(), "import").listen([this] (auto buttonKey) {
            this->runMigration();
        }).leak();

        auto checkDict = [this](CCDictionary* dict, auto&& conversion, auto&& predicate) {
            for (auto [key, value] : CCDictionaryExt<std::string, CCString*>(dict)) {
                if (auto level = levelForKey(key)) {
                    if (predicate(level, conversion(value->getCString()))) {
                        return true;
                    }
                }
            }
            return false;
        };

        m_canMigrate = checkDict(m_practiceAttemptDict, BetterInfo::stoi, [](GJGameLevel*, int attempts) { 
                return attempts > 0; 
            }) || checkDict(m_normalDict, BetterInfo::strtol, [](GJGameLevel* level, time_t timestamp) { 
                if(level->m_newNormalPercent2 < 100 || level->isPlatformer()) return false;

                auto firstPlayed = LevelUtils::firstPlayed(level);
                return !((firstPlayed > 0 && timestamp >= firstPlayed) || timestamp <= 0 || timestamp >= INT_MAX);
            });
    });
}

void BetterInfoStats::offerMigration() {
    if(!m_canMigrate) return;

    auto popup = PopupManager::get().quickPopup(
        "BetterInfo Level Stats", 
        "Some <cl>level statistics</c> collected by <cg>BetterInfo</c> were added to Geometry Dash in <co>2.209</c>.\nWould you like to <cy>import</c> them to your save file?",
        "No",
        "Yes",
        [this](FLAlertLayer* layer, bool btn2) {
            if(!btn2) {
                PopupManager::get().quickPopup(
                    "BetterInfo Level Stats",
                    "Level statistics were not imported. You can always import them later by pressing the <cy>Import</c> button in the BetterInfo settings.",
                    "OK"
                ).showQueue();

                m_refusedMigration = true;
                return;
            }

            if(!asp::fs::copy(Mod::get()->getSaveDir() / "CCBetterInfoStats.dat", Mod::get()->getSaveDir() / fmt::format("CCBetterInfoStats-premigration-{}.dat", std::time(nullptr)))) {
                log::error("Failed to back up CCBetterInfoStats.dat before migration");
            }

            // please wait layer
            Ref layerColor = CCLayerColor::create({0, 0, 0, 200});
            CCScene::get()->addChild(layerColor, CCScene::get()->getHighestChildZ() + 1);

            auto label = Label::create("Please wait...", "goldFont.fnt");
            label->setPosition(layerColor->getContentSize() / 2 + CCPoint{0, 20});
            layerColor->addChild(label);

            auto label2 = Label::create("Importing level stats", "chatFont.fnt");
            label2->setScale(1.1f);
            label2->setPosition(layerColor->getContentSize() / 2 - CCPoint{0, 5});
            layerColor->addChild(label2);

            // start migration
            Loader::get()->queueInMainThread([this, layerColor] {
                Loader::get()->queueInMainThread([this, layerColor] {
                    this->runMigration();
                    layerColor->removeFromParent();
                });
            });
        },
        340.f
    );
    popup.showQueue();
}

void BetterInfoStats::runMigration() {
    std::vector<std::string> keysToRemove;

    log::info("Starting migration of BetterInfo stats to Geometry Dash save file");
    log::NestScope nest;

    // migrate practice attempts
    for(auto [key, value] : CCDictionaryExt<std::string, CCString*>(m_practiceAttemptDict)) {
        if(auto level = levelForKey(key)) {
            auto attempts = BetterInfo::stoi(value->getCString());
            level->m_practiceAttempts += attempts;
            keysToRemove.push_back(key);
            log::info("Migrated {} practice attempts for level {} ({}), new total: {}", attempts, level->m_levelID, level->m_levelName.c_str(), level->m_practiceAttempts);
        }
    }

    for(const auto& key : keysToRemove) {
        m_practiceAttemptDict->removeObjectForKey(key);
    }
    keysToRemove.clear();

    // migrate normal completions
    for(auto [key, value] : CCDictionaryExt<std::string, CCString*>(m_normalDict)) {
        if(auto level = levelForKey(key)) {
            auto timestamp = BetterInfo::strtol(value->getCString());
            if(level->m_newNormalPercent2 >= 100) {
                auto firstPlayed = LevelUtils::firstPlayed(level);
                if((firstPlayed > 0 && timestamp >= firstPlayed) || timestamp <= 0 || timestamp >= INT_MAX) {
                    continue;
                }

                level->ensureSessionLog();
                level->m_sessionLogDirty = true;
                if(!level->m_sessionLog.empty()) level->m_sessionLog += "|";
                level->m_sessionLog += fmt::format("{}:100::{}:100", timestamp, level->m_attemptTime);
                level->m_completions++;
                if(level->m_lastExitedUnix <= 0) level->m_lastExitedUnix = timestamp;
                if(level->m_deathTrackerFormatVersion < 2) level->m_deathTrackerFormatVersion = 2;
                keysToRemove.push_back(key);
                log::info("Migrated normal completion for level {} ({}), new total completions: {}", level->m_levelID, level->m_levelName.c_str(), level->m_completions);
            }
        }
    }

    auto GM = GameManager::sharedState();
    GM->m_quickSave = true;
    GM->save(false);
    GM->m_quickSave = false;
    this->save();

    // and we're done
    /*PopupManager::get().quickPopup(
        "BetterInfo Level Stats",
        "<cl>Level statistics</c> have been\n<cg>imported</c> to your save file.",
        "OK",
        nullptr,
        [](FLAlertLayer* layer, bool btn2) {},
        250.f
    ).showQueue();*/

    m_canMigrate = false;
    Notification::create("Level statistics have been\nimported into your save file.", NotificationIcon::Success)->show();
}