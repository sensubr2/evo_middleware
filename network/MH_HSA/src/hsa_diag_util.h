/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/

#ifndef _INCLUDE_HSA_DIAG_UTIL_DEFINED_
#define _INCLUDE_HSA_DIAG_UTIL_DEFINED_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HSA_DIAG_ERROR_LOG_LEVEL         (0x1)
#define HSA_DIAG_WARN_LOG_LEVEL          (0x2)
#define HSA_DIAG_DBG_HIGH_LOG_LEVEL      (0x3)
#define HSA_DIAG_DBG_LOW_LOG_LEVEL       (0x4)
#define HSA_DIAG_EXIT_LOG_LEVEL          (0x5)
#define HSA_DIAG_ENTRY_LOG_LEVEL         (0x6)


/*******************************************************************************
 *
 *  Function Name : HSA_DIAG_UTIL_Init
 *  Description   : Initialized HSA diagonastics
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_DIAG_UTIL_Init (void);


/*******************************************************************************
 *
 *  Function Name : HSA_DIAG_UTIL_Init
 *  Description   : Terminates HSA diagonastics
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_DIAG_UTIL_Term (void);


/*******************************************************************************
 *
 *  Function Name : HSA_DIAG_UTIL_LogMsg
 *  Description   : Frames and routes the HSA Log message to API Debug
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_DIAG_UTIL_LogMsg (int loglevel, char *function, const char *file_name , int line, char *msg, ...);

#ifdef __cplusplus
}
#endif
#endif /* _INCLUDE_HSA_DIAG_UTIL_DEFINED_ */

