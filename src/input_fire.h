#ifndef INPUT_FIRE_H
#define INPUT_FIRE_H

#include "config.h"
#include <chrono>

class InputFire {
public:
    InputFire() = default;

    // Call on every frame cycle when target_detected is true or false
    void ProcessTrigger(bool targetDetected, AppConfig& config);

    // Forces immediate left click
    static void TriggerLeftClick(int holdMs);

    // Mouse stabilization freeze helpers
    static void LockMousePosition();
    static void UnlockMousePosition();

private:
    enum State {
        STATE_IDLE,
        STATE_WAITING_DELAY,
        STATE_HOLDING_CLICK,
        STATE_COOLDOWN
    };

    State m_state = STATE_IDLE;
    std::chrono::high_resolution_clock::time_point m_stateStartTime;
    
    bool m_mouseLocked = false;
    std::chrono::high_resolution_clock::time_point m_lockStartTime;
};

#endif // INPUT_FIRE_H
