#include "input_fire.h"
#include <windows.h>

static void SendMouseClickDown() {
    INPUT in = {};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    in.mi.dwExtraInfo = GetMessageExtraInfo();
    SendInput(1, &in, sizeof(INPUT));
    mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
}

static void SendMouseClickUp() {
    INPUT in = {};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = MOUSEEVENTF_LEFTUP;
    in.mi.dwExtraInfo = GetMessageExtraInfo();
    SendInput(1, &in, sizeof(INPUT));
    mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
}

void InputFire::LockMousePosition() {
    POINT pt;
    if (GetCursorPos(&pt)) {
        RECT rect = { pt.x, pt.y, pt.x + 1, pt.y + 1 };
        ClipCursor(&rect);
    }
}

void InputFire::UnlockMousePosition() {
    ClipCursor(NULL);
}

void InputFire::TriggerLeftClick(int holdMs) {
    SendMouseClickDown();
    if (holdMs > 0) {
        Sleep(holdMs);
    }
    SendMouseClickUp();
}

void InputFire::ProcessTrigger(bool targetDetected, AppConfig& config) {
    auto now = std::chrono::high_resolution_clock::now();
    int freezeMs = config.mouse_freeze_ms.load();

    // Manage mouse lock timer expiry
    if (m_mouseLocked) {
        auto freezeElapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lockStartTime).count();
        if (freezeElapsed >= freezeMs || !config.enabled.load()) {
            UnlockMousePosition();
            m_mouseLocked = false;
        }
    }

    if (!config.enabled.load()) {
        if (m_mouseLocked) {
            UnlockMousePosition();
            m_mouseLocked = false;
        }
        m_state = STATE_IDLE;
        return;
    }

    // Check hotkey activation mode
    int hkMode = config.hotkey_mode.load();
    if (hkMode == HOTKEY_HOLD) {
        int vk = config.hotkey_vk.load();
        if ((GetAsyncKeyState(vk) & 0x8000) == 0) {
            config.hotkey_active = false;
            if (m_mouseLocked) {
                UnlockMousePosition();
                m_mouseLocked = false;
            }
            m_state = STATE_IDLE;
            return;
        }
        config.hotkey_active = true;
    } else if (hkMode == HOTKEY_TOGGLE) {
        // Toggle key logic (e.g. key press flips hotkey_active state)
        int vk = config.hotkey_vk.load();
        if (GetAsyncKeyState(vk) & 0x1) { // Key toggled
            config.hotkey_active = !config.hotkey_active.load();
        }
        if (!config.hotkey_active.load()) {
            if (m_mouseLocked) {
                UnlockMousePosition();
                m_mouseLocked = false;
            }
            m_state = STATE_IDLE;
            return;
        }
    } else { // HOTKEY_ALWAYS_ON (Auto Fire)
        config.hotkey_active = true;
    }

    int delayMs = config.trigger_delay_ms.load();
    int holdMs = config.trigger_hold_ms.load();
    int cooldownMs = config.trigger_cooldown_ms.load();

    auto executeFire = [&]() {
        SendMouseClickDown();
        if (freezeMs > 0) {
            LockMousePosition();
            m_mouseLocked = true;
            m_lockStartTime = now;
        }
    };

    switch (m_state) {
        case STATE_IDLE:
            if (targetDetected) {
                if (delayMs > 0) {
                    m_state = STATE_WAITING_DELAY;
                    m_stateStartTime = now;
                } else {
                    executeFire();
                    m_state = STATE_HOLDING_CLICK;
                    m_stateStartTime = now;
                }
            }
            break;

        case STATE_WAITING_DELAY:
            if (!targetDetected) {
                m_state = STATE_IDLE; // Target left FOV before delay finished
            } else {
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_stateStartTime).count();
                if (elapsed >= delayMs) {
                    executeFire();
                    m_state = STATE_HOLDING_CLICK;
                    m_stateStartTime = now;
                }
            }
            break;

        case STATE_HOLDING_CLICK: {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_stateStartTime).count();
            if (elapsed >= holdMs) {
                SendMouseClickUp();
                m_state = STATE_COOLDOWN;
                m_stateStartTime = now;
            }
            break;
        }

        case STATE_COOLDOWN: {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_stateStartTime).count();
            if (elapsed >= cooldownMs) {
                m_state = STATE_IDLE;
            }
            break;
        }
    }
}
