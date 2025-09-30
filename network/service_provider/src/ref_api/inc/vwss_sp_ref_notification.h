/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO/NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Service Provider Referemce API notification implementation
*  Task/Module Name     : sp ref notification
*  File Name                   : vwss_sp_ref_notification.h
*  Author                       : Sourav Dutta
*  Originated                  : 29-July-2016
*
*  Description         : This file provides the interfaces to provide notifications
*
******************************************************************************/
#ifndef __VWSS_SP_REF_NOTIFICATION_H__
#define __VWSS_SP_REF_NOTIFICATION_H__

#define REF_PLANNER_NOTIFICATION_NAMESPACE                      "ns:planner"
#define REF_PLANNER_NOTIFICATION_NAMESPACE_URL                  "http://www.cisco.com/planner"
#define REF_PLANNER_NOTIFICATION_NODE_NAME                      "planner-events"


#define REF_PLANNER_NOTIFICATION_JSON_STRING_EVENTTYPE_ADDED    "PlannerAdded"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_EVENTTYPE_DELETED  "PlannerDeleted"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_EVENTTYPE_UPDATED  "PlannerUpdated"
#define REF_PLANNER_NOTIFICATION_RNC_EVENTTYPE_MAX_LEN          (30U)

#define REF_PLANNER_NOTIFICATION_JSON_STRING_RESOURCE_TYPE      "resourceType"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_NOTIFICATION_TYPE  "notificationType"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_PAYLOAD            "payload"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_ITEMS              "items"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_ID                 "id"


#define REF_PLANNER_NOTIFICATION_JSON_STRING_BOOKING            "booking"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_REMINDER           "reminder"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_TRANSCODE          "transcodebooking"

#define REF_PLANNER_NOTIFICATION_JSON_STRING_ADDED              "added"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_DELETED            "deleted"
#define REF_PLANNER_NOTIFICATION_JSON_STRING_UPDATED            "updated"

typedef enum _SP_REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_
{
    REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_INVALID      = 0x0,
    REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING      = 0x1,
    REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_REMINDER     = 0x2,
    REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_TRANSCODE    = 0x3,
    REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_VALUE        = 0xF
}SP_REF_NOTIFICATION_PLANNER_RESOURCE_TYPE;

typedef enum _SP_REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_
{
    REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_INVALID      = 0x0,
    REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_ADDED        = 0x1,
    REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_DELETED      = 0x2,
    REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_UPDATED      = 0x3,
    REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_VALUE        = 0xF
}SP_REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE;

typedef struct _SP_REF_PLANNER_NOTIFICATION_INFO_
{
    SP_REF_NOTIFICATION_PLANNER_RESOURCE_TYPE       resource_type;
    SP_REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE   notification_type;
    PPM_API_RECORD_NOTIFICATION_TYPE                record_notification_type;
    ULONG                                           prog_id;
    UBYTE                                           content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
}SP_REF_PLANNER_NOTIFICATION_INFO;

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_NotifyPlannerUpdate
 *****************************************************************************/
 /*!
 *  \brief          An interface to process planner update nitification.
 *
 *  \param[IN]      payload -  PPM_API_NOTIFICATION_PAYLOAD
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP and PPM should be initialized.
 *
 *  \post           The success sent as a JSON response to RNC
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_NotifyPlannerUpdate(PPM_API_NOTIFICATION_PAYLOAD  *payload);

/******************************************************************************
*  Function Name : VWSS_SP_Ref_NotifyStreamState
*****************************************************************************/
/*!
*  \brief          An interface to send stream state notification.
*
*  \param[IN]
*           stream_notification
*           stream_type
*           loc
*           speed
*           pos
*           delivery_type
*           delivery_sub_type
*
*
*  \return         VWSS_API_STATUS_OK - Upon success.
*                  VWSS_API_STATUS_ERROR - Otherwise.
*
*  \pre            SP and Engine should be initialized.
*
*  \post           The success sent as a JSON response to RNC
*
*****************************************************************************/

STATUS VWSS_SP_Ref_NotifyStreamState(ULONG stream_notification,STREAM_TYPE stream_type,LOCATOR *loc,ULONG speed, ULONG pos,UBYTE delivery_type,UBYTE delivery_sub_type);

#endif /* __VWSS_SP_REF_NOTIFICATION_H__ */

