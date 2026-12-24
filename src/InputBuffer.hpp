#pragma once

// The buffering rules, with no game code, so they are easy to read and test.
//
// GD already jumps if you are HOLDING when you land. What it drops is a quick
// tap that ends just before you can act. So we delay telling the game about the
// release until the press gets used, or until the window runs out.
struct InputBuffer {
    bool tracking = false;       // the game has a press we are watching
    bool releasePending = false; // finger is up, but the game still thinks it's down
    bool consumed = false;       // the press caused a jump or orb hit
    double pressTime = 0.0;
    double consumeTime = 0.0;
    double holdLength = 0.0;     // how long the finger was really down

    void press(double now) {
        *this = {};
        tracking = true;
        pressTime = now;
    }

    void consume(double now) {
        if (!tracking || consumed) return;
        consumed = true;
        consumeTime = now;
    }

    // Finger lifted. True = pass the release to the game right away.
    bool release(double now, double window) {
        if (!tracking) return true;
        holdLength = now - pressTime;
        if (consumed || holdLength >= window) {
            *this = {}; // also drops any release still queued
            return true;
        }
        releasePending = true;
        return false;
    }

    // Called every physics step. True = send the delayed release now.
    bool tick(double now, double window) {
        if (!releasePending) return false;
        // Time going backwards means a restart or checkpoint load.
        // A used press is replayed with its original length, so a short robot
        // tap stays a short robot jump.
        bool due = now < pressTime
            || (consumed ? now >= consumeTime + holdLength : now >= pressTime + window);
        if (due) *this = {};
        return due;
    }
};
