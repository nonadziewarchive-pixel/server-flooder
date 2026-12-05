#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <asp/fs.hpp>
#include <string>

using namespace geode::prelude;

namespace {
    constexpr const char* TARGET_LEVEL_NAME = "TeamHaxCrashTester";
    static bool s_shownOnLaunch = false;

    std::string buildPayloadString(const std::string& mode) {
        if (mode == "truncated_string") {
            return "kS38,1_40_2_40;1,8,2,";
        }
        if (mode == "bad_chars") {
            return "kS38,;1,NAN,2,INF,3,INVALID_TOKEN;";
        }
        return "kS38,;1,999999999,2,-999999,3,999999999;";
    }

    GJGameLevel* createCrasherLevel(const std::string& mode) {
        auto* level = GJGameLevel::create();
        if (!level) return nullptr;

        level->m_levelName = TARGET_LEVEL_NAME;
        level->m_levelString = buildPayloadString(mode);
        level->m_levelDesc = "TeamHaxCrashTester payload";
        level->m_audioTrack = 0;
        level->m_levelLength = 0;

        auto logPath = Mod::get()->getSaveDir() / "crashtester_last_payload.txt";
        (void)asp::fs::write(logPath, level->m_levelString.c_str());

        return level;
    }

    void showStartupCrasherUI() {
        geode::createQuickPopup(
            "TeamHaxCrashTester",
            "Create a crasher level?",
            "No",
            "Yes",
            [](auto*, bool isYes) {
                if (!isYes) {
                    log::info("Startup prompt dismissed (No).");
                    return;
                }

                auto mode = Mod::get()->getSettingValue<std::string>("fuzz_mode");
                auto* level = createCrasherLevel(mode);
                if (level) {
                    log::info("Created '{}' with mode '{}'", level->m_levelName, mode);
                    FLAlertLayer::create(
                        "TeamHaxCrashTester",
                        "Created crasher level.",
                        "OK"
                    )->show();
                }
            }
        );
    }
}

class $modify(StartupCrashTesterMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (!s_shownOnLaunch) {
            s_shownOnLaunch = true;
            geode::queueInMainThread([] {
                showStartupCrasherUI();
            });
        }

        return true;
    }
};
