/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM event and its payload information
*  File Name           : ppm_event.h
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM events and its payload information
*
******************************************************************************/

#ifndef _PPM_EVENT_H_
#define _PPM_EVENT_H_

/*!
 ************************************************************
 *  \brief  PPM Events Base Value
 ************************************************************
 */
#define PPM_EVENT_BASE                              (0xA0000000U)

/*!
 *  \brief  Events for PPM requests
 */
#define PPM_EVENT_EXECUTE_REQUEST                   (PPM_EVENT_BASE + 0x00000001U)                  /*<! Execute PPM request */
#define PPM_EVENT_TIMER_EXPIRED                     (PPM_EVENT_BASE + 0x00000002U)                  /*<! 1 Sec timer expired, notify to agents */
#define PPM_EVENT_CONFLICT                          (PPM_EVENT_BASE + 0x00000003U)                  /*<! Conflict event */
#ifdef MSP_DOESNOT_DO_DELETION_FROM_DP_XCATALOG
#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
#define PPM_EVENT_MSP_SESSION_DESTROYED             (PPM_EVENT_BASE + 0x00000004U)                  /*<! event received on MSP session destroy */
#endif
#endif

/*!
 ************************************************************
 *  \brief  PPM XTV AGENT Events Base Value
 ************************************************************
 */
#define PPM_LOCAL_AGENT_EVENT_BASE                  (0xA0001000U)                                   /*<! Local agent base, all events start from this will be notified to Local Agent */

/*!
 *  \brief  Event for the XTV Notifications via LPS to PPM local agent
 */
#define PPM_LOCAL_AGENT_NOTIFY_XTV_EVENTS  (PPM_LOCAL_AGENT_EVENT_BASE + 0x00000001U) /*<! Notify XTV Events to PPM local agent */

/*!
 *  \brief  Event for UPNP planner actions to PPM local agent
 */
#define PPM_LOCAL_AGENT_SRS_BOOKING_EVENT       (PPM_LOCAL_AGENT_EVENT_BASE + 0x00000002U) /*<! Notify UPNP SRS booking actions*/
#define PPM_LOCAL_AGENT_CDS_PLANNER_EVENT       (PPM_LOCAL_AGENT_EVENT_BASE + 0x00000003U) /*<! Notify UPNP CDS planner action like delete,update,transcode booking etc.*/
#define PPM_LOCAL_AGENT_TRANSFER_START_EVENT    (PPM_LOCAL_AGENT_EVENT_BASE + 0x00000004U) /*<! Transfer request event */

/*!
 *  \brief  Event for EMM based planner actions from CASM to PPM local agent
 */
/*<! Notify data2IRD EMM based remote planner actions               */
/*<!  Notify data2IRD EMM based target xpush planner actions.       */

#define PPM_LOCAL_AGENT_DATA2IRD_EVENT      (PPM_LOCAL_AGENT_EVENT_BASE + 0x00000005U)

/*!
 *  \brief  Event from CRID resolver for XPUSH booking.
 */
#define PPM_LOCAL_AGENT_CRID_EVENT          (PPM_LOCAL_AGENT_EVENT_BASE + 0x00000006U)

/*!
 ************************************************************
 *  \brief  PPM NPVR AGENT Events Base Value
 ************************************************************
 */

#define PPM_NPVR_AGENT_EVENT_BASE                             (0xA0002000U)     /*<! NPVR agent base, all events starting form this will be notified to NPVR Agent */

#define PPM_NPVR_AGENT_UPDATE_HOUSEHOLD_ID                    (PPM_NPVR_AGENT_EVENT_BASE + 0x00000001U)    /*<! NPVR Agent Event for household id update notification from DUPM */
#define PPM_NPVR_AGENT_PPS_RESPONSE_PROCESS                   (PPM_NPVR_AGENT_EVENT_BASE + 0x00000002U)    /*<! NPVR Agent Event for processing PPS response of planner management request */
#define PPM_NPVR_AGENT_UPDATE_PROVISION_INFO_CFG                 (PPM_NPVR_AGENT_EVENT_BASE + 0x00000003U)    /*<! NPVR Agent Event for Updating TMS Server configurations */
#define PPM_NPVR_AGENT_TMS_UPDATE_QUERY_PPS_RESPONSE          (PPM_NPVR_AGENT_EVENT_BASE + 0x00000004U)    /*<! NPVR Agent Event for processing PPS response of PPS request on TMS update notification */
#define PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RETRY_TIMER_TIMEOUT   (PPM_NPVR_AGENT_EVENT_BASE + 0x00000005U)    /*<! NPVR Agent Timer Timeout Event for retrying PPS request on TMS update notification query. */
#define PPM_NPVR_AGENT_TMS_MSG_EVENT                          (PPM_NPVR_AGENT_EVENT_BASE + 0x00000006U)    /*<! A new TMS message is received by  NPVR agent */

/*!
 ************************************************************
 *  \brief  PPM XTV AGENT Events Base Value
 ************************************************************
 */

#define PPM_MRDVR_AGENT_EVENT_BASE                  (0xA0003000U)

/* PPM request payload - This structure is used to hold user tag and listner */
/*                       to be notified for PPM request                      */
typedef struct _PPM_EXECUTE_REQUEST_PAYLOAD_
{
    PPM_API_REQUEST_HANDLE                  request_handle;
    PPM_API_USER_TAG                       *user_tag;
    PPM_API_EXECUTION_RESPONSE_LISTENER     exe_listener;
} PPM_EXECUTE_REQUEST_PAYLOAD;

typedef struct _PPM_TMS_EVENT_PAYLOAD_
{
    uint8_t                                *tms_msg;                                /*<! TMS message of dynamic size */
    uint32_t                                msg_size;                               /*<! TMS message length */
} PPM_TMS_EVENT_PAYLOAD;

#ifdef MSP_DOESNOT_DO_DELETION_FROM_DP_XCATALOG
#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
typedef struct _PPM_MSP_SESSION_DESTROYED_PAYLOAD_
{
    ULONG   prog_id;    /*<! XTV ProgramId of the content whose session is destroyed */
}PPM_MSP_SESSION_DESTROYED_PAYLOAD;
#endif
#endif

#endif /* _PPM_EVENT_H_ */
