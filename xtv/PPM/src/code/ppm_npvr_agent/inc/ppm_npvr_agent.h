/*****************************************************************************
 *  Copyright (c) 2013  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent.h
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM NPVR Agent internal interfaces declaration.
 *
 ******************************************************************************/

#ifndef _PPM_NPVR_AGENT_H_DEFINED_
#define _PPM_NPVR_AGENT_H_DEFINED_

PPM_INT_STATUS PPM_nPVRAgentInitialise(void);
PPM_INT_STATUS PPM_nPVRAgentTerminate(void);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_NotifyUpdateEvent
******************************************************************************/
/*!
*  \brief         Notify update event to PPM clients.
*
*  \param[in]     prog_id - Program id of the event for which update occured.
*  \param[in]     update_info - Information on properties that was updated.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_NotifyUpdateEvent(
                            uint32_t                            prog_id,
                            PPM_API_UPDATE_NOTIFICATION_INFO   *update_info);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_NotifyRecordEvent
******************************************************************************/
/*!
*  \brief         Notify TMS record event to PPM clients.
*
*  \param[in]     prog_id - Program id of the event.
*  \param[in]     rec_notification_type - type STARTED / FAILED / IN PROGRESS.
*  \param[in]     rec_reason - reason in case of failure.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_NotifyRecordEvent(
                            uint32_t                            prog_id,
                            PPM_API_RECORD_NOTIFICATION_TYPE    rec_notification_type,
                            PPM_API_RECORD_REASON               rec_reason);

#endif /* _PPM_NPVR_AGENT_H_DEFINED_ */
