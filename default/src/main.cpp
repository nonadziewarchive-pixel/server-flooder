#include <Geode/Geode.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <deque>

using namespace geode::prelude;

namespace {

class BatchUploadQueue {
public:
    static BatchUploadQueue& get() {
        static BatchUploadQueue instance;
        return instance;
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

        // Verify Hack: mark level as verified locally without playtesting
        nextLevel->m_isVerified = true;

        // Dispatch upload request through GameLevelManager
        glm->uploadLevel(nextLevel);

        m_busy = true;
        m_cooldown = 0.5f;
        log::info("Dispatched batch upload for '{}'", nextLevel->m_levelName);
    }

private:
    std::deque<GJGameLevel*> m_queue;
    bool m_busy = false;
    float m_cooldown = 0.0f;
};

} // namespace
