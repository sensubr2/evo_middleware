/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: xdb_common.h $    $Revision: 9 $
  VSS last change:    $Author: Ysokolov $    $Date: 7/01/04 5:22p $    $Modtime: 7/01/04 4:24p $
  
\*****************************************************************************/

#ifndef XDBINC_H
#define XDBINC_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#ifdef WIN32
#include <memory.h>
#endif

/* project include files */
#include "xtvser_common.h"
#include "xtv1_037.h"
#include "xporting.h"
#include "tdate.h"
#include "deviceman.h"
#include "mil_debug_api.h"
#include "mil_xtv_xdb_milestones.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


// Some general purpose stuff for XDB

#define XSTRING	XCHAR*
#define MAX_XUSHORT_VAL        65535
#define MAX_SEQNUM_28BIT       0x0FFFFFFF


/* message macros */
#define DEV_HANDLE		info.l[0]
#define STATE_TYPE		info.l[1]
#define DISK_POWER_ON	info.l[0]

/*Remove the rollback support for DB files if XTVSER_FEATURE_REMOVE_PREV_ENG_VER_SUPPORT is defined*/
#ifndef XTVSER_FEATURE_REMOVE_PREV_ENG_VER_SUPPORT
#define XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
#endif

#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
#define XDB_SAM_CLIENT_ID    (9)
#endif

#define PRIMARY_DEVICE_HANDLE	xdb_dev[XDB_DEVICE_PRIMARY].p_info->handle
#define BACKUP_DEVICE_HANDLE	xdb_dev[XDB_DEVICE_BACKUP].p_info->handle

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
#define ROLLBACK_DEVICE_HANDLE	xdb_dev[XDB_DEVICE_ROLLBACK].p_info->handle
#endif

#define TEMP_DEVICE_HANDLE		xdb_dev[XDB_DEVICE_TEMP].p_info->handle

#if 0

typedef struct XDATA_
{
    XUCHAR  *data;
    XUSHORT length;
} XDATA;

#define X_NOK	X_ERROR

#endif

#define X_UNINITIALIZED     XSTATUS_NOT_INITIALIZED 
#define X_FAIL				X_NOK
#define XMIN(x,y)			(((x) < (y)) ? (x) : (y))
#define XMAX(x,y)			(((x) > (y)) ? (x) : (y))
#define XABS(x)				(((x) < (0)) ? (-1*x) : (x))
#define XELEMS(a)			(sizeof(a)/sizeof(a[0]))
//#define XDB_ASSERT(a)			DBUTIL_assert((int)(a), (XCHAR *) #a, 1);
//#define XDB_ASSERT2(a,stat)	if (DBUTIL_assert((int)(a), (XCHAR *) #a, 0)) {return (stat);}

#define XMATCH(a,b)			(strcmp(a,b)==0)

#define IS_TEMPORARY_CLIENT(client)  (!(client->xdb))

#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT

#ifdef XTVSER_CONFIG_XDB_ROLLBACK_SUPP_ENG_2
#define XDB_PREVIOUS_ENGINE_VERSION 2
#elif defined  XTVSER_CONFIG_XDB_ROLLBACK_SUPP_ENG_3
#define XDB_PREVIOUS_ENGINE_VERSION 3
#else
#error Undefined XDB rollback support engine
#endif

#endif /*XDB_PREVIOUS_ENGINE_VERSION_SUPPORT*/

#define TBL_ENGINE_VERSION 4	/* current engine (file format) version */
#define XDB_UNSUPPORTED_VERSION 1

/* max size for file name in XTVFS */
#define XDB_MAX_FILE_NAME_SIZE 9
/* max size for file extension in XTVFS */
#define XDB_MAX_EXTENSION_SIZE 4

// All the include files relating to XDB and XDB internals

#include "xdb.h"

typedef XDB_TABLE		TBL;
typedef XDB_INDEX		INDEX;
typedef XDB_TABLE_INIT	TBL_INIT;
typedef XDB_INDEX_INIT	INDEX_INIT;
typedef XDB_PROP		TBL_PROP;

#include "dbpower.h"
#include "dbport.h"
#include "cache.h"
#include "tbl.h"
#include "index.h"
#include "dbutil.h"
#include "roll.h"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif
