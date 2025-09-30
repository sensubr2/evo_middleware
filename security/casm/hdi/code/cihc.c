/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  FTA WORLDSAT CORE
*  Task/Module Name    :  Common Interface host control
*  File Name           :  CiHc.c
*  Author              :  Didier Convenant
*  Originated          :  20 February 2004
*
*  Description         :  Manage the common interface host control.
*                       :  Implement the functions called by the CI HDI stack
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*     - v1.0        Initial version.
*
*  $Revision:   1.1  $$Author:   ramaraom  $$Date:   Jan 10 2007 17:51:48  $
*
******************************************************************************/


/*****************************************************************************/
/* include files                                                             */
/*****************************************************************************/

#include <time.h>

#include "type.h"
#include "apitype.h"
#include "ca_core.h"
#include "ucos.h"
#ifdef    CI_SUPPORT
#include "cihc.h"
#include "hdicicam.h"

/*****************************************************************************/
/* #defines                                                                  */
/*****************************************************************************/
#define MAIN_TUNE 0xFFFF
/*****************************************************************************/
/* typedefs - emunerations                                                   */
/*****************************************************************************/

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/*****************************************************************************/
/* data definitions                                                          */
/*****************************************************************************/
USHORT Tune_Reference = MAIN_TUNE;
/*****************************************************************************/
/* function prototypes                                                       */
/*****************************************************************************/

/*****************************************************************************/
/* local macros                                                              */
/*****************************************************************************/

/*******************************************************************************
 *
 *  Function Name : CORECiHcTune
 *  Description   : Call back function from the common interface stack.
 *                    It aks the core to tune to a specific service
 *
 *  Parameters    : USHORT netwok_id,USHORT original_network_id,
 *                  : USHORT transport_stream_id,USHORT service_id
 *                  : USHORT reference: Reference of this tune. To be used in
 *                  : conjunction with CORECiHcClear function. Only 0xFFFF will be
 *                  : used by this function.
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
/* void RS_hcTune(USHORT netwokId,
               USHORT originalNetworkId,
               USHORT transportStreamId,
               USHORT serviceId);*/
#if CORE >= 40
HDI_STATUS CORECiHcTune(USHORT network_id,
                               USHORT original_network_id,
                               USHORT transport_stream_id,
                               USHORT service_id,
                               USHORT reference,
                               USHORT slot_id)
#else
HDI_STATUS CORECiHcTune(USHORT network_id,
                        USHORT original_network_id,
                        USHORT transport_stream_id,
                        USHORT service_id,
                        USHORT reference)
#endif
{
    HDI_STATUS status=ERROR;
#ifdef HC_SUPPORTED
    /* Code here can be found in previous versions of this file in PVCS but has not been tested !!! */
#else
    status=FEATURE_NOT_SUPPORTED;
#endif
  return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiHcReplace
 *  Description   : Call back function from the common interface stack.
 *                  :    It aks the core to replace a specific elementary stream
 *                  : by another one.
 *
 *  Parameters    : USHORT old_pid,USHORT new_pid,USHORT reference.
 *  Changes       :
 *  Returns       : OK on success ERROR otherwise.
 *
 ******************************************************************************/
#if CORE >= 40
HDI_STATUS CORECiHcReplace(	USHORT old_pid,
                                    USHORT new_pid,
                                    USHORT reference,
                                    USHORT slot_id)
#else
HDI_STATUS CORECiHcReplace(    USHORT old_pid,
                        USHORT new_pid,
                        USHORT reference)
#endif
{
    HDI_STATUS status=ERROR;
    /* Not implemented at the moment */
#ifdef HC_SUPPORTED
#else
    status=FEATURE_NOT_SUPPORTED;
#endif
    return status;
}
/*******************************************************************************
 *
 *  Function Name : CORECiHcClear
 *  Description   : Call back function from the common interface stack.
 *                  :    It aks the core to restore a specific elementaty stream
 *                  : changed by a RS_hcReplace function.
 *                  : Is above all informs that the CAM release the tuner control.
 *
 *  Parameters    : USHORT reference
 *  Changes       :
 *  Returns       : OK on success ERROR otherwise.
 *
 ******************************************************************************/
#if CORE >= 40
HDI_STATUS CORECiHcClear(USHORT reference,
								USHORT slot_id)
#else
HDI_STATUS CORECiHcClear(USHORT reference)
#endif
{
    HDI_STATUS status=ERROR;
    /* Implemented only to manage the CAM tuner control release */
#ifdef HC_SUPPORTED
    /* Code here can be found in previous versions of this file in PVCS but has not been tested !!! */
#else
    status=FEATURE_NOT_SUPPORTED;
#endif
    return status;
}
#endif    /*CI_SUPPORT*/


