/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: xquota.h $    $Revision: 4 $
  VSS last change:    $Author: Rnimrod $    $Date: 6/03/04 7:22p $    $Modtime: 6/03/04 7:18p $
  
\*****************************************************************************/


#ifndef XQUOTA_COMMON_H
#define XQUOTA_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

#include "xtv1_037.h"
#include "xdevman_xtv.h"
#include "alarm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XQUOTA_SIZE_ILLEGAL (0xFFFFFFFF)

#define XQUOTA_ALL XQUOTA_MAX_QUOTAS

#define XQUOTA_DISK_ID_LEGACY 0xFFFE
#define XQUOTA_DISK_ID_ILLEGAL 0xFFFF

#define XQUOTA_MAX_PARTS (XQUOTA_MAX_DEVICES * XQUOTA_MAX_QUOTAS)

typedef struct _XQUOTA_ENTRY {
	XQUOTA_PART_HANDLE  handle;	/*< part handle */
	XQUOTA_ID quotaType;		/*< quota type */
	XULONG	maxSize;		/* in kilobytes */
	XULONG	usedSize;		/* size that is stored here is temporary -
							shows used size on time of disk check (currently every 30 sec).
							Can be used in the future for optimization */
	/*	warning limit should use the entry specific no., but for now uses global	*/
	XULONG	warningLimit;	/* limit size for the quota - minimum size
							required to continue recording */
	XUSHORT flags;			/* entry specific booleans */
	XULONG diskID;	/* reference to disk offset in array */
	XULONG cachedDiskFreeSize; /* used for ghost calculations */
} XQUOTA_ENTRY;

#define XQUOTA_ENTRY_FLAG_ACTIVE  0x1		/*	Is quota being used	*/
#define XQUOTA_ENTRY_FLAG_DEFAULT 0x2		/*	Is quota using remainder of space */
#define XQUOTA_ENTRY_FLAG_LEGACY  0x4		/*	A legacy quota ID was used to access this */
#define XQUOTA_ENTRY_FLAG_EXT_HDD 0x8		/*	Quota part of External Hard disk with no PVR capability(eHDD)*/




/* mapping between device handle and out diskID */
typedef struct _XQUOTA_DISK_REFERENCE
{
	XULONG diskID;	/*< self assigned */
	XDEVMAN_LOGICAL_DEVICE_HANDLE deviceHandle; 	/*< from device manager */
	XDEVMAN_LOGICAL_DEVICE_TYPE devType;		/*< from devman, so far internal or external */
	XULONG flags;
	XULONG unassigned;	/*< space that should not be assigned to quotas */
	XULONG minimum;		/*< floor size, below this, no quotas assigned */
	XULONG size;		/*< will store total size in KB */
	XULONG unusedSize; /*< space unused by any quota */
	XUSHORT entryCount;
	XQUOTA_PART_HANDLE entries[XQUOTA_MAX_QUOTAS];
} XQUOTA_DISK_REFERENCE;


/*	TODO set better disk ids.... */
#define XQUOTA_INTERNAL_DISK_ID 0
#define XQUOTA_ALL_DISKS_ID 1

#define XQUOTA_DISK_FLAG_ACTIVE 0x1		/*	Is disk active	*/
#define XQUOTA_DISK_FLAG_SINGLE 0x2		/*	Entire disk is a single quota */

typedef struct _XQUOTA_TYPE_PART {
/*	XQUOTA_ID quotaType;	implicit from the offset in the array */
	XUSHORT entryCount;
	XQUOTA_PART_HANDLE entries[XQUOTA_MAX_DEVICES];
} XQUOTA_TYPE_PART;

/*	for LEGACY support, to total certain types of data */
typedef enum _XQUOTA_STAT_TYPE {
	XQUOTA_STAT_NONE = 0,
	XQUOTA_STAT_TOTAL_SIZE,
	XQUOTA_STAT_USED_SIZE,
	XQUOTA_STAT_WARNING_LIMIT,
	XQUOTA_STAT_LAST
} XQUOTA_STAT_TYPE;

typedef struct _XQUOTA_INTERNAL_DATA {
	XQUOTA_ENTRY entries[XQUOTA_MAX_PARTS];
	XULONG totalPartsUsed;
	XULONG nextPartHandle;
	XQUOTA_DISK_REFERENCE diskRefs[XQUOTA_MAX_DEVICES];
	XQUOTA_TYPE_PART typeParts[XQUOTA_MAX_QUOTAS];
	XQUOTA_PART_HANDLE allInUse[XQUOTA_MAX_PARTS];	/* total list */

/* client handle to device manager (for disk attach/detach). */
	XDEVMAN_USER_HANDLE deviceManClient;

	XDURATION timeOffset;
	ALARM_REL alarm;
	XUSHORT flags;
} XQUOTA_INTERNAL_DATA;

extern XQUOTA_INTERNAL_DATA XquotaData;
extern XBOOL XquotaIsInitialized;
extern XBOOL XquotaIsPrepared;

#if XTVSER_FEATURE_HDD_EXTENDER

#define XQUOTA_CLIENT_NAME_MAX_SIZE 24

#define XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG 0xFFFFFFFF

#define XQUOTA_ILLEGAL_CLIENT_ID 0xFFFFFFFF

#define MAX_XQUOTA_CLIENTS 4

typedef enum _XQUOTA_MONITOR_EVENT
{
	 XQUOTA_MONITOR_EVENT_ILLEGAL = 0,
	 XQUOTA_MONITOR_EVENT_USED_SIZE_PCT,
	 XQUOTA_MONITOR_EVENT_FREE_SIZE_MIN,
	 XQUOTA_MONITOR_EVENT_LAST
}XQUOTA_MONITOR_EVENT;

#define MAX_XQUOTA_MONITOR_EVENTS XQUOTA_MONITOR_EVENT_LAST - 1

typedef struct _XQUOTA_MONITOR_EVENT_CONFIG
{
	XQUOTA_MONITOR_EVENT event;
	XULONG config;
}XQUOTA_MONITOR_EVENT_CONFIG;

typedef struct _XQUOTA_MONITOR_PART
{
	XQUOTA_PART_HANDLE partHandle;
	XUSHORT numberOfEvents;
	XQUOTA_MONITOR_EVENT_CONFIG eventConfig[MAX_XQUOTA_MONITOR_EVENTS];
}XQUOTA_MONITOR_PART;	 	

typedef void (*MonitorCallback)(XQUOTA_PART_HANDLE partHandle, XQUOTA_MONITOR_EVENT event, void* payLoad1, void* payLoad2);

typedef struct _XQUOTA_CLIENT
{
char clientName[XQUOTA_CLIENT_NAME_MAX_SIZE];
XULONG clientID;
void* clientData;
MonitorCallback callBackFunc;
XQUOTA_MONITOR_PART partsToMonitor[XQUOTA_MAX_PARTS];
}XQUOTA_CLIENT;

#endif

#endif
