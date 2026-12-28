#include <port/runtime.h>

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <thread>

#ifdef __XSDK__
#include <unistd.h>
#include <xsdk/kernel.h>
#include <xsdk/terminate.h>
#include <xsdk/thread.h>
#endif

namespace {

std::atomic<uint32_t> sVsyncTicks{0};

#ifdef __XSDK__
void on_terminate() {
    // Runs with the title frozen on a console thread: raw kernel calls only.
    partyboard_stop_all_rumble();
}
#endif

} // namespace

extern "C" {

void partyboard_log_line(const char *fmt, ...) {
    char line[512];
    va_list args;
    va_start(args, fmt);
    int length = vsnprintf(line, sizeof(line) - 1, fmt, args);
    va_end(args);
    if (length < 0) {
        return;
    }
    if (static_cast<size_t>(length) > sizeof(line) - 2) {
        length = static_cast<int>(sizeof(line) - 2);
    }
    line[length++] = '\n';
#ifdef __XSDK__
    (void)write(STDERR_FILENO, line, static_cast<size_t>(length));
#else
    fwrite(line, 1, static_cast<size_t>(length), stderr);
    fflush(stderr);
#endif
}

void partyboard_stop_all_rumble(void) {
#ifdef __XSDK__
    for (uint32_t i = 0; i < 4; ++i) {
        INPUT_VIBRATION vibration{0, 0};
        XamInputSetState(i, 0, &vibration);
    }
#endif
}

void partyboard_pad_vsync_tick(void) {
    sVsyncTicks.fetch_add(1, std::memory_order_relaxed);
}

void partyboard_start_watchdog(void) {
#ifdef __XSDK__
    static std::atomic<bool> started{false};
    bool expected = false;
    if (!started.compare_exchange_strong(expected, true)) {
        return;
    }
    xsdk_on_terminate(on_terminate);
    std::thread([] {
        (void)xsdk_thread_move(1);
        uint32_t last = sVsyncTicks.load(std::memory_order_relaxed);
        unsigned stale = 0;
        bool stalled = false;
        for (;;) {
            xsdk_thread_sleep(100);
            const uint32_t now = sVsyncTicks.load(std::memory_order_relaxed);
            if (now != last) {
                last = now;
                stale = 0;
                if (stalled) {
                    stalled = false;
                    partyboard_log_line("[PB] watchdog: vsync resumed");
                }
            } else if (++stale >= 20) {
                if (!stalled) {
                    stalled = true;
                    partyboard_log_line("[PB] watchdog: no vsync for 2 s, stopping rumble");
                }
                partyboard_stop_all_rumble();
            }
        }
    }).detach();
#endif
}

} // extern "C"
