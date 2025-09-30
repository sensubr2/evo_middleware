#ifndef _TFTP_NOTIFY_H
#define _TFTP_NOTIFY_H 1

#ifdef __cplusplus
extern "C" {
#endif


void init_progress_notification();

void check_and_notify(unsigned long byte_count);

#ifdef __cplusplus
}
#endif


#endif

