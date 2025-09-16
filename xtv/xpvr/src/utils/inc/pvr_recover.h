/*****************************************************************************
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
==========================================================================
\Implementation details:

This module described the interfaces of power failure recovery module.
===========================================================================
\File       : pvr_recover.h
\Created    : April 8, 2008 
===========================================================================

$History: 
*****************************************************************************/

#ifndef _PVR_RECOVER_H_
#define _PVR_RECOVER_H_


#include "pvr_common.h"

/*****************************************************************************
/ Constants
*****************************************************************************/

PUBFUNC XSTATUS PvrRecover_Init(_in_ XCATHANDLE pvr_cat_handle);
PUBFUNC XSTATUS PvrRecover_Start(void);


typedef struct _ProgramProps{
	XPROGRAM_ID		progId; 
	XBOOL			IsRB;
	XBOOL			Is_SaveRB;
	XBOOL			Is_SFRB;
	XULONG          startTime; 
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR	file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
#else
	XUCHAR	file_name[XFILE_NAME_MAX_LEN];
#endif

	XEVENT_STATUS    event_status ;
	XRECORD_REASON   reason;
	E_INTERNAL_REC   rec_stat;
	XDURATION        file_duration;
}ProgramProps;

typedef struct _RbFileName{
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		XUCHAR	file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
#else
		XUCHAR	file_name[XFILE_NAME_MAX_LEN];
#endif

}RbFileName;


/* Power Cut Recovery failure possible reasons */
typedef enum E_RECOVER_FAIL_REASON_ 
{
	E_RECOVER_PROCESS_FAIL  = 0,
	E_DURATION_TOO_SHORT,
	E_RECOVERY_OK
} E_RECOVER_FAIL_REASON;

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
/* DirecTV requires us to support 15 second events. After a chop & save of these events,
* it is possible (depending on cluster alignment) that an event will be less than 10 seconds. Therefore
* use a minimum duration of 5 seconds.
*/
#define PVR_MIN_FILE_DURATION (5 * MILI_PER_SEC)
#else
#define PVR_MIN_FILE_DURATION (10 * MILI_PER_SEC)
#endif

#ifdef XTVSER_FEATURE_BDL
#define PVR_MIN_BDL_FILE_DURATION (2 * MILI_PER_SEC)
#define PVR_MIN_DATA_XPUSH_FILE_DURATION (0 * MILI_PER_SEC)
#endif

#endif /* _PVR_RECOVER_H_ */
