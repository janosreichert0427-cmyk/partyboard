#ifndef PORT_RUNTIME_H_
#define PORT_RUNTIME_H_

#ifdef __cplusplus
extern "C" {
#endif

void partyboard_log_line(const char *fmt, ...);
void partyboard_pad_vsync_tick(void);
void partyboard_stop_all_rumble(void);
void partyboard_start_watchdog(void);

#ifdef __cplusplus
}
#endif

#endif
