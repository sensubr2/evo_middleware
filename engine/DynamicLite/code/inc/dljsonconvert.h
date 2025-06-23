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
*  Task/Module Name    :  Dynamic Lite JSON Convert                           *
*  File Name           :  dljsonconvert.h                                     *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to process convert campaign list into zone*
*                         list, zone list into JSON format and then persist to*
*                         ffs.                                                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:                 $$Date:                       *
*                                                                             *
******************************************************************************/



#ifndef _DL_JSON_CONVERT_H_
#define _DL_JSON_CONVERT_H_

#define MAX_CRITERIA_ZONE 20
#define MAX_CRITERIA_GENRE  16

typedef struct _DL_JSON_BUFF
{
    ULONG file_size;
    UBYTE *file_buffer;
} DL_JSON_BUFF;

typedef struct _DL_CRITERIA_ZONE
{
    UBYTE zone_num;
    USHORT zone[MAX_CRITERIA_ZONE];
} DL_CRITERIA_ZONE;

typedef struct _DL_CRITERIA_TIME_NODE
{
    USHORT start; /* in minute*/
    USHORT end;
    struct _DL_CRITERIA_TIME_NODE *next;
} DL_CRITERIA_TIME_NODE;

typedef struct _DL_CRITERIA_SERVICE_NODE
{
    USHORT onid;
    USHORT tsid;
    USHORT sid;
    struct _DL_CRITERIA_SERVICE_NODE *next;
}DL_CRITERIA_SERVICE_NODE;

typedef struct _DL_CRITERIA_EVENT_NODE
{
    USHORT onid;
    USHORT tsid;
    USHORT sid;
    USHORT eid;
    struct _DL_CRITERIA_EVENT_NODE *next;
}DL_CRITERIA_EVENT_NODE;

typedef struct _DL_CRITERIA_GENRE
{
    UBYTE genre_num;
    UBYTE genre[MAX_CRITERIA_GENRE];
} DL_CRITERIA_GENRE;

typedef struct _DL_CRITERIA
{
    DL_CRITERIA_ZONE zones;
    DL_CRITERIA_TIME_NODE *times;
    DL_CRITERIA_SERVICE_NODE *services;
    DL_CRITERIA_EVENT_NODE *events;
    DL_CRITERIA_GENRE genre;
    struct _DL_CRITERIA *next;
} DL_CRITERIA;

typedef struct _DL_CAMPAIGN_REF
{
    ULONG campaign_id;
    DL_CRITERIA *criteria;
    struct _DL_CAMPAIGN_REF *next;
} DL_CAMPAIGN_REF;

typedef struct _DL_ZONE_NODE
{
    ULONG zone_id;
    DL_CAMPAIGN_REF *campaign_ref;
} DL_ZONE_NODE;

typedef struct _DL_ZONE_LIST_NODE
{
    DL_ZONE_NODE zone_node;
    struct _DL_ZONE_LIST_NODE *next;
} DL_ZONE_LIST_NODE;

typedef enum _DL_LINKAGE_TYPE
{
    DL_LINKAGE_TYPE_HTTP_URL = 1,
    DL_LINKAGE_TYPE_DVB_URL = 3,
    DL_LINKAGE_TYPE_SCREEN_ID = 6
}DL_LINKAGE_TYPE;

/*********************************************************************/
/* Function: DLJSONCONVERT_ProcessAdsData                            */
/*                                                                   */
/* Description: This function used to convert campaign list into zone*/
/*              list, zone list into JSON format and then persist to */
/*              ffs.                                                 */
/*                                                                   */
/* Parameters: none                                                  */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLJSONCONVERT_ProcessAdsData(void);
#endif /* _DL_JSON_CONVERT_H_ */

