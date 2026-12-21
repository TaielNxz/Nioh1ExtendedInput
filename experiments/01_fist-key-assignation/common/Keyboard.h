#pragma once

#include <windows.h>
#include <dinput.h>
#include <array>

static_assert(DIK_GRAVE == 0x29);
static_assert(DIK_W == 0x11);

class Keyboard {
public:
    Keyboard() = default;
    ~Keyboard();
    Keyboard(const Keyboard&) = delete;
    Keyboard& operator=(const Keyboard&) = delete;

    HRESULT open(HWND window, DWORD cooperativeLevel, bool buffered);
    void close();
    HRESULT acquire();
    void unacquire();
    HRESULT readState(std::array<BYTE, 256>& keys);
    HRESULT readEvents(DIDEVICEOBJECTDATA* events, DWORD& count);

private:
    IDirectInput8W* input_ = nullptr;
    IDirectInputDevice8W* keyboard_ = nullptr;
};
