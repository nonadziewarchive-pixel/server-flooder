#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <asp/fs.hpp>
#include <string>

using namespace geode::prelude;

namespace {
    constexpr const char* TARGET_LEVEL_NAME = "TeamHaxCrashTester";

    std::string buildPayloadString(const std::string& mode) {
        if (mode == "truncated_string") {
            return "kS38,1_40_2_40;1,8,2,";
        }
        if (mode == "bad_chars") {
            return "kS38,;1,NAN,2,INF,3,INVALID_TOKEN;";
        }
        return "kS38,;1,999999999,2,-999999,3,999999999;";
    }

    GJGameLevel* createTestLevel(const std::string& mode) {
        auto* level = GJGameLevel::create();
        if (!level) return nullptr;

        level->m_levelName = TARGET_LEVEL_NAME;
        level->m_levelString = buildPayloadString(mode);
        level->m_levelDesc = "Geode 6.1.0 / 2.2091 test payload";
        level->m_audioTrack = 0;
        level->m_levelLength = 0;
        return level;
    }

    void writeDebugReport(const std::string& mode, const std::string& payload) {
        auto logPath = Mod::get()->getSaveDir() / "crashtester_last_payload.txt";
        std::string content = "Mode: " + mode + "\nLevel: " + TARGET_LEVEL_NAME + "\nPayload: " + payload + "\n";
        (void)asp::fs::write(logPath, content);
    }
}

class $modify(CrashTesterMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto mode = Mod::get()->getSettingValue<std::string>("fuzz_mode");
        auto* level = createTestLevel(mode);
        if (level) {
            writeDebugReport(mode, level->m_levelString.c_str());
            log::info("Prepared '{}' [mode={}] for GD 2.2091 on Geode 6.1.0", level->m_levelName, mode);
        }

        return true;
    }
};
