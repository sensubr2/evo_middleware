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
*  Project Name        : IRIS-MPL
*  Task/Module Name    : IRIS-MPL-INFRA-LOGGER
*  File Name           : iris-mpl-infra-logger.c
*  Author              : Angayarsabarinathan Muthaiya
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-INFRA-LOGGER MPL layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <stdio.h>

#include "iris-mpl-logger.h"

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
void IRIS_MPL_INFRA_LOGGER_PrintDebug(const char* p_debug_str)
{
    puts(p_debug_str);
}
