#ifndef __LINUXDEF_H__
#define __LINUXDEF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <pthread.h>
#include <stdio.h>
#include <errno.h>
#include <assert.h>

#ifndef OVERRIDE_MAX_USER_PRIORITY
#define MAX_USER_PRIORITY	20
#endif

#define NDS_OS_PRIORITY_LEVEL_0			(MAX_USER_PRIORITY)
#define NDS_OS_PRIORITY_LEVEL_1			(MAX_USER_PRIORITY)
#define NDS_OS_PRIORITY_LEVEL_2			(MAX_USER_PRIORITY - 1)
#define NDS_OS_PRIORITY_LEVEL_3			(MAX_USER_PRIORITY - 2)
#define NDS_OS_PRIORITY_LEVEL_4			(MAX_USER_PRIORITY - 3)
#define NDS_OS_PRIORITY_LEVEL_5			(MAX_USER_PRIORITY - 4)
#define NDS_OS_PRIORITY_LEVEL_6			(MAX_USER_PRIORITY - 5)
#define NDS_OS_PRIORITY_LEVEL_7			(MAX_USER_PRIORITY - 6)
#define NDS_OS_PRIORITY_LEVEL_8			(MAX_USER_PRIORITY - 7)
#define NDS_OS_PRIORITY_LEVEL_9			(MAX_USER_PRIORITY - 8)
#define NDS_OS_PRIORITY_LEVEL_10		(MAX_USER_PRIORITY - 9)
#define NDS_OS_PRIORITY_LEVEL_11		(MAX_USER_PRIORITY - 10)
#define NDS_OS_PRIORITY_LEVEL_12		(MAX_USER_PRIORITY - 11)
#define NDS_OS_PRIORITY_LEVEL_13		(MAX_USER_PRIORITY - 12)
#define NDS_OS_PRIORITY_LEVEL_14		(MAX_USER_PRIORITY - 13)
#define NDS_OS_PRIORITY_LEVEL_15		(MAX_USER_PRIORITY - 14)
#define NDS_OS_PRIORITY_LEVEL_16		(MAX_USER_PRIORITY - 15)
#define NDS_OS_PRIORITY_LEVEL_17		(MAX_USER_PRIORITY - 16)
#define NDS_OS_PRIORITY_LEVEL_18		(MAX_USER_PRIORITY - 17)
#define NDS_OS_PRIORITY_LEVEL_19		(MAX_USER_PRIORITY - 18)
#define NDS_OS_PRIORITY_LEVEL_20		(MAX_USER_PRIORITY - 19)

/* for debugging */
extern pthread_mutex_t __out_mutex;

#define THREE_NOPS asm("nop; nop; nop;")
#ifdef DEBUG
#define DebugOut(format, args...) { pthread_mutex_lock(&__out_mutex); fprintf(stderr, "[%lu/%u]"format , pthread_self() , getpid() , ## args); pthread_mutex_unlock(&__out_mutex); }
#define DebugOut2(format, args...) { pthread_mutex_lock(&__out_mutex); fprintf(stderr, format , ## args); pthread_mutex_unlock(&__out_mutex); }
#define ErrorOut(strng) { pthread_mutex_lock(&__out_mutex); perror(strng); pthread_mutex_unlock(&__out_mutex); }
#else /* ! DEBUG */
#define DebugOut(format, args...)
#define DebugOut2(format, args...)
#define ErrorOut(strng)
#endif /* DEBUG */

/* Key for semaphores and message queues */
#define IPC_KEY 0x99887766

/* Name task entry point */
/*#define NDS_OS_MAIN_FUNCTION tTaskMain*/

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
