/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Type definitions common for all the Media Streamer
 
  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/


#ifndef MS_TYPES_H
#define MS_TYPES_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms.h"
#define VIRTUAL
#define PROTECTED


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef XULONG          ITEM_ID;
typedef XULONG          MS_FILTER_ID;
typedef XI64                    MS_PACKET_NUMBER;

#define MS_PATH_SEPARATOR '\\'
#define MS_HANDLE_INVALID      (MS_HANDLE)-1
#define MS_SESSION_HANDLE_INVALID  MS_HANDLE_INVALID
#define ITEM_HANDLE_INVALID    MS_HANDLE_INVALID
#define MS_MONITOR_HANDLE_INVALID  MS_HANDLE_INVALID

typedef XSHORT MS_SEMAPHORE_ID;

#define MS_DEFAULT_SPEED      1000  /* speed of "regular" live viewing */
/* The maximum PMT size we can handle */
#define MAX_PMT_SIZE    1024         

/* the maximum size allowed for record/playback file name */
#define MS_MAX_FILE_NAME 100

/* the maximum network tranport unit */
#define MTU 1504

#define DEVICE_NAME_PREFIX    "/dev/nds"

/* TBD: disk sector size might vary between storage devices, hence might be configurable */
#define DISK_SECTOR_SIZE      512
/* TBD: Average number of bytes per second */
#define BYTES_PER_SECOND      80000
#define NOTICE_TIME_IN_BYTES    BYTES_PER_SECOND/100  /* want 10ms notice */

#define MPEG_PACKET_SIZE      188

#define MAX_NETWORK_SOURCES 5 /* max net sources to be remuxed per item */

/* Continues the MS_STATUS enumeration for internal statuses */
typedef enum _MS_STATUS_INTERNAL
{
    MS_STATUS_BOF = MS_STATUS_LAST + 1,
    MS_STATUS_EOF,
    MS_STATUS_MDI_INFO_MISSING,    
    MS_STATUS_INTERNAL_LAST

} MS_STATUS_INTERNAL;


typedef struct _ITEM ITEM;
typedef struct _MS_DEST_PULL MS_DEST_PULL;
typedef struct _MS_SRC_PULL MS_SRC_PULL;
typedef struct _MS_SRC_PUSH MS_SRC_PUSH;
typedef struct _MS_DEST_PUSH MS_DEST_PUSH;


typedef enum _MS_XCON_TYPE_INTERNAL
{
    MS_XCON_TYPE_INTERNAL_INVALID = MS_XCON_TYPE_LAST + 1,
    MS_XCON_TYPE_INTERNAL_LOCAL_PLAYBACK_W_PACER,
    MS_XCON_TYPE_INTERNAL_LOCAL_PLAYBACK_TEST_2,
    MS_XCON_TYPE_INTERNAL_LOCAL_PLAYBACK_SIMPLE,
    MS_XCON_TYPE_INTERNAL_LOCAL_RECORD_TEST,
    MS_XCON_TYPE_INTERNAL_LAST    
} MS_XCON_TYPE_INTERNAL;


/* The various modes in which the trick play operates */
typedef enum _PLAYBACK_MODE
{
    E_PB_MODE_INVALID = 0,
    E_PB_MODE_SMOOTH,
    E_PB_MODE_I_FRAMES_FORWARD,
    E_PB_MODE_I_FRAMES_REVERSE,
    E_PB_MODE_REVERSE_GOPS,
    E_PB_MODE_DSFF,
    E_PB_MODE_LAST
} PLAYBACK_MODE;

#endif /* MS_TYPES_H */



