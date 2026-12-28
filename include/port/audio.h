#ifndef PORT_AUDIO_H_
#define PORT_AUDIO_H_

#include <dolphin/dvd.h>
#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void partyboard_audio_lock(void);
void partyboard_audio_unlock(void);
void partyboard_audio_pre_init(void);
void partyboard_audio_start(void);
void partyboard_audio_shutdown(void);
BOOL partyboard_audio_read_async(DVDFileInfo *fileInfo, void *addr, s32 length, s32 offset, DVDCallback callback);
BOOL partyboard_audio_read_busy(const DVDFileInfo *fileInfo);
void partyboard_audio_cancel_reads(DVDFileInfo *fileInfo);
void partyboard_audio_log_stats(const char *reason);

#ifdef __cplusplus
}
#endif

#endif
