/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

#ifndef SD_RECORD_H
#define SD_RECORD_H

#ifdef __cplusplus
extern "C" {
#endif
	
/* ~~~~~~~~ A MODULE'S TALE ~~~~~~~~~~
* See documentation in sd_record.c */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

#include "asmlib_sd_shared_session_list.h"
#include "asmlib_sd_common.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/*****************************************************************************\
  \Package functions definitions
\*****************************************************************************/

/* The init is used in order to register with DSD to get signals */
SYSTEM_STATUS SD_RECORD_Init(void);

/* unregister with DSD */
SYSTEM_STATUS SD_RECORD_Term(void);

/* Called by DSD for each start of record connetion. */
SYSTEM_STATUS SD_RECORD_RecordStart(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									ASM_COMMON_SESSION_HANDLE recordSession);

/* Called by DSD for each end of record connection. */
SYSTEM_STATUS SD_RECORD_RecordEnd(ASM_COMMON_SESSION_HANDLE recordSession);

/* Called by DSD when shared session is suspended. */
SYSTEM_STATUS SD_RECORD_RecordCleanSpots(ASM_COMMON_SESSION_HANDLE recordSession);

/*============================================================================*/
#ifdef __cplusplus
}
#endif

#endif /* #define SD_RECORD_CLIENT_H */
