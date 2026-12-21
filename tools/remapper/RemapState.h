#pragma once

class RemapState {
public:
    template <typename Emit>
    bool update(bool active, bool sourceDown, bool targetDown, Emit emit) {
        if (!active || !sourceDown) {
            armed_ = active;
            if (ownsTarget_) {
                if (!emit(false)) return false;
                ownsTarget_ = false;
            }
            return true;
        }

        if (!armed_) return true;
        armed_ = false;

        if (!targetDown && !ownsTarget_) {
            if (!emit(true)) return false;
            ownsTarget_ = true;
        }
        return true;
    }

private:
    bool armed_ = false;
    bool ownsTarget_ = false;
};
