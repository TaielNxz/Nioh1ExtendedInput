#include "Keyboard.h"

Keyboard::~Keyboard() {
    close();
}

HRESULT Keyboard::open(HWND window, DWORD cooperativeLevel, bool buffered) {
    close();
    HRESULT result = DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION,
        IID_IDirectInput8W, reinterpret_cast<void**>(&input_), nullptr);
    if (FAILED(result)) return result;

    result = input_->CreateDevice(GUID_SysKeyboard, &keyboard_, nullptr);
    if (SUCCEEDED(result)) result = keyboard_->SetDataFormat(&c_dfDIKeyboard);
    if (SUCCEEDED(result)) result = keyboard_->SetCooperativeLevel(window, cooperativeLevel);
    if (SUCCEEDED(result) && buffered) {
        DIPROPDWORD property{};
        property.diph.dwSize = sizeof(property);
        property.diph.dwHeaderSize = sizeof(property.diph);
        property.diph.dwHow = DIPH_DEVICE;
        property.dwData = 128;
        result = keyboard_->SetProperty(DIPROP_BUFFERSIZE, &property.diph);
    }
    if (FAILED(result)) close();
    return result;
}

void Keyboard::close() {
    if (keyboard_) {
        keyboard_->Unacquire();
        keyboard_->Release();
        keyboard_ = nullptr;
    }
    if (input_) {
        input_->Release();
        input_ = nullptr;
    }
}

HRESULT Keyboard::acquire() {
    return keyboard_->Acquire();
}

void Keyboard::unacquire() {
    keyboard_->Unacquire();
}

HRESULT Keyboard::readState(std::array<BYTE, 256>& keys) {
    return keyboard_->GetDeviceState(static_cast<DWORD>(keys.size()), keys.data());
}

HRESULT Keyboard::readEvents(DIDEVICEOBJECTDATA* events, DWORD& count) {
    return keyboard_->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), events, &count, 0);
}
