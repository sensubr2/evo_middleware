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
*  File Name           :  CaPpvEvD.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV event decoder header
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.6  $$Author:   umeshns  $$Date:   Dec 17 2004 14:43:42  $
*
******************************************************************************/
#ifndef CA_PPVEVD_H
#define CA_PPVEVD_H

/**************
 *  defines   *
 **************/

#define PRICE_BUFFER_LENGTH           (48)
#define CA_MAX_EVENT_STATUS           (7)

/**************
* typedefs    *
**************/

/**************
* Prototypes  *
**************/

void SendCAViewingStatusToApp (const DVB_EVENT_REF *event_ref,
                                                 void *x_connection,
                                                 ULONG stream_types,
                                                 ULONG viewing_problem,
                                                 ULONG ca_service_id,
                                                 UBYTE entitlement_type,
                                                 UBYTE entitlement_status,
                                                 UBYTE extra_authorisation,
                                                 UBYTE master_slave_status);
#ifdef ENABLE_PVR_WITH_DRM
 void SendCAErrorInDRMViewingStatus(ULONG xconnection, ULONG drm_viewing_problem, ULONG ca_viewing_problem);
#endif

static void DecodeJupiterLimits(UBYTE num_limits, UBYTE *jupiter_limits, ULONG *problem);
static void DecodeJupiterViewProblems(UBYTE num_problems, UBYTE *jupiter_problem, ULONG *problem);
static void DecodeJupiterPurchaseProblems(UBYTE num_problems, UBYTE *jupiter_problem, ULONG *problem);
static void DecodeJupiterEntitlementType(USHORT jentitlement_type, UBYTE *entitlement_type);
static void DecodeJupiterServiceIdBuffer(UBYTE *service_id_buffer, DVB_EVENT_REF *event_ref,TAG connection);
static void DecodeJupiterCostType(UBYTE jcost_type, UBYTE *cost_type);

#endif /*CA_PPVEVD_H*/

