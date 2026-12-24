#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "InputBuffer.hpp"

using namespace geode::prelude;

static constexpr int JUMP = static_cast<int>(PlayerButton::Jump);

class $modify(BufferLayer, GJBaseGameLayer) {
    struct Fields {
        // Slot 0 = player 1 (or both players), slot 1 = player 2 in 2-player levels.
        InputBuffer buffers[2];
        // The isPlayer1 value each press arrived with, so the release matches it.
        bool sides[2] = {true, false};
    };

    bool isTwoPlayer() {
        return m_levelSettings && m_levelSettings->m_twoPlayerMode && m_gameState.m_isDualMode;
    }

    double now() {
        return m_gameState.m_levelTime;
    }

    double window() {
        return Mod::get()->getSettingValue<int64_t>("buffer-ms") / 1000.0;
    }

    bool isAllowed() {
        if (!Mod::get()->getSettingValue<bool>("enabled")) return false;
        auto play = PlayLayer::get();
        // No PlayLayer means the editor playtest.
        if (!play || play->m_isPracticeMode) return true;
        return Mod::get()->getSettingValue<bool>("allow-normal-mode");
    }

    // Holding changes the flight path in these modes, so never stretch a tap.
    static bool isFlyingPlayer(PlayerObject* player) {
        return player && (player->m_isShip || player->m_isBird || player->m_isDart || player->m_isSwing);
    }

    bool slotIsFlying(int slot) {
        if (this->isTwoPlayer()) {
            return isFlyingPlayer(slot == 0 ? m_player1 : m_player2);
        }
        return isFlyingPlayer(m_player1)
            || (m_gameState.m_isDualMode && isFlyingPlayer(m_player2));
    }

    // Forget what we were tracking, and deliver the release if one was waiting.
    // Clearing first means the release passes straight through our own hook.
    void finishSlot(int slot) {
        auto& buffer = m_fields->buffers[slot];
        bool pending = buffer.releasePending;
        buffer = {};
        if (pending) GJBaseGameLayer::handleButton(false, JUMP, m_fields->sides[slot]);
    }

    void flushBuffers() {
        this->finishSlot(0);
        this->finishSlot(1);
    }

    void onPressUsed(PlayerObject* player) {
        int slot = this->isTwoPlayer() && player == m_player2 ? 1 : 0;
        m_fields->buffers[slot].consume(this->now());
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (button != JUMP) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }

        int slot = this->isTwoPlayer() && !isPlayer1 ? 1 : 0;
        auto& buffer = m_fields->buffers[slot];

        if (down) {
            // Tapped again while the last release was still waiting: finish it first.
            this->finishSlot(slot);
            m_fields->sides[slot] = isPlayer1;
            // Start tracking BEFORE the game sees the press, since it may use it instantly.
            if (this->isAllowed()) buffer.press(this->now());
            return GJBaseGameLayer::handleButton(true, button, isPlayer1);
        }

        if (!this->isAllowed() || this->slotIsFlying(slot)) {
            buffer = {};
            return GJBaseGameLayer::handleButton(false, button, isPlayer1);
        }

        if (buffer.release(this->now(), this->window())) {
            GJBaseGameLayer::handleButton(false, button, isPlayer1);
        }
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        for (int slot = 0; slot < 2; ++slot) {
            auto& buffer = m_fields->buffers[slot];
            if (!buffer.releasePending) continue;

            if (!this->isAllowed() || this->slotIsFlying(slot)) {
                this->finishSlot(slot);
            }
            else if (buffer.tick(this->now(), this->window())) {
                // tick() already cleared the buffer.
                GJBaseGameLayer::handleButton(false, JUMP, m_fields->sides[slot]);
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

// Tell the buffer when the game actually uses a press.
static void notifyPressUsed(PlayerObject* player) {
    auto layer = GJBaseGameLayer::get();
    // Skip menu and icon-preview players.
    if (!layer || (player != layer->m_player1 && player != layer->m_player2)) return;
    static_cast<BufferLayer*>(layer)->onPressUsed(player);
}

class $modify(PlayerObject) {
    // Ground jumps.
    void incrementJumps() {
        PlayerObject::incrementJumps();
        notifyPressUsed(this);
    }

    // Jump orbs and dash orbs. This can run without activating, so compare before and after.
    void ringJump(RingObject* object, bool skipCheck) {
        bool jumped = m_ringJumpedSincePress;
        bool dashing = m_isDashing;
        PlayerObject::ringJump(object, skipCheck);
        if ((!jumped && m_ringJumpedSincePress) || (!dashing && m_isDashing)) {
            notifyPressUsed(this);
        }
    }

    // Spider teleports.
    void spiderTestJump(bool dynamic) {
        auto before = m_lastSpiderFlipTime;
        PlayerObject::spiderTestJump(dynamic);
        if (m_lastSpiderFlipTime != before) notifyPressUsed(this);
    }
};

class $modify(PlayLayer) {
    // Don't carry a delayed release into the next attempt.
    void resetLevel() {
        static_cast<BufferLayer*>(static_cast<GJBaseGameLayer*>(this))->flushBuffers();
        PlayLayer::resetLevel();
    }
};
