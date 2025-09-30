/*****************************************************************************
*  Copyright (c) 2013  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CASM interface for Proximitycheck Module
*  File Name           :  Capxm.h
*  Author              :  Sreenath R
*  Originated          :  24 September 2013
*
*  Description         :  Interface to deal with PXM and VGDRM modules of Verifier
*
******************************************************************************/

#ifndef _CAPXM_H_INCLUDED_
#define _CAPXM_H_INCLUDED_

/*! \file capxm.h
 *  \brief Interface to deal with PXM and VGDRM modules of Verifier.
 */

/**************
 * prototypes *
 **************/
/*! \ingroup Proximity check functions
 * @{
 */
/******************************************************************************
 *
 *  Function Name : CAPXM_Init
 *  Description   : This function is called to initialize PXM module.
 *                  CAPXM registers with PXM as a client.
 *                  CAPXM registers with Navigator as an observer.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
GCA_STATUS CAPXM_Init(void);

/******************************************************************************
 *
 *  Function Name : CAPXM_ProcessActivationStatusUpdate
 *  Description   : This function is called when Activation object status is ACTIVATED.
 *                  This function will update the peer device list with PXM.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CAPXM_ProcessActivationStatusUpdate(void);

/******************************************************************************
 *
 *  Function Name : CAPXM_ActionHandlePXMRequest
 *  Description   : This function handles the PXM requests to control the state
 *                  of Proximity feature Or to retest the deices.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CAPXM_ActionHandlePXMRequest(ULONG event_type, void *payload, ULONG payload_length);

/******************************************************************************
 *
 *  Function Name : CAPXM_ActionHandleNAVEvent
 *  Description   : This function handles the NAV events related to discovery observer
 *                  or UPnP device notification i.e. device addition or removal or
 *                  update etc.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CAPXM_ActionHandleNAVEvent(void *payload);

/*******************************************************************************
 *
 *  Function Name : CAPXM_ActionHandleDRMEvent
 *  Description   : This function handles the DRM session notifications for session
 *                  creation or proximity operation.
 *
 *  Parameters    : [IN]: payload
 *  Changes       :
 *  Return        : void
 *
 ******************************************************************************/
void CAPXM_ActionHandleDRMEvent(void *payload);

/*******************************************************************************
 *
 *  Function Name : CAPXM_GetProximityDiagnosticData
 *  Description   : Retrieves Proximity result data for the diagnostic screen.
 *                  Data returned by this routine is displayed as diagnostic
 *                  information for use by technical personnel.
 *
 *  Parameters    : *diag_data      Pointer where diagnostics data will be filled.
 *  Changes       :
 *  Return     :    GCA_OK: Success.
 *              GCA_INVALID_PARAMETERS: If invalid input parameters are provided.
 *              GCA_ACTION_FAILED: Failed to get the info.
 *              GCA_NOT_SUPPORTED: If feature not supported.
 *
 ******************************************************************************/
GCA_STATUS CAPXM_GetProximityDiagnosticData(void* diag_data);

/*! @} */
#endif /* _CAPXM_H_INCLUDED_ */

