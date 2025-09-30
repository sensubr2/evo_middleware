/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    the SSM server interface


    Change History

    Date        Author      Description
    17/09/07    D. Gilson   Added header to file

*************************************************************************/

#ifndef _SSM_PTHREAD_H_
#define _SSM_PTHREAD_H_

#include "systemutil_thread.h"
#include "memman_api.h"

#ifdef SSM_COMPONENT_TEST
#define SSM_PRIVATE
#else
#define SSM_PRIVATE static
#endif

typedef void* (*SSM_PTHREAD_ROUTINE)(void* input);

/** @brief Prints an info message
  * @param[in] msg - info message to print
  * @return 0
  */
SSM_PRIVATE int SSM_SystemUtil_PrintMsg(char *msg);

/** @brief Prints an error message
  * @param[in] msg - error message to print
  * @return 0
  */
SSM_PRIVATE int SSM_SystemUtil_PrintError(char *msg);

/** @brief Spawns a thread
  * @param[out] threadID - thread ID
  * @param[in] start_routine - routine to spawn
  * @param[in] thread_config_name - Section of config file containing stack and priority info.
  * @return PREFS_STATUS_OK or PREFS_STATUS_ERROR
  */
SYSTEM_STATUS SSM_PTHREAD_Spawn(SYSTEMUTIL_THR_Thread_t *thread_id, uint32_t detach_state,
                                const char *configFileName, const char *thread_section_name,
                                SSM_PTHREAD_ROUTINE start_routine,void * start_routine_param);


/** @brief Joins a thread
  * This is a NON-BLOCKING method.
  *   @param[out] threadID - thread ID
  *   @return SSM_COMMON_STATUS_OK or SSM_COMMON_STATUS_FAILURE
  */
SYSTEM_STATUS SSM_PTHREAD_join(SYSTEMUTIL_THR_Thread_t *thread_id);



#endif /* _SSM_PTHREAD_H_ */


