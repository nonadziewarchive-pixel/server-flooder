#include <Geode/Geode.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/LocalLevelManager.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <deque>
#include <random>
#include <string>

using namespace geode::prelude;

namespace {

constexpr float kEnqueueIntervalSeconds = 1.5f;
constexpr float kUploadStepCooldownSeconds = 1.5f;
constexpr float kPollTickSeconds = 0.05f;
constexpr size_t kLevelNameLength = 18;

std::string makeRandom18LetterName() {
    static constexpr char kLetters[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<size_t> dist(0, sizeof(kLetters) - 2);

    std::string name;
    name.reserve(kLevelNameLength);
    for (size_t i = 0; i < kLevelNameLength; ++i) {
        name.push_back(kLetters[dist(rng)]);
    }
    return name;
}

// Standard header + single spike object (object ID 8 at x=300, y=15)
std::string makeSingleSpikeLevelString() {
    return "kA2,0,kA3,0,kA4,0,kA6,0,kA7,0,kA13,0,kA14,0,kA15,0,kA16,0,kA17,0,kA18,0,kS38,1,kA19,0,kA20,0,kA21,0,kA22,0,kA23,0,kA24,0,kA25,0,kA26,0,kA27,0,kA28,0,kA29,0,kA30,0,kA31,0,kA32,0,kA33,0,kA34,0,kA35,0,kA36,0,kA37,0,kA38,0,kA39,0,kA40,0,kA41,0,kA42,0,kA43,0,kA44,0,kA45,0,kA46,0,kA47,0,kA48,0,kA49,0,kA50,0;1,8,2,300,3,15;";
}

GJGameLevel* createSingleSpikeLevel() {
    auto* glm = GameLevelManager::sharedState();
    if (!glm) {
        log::warn("GameLevelManager is null");
        return nullptr;
    }

    GJGameLevel* level = glm->createNewLevel();
    if (!level) {
        log::warn("Failed to create GJGameLevel");
        return nullptr;
    }

    level->m_levelName = makeRandom18LetterName();
    level->m_levelString = makeSingleSpikeLevelString();
    level->m_isVerified = true;
    level->m_levelVersion = 1;
    level->m_gameVersion = 22;
    level->m_binaryVersion = 45;
    level->m_audioTrack = 0;
    level->m_songID = 0;
    level->m_objects = 1;
    level->m_levelLength = 1;

    if (auto* llm = LocalLevelManager::sharedState()) {
        if (!llm->m_localLevels) {
            llm->m_localLevels = CCArray::create();
        }
        if (!llm->m_localLevels->containsObject(level)) {
            llm->m_localLevels->insertObject(level, 0);
        }
    }

    return level;
}

class BatchUploadQueue {
public:
    static BatchUploadQueue& get() {
        static BatchUploadQueue instance;
        return instance;
    }

    void setEnabled(bool enabled) {
        m_enabled = enabled;
        m_spawnTimer = 0.0f;
        if (!enabled) {
            m_busy = false;
            m_cooldown = 0.0f;
        }
    }

    bool isEnabled() const {
        return m_enabled;
    }

    void enqueue(GJGameLevel* level) {
        if (level) {
            m_queue.push_back(level);
        }
    }

    void clear() {
        m_queue.clear();
        m_busy = false;
        m_cooldown = 0.0f;
    }

    size_t remaining() const {
        return m_queue.size();
    }

    void update(float dt) {
        if (m_enabled) {
            m_spawnTimer += dt;
            if (m_spawnTimer >= kEnqueueIntervalSeconds) {
                m_spawnTimer -= kEnqueueIntervalSeconds;
                if (auto* level = createSingleSpikeLevel()) {
                    enqueue(level);
                }
            }
        }

        if (m_busy) {
            m_cooldown -= dt;
            if (m_cooldown <= 0.0f) {
                m_busy = false;
            }
            return;
        }

        if (m_queue.empty()) {
            return;
        }

        auto* glm = GameLevelManager::sharedState();
        GJGameLevel* nextLevel = m_queue.front();
        m_queue.pop_front();

        if (!glm || !nextLevel) {
            return;
        }

        nextLevel->m_isVerified = true;
        log::info("Uploading '{}' (objs={}, verified={})", nextLevel->m_levelName, nextLevel->m_objects.value(), nextLevel->m_isVerified);
        glm->uploadLevel(nextLevel);

        m_busy = true;
        m_cooldown = kUploadStepCooldownSeconds;
    }

private:
    std::deque<GJGameLevel*> m_queue;
    bool m_enabled = false;
    bool m_busy = false;
    float m_spawnTimer = 0.0f;
    float m_cooldown = 0.0f;
};

} // namespace

class $modify(SpikeBatchMenuLayer, MenuLayer) {
    struct Fields {
        CCMenuItemToggler* m_toggle = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto* menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("spike-batch-menu"_spr);
        this->addChild(menu, 10);

        auto* offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto* onSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

        auto* toggler = CCMenuItemToggler::create(
            offSpr,
            onSpr,
            this,
            menu_selector(SpikeBatchMenuLayer::onToggle)
        );
        toggler->setPosition({winSize.width - 40.f, winSize.height - 40.f});
        toggler->toggle(BatchUploadQueue::get().isEnabled());
        toggler->setID("spike-batch-toggle"_spr);

        menu->addChild(toggler);
        m_fields->m_toggle = toggler;

        this->schedule(schedule_selector(SpikeBatchMenuLayer::onTick), kPollTickSeconds);
        return true;
    }

    void onToggle(CCObject* sender) {
        auto* toggler = static_cast<CCMenuItemToggler*>(sender);
        bool nextState = !toggler->isToggled();
        BatchUploadQueue::get().setEnabled(nextState);

        Notification::create(
            nextState ? "Spike Batch: ON" : "Spike Batch: OFF",
            NotificationIcon::Info
        )->show();
    }

    void onTick(float dt) {
        BatchUploadQueue::get().update(dt);
    }
};
