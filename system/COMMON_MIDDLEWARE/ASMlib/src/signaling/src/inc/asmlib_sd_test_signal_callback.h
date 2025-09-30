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

#ifndef SD_TEST_SIGNAL_H
#define SD_TEST_SIGNAL_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/*****************************************************************************\
  \Package functions definitions
\*****************************************************************************/

/* The init is used in order to register with DSD to get signals 
also removed and creates directory to write test files to.*/
SYSTEM_STATUS SD_Test_Signal_Init(void);
/* unregister with DSD */
SYSTEM_STATUS SD_Test_Signal_Term(void);
/* Called by DSD for each start session. Opens the record file */
SYSTEM_STATUS SD_Test_Signal_StartSession(ASMLIB_SHARED_SESSION_HANDLE asm_shared_session_handle);
/* Called by DSD for each end of session. Closes the record file */
SYSTEM_STATUS SD_Test_Signal_TermSession(ASMLIB_SHARED_SESSION_HANDLE asm_shared_session_handle);

/*============================================================================*/

#endif /* #define SD_TEST_SIGNAL_H */
