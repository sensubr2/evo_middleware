/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaN3App.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Core - CA APP N3 Glue   Interface
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.13  $$Author:   EDWARDSL  $$Date:   Nov 07 2003 16:56:32  $
*
******************************************************************************/
#ifndef CAN3APP_H
#define CAN3APP_H

/**************
* Prototypes  *  
**************/
/* CORE wrapper -> App Wrapper Layer */
void CaN3AppInitGlue(void);
void CaN3AppEnteredStandby(void);

void CaN3AppCallbackFecmAcquired(TAG table_tag);
void CaN3AppCallbackPFAcquired(TAG table_tag);
void CaN3AppCallbackMultiPricingTableAcquired(TAG table_tag);

void CaN3AppHandleVerifierEvent(unsigned long event_id, unsigned long payload_handle);
void CaN3AppHandleSvmFecmAcquired(void *pl);
void CaN3AppHandleSvmPFAcquired(void *pl);
void CaN3AppHandleSvmMultiPricingTableAcquired(void *pl);
void CaN3AppHandleSvmEnableEITPFActual(void *pl);
void CaN3AppHandleSvmDisableEITPFActual(void *pl);
void CaN3AppHandleOobFecmAcquired(void *pl);

GCA_STATUS CaPpvEventEnquiry(const DVB_EVENT_REF *event_ref);

void Handle_PpvOptionsTimedOut(void);
/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
int GetNumScrambledElemStreams(TAG xconn);

#ifdef IP_CMDC_LINEAR_OFFERS
void CaN3AppHandleRmdFecmAcquired(void *pl);
#endif

#define CLEAR_MODE_OSD_NUM      8
#define CLEAR_OSD_AREA          0

#define VIEWING_PROHIBITED      (CLEAR_MODE_OSD_NUM)
#define VIEWING_PERMITTED       (CLEAR_OSD_AREA) 

struct osd_msg_state
{
    UBYTE number;
    UBYTE clear_mode_status;
};
#endif



