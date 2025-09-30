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
*  File Name           : iris-mpl-probe-stub.c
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
#include "iris-mpl-infra-probe-impl.h"

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*
* As per our current implementation we build iris-impl & dai-sdk evo as a separate components
* So When we enable stub layer we are providing the stub layer for iris-impl internal API's in each modules.
* Other external API stub implementation will be provided by dai-sdk.
*/

/*============================================================================*/
void IRIS_MPL_PROBE_NotifyProbeData(IRIS_MPL_PROBE_EVENT event, IRIS_MPL_PROBE_DATA* probe_data)
{
    return;
}
