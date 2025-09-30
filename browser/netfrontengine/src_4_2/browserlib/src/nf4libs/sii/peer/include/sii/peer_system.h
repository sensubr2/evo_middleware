/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_PEER_SYSTEM_H
#define SII_PEER_SYSTEM_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

/* tick */
sii_int sii_peer_tick_get_tick_count(void);

/* datetime */
sii_int sii_peer_datetime_get_current_datetime(sii_int *out_year, sii_int *out_mon, sii_int *out_mday, sii_int *out_hour, sii_int *out_min, sii_int *out_sec, sii_int *out_msec);
sii_int sii_peer_datetime_get_tzoffset(void);

/* memory */
#ifdef SII_CONFIG_DEBUG
typedef sii_bool (*sii_memory_debug_callback_proc)(sii_int in_size);
void sii_peer_memory_debug_set_intentional_fail_proc(sii_memory_debug_callback_proc in_proc);
void *sii_peer_memory_debug_alloc(sii_opaque in_context, sii_int in_size, char *in_filename, int in_lineno);
void *sii_peer_memory_debug_realloc(sii_opaque in_context, void *in_p, sii_int in_size, char *in_filename, int in_lineno);
void sii_peer_memory_debug_free(sii_opaque in_context, void *in_p, char *in_filename, int in_lineno);
#endif
void *sii_peer_memory_alloc(sii_opaque in_context, sii_int in_size);
void *sii_peer_memory_realloc(sii_opaque in_context, void *in_p, sii_int in_size);
void sii_peer_memory_free(sii_opaque in_context, void *in_p);

/* file */
typedef sii_opaque FPeerFile;

sii_int FPeerFile_Open(sii_byte *in_fname, sii_int in_fname_len, sii_int in_flag, FPeerFile *out_self);
void FPeerFile_Close(FPeerFile self);
sii_int FPeerFile_Read(FPeerFile self, sii_byte *out_buf, sii_int in_len, sii_int *out_read);
sii_int FPeerFile_Write(FPeerFile self, sii_byte *in_buf, sii_int in_len, sii_int *out_written);
sii_int FPeerFile_Seek(FPeerFile self, sii_int in_offset_from_origin, sii_int in_origin, sii_int *out_current_offset);
sii_int FPeerFile_Unlink(sii_byte *in_fname, sii_int in_fname_len);
sii_int FPeerFile_GetMIMEType(sii_byte *in_fname, sii_int in_fname_len, sii_char *out_mime_type, sii_int *out_mime_type_len);

/* timer */
typedef sii_opaque FPeerTimer;

typedef void (*FPeerTimer_TimeoutProc)(sii_opaque in_userdata);
void FPeerTimer_KillTimer(FPeerTimer self);
sii_bool FPeerTimer_SetTimer(sii_int in_interval, FPeerTimer_TimeoutProc in_proc, sii_opaque in_userdata, FPeerTimer *out_peer_timer);

/* Pseudo-random number sequence generator */
sii_bool sii_peer_random_get_bytes(sii_word in_len, sii_byte *out_random);

SII_END_C_LINKAGE

#endif /* SII_PEER_SYSTEM_H*/
