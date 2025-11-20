/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-STUB
*  File Name           : iris-mpl-live-stub.c
*  Author              : 
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL stub API.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include "iris-impl-types.h"
#include "iris-mpl-live-impl.h"

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*
* As per our current implementation we build iris-impl & dai-sdk evo as a separate components
* So When we enable stub layer we are providing the stub layer for iris-impl internal API's in each modules.
* Other external API stub implementation will be provided by dai-sdk.
*/

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Init(void)
{
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Term(void)
{
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_GetCurrentLiveStreamInfo(IRIS_MPL_LIVE_STREAM_INFO *p_mpl_stream_info)
{
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
dai_uint64_t IRIS_MPL_LIVE_IMPL_GetCurrentVideoDisplayPTS (void)
{
    return 0;
}