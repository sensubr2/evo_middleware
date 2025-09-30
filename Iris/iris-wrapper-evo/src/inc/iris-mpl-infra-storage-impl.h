/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-SDK
*  Task/Module Name   : IRIS-MPL
*  File Name          : iris-mpl-infra-storage-impl
*  Author             :
*  Originated         :
*
*  Description        :
*
******************************************************************************/


#ifndef _IRIS_MPL_INFRA_STORAGE_IMPL_H_
#define _IRIS_MPL_INFRA_STORAGE_IMPL_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-mpl-common-types.h"
#include "iris-impl-types.h"
#include "iris-mpl-live.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */



/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_Init
 *****************************************************************************/
 /*!
 *  \brief      brief Initializes the MPL Persistence Storage interface.
 *              All clients should call this before any further calls
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_STORAGE_Init (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_Term
 *****************************************************************************/
 /*!
 *  \brief      brief Terminates the MPL Persistence Storage interface.
 *              No other call is allowed after this call.
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_STORAGE_Term (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue
 *****************************************************************************/
 /*!
 *  \brief      brief Get the iris enabled value from local copy. Not from NVRAM memory
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_MPL_STATUS_NOT_READY in case of not ready
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue (uint32_t* p_iris_enabled_value);

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_INTERNAL_GetOperatingMode
 *****************************************************************************/
 /*!
 *  \brief      brief Get the operating mode from nvram and return appropriate string
 *
 *  \params     None
 *
 *  \retval     #"BROADCAST" - bydefault
 *  \retval     #if NVRAM mode is ip means "IP" else DTH means "BROADCAST"
 *
 *****************************************************************************/
char * IRIS_MPL_STORAGE_INTERNAL_GetOperatingMode (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_SetSubstStatus
 *****************************************************************************/
 /*!
 *  \brief      brief to set substitution status to storage so that during format
 *              if substitution is active then format can be waited till stop.
 *
 *  \params     adsubststatus-current substitution status
 *
 *  \retval     None
 *
 *****************************************************************************/
void IRIS_MPL_STORAGE_SetSubstStatus(E_IRIS_MPL_LIVE_ADSUBST_STATUS adsubststatus);

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_INTERNAL_UpdateDiskActiveState
 *****************************************************************************/
 /*!
 *  \brief      brief Get the Get the disk state is in active status and update to iris plugin.
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of fail
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_STORAGE_INTERNAL_UpdateDiskActiveState (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_NotifyDiskReady
 *****************************************************************************/
 /*!
 *  \brief      brief Update Disk Active State
 *
 *  \params     None
 *
 *  \retval     None
 *
 *****************************************************************************/

void IRIS_MPL_STORAGE_NotifyDiskReady(void);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_NotifyDiskSuspend
 *  Description   : This function notifies registered Listener for Disk State ready
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_STORAGE_NotifyDiskSuspend(void);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _IRIS_MPL_INFRA_STORAGE_IMPL_H_ */

