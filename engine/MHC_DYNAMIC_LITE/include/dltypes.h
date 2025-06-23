/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dynamic Lite Types                                  *
*  File Name           :  dltypes.h                                           *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Parsing of Ads               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: pranayj         $$Date:                       *
*                                                                             *
******************************************************************************/

#ifndef _DL_TYPES_H
#define _DL_TYPES_H

/* Common Includes */
#include <stdio.h>
#include "type.h"
#include "apitype.h"

typedef USHORT DL_STATUS;

#define DL_OK       (0)
#define DL_ERROR    (0xFFFF)
#define DL_ILLEGAL_PARAMETER    (0xFFFA)
#define DL_STATUS_CONTINUE      (0xFFFD)
#define DL_STATUS_NOT_HANDLED   (0xFFFC)

#define _in_
#define _out_
#define _in_out_

#define DL_INVALID_ZONE_ID (0xFFFF)
#define DL_INVALID_MODULE_HANDLE (0)
#define DL_MAX_FILENAME_LENGTH  (255)
#define DL_MAX_TEXT_LENGTH      (255)
#define DL_INVALID_TIMER_ID     (0xFFFFFFFF)
#define DL_INVALID_TIME         (-1)
#define DL_MAX_SECONDS_PER_DAY  (24L * 60L * 60L)
#define DL_SECONDS_PER_MINUTE   (60L)
#define DL_MAX_LINKAGE_LENGTH   (256)
#define DL_MAX_APP_CLIENT (2)

/*----------------------- Structures --------------------------*/
typedef struct _DL_TIME_STAMP
{
    USHORT start_time; /* Time from which campaign is applicable - Minutes since Midnight (GMT) */
    USHORT end_time; /* Time till which campaign is applicable - Minutes since Midnight (GMT) */
}DL_TIME_STAMP;

typedef struct _DL_LOCATOR_CACHE_DATA
{
    ULONG cache_type;
    ULONG cache_index;
} DL_LOCATOR_CACHE_DATA;

typedef struct _DL_EVENT_REF
{
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} DL_EVENT_REF;

typedef struct _DL_SERVICE_REF
{
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
}DL_SERVICE_REF;

typedef struct _DL_LOCATOR
{
    ULONG loc_type;
    union
    {
        DL_SERVICE_REF srv_ref;
        DL_EVENT_REF evt_ref;
        ULONG xtv_prog_id;
    }loc;

    union
    {
        DL_LOCATOR_CACHE_DATA cache_info;
        DL_EVENT_REF ts_evt_ref;
    } extra_info;
} DL_LOCATOR;

typedef enum _DL_ACQUISITION_MEDIUM
{
    DL_MEDIUM_MHC,
    DL_MEDIUM_IP
}DL_ACQUISITION_MEDIUM;

typedef DL_STATUS (*DL_TIMER_CALLBACK)(TAG user_data);

#endif

