#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "mouse/MouseNative.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <limits>

extern "C" {
extern volatile LONG MouseNativeReady;
extern wchar_t MouseLabelX1[32];
extern wchar_t MouseLabelX2[32];
extern wchar_t MouseLabelEmpty[1];
extern const wchar_t TestNativeLabel[] = L"Native";

std::uint32_t TestMouseCapture(std::uint32_t selector);
void TestMousePriorityInit(unsigned char* flags);
bool TestMousePriorityMark(std::uint64_t selector);
bool TestMousePriorityCheck(std::uint32_t selector);
const wchar_t* TestMouseLabelHelper(std::uint32_t selector);
const wchar_t* TestMouseLabelCapture(const void* editor, std::uint32_t registerValue);
const wchar_t* TestMouseLabelRow(const void* editor, std::size_t rowOffset, std::uint32_t registerValue);

extern void* MouseCaptureOriginal;
extern void* MouseCaptureNext;
extern void* MouseCaptureDone;
extern void* MousePriorityInitOriginal;
extern void* MousePriorityInitDone;
extern void* MousePriorityMarkOriginal;
extern void* MousePriorityMarkValid;
extern void* MousePriorityMarkSkip;
extern void* MousePriorityCheckOriginal;
extern void* MousePriorityCheckValid;
extern void* MousePriorityCheckSkip;
extern void* MousePriorityOriginal;
std::uintptr_t MousePriorityDispatch(void*, std::uintptr_t, void*);
extern void* MouseLabelHelperOriginal;
extern void* MouseLabelHelperDone;
extern void* MouseLabelHelperInvalid;
extern void* MouseLabelCaptureOriginal;
extern void* MouseLabelCaptureDone;
extern void* MouseLabelRowOriginal;
extern void* MouseLabelRowDone;

void TestCaptureOriginal();
void TestCaptureLoop();
void TestCaptureExit();
void TestPriorityInitOriginal();
void TestPriorityInitDone();
void TestPriorityMarkOriginal();
void TestPriorityMarkValid();
void TestPriorityMarkSkip();
void TestPriorityCheckOriginal();
void TestPriorityCheckValid();
void TestPriorityCheckSkip();
void TestLabelHelperOriginal();
void TestLabelHelperDone();
void TestLabelHelperInvalid();
void TestLabelCaptureOriginal();
void TestLabelCaptureDone();
void TestLabelRowOriginal();
void TestLabelRowDone();
}

#define CHECK(condition) do { if (!(condition)) { \
    std::printf("Failed: %s\n", #condition); return 1; } } while (0)

namespace {
void setFixture(void*& target, void (*fixture)()) {
    target = reinterpret_cast<void*>(fixture);
}

// Simulate an entire arbitration invocation. The first invocation begins with
// the mouse integration inactive and publishes readiness while it is running.
std::uintptr_t priorityFixture(void*, std::uintptr_t activateDuringPass, void*) {
    if (activateDuringPass) InterlockedExchange(&MouseNativeReady, 1);
    if (!TestMousePriorityMark(8) || !TestMousePriorityCheck(8)) return 0;
    const bool acceptExtension = !activateDuringPass;
    for (const auto selector : {9u, 10u}) {
        if (TestMousePriorityMark(selector) != acceptExtension ||
            TestMousePriorityCheck(selector) != acceptExtension) return 0;
    }
    if (TestMousePriorityMark(11) || TestMousePriorityCheck(11)) return 0;
    return 1;
}
}

int main() {
    CHECK(!native::installMouse(nullptr));
    setFixture(MouseCaptureOriginal, TestCaptureOriginal);
    setFixture(MouseCaptureNext, TestCaptureLoop);
    setFixture(MouseCaptureDone, TestCaptureExit);
    setFixture(MousePriorityInitOriginal, TestPriorityInitOriginal);
    setFixture(MousePriorityInitDone, TestPriorityInitDone);
    setFixture(MousePriorityMarkOriginal, TestPriorityMarkOriginal);
    setFixture(MousePriorityMarkValid, TestPriorityMarkValid);
    setFixture(MousePriorityMarkSkip, TestPriorityMarkSkip);
    setFixture(MousePriorityCheckOriginal, TestPriorityCheckOriginal);
    setFixture(MousePriorityCheckValid, TestPriorityCheckValid);
    setFixture(MousePriorityCheckSkip, TestPriorityCheckSkip);
    MousePriorityOriginal = reinterpret_cast<void*>(priorityFixture);
    setFixture(MouseLabelHelperOriginal, TestLabelHelperOriginal);
    setFixture(MouseLabelHelperDone, TestLabelHelperDone);
    setFixture(MouseLabelHelperInvalid, TestLabelHelperInvalid);
    setFixture(MouseLabelCaptureOriginal, TestLabelCaptureOriginal);
    setFixture(MouseLabelCaptureDone, TestLabelCaptureDone);
    setFixture(MouseLabelRowOriginal, TestLabelRowOriginal);
    setFixture(MouseLabelRowDone, TestLabelRowDone);
    wcscpy_s(MouseLabelX1, L"Mouse X1");
    wcscpy_s(MouseLabelX2, L"Mouse X2");

    constexpr auto invalid = std::numeric_limits<std::uint32_t>::max();
    constexpr std::size_t rowOffset = 3 * 0x1c;
    std::array<std::uint32_t, (0x150 + rowOffset) / 4 + 1> editor{};
    const auto captureLabel = [&](std::uint32_t selector, std::uint32_t registerValue) {
        editor[0x138 / 4] = selector;
        return TestMouseLabelCapture(editor.data(), registerValue);
    };
    const auto rowLabel = [&](std::uint32_t selector, std::uint32_t registerValue) {
        editor[(0x150 + rowOffset) / 4] = selector;
        return TestMouseLabelRow(editor.data(), rowOffset, registerValue);
    };
    for (const bool active : {false, true}) {
        InterlockedExchange(&MouseNativeReady, active ? 1 : 0);
        const unsigned limit = active ? 11 : 9;
        for (unsigned selector = 0; selector <= 11; ++selector) {
            const auto next = selector + 1;
            CHECK(TestMouseCapture(selector) == (next | (next < limit ? 0x100 : 0x200)));
            // Calls without a captured priority pass cannot use extended slots.
            CHECK(TestMousePriorityMark(selector) == (selector < 9));
            CHECK(TestMousePriorityCheck(selector) == (!active || selector < 9));
        }
        CHECK(!TestMousePriorityMark(invalid));
        CHECK(!TestMousePriorityCheck(invalid));

        std::array<unsigned char, 16> flags{};
        TestMousePriorityInit(flags.data());
        for (unsigned i = 0; i < flags.size(); ++i)
            CHECK(flags[i] == (i < limit ? 1 : 0xaa));

        for (std::uint32_t selector = 0; selector < 9; ++selector) {
            CHECK(TestMouseLabelHelper(selector) == TestNativeLabel);
            CHECK(captureLabel(selector, 9) == TestNativeLabel);
            CHECK(rowLabel(selector, 10) == TestNativeLabel);
        }
        const wchar_t* x1 = active ? MouseLabelX1 : TestNativeLabel;
        const wchar_t* x2 = active ? MouseLabelX2 : TestNativeLabel;
        CHECK(TestMouseLabelHelper(9) == x1 && TestMouseLabelHelper(10) == x2);
        CHECK(captureLabel(9, 0) == x1 && captureLabel(10, 8) == x2);
        CHECK(rowLabel(9, 0) == x1 && rowLabel(10, 8) == x2);
        if (active) {
            for (const auto unsupported : {11u, invalid, invalid - 1}) {
                CHECK(TestMouseLabelHelper(unsupported) == nullptr);
                CHECK(captureLabel(unsupported, 9) == MouseLabelEmpty);
                CHECK(rowLabel(unsupported, 10) == MouseLabelEmpty);
            }
        }
    }
    InterlockedExchange(&MouseNativeReady, 0);
    CHECK(MousePriorityDispatch(nullptr, 1, nullptr) == 1);
    CHECK(MousePriorityDispatch(nullptr, 0, nullptr) == 1);
    CHECK(!TestMousePriorityMark(9) && !TestMousePriorityCheck(9));
    InterlockedExchange(&MouseNativeReady, 0);
    return 0;
}
