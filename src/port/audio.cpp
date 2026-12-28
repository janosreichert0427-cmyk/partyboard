#include "port/audio.h"

#include <SDL3/SDL_error.h>
#include <aurora/lib/logging.hpp>
#include <dolphin/ai.h>
#include <musyx/musyx.h>
#include <musyx/pc.h>
#include <port/settings.h>
#include <port/runtime.h>
#ifdef __XSDK__
#include <xsdk/audio.h>
#include <xsdk/thread.h>
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {

aurora::Module Log("partyboard::audio");

std::recursive_mutex sAudioMutex;

AIDCallback sDmaCallback = nullptr;
s32 sMasterVolume = 100;

bool sDeviceOpened = false;
bool sDeviceStarted = false;

std::thread sSilentThread;
std::atomic<bool> sSilentRunning{false};

#ifdef __XSDK__
bool sPcConfigured = false;
std::atomic<bool> sXAudioOpened{false};
std::atomic<bool> sXAudioRunning{false};
std::thread sXAudioThread;
// The largest queue the kernel driver takes, for the most slack against scheduling jitter.
constexpr u32 kAudioFramesAhead = 16;
#endif

struct StreamRead {
    DVDFileInfo *fileInfo;
    void *addr;
    s32 length;
    s32 offset;
    DVDCallback callback;
    u32 epoch;
};

std::mutex sReadMutex;
std::condition_variable sReadCond;
std::deque<StreamRead> sReadQueue;
std::thread sReadThread;
bool sReadStop = false;
std::unordered_map<const DVDFileInfo *, u32> sFileEpoch;
const DVDFileInfo *sInflightFile = nullptr;

std::atomic<u32> sReadsCompleted{0};
std::atomic<u32> sReadErrors{0};
std::atomic<u32> sReadCancels{0};
std::atomic<u32> sReadOverlaps{0};
#ifdef __XSDK__
std::atomic<u32> sFeederFrames{0};
std::atomic<u32> sWinFrames{0};
std::atomic<u32> sWinRenderSumUs{0};
std::atomic<u32> sWinRenderMaxUs{0};
std::atomic<u32> sWinConvertMaxUs{0};
std::atomic<u32> sWinQueueMaxUs{0};
std::atomic<u32> sWinBuildMaxUs{0};
std::atomic<u32> sWinGapMaxUs{0};
std::atomic<u32> sWinPeak{0};
std::atomic<u32> sWinVoicesMax{0};
std::atomic<u32> sWinVoicesSum{0};
std::atomic<u32> sWinFxMask{0};
std::atomic<u32> sWinLockFeederWaitMax{0};
std::atomic<u32> sWinLockFeederHoldMax{0};
std::atomic<u32> sWinLockOtherWaitMax{0};
std::atomic<u32> sWinLockOtherHoldMax{0};
std::atomic<u32> sWinLockOtherCount{0};
std::atomic<u32> sWinVoiceSumUs{0};
std::atomic<u32> sWinVoiceMaxUs{0};
std::atomic<u32> sWinAuxSumUs{0};
std::atomic<u32> sWinAuxMaxUs{0};
u32 sLastClips = 0;

thread_local int tLockDepth = 0;
thread_local u32 tLockHeldSince = 0;
thread_local bool tIsFeeder = false;

u32 now_us() {
    using namespace std::chrono;
    return static_cast<u32>(duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count());
}

void update_max(std::atomic<u32> &value, u32 sample) {
    u32 current = value.load(std::memory_order_relaxed);
    while (sample > current && !value.compare_exchange_weak(current, sample, std::memory_order_relaxed)) {
    }
}
#endif

extern "C" {
u32 partyboard_audio_now_us(void) {
    using namespace std::chrono;
    return static_cast<u32>(duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count());
}
#ifdef __XSDK__
extern volatile u32 salPCVoiceCount;
extern volatile u32 salPCEffectMask;
extern volatile u32 salPCClipSamples;
extern volatile u32 salPCVoiceUs;
extern volatile u32 salPCAuxUs;
extern volatile u32 salPCStudioUs;
#endif
}

void output_callback(s16 *output, size_t frames, u32 rate, u32 channels) {
    (void)rate;

    // 5 ms MusyX cycle
    if (sDmaCallback != nullptr) {
        sDmaCallback();
    }

    if (sMasterVolume < 100) {
        const s32 gain = sMasterVolume * 32768 / 100;
        for (size_t i = 0; i < frames * channels; ++i) {
            output[i] = static_cast<s16>((output[i] * gain) >> 15);
        }
    }
}

void silent_render_loop() {
    using namespace std::chrono;

#ifdef __XSDK__
    (void)xsdk_thread_move(1);
#endif

    const SND_PC_RENDER_INFO info = sndPCGetRenderInfo();
    const u64 cycleFrames = (info.mixRate + 199) / 200;
    std::vector<s16> buffer(cycleFrames * info.channels);
    const auto start = steady_clock::now();
    u64 rendered = 0;

    while (sSilentRunning.load(std::memory_order_relaxed)) {
        const u64 elapsedUs = duration_cast<microseconds>(steady_clock::now() - start).count();
        const u64 due = elapsedUs * info.mixRate / 1000000;
        // don't try to catch up on more than a second
        if (due > rendered + info.mixRate) {
            rendered = due - info.mixRate;
        }
        while (rendered < due) {
            const u64 frames = std::min(cycleFrames, due - rendered);
            sndPCRender(buffer.data(), frames);
            rendered += frames;
        }
        std::this_thread::sleep_for(milliseconds(5));
    }
}

#ifdef __XSDK__
void xaudio_feeder_loop() {
    // Hardware thread 1 is kept for the feeder alone; the main thread, renderer and I/O workers live on the other cores.
    (void)xsdk_thread_move(1);
    tIsFeeder = true;

    alignas(32) s16 pcm[XSDK_AUDIO_FRAME_SAMPLES * XSDK_AUDIO_CHANNELS];
    constexpr float scale = 1.0f / 32768.0f;
    u32 lastQueuedUs = now_us();

    while (sXAudioRunning.load(std::memory_order_relaxed)) {
        float *frame = nullptr;
        const NTSTATUS status = xsdk_audio_next_frame(100, &frame);
        if (status == STATUS_IO_TIMEOUT) {
            continue;
        }
        if (!NT_SUCCESS(status)) {
            break;
        }

        const u32 beganUs = now_us();
        const bool rendered = sndPCRender(pcm, XSDK_AUDIO_FRAME_SAMPLES);
        const u32 renderedUs = now_us();
        const u32 voices = salPCVoiceCount;
        const u32 fxMask = salPCEffectMask;
        const u32 voiceUs = salPCVoiceUs;
        const u32 auxUs = salPCAuxUs;
        u32 peak = 0;
        if (rendered) {
            for (u32 ch = 0; ch < XSDK_AUDIO_CHANNELS; ++ch) {
                float *out = frame + ch * XSDK_AUDIO_FRAME_SAMPLES;
                for (u32 i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; ++i) {
                    const s16 sample = pcm[i * XSDK_AUDIO_CHANNELS + ch];
                    out[i] = static_cast<float>(sample) * scale;
                    const u32 magnitude = sample < 0 ? static_cast<u32>(-static_cast<s32>(sample)) : static_cast<u32>(sample);
                    if (magnitude > peak) {
                        peak = magnitude;
                    }
                }
            }
        } else {
            for (u32 i = 0; i < XSDK_AUDIO_FRAME_FLOATS; ++i) {
                frame[i] = 0.0f;
            }
        }
        const u32 convertedUs = now_us();
        xsdk_audio_queue_frame();
        const u32 doneUs = now_us();

        const u32 renderUs = renderedUs - beganUs;
        const u32 convertUs = convertedUs - renderedUs;
        const u32 queueUs = doneUs - convertedUs;
        const u32 buildUs = doneUs - beganUs;
        const u32 gapUs = doneUs - lastQueuedUs;
        lastQueuedUs = doneUs;

        sFeederFrames.fetch_add(1, std::memory_order_relaxed);
        sWinFrames.fetch_add(1, std::memory_order_relaxed);
        sWinRenderSumUs.fetch_add(renderUs, std::memory_order_relaxed);
        update_max(sWinRenderMaxUs, renderUs);
        update_max(sWinConvertMaxUs, convertUs);
        update_max(sWinQueueMaxUs, queueUs);
        update_max(sWinBuildMaxUs, buildUs);
        update_max(sWinGapMaxUs, gapUs);
        update_max(sWinPeak, peak);
        if (voices > 0) {
            update_max(sWinVoicesMax, voices);
            sWinVoicesSum.fetch_add(voices, std::memory_order_relaxed);
        }
        if (fxMask != 0) {
            sWinFxMask.fetch_or(fxMask, std::memory_order_relaxed);
        }
        sWinVoiceSumUs.fetch_add(voiceUs, std::memory_order_relaxed);
        update_max(sWinVoiceMaxUs, voiceUs);
        sWinAuxSumUs.fetch_add(auxUs, std::memory_order_relaxed);
        update_max(sWinAuxMaxUs, auxUs);
    }
}
#endif

void stream_read_loop() {
#ifdef __XSDK__
    // Blocking USB reads must never share core 0 with the audio feeder.
    (void)xsdk_thread_move(5);
#endif

    std::unique_lock lock(sReadMutex);
    while (true) {
        sReadCond.wait(lock, [] { return sReadStop || !sReadQueue.empty(); });
        if (sReadStop) {
            break;
        }
        const StreamRead request = sReadQueue.front();
        sReadQueue.pop_front();
        sInflightFile = request.fileInfo;
        lock.unlock();

        // Priority 0: stream refills jump ahead of bulk level/REL reads on the DVD worker.
        const s32 result = DVDReadPrio(request.fileInfo, request.addr, request.length, request.offset, 0);
        {
            std::lock_guard audioLock(sAudioMutex);
            bool stale;
            {
                std::lock_guard readLock(sReadMutex);
                const auto it = sFileEpoch.find(request.fileInfo);
                stale = it != sFileEpoch.end() && it->second != request.epoch;
            }
            if (result >= 0) {
                sReadsCompleted.fetch_add(1, std::memory_order_relaxed);
            } else {
                sReadErrors.fetch_add(1, std::memory_order_relaxed);
            }
            if (!stale && request.callback != nullptr) {
                request.callback(result, request.fileInfo);
            }
        }

        lock.lock();
        if (sInflightFile == request.fileInfo) {
            sInflightFile = nullptr;
        }
    }
}

}

extern "C" {

void partyboard_audio_lock(void) {
#ifdef __XSDK__
    const u32 beforeUs = now_us();
    sAudioMutex.lock();
    if (tLockDepth++ == 0) {
        tLockHeldSince = now_us();
        const u32 waitedUs = tLockHeldSince - beforeUs;
        if (tIsFeeder) {
            update_max(sWinLockFeederWaitMax, waitedUs);
        } else {
            update_max(sWinLockOtherWaitMax, waitedUs);
            sWinLockOtherCount.fetch_add(1, std::memory_order_relaxed);
        }
    }
#else
    sAudioMutex.lock();
#endif
}

void partyboard_audio_unlock(void) {
#ifdef __XSDK__
    if (tLockDepth > 0) {
        if (--tLockDepth == 0) {
            const u32 heldUs = now_us() - tLockHeldSince;
            if (tIsFeeder) {
                update_max(sWinLockFeederHoldMax, heldUs);
            } else {
                update_max(sWinLockOtherHoldMax, heldUs);
            }
        }
    }
#endif
    sAudioMutex.unlock();
}

void partyboard_audio_pre_init(void) {
    sMasterVolume = std::clamp(partyboard::getSettings().audio.masterVolume.getValue(), 0, 100);
    sndPCSetSynchronization(partyboard_audio_lock, partyboard_audio_unlock);

#ifdef __XSDK__
    const SND_PC_CONFIG config{XSDK_AUDIO_RATE_HZ, XSDK_AUDIO_CHANNELS};
    sPcConfigured = sndPCConfigure(&config);
    if (sPcConfigured) {
        Log.info("Audio output: {} Hz, {} channels", config.mixRate, config.channels);
    } else {
        Log.warn("Unable to configure MusyX audio output, sound will be muted");
    }
#else
    SND_PC_CONFIG obtained{};
    sDeviceOpened = sndPCOpenAudio(nullptr, &obtained);
    if (sDeviceOpened) {
        Log.info("Audio output: {} Hz, {} channels", obtained.mixRate, obtained.channels);
    } else {
        Log.warn("Unable to open an audio device, sound will be muted: {}", SDL_GetError());
    }
#endif
}

void partyboard_audio_start(void) {
    sndPCSetOutputCallback(output_callback);

    {
        std::lock_guard lock(sReadMutex);
        sReadStop = false;
    }
    sReadThread = std::thread(stream_read_loop);

#ifdef __XSDK__
    if (sPcConfigured) {
        const NTSTATUS status = xsdk_audio_open(kAudioFramesAhead);
        if (NT_SUCCESS(status)) {
            sXAudioOpened.store(true, std::memory_order_relaxed);
            sXAudioRunning.store(true, std::memory_order_relaxed);
            sXAudioThread = std::thread(xaudio_feeder_loop);
            return;
        }
        Log.warn("Unable to open xsdk audio output (0x{:08X}), sound will be muted",
                 static_cast<unsigned>(status));
    }
#else
    if (sDeviceOpened) {
        sDeviceStarted = sndPCStartAudio();
        if (sDeviceStarted) {
            return;
        }
        Log.warn("Unable to start audio playback, sound will be muted: {}", SDL_GetError());
    }
#endif
    sSilentRunning.store(true);
    sSilentThread = std::thread(silent_render_loop);
}

void partyboard_audio_shutdown(void) {
    // stop rendering first
#ifdef __XSDK__
    if (sXAudioOpened.load(std::memory_order_relaxed)) {
        partyboard_audio_log_stats("shutdown");
        sXAudioOpened.store(false, std::memory_order_relaxed);
        sXAudioRunning.store(false, std::memory_order_relaxed);
        xsdk_audio_close();
        if (sXAudioThread.joinable()) {
            sXAudioThread.join();
        }
    }
#else
    if (sDeviceOpened) {
        sndPCStopAudio();
        sDeviceOpened = sDeviceStarted = false;
    }
#endif
    if (sSilentThread.joinable()) {
        sSilentRunning.store(false);
        sSilentThread.join();
    }
    if (sReadThread.joinable()) {
        {
            std::lock_guard lock(sReadMutex);
            sReadStop = true;
            sReadQueue.clear();
        }
        sReadCond.notify_one();
        sReadThread.join();
    }
}

void partyboard_audio_log_stats(const char *reason) {
    XsdkAudioStats stats{};
#ifdef __XSDK__
    if (sXAudioOpened.load(std::memory_order_relaxed)) {
        xsdk_audio_stats(&stats);
    }
    const u32 frames = sWinFrames.exchange(0, std::memory_order_relaxed);
    const u32 renderSumUs = sWinRenderSumUs.exchange(0, std::memory_order_relaxed);
    const u32 renderMaxUs = sWinRenderMaxUs.exchange(0, std::memory_order_relaxed);
    const u32 convertMaxUs = sWinConvertMaxUs.exchange(0, std::memory_order_relaxed);
    const u32 queueMaxUs = sWinQueueMaxUs.exchange(0, std::memory_order_relaxed);
    const u32 buildMaxUs = sWinBuildMaxUs.exchange(0, std::memory_order_relaxed);
    const u32 gapMaxUs = sWinGapMaxUs.exchange(0, std::memory_order_relaxed);
    const u32 peak = sWinPeak.exchange(0, std::memory_order_relaxed);
    const u32 voicesMax = sWinVoicesMax.exchange(0, std::memory_order_relaxed);
    const u32 voicesSum = sWinVoicesSum.exchange(0, std::memory_order_relaxed);
    const u32 fxMask = sWinFxMask.exchange(0, std::memory_order_relaxed);
    const u32 feederWait = sWinLockFeederWaitMax.exchange(0, std::memory_order_relaxed);
    const u32 feederHold = sWinLockFeederHoldMax.exchange(0, std::memory_order_relaxed);
    const u32 otherWait = sWinLockOtherWaitMax.exchange(0, std::memory_order_relaxed);
    const u32 otherHold = sWinLockOtherHoldMax.exchange(0, std::memory_order_relaxed);
    const u32 otherCount = sWinLockOtherCount.exchange(0, std::memory_order_relaxed);
    const u32 voiceSumUs = sWinVoiceSumUs.exchange(0, std::memory_order_relaxed);
    const u32 voiceMaxUs = sWinVoiceMaxUs.exchange(0, std::memory_order_relaxed);
    const u32 auxSumUs = sWinAuxSumUs.exchange(0, std::memory_order_relaxed);
    const u32 auxMaxUs = sWinAuxMaxUs.exchange(0, std::memory_order_relaxed);
    const u32 clipsNow = static_cast<u32>(salPCClipSamples);
    const u32 clips = clipsNow - sLastClips;
    sLastClips = clipsNow;
    partyboard_log_line(
        "[PB] audio: %s played=%u silent=%u fewest_queued=%u longest_wait_us=%u frames=%u win_frames=%u "
        "render_avg_us=%u render_max_us=%u voice_avg_us=%u voice_max_us=%u aux_avg_us=%u aux_max_us=%u "
        "convert_max_us=%u queue_max_us=%u build_max_us=%u gap_max_us=%u "
        "peak=%u clips=%u voices_max=%u voices_avg=%u fx=%u feeder_lock_wait_us=%u feeder_lock_hold_us=%u "
        "other_lock_wait_us=%u other_lock_hold_us=%u other_locks=%u reads=%u errors=%u cancels=%u overlaps=%u",
        reason != nullptr ? reason : "", stats.played, stats.silent, stats.fewest_queued, stats.longest_wait_us,
        sFeederFrames.load(std::memory_order_relaxed), frames, frames ? renderSumUs / frames : 0u, renderMaxUs,
        frames ? voiceSumUs / frames : 0u, voiceMaxUs, frames ? auxSumUs / frames : 0u, auxMaxUs,
        convertMaxUs, queueMaxUs, buildMaxUs, gapMaxUs, peak, clips, voicesMax, frames ? voicesSum / frames : 0u,
        fxMask, feederWait, feederHold, otherWait, otherHold, otherCount,
        sReadsCompleted.load(std::memory_order_relaxed), sReadErrors.load(std::memory_order_relaxed),
        sReadCancels.load(std::memory_order_relaxed), sReadOverlaps.load(std::memory_order_relaxed));
#else
    partyboard_log_line(
        "[PB] audio: %s played=%u silent=%u fewest_queued=%u longest_wait_us=%u reads=%u errors=%u cancels=%u overlaps=%u",
        reason != nullptr ? reason : "", stats.played, stats.silent, stats.fewest_queued, stats.longest_wait_us,
        sReadsCompleted.load(std::memory_order_relaxed), sReadErrors.load(std::memory_order_relaxed),
        sReadCancels.load(std::memory_order_relaxed), sReadOverlaps.load(std::memory_order_relaxed));
#endif
}

BOOL partyboard_audio_read_async(DVDFileInfo *fileInfo, void *addr, s32 length, s32 offset, DVDCallback callback) {
    // DVDGetCommandBlockStatus
    fileInfo->cb.state = DVD_STATE_BUSY;
    {
        std::lock_guard lock(sReadMutex);
        bool overlap = sInflightFile == fileInfo;
        if (!overlap) {
            for (const StreamRead &queued : sReadQueue) {
                if (queued.fileInfo == fileInfo) {
                    overlap = true;
                    break;
                }
            }
        }
        if (overlap) {
            sReadOverlaps.fetch_add(1, std::memory_order_relaxed);
            const u32 epoch = ++sFileEpoch[fileInfo];
            const size_t before = sReadQueue.size();
            sReadQueue.erase(std::remove_if(sReadQueue.begin(), sReadQueue.end(),
                                [fileInfo](const StreamRead &queued) { return queued.fileInfo == fileInfo; }),
                sReadQueue.end());
            sReadCancels.fetch_add(static_cast<u32>(before - sReadQueue.size()), std::memory_order_relaxed);
            sReadQueue.push_back({fileInfo, addr, length, offset, callback, epoch});
        } else {
            sReadQueue.push_back({fileInfo, addr, length, offset, callback, sFileEpoch[fileInfo]});
        }
    }
    sReadCond.notify_one();
    return TRUE;
}

BOOL partyboard_audio_read_busy(const DVDFileInfo *fileInfo) {
    std::lock_guard lock(sReadMutex);
    if (sInflightFile == fileInfo) {
        return TRUE;
    }
    for (const StreamRead &queued : sReadQueue) {
        if (queued.fileInfo == fileInfo) {
            return TRUE;
        }
    }
    return FALSE;
}

void partyboard_audio_cancel_reads(DVDFileInfo *fileInfo) {
    std::lock_guard lock(sReadMutex);
    ++sFileEpoch[fileInfo];
    const size_t before = sReadQueue.size();
    sReadQueue.erase(std::remove_if(sReadQueue.begin(), sReadQueue.end(),
                        [fileInfo](const StreamRead &queued) { return queued.fileInfo == fileInfo; }),
        sReadQueue.end());
    sReadCancels.fetch_add(static_cast<u32>(before - sReadQueue.size()), std::memory_order_relaxed);
}

void AIInit(u8 *stack) { (void)stack; }

AIDCallback AIRegisterDMACallback(AIDCallback callback) {
    std::lock_guard lock(sAudioMutex);
    const AIDCallback old = sDmaCallback;
    sDmaCallback = callback;
    return old;
}

void AISetStreamPlayState(u32 state) { (void)state; }
void AISetStreamVolLeft(u8 vol) { (void)vol; }
void AISetStreamVolRight(u8 vol) { (void)vol; }

}
