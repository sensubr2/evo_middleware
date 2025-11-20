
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
*  Task/Module Name    : test
*  File Name           : iris-client-api-mock.c
*  Author              :
*  Originated          :
*
*  Description         : provide mock implementation of iris-plugins API
******************************************************************************/
/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include "iris-client-api.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

IRIS_CLIENT_API_STATUS IRIS_CLIENT_API_InitialiseSDK(IRIS_CLIENT_SDK_CONFIG* p_config)
{
    return IRIS_CLIENT_API_STATUS_OK;
}

IRIS_CLIENT_API_STATUS IRIS_CLIENT_API_ShutdownSDK(void)
{
    return IRIS_CLIENT_API_STATUS_OK;
}

IRIS_CLIENT_API_STATUS IRIS_CLIENT_API_GetDiagnosticsInfo(_in_ E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE diag_info_type,
                                                            _in_ uint32_t diag_buffer_len,
                                                            _in_out_ char* p_diag_buffer)
{
    return IRIS_CLIENT_API_STATUS_OK;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */


