#ifndef __LINUXDEF_H__
#define __LINUXDEF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <pthread.h>
#include <stdio.h>
#include <errno.h>
#include <assert.h>

/* for debugging */
extern pthread_mutex_t __out_mutex;

#define THREE_NOPS asm("nop; nop; nop;")
#ifdef FULL_DEBUG
#define DebugOut(format, args...) { pthread_mutex_lock(&__out_mutex); fprintf(stderr, "[%lu/%u]"format , pthread_self() , getpid() , ## args); pthread_mutex_unlock(&__out_mutex); }
#define DebugOut2(format, args...) { pthread_mutex_lock(&__out_mutex); fprintf(stderr, format , ## args); pthread_mutex_unlock(&__out_mutex); }
#define ErrorOut(strng) { pthread_mutex_lock(&__out_mutex); perror(strng); pthread_mutex_unlock(&__out_mutex); }
#else /* ! FULL_DEBUG */
#ifdef DEBUG
#define ErrorOut(strng) { pthread_mutex_lock(&__out_mutex); perror(strng); pthread_mutex_unlock(&__out_mutex); }
#else
#define ErrorOut(strng)
#endif /* DEBUG */
#define DebugOut(format, args...)
#define DebugOut2(format, args...)
#endif /* FULL_DEBUG */

/* Key for semaphores and message queues */
#define IPC_KEY 0x99887766

/* Name task entry point */
#define NDS_OS_MAIN_FUNCTION tTaskMain

/* Minimal priority level for verifier threads */
#define MIN_PRIORITY 0

/* Defines for ndcport.h */
#define NCHAR   char
#define NUCHAR  unsigned char
#define NUSHORT unsigned short
#define NBOOL   int
#define NHANDLE unsigned long

#ifndef USHORT
#define USHORT  unsigned short
#endif
#ifndef BYTE
#define BYTE    unsigned char
#endif

#ifndef NDS_BYTE
#define NDS_BYTE BYTE
#endif

#ifndef NDS_ULONG
#define NDS_ULONG unsigned long
#endif

#ifndef NDS_USHORT
#define NDS_USHORT unsigned short
#endif

#ifndef NDS_BOOLEAN
#define NDS_BOOLEAN NBOOL
#endif

#define NSTATUS  int
#define NERRFLAG unsigned long
#define NWFAR
#define NWEXPORT

#ifndef NDS_STATUS
#define NDS_STATUS NSTATUS
#endif

#define NDATA    unsigned char*

#ifndef STATUS_OK
#define STATUS_OK 0
#endif /* !STATUS_OK */
#ifndef STATUS_FAIL
#define STATUS_FAIL -1
#endif /* !STATUS_FAIL */

#ifdef __cplusplus
}
#endif

#endif /* __LINUXDEF_H__ */
