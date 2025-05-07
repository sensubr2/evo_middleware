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
*  Project Name        :  MHC SDLM CLIENT                                      *
*  Task/Module Name    :  SDLM Types                                  *
*  File Name           :  sdlmtypes.h                                           *
*  Author              :  SHIV KEDIA                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with software and application downloads               *
*                      :                                                      *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _SDLM_TYPES_H
#define _SDLM_TYPES_H

/* Common Includes */
#include <stdio.h>
#include "type.h"
#include "apitype.h"

typedef USHORT SDLM_STATUS;

#define SDLM_OK       (0)
#define SDLM_ERROR    (0xFFFF)
#define SDLM_ILLEGAL_PARAMETER    (0xFFFA)
#define SDLM_STATUS_CONTINUE      (0xFFFD)
#define SDLM_STATUS_NOT_HANDLED   (0xFFFC)

#define _in_
#define _out_
#define _in_out_

#define SDLM_INVALID_ZONE_ID (0xFFFF)
#define SDLM_INVALID_MODULE_HANDLE (0)
#define SDLM_MAX_FILENAME_LENGTH  (255)
#define SDLM_MAX_TEXT_LENGTH      (255)
#define SDLM_INVALID_TIMER_ID     (0xFFFFFFFF)
#define SDLM_INVALID_TIME         (-1)
#define SDLM_MAX_SECONDS_PER_DAY  (24L * 60L * 60L)
#define SDLM_SECONDS_PER_MINUTE   (60L)
#define SDLM_MAX_LINKAGE_LENGTH   (256)
#define SDLM_MAX_APP_CLIENT (2)

/*----------------------- Structures --------------------------*/
typedef struct _SDLM_TIME_STAMP
{
    USHORT start_time; /* Time from which campaign is applicable - Minutes since Midnight (GMT) */
    USHORT end_time; /* Time till which campaign is applicable - Minutes since Midnight (GMT) */
}SDLM_TIME_STAMP;

typedef struct _SDLM_LOCATOR_CACHE_DATA
{
    ULONG cache_type;
    ULONG cache_index;
} SDLM_LOCATOR_CACHE_DATA;

typedef struct _SDLM_EVENT_REF
{
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} SDLM_EVENT_REF;

typedef struct _SDLM_SERVICE_REF
{
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
}SDLM_SERVICE_REF;

typedef struct _SDLM_LOCATOR
{
    ULONG loc_type;
    union
    {
        SDLM_SERVICE_REF srv_ref;
        SDLM_EVENT_REF evt_ref;
        ULONG xtv_prog_id;
    }loc;

    union
    {
        SDLM_LOCATOR_CACHE_DATA cache_info;
        SDLM_EVENT_REF ts_evt_ref;
    } extra_info;
} SDLM_LOCATOR;

typedef enum _SDLM_ACQUISITION_MEDIUM
{
    SDLM_MEDIUM_MHC,
    SDLM_MEDIUM_IP
}SDLM_ACQUISITION_MEDIUM;

typedef SDLM_STATUS (*SDLM_TIMER_CALLBACK)(TAG user_data);

#endif

