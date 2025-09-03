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
*  Project Name        : IRIS SHIM IMPLEMENTATION
*  Task/Module Name    : SHIM_IRIS_WRAPPER
*  File Name           : shim_iris_live_esp.h
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS LIVE ESP
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "shim_iris_live.h"

/* ========================================================================= */
/*                         SHIM IRIS Live ESP FUNCTIONS                      */
/* ========================================================================= */


/*============================================================================*/

HDI_STATUS Demux_GetElementaryFilterFD (XCONNECTION xconn,
                                        int *p_aud_es_fd,
                                        int *p_vid_es_fd);
void SHIM_Iris_ConfigureSWESP(uint32_t clock_user_jitter_in_ms);

