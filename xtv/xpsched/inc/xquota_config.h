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


#ifndef XQUOTA_CONFIG_H
#define XQUOTA_CONFIG_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xinfo.h"
#include "x37_psched.h"
#include "xsetup.h"
#include "xutil_disk.h"
#include "xquota_common.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _XQUOTA_SETUP_SIZE_TYPE {
	XQUOTA_SETUP_SIZE_NONE = 0,
	XQUOTA_SETUP_SIZE_PCT,			/*< The size is a pct of the disk space */
	XQUOTA_SETUP_SIZE_KB,			/*< The size is absolute in KB */
	XQUOTA_SETUP_SIZE_SEC,			/*< The size is in seconds of recording time */
	XQUOTA_SETUP_SIZE_REMAIN,		/*< The allocation should be all remainin space */
	XQUOTA_SETUP_SIZE_LAST
} XQUOTA_SETUP_SIZE_TYPE;

#define XQUOTA_USE_ALL_REMAINING_SPACE 0xFFFFFFFF

/* project setup structures */
/* All sizes in KB, PCTs in whole pcts.  */
typedef struct _XQUOTA_SETUP_QUOTA {
	XQUOTA_ID id;			/*< quota type - NETWORK/USER */
	XQUOTA_SETUP_SIZE_TYPE sizeType;	/*< defines how next parameter is used */
	XULONG size;	/*< size to be allocated to quota. Type defines it */
} XQUOTA_SETUP_QUOTA;


struct _XQUOTA_SETUP_DEV;
typedef struct _XQUOTA_SETUP_DEV XQUOTA_SETUP_DEV;

typedef XSTATUS (*XQUOTA_SetDiskQuotas_CB)(XQUOTA_DISK_REFERENCE *diskRef, XQUOTA_SETUP_DEV *config);

struct _XQUOTA_SETUP_DEV {
	XDEVMAN_LOGICAL_DEVICE_TYPE devType;	/*< device type - INTERNAL DISK, EXTERNAL DISK, ??DISK ON KEY?? */
	XULONG minSize;				/*< can't assign below this size (>=). May be cascading.... zero for no limit */
	XULONG maxSize;				/*< can't assign above this size (<). May be cascading.... zero for no limit */
	XULONG unassigned;			/*< leave this amount unused */
	XULONG quotaCount;			/*< number of quotas defined */
	XQUOTA_SetDiskQuotas_CB cb;
	XQUOTA_SETUP_QUOTA quotas[XQUOTA_MAX_QUOTAS]; /*< the quota setup structures */
};


#endif /* XQUOTA_CONFIG_H */
