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
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-MPL implementation
*  File Name          : iris-mpl-live-impl.h
*  Author             :
*  Originated         :
*
*  Description        : IRIS-IMPL Internal (package scope) APIs provided by
*                       iris-mpl-live-impl module.
*
******************************************************************************/

#ifndef _IRIS_MPL_LIVE_IMPL_H_
#define _IRIS_MPL_LIVE_IMPL_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-impl-types.h"
#include "iris-mpl-live.h"
#include "iris-impl-util-pts-utils.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/


/*****************************************************************************\
Functions prototypes
\*****************************************************************************/

/******************************************************************************
 *!
 *  \brief      Initialise resources needed by IRIS_MPL_LIVE_IMPL.
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Init(void);

/******************************************************************************
 *!
 *  \brief      Releases all resources allocated by IRIS_MPL_LIVE_IMPL.
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Term(void);

/******************************************************************************
 *!
 *  \brief      Get the currently displayed video PTS
 *              This API is specifically added for probe purpose.
 *              shouldn't use for logical code.
 *
 *  \return     PTS in 64bit types
 *
 *****************************************************************************/
dai_uint64_t IRIS_MPL_LIVE_IMPL_GetCurrentVideoDisplayPTS (void);


/******************************************************************************
 *!
 *  \brief      Notifies about disk format if substitution is going on
                to stop substitution and close file from HDD.
 *
 *  \return     IRIS_IMPL_STATUS_OK on successful posting of message to plugin
 *              IRIS_IMPL_STATUS_FAILED - on any error
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DisableSubstitutionForDiskSuspend(void);

#ifdef COMPONENT_TEST_ENABLED
/******************************************************************************
 *!
 *  \brief      To verify isiris enabled service API in component test
 *
 *  \return     TRUE if its a iris enabled live service
 *              FALSE if its a non iris channel
 *
 *****************************************************************************/
bool VerifyIsIrisEnabledLiveService(uint16_t onid, uint16_t tsid, uint16_t sid);
#endif

#ifdef __cplusplus
}
#endif

#endif /* _IRIS_MPL_LIVE_IMPL_H_ */
