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
    if(getCompletion(level, practice) != 0) return;

    logCompletion(level, practice, std::time(nullptr));
}

void BetterInfoStats::logCompletion(GJGameLevel* level, bool practice, time_t timestamp) {
    auto dict = practice ? m_practiceDict : m_normalDict;
    dict->setObject(CCString::create(std::to_string(timestamp).c_str()), keyForLevel(level));

    m_diffJson[practice ? "practiceCompletions" : "normalCompletions"][keyForLevel(level)] = timestamp;
    
    this->saveTemp();
}

time_t BetterInfoStats::getCompletion(GJGameLevel* level, bool practice) {
    auto dict = practice ? m_practiceDict : m_normalDict;

    auto ret = dict->valueForKey(keyForLevel(level));
    if(std::string_view(ret->getCString()).empty()) return 0;

    return BetterInfo::strtol(ret->getCString());
}

void BetterInfoStats::logPlay(GJGameLevel* level) {

    auto idString = keyForLevel(level);
    auto timeString = CCString::create(std::to_string(std::time(nullptr)).c_str());

    /*m_lastPlayedDict->setObject(timeString, idString);
    m_diffJson["lastPlayed"][idString] = timeString->getCString();*/

    /*if(getPlay(level, false) == 0 && level->m_normalPercent <= 0) {
        m_firstPlayedDict->setObject(timeString, idString);
        m_diffJson["firstPlayed"][idString] = timeString->getCString();
    }*/


    if(level->m_normalPercent == 100 && getCompletion(level, false) == 0) logCompletion(level, false, -1);
    if(level->m_practicePercent == 100 && getCompletion(level, true) == 0) logCompletion(level, true, -1);
    
    this->saveTemp();
}

time_t BetterInfoStats::getPlay(GJGameLevel* level, bool last) {
    auto dict = last ? m_lastPlayedDict : m_firstPlayedDict;
    auto ret = dict->valueForKey(keyForLevel(level));
    if (ret->length() == 0) return 0;

    time_t dictTime = BetterInfo::strtol(ret->getCString());
    time_t levelTime = last ? level->m_lastExitedUnix : level->m_firstPlayedUnix;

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
    
    /*data->setDictForKey("normalCompletions", m_normalDict);
    data->setDictForKey("practiceCompletions", m_practiceDict);
    data->setDictForKey("firstPlayed", m_firstPlayedDict);
    data->setDictForKey("lastPlayed", m_lastPlayedDict);
    data->setDictForKey("normalAttempt", m_normalAttemptDict);
    data->setDictForKey("practiceAttempt", m_practiceAttemptDict);
    data->setDictForKey("listFolderAssignments", m_listFolderAssignmentsDict);*/

    // frame delay so saves are established
    Loader::get()->queueInMainThread([this]() {
        auto checkDict = [this](CCDictionary* dict) {
            for(auto [key, value] : CCDictionaryExt<std::string, CCString*>(dict)) {
                if(levelForKey(key)) {
                    return true;
                }
            }
            return false;
        };

        std::array dicts = {m_firstPlayedDict, m_lastPlayedDict, m_practiceAttemptDict};

        for (auto dict : dicts) {
            if (checkDict(dict)) {
                m_canMigrate = true;
                return;
            }
        }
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
            if(!btn2) return;

            if(!asp::fs::copy(Mod::get()->getSaveDir() / "CCBetterInfoStats.dat", Mod::get()->getSaveDir() / fmt::format("CCBetterInfoStats-premigration-{}.dat", std::time(nullptr)))) {
                log::error("Failed to back up CCBetterInfoStats.dat before migration");
            }

            std::vector<std::string> keysToRemove;

            // migrate practice attempts
            for(auto [key, value] : CCDictionaryExt<std::string, CCString*>(m_practiceAttemptDict)) {
                if(auto level = levelForKey(key)) {
                    auto attempts = BetterInfo::stoi(value->getCString());
                    level->m_practiceAttempts += attempts;
                    keysToRemove.push_back(key);
                }
            }

            for(const auto& key : keysToRemove) {
                m_practiceAttemptDict->removeObjectForKey(key);
            }
            keysToRemove.clear();

            // migrate first played
            for(auto [key, value] : CCDictionaryExt<std::string, CCString*>(m_firstPlayedDict)) {
                if(auto level = levelForKey(key)) {
                    auto timestamp = BetterInfo::stoi(value->getCString());
                    if(timestamp < level->m_firstPlayedUnix || level->m_firstPlayedUnix == 0) {
                        level->m_firstPlayedUnix = timestamp;
                        keysToRemove.push_back(key);
                    }
                }
            }

            for(const auto& key : keysToRemove) {
                m_firstPlayedDict->removeObjectForKey(key);
            }
            keysToRemove.clear();

            // migrate last played
            for(auto [key, value] : CCDictionaryExt<std::string, CCString*>(m_lastPlayedDict)) {
                if(auto level = levelForKey(key)) {
                    auto timestamp = BetterInfo::stoi(value->getCString());
                    if(timestamp > level->m_lastExitedUnix) {
                        level->m_lastExitedUnix = timestamp;
                        keysToRemove.push_back(key);
                    }
                }
            }

            for(const auto& key : keysToRemove) {
                m_lastPlayedDict->removeObjectForKey(key);
            }
            keysToRemove.clear();

            // and we're done
            PopupManager::get().quickPopup(
                "BetterInfo Level Stats",
                "<cl>Level statistics</c> have been\n<cg>imported</c> to your save file.",
                "OK",
                nullptr,
                [](FLAlertLayer* layer, bool btn2) {},
                250.f
            ).showQueue();
        },
        340.f
    );
    popup.showQueue();
}