#include <dolphin.h>
#include <stdarg.h>
#include <stdio.h>
#include <types.h>

#include <game/dvd.h>
#include <game/object.h>
#include <port/runtime.h>

#ifdef __XSDK__
#include <xsdk/thread.h>
#endif

// Credits: Super Monkey Ball

static VIRetraceCallback sVIRetraceCallback = NULL;

#ifdef __XSDK__
// The xsdk log transport makes every formatted line expensive, and the game prints a lot of debug output.
#define PB_STUB_LOG(...) ((void)0)
#else
#define PB_STUB_LOG(...) puts(__VA_ARGS__)
#endif

void OSReport(const char *msg, ...)
{
#ifdef __XSDK__
    (void)msg;
#else
    va_list args;
    va_start(args, msg);
    vprintf(msg, args);
    fflush(stdout);
    va_end(args);
#endif
}

u32 OSGetConsoleType()
{
    return OS_CONSOLE_RETAIL1;
}

u32 OSGetSoundMode()
{
    return 2;
}

void DCFlushRange(void *addr, u32 nBytes)
{
    //puts("DCFlushRange is a stub");
}

void DCFlushRangeNoSync(void *addr, u32 nBytes)
{
    //puts("DCFlushRangeNoSync is a stub");
}

void DCInvalidateRange(void *addr, u32 nBytes)
{
    //puts("DCInvalidateRange is a stub");
}

void DCStoreRange(void *addr, u32 nBytes)
{
    //puts("DCStoreRange is a stub");
}

void DCStoreRangeNoSync(void *addr, u32 nBytes)
{
    //puts("DCStoreRangeNoSync is a stub");
}

void DEMOUpdateStats(unsigned char inc)
{
    PB_STUB_LOG("DEMOUpdateStats is a stub");
}

void DEMOPrintStats(void)
{
    PB_STUB_LOG("DEMOPrintStats is a stub");
}

// s32 DVDCancel(volatile DVDCommandBlock *block)
// {
//     puts("DVDCancel is a stub");
//     return 0;
// }

// int DVDReadAbsAsyncForBS(DVDCommandBlock* block, void* addr, s32 length, s32 offset, DVDCBCallback callback)
// {
//     puts("DVDReadAbsAsyncForBS is a stub");
//     return 0;
// }

// int DVDReadDiskID(DVDCommandBlock* block, DVDDiskID* diskID, DVDCBCallback callback)
// {
//     puts("DVDReadDiskID is a stub");
//     return 0;
// }
//
// void DVDReset()
// {
//     puts("DVDReset is a stub");
// }

BOOL EXIDeselect(s32 chan)
{
    PB_STUB_LOG("EXIDeselect is a stub");
    return FALSE;
}

BOOL EXIDma(s32 chan, void *buffer, s32 size, u32 d, EXICallback e)
{
    PB_STUB_LOG("EXIDma is a stub");
    return FALSE;
}

BOOL EXIImm(s32 chan, void *b, s32 c, u32 d, EXICallback e)
{
    PB_STUB_LOG("EXIImm is a stub");
    return FALSE;
}

BOOL EXILock(s32 chan, u32 b, EXICallback c)
{
    PB_STUB_LOG("EXILock is a stub");
    return FALSE;
}

BOOL EXISelect(s32 chan, u32 b, u32 c)
{
    PB_STUB_LOG("EXISelect is a stub");
    return FALSE;
}

BOOL EXISync(s32 chan)
{
    PB_STUB_LOG("EXISync is a stub");
    return FALSE;
}

BOOL EXIUnlock(s32 chan)
{
    PB_STUB_LOG("EXIUnlock is a stub");
    return FALSE;
}

void LCEnable()
{
    PB_STUB_LOG("LCEnable is a stub");
}

void OSClearContext(OSContext *context)
{
    PB_STUB_LOG("OSClearContext is a stub");
}

BOOL OSDisableInterrupts()
{
    PB_STUB_LOG("OSDisableInterrupts is a stub");
    return FALSE;
}

void OSDumpContext(OSContext *context)
{
    PB_STUB_LOG("OSDumpContext is a stub");
}

OSThread *OSGetCurrentThread()
{
    PB_STUB_LOG("OSGetCurrentThread is a stub");
    return 0;
}

u16 OSGetFontEncode()
{
    PB_STUB_LOG("OSGetFontEncode is a stub");
    return 0;
}

char *OSGetFontTexture(const char *string, void **image, s32 *x, s32 *y, s32 *width)
{
    PB_STUB_LOG("OSGetFontTexture is a stub");
    return 0;
}

char *OSGetFontWidth(const char *string, s32 *width)
{
    PB_STUB_LOG("OSGetFontWidth is a stub");
    return 0;
}

BOOL OSGetResetButtonState()
{
    PB_STUB_LOG("OSGetResetButtonState is a stub");
    return FALSE;
}

u32 OSGetStackPointer()
{
    PB_STUB_LOG("OSGetStackPointer is a stub");
    return 0;
}

BOOL OSInitFont(OSFontHeader *fontData)
{
    PB_STUB_LOG("OSInitFont is a stub");
    return FALSE;
}

BOOL OSLink(OSModuleInfo *newModule, void *bss)
{
    PB_STUB_LOG("OSLink is a stub");
    return TRUE;
}

void OSLoadContext(OSContext *context)
{
    PB_STUB_LOG("OSLoadContext is a stub");
}

void OSResetSystem(int reset, u32 resetCode, BOOL forceMenu)
{
    partyboard_stop_all_rumble();
    PB_STUB_LOG("OSResetSystem is a stub");
}

BOOL OSRestoreInterrupts(BOOL level)
{
    PB_STUB_LOG("OSRestoreInterrupts is a stub");
    return FALSE;
}

s32 OSResumeThread(OSThread *thread)
{
    PB_STUB_LOG("OSResumeThread is a stub");
    return 0;
}

void OSSetCurrentContext(OSContext *context)
{
    PB_STUB_LOG("OSSetCurrentContext is a stub");
}

void OSSetStringTable(void *stringTable)
{
    PB_STUB_LOG("OSSetStringTable is a stub");
}

s32 OSSuspendThread(OSThread *thread)
{
    PB_STUB_LOG("OSSuspendThread is a stub");
    return 0;
}

BOOL OSUnlink(OSModuleInfo *oldModule)
{
    PB_STUB_LOG("OSUnlink is a stub");
    return FALSE;
}

void OSWakeupThread(OSThreadQueue *queue)
{
    PB_STUB_LOG("OSWakeupThread is a stub");
}

void PPCHalt()
{
#ifdef __XSDK__
    partyboard_log_line("[PB] PPCHalt: halting title");
    partyboard_stop_all_rumble();
    for (;;) {
        xsdk_thread_sleep(1000);
    }
#else
    PB_STUB_LOG("PPCHalt is a stub");
#endif
}

void SoundChoID(int a, int b)
{
    PB_STUB_LOG("SoundChoID is a stub");
}

void SoundPan(int a, int b, int c)
{
    PB_STUB_LOG("SoundPan is a stub");
}

void SoundPitch(u16 a, int b)
{
    PB_STUB_LOG("SoundPitch is a stub");
}

void SoundRevID(int a, int b)
{
    PB_STUB_LOG("SoundRevID is a stub");
}

u32 VIGetRetraceCount()
{
#ifdef __XSDK__
    return (u32)(OSGetTime() / (OS_TIMER_CLOCK / 60));
#else
    // puts("VIGetRetraceCount is a stub");
    return 0; // TODO this might be important
#endif
}

u32 VIGetNextField()
{
    PB_STUB_LOG("VIGetNextField is a stub");
    return 0;
}

void VISetBlack(BOOL black)
{
    PB_STUB_LOG("VISetBlack is a stub");
}

void VISetNextFrameBuffer(void *fb)
{
    // puts("VISetNextFrameBuffer is a stub");
}

void VIWaitForRetrace()
{
if (sVIRetraceCallback)
{
    sVIRetraceCallback(0);
}
}

void __GXSetSUTexSize()
{
    PB_STUB_LOG("__GXSetSUTexSize is a stub");
}

u32 __OSGetDIConfig()
{
    PB_STUB_LOG("__OSGetDIConfig is a stub");
    return 0;
}

__OSInterruptHandler __OSSetInterruptHandler(__OSInterrupt interrupt, __OSInterruptHandler handler)
{
    PB_STUB_LOG("__OSSetInterruptHandler is a stub");
    return 0;
}

OSInterruptMask __OSUnmaskInterrupts(OSInterruptMask mask)
{
    PB_STUB_LOG("__OSUnmaskInterrupts is a stub");
    return 0;
}

void SISetSamplingRate(u32 msec)
{
    // Maybe we could include SI later
    PB_STUB_LOG("SISetSamplingRate is a stub");
}

VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback callback)
{
sVIRetraceCallback = callback;
    return callback;
}

void GXSetGPMetric(GXPerf0 perf0, GXPerf1 perf1)
{
    // puts("GXSetGPMetric is a stub");
}

void GXReadGPMetric(u32 *cnt0, u32 *cnt1)
{
    // puts("GXReadGPMetric is a stub");
}

void GXClearGPMetric(void)
{
    // puts("GXClearGPMetric is a stub");
}

void GXReadMemMetric(
    u32 *cp_req, u32 *tc_req, u32 *cpu_rd_req, u32 *cpu_wr_req, u32 *dsp_req, u32 *io_req, u32 *vi_req, u32 *pe_req, u32 *rf_req, u32 *fi_req)
{
    // puts("GXReadMemMetric is a stub");
}

void GXClearMemMetric(void)
{
    // puts("GXClearMemMetric is a stub");
}

void GXClearVCacheMetric(void)
{
    // puts("GXClearVCacheMetric is a stub");
}

void GXReadPixMetric(u32 *top_pixels_in, u32 *top_pixels_out, u32 *bot_pixels_in, u32 *bot_pixels_out, u32 *clr_pixels_in, u32 *copy_clks)
{
    // puts("GXReadPixMetric is a stub");
}

void GXClearPixMetric(void)
{
    // puts("GXClearPixMetric is a stub");
}

void GXSetVCacheMetric(GXVCachePerf attr)
{
    // puts("GXSetVCacheMetric is a stub");
}

void GXReadVCacheMetric(u32 *check, u32 *miss, u32 *stall)
{
    // puts("GXReadVCacheMetric is a stub");
}

#ifndef __XSDK__
void GXSetDrawSync(u16 token)
{
    // puts("GXSetDrawSync is a stub");
}
#endif

#ifndef __XSDK__
GXDrawSyncCallback GXSetDrawSyncCallback(GXDrawSyncCallback cb)
{
    PB_STUB_LOG("GXSetDrawSyncCallback is a stub");
    // TODO
    return cb;
}
#endif

void PPCSync(void)
{
    //puts("PPCSync is a stub");
}

void GXUnknownu16(const u16 x)
{
    PB_STUB_LOG("GXUnknownu16 is a stub");
}

#ifndef __XSDK__
void GXWaitDrawDone(void)
{
    // puts("GXWaitDrawDone is a stub");
}
#endif

void GXResetWriteGatherPipe(void)
{
    // puts("GXResetWriteGatherPipe is a stub");
}

// Hudson
void HuDvdErrDispInit(GXRenderModeObj *rmode, void *xfb1, void *xfb2) { }

void OSSetSoundMode(u32 mode)
{
}

s32 HuSoftResetButtonCheck(void)
{
    //puts("HuSoftResetButtonCheck is a stub");
    return 0;
}

s16 HuTHPSprCreateVol(char *path, s16 loop, s16 prio, float volume)
{
    return 0;
}

s16 HuTHPSprCreate(char *path, s16 loop, s16 prio)
{
    return 0;
}

s16 HuTHP3DCreateVol(char *path, s16 loop, float volume)
{
    return 0;
}

s16 HuTHP3DCreate(char *path, s16 loop)
{
    return 0;
}

void HuTHPStop(void)
{
}

void HuTHPClose(void)
{
}

void HuTHPRestart(void)
{
}

BOOL HuTHPEndCheck(void)
{
    return TRUE;
}

s32 HuTHPFrameGet(void)
{
    return 0;
}

s32 HuTHPTotalFrameGet(void)
{
    return 0;
}

void HuTHPSetVolume(s32 left, s32 right)
{
}
