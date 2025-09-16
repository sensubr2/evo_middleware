#ifndef _DBUTIL_H
#define _DBUTIL_H

// semaphore IDs

#define DBUTIL_DATASEM	0
#define DBUTIL_DISKSEM	1
#define DBUTIL_POWERSEM	2

//int		DBUTIL_assert(XBOOL val, XCHAR *str, XBOOL to_abort);
XSTATUS DBUTIL_Init(void);
XSTATUS DBUTIL_Term(void);
XSTATUS DBUTIL_GetSem(XUSHORT sem);
XSTATUS DBUTIL_ReleaseSem(XUSHORT sem);
#endif
