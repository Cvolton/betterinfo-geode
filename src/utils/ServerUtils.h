#pragma once

#include <Geode/Geode.hpp>
#include "../utils.hpp"

#include <Geode/utils/web.hpp>

using namespace geode::prelude;

namespace ServerUtils {
    struct ParsedResponse {
        std::vector<std::string_view> m_parts;
        std::unique_ptr<std::string> m_response;
        bool m_ok = false;
        bool m_explicitError = false;

        operator bool() const { return m_ok; }
    };

    BI_DLL bool isGDPS();
    BI_DLL web::WebRequest getBaseRequest(bool setUserAgent = true);
    BI_DLL std::string getBaseURL();
    BI_DLL std::string getBasePostString(bool includeAccount = true);
    BI_DLL std::string getSearchObjectKey(GJSearchObject* searchObject);
    BI_DLL void showResponseError(const web::WebResponse& response);
    BI_DLL void storeUserNames(std::string_view userData);
    BI_DLL ParsedResponse parseResponse(const web::WebResponse& response, size_t expectedParts);
    BI_DLL void getLevelLists(GJSearchObject* searchObject, std::function<void(std::shared_ptr<std::vector<Ref<GJLevelList>>>, bool)> callback, bool cacheLevels = true);
    BI_DLL void getOnlineLevels(GJSearchObject* searchObject, std::function<void(std::shared_ptr<std::vector<Ref<GJGameLevel>>>, bool success, bool explicitError)> callback, bool cacheLevels = true);
    BI_DLL cocos2d::CCArray* getStoredOnlineLevels(const std::string& key);
    BI_DLL void resetCache();
    BI_DLL bool showCFError(const std::string& data);
    BI_DLL bool showRateLimitError(int seconds);
    BI_DLL void fetchCachableTypes();
    BI_DLL bool isCachableType(int typeID);
    BI_DLL void loadCachableType(int typeID, std::function<void(bool success)> callback);
    BI_DLL void processLevelResponse(std::function<void(std::shared_ptr<std::vector<Ref<GJGameLevel>>>, bool success, bool explicitError)> callback, const ParsedResponse& parsed, const std::string& key, bool cacheLevels = true);
}