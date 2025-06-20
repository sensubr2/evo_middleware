/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef RNC_MAIN_H_
#define RNC_MAIN_H_

#include <time.h>

#include "rnc.h"
#include "rnc_msg.h"
#include "memman_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "systemitc_api.h"
/*****************************************************************************\
  Definitions
\*****************************************************************************/
#define IN_RNC_MAIN_THREAD (pthread_equal(pthread_self(), g_mainLoopData.thrId))

/* loop data */
typedef struct _TmcMainLoopData
{
/*lint -save -e43*/
	struct timespec	timeS;
/*lint -save +e43*/
	pthread_t		thrId;
} TmcMainLoopData;
/*===========================================================================*/
/*                       Global variables                                    */
/*===========================================================================*/
extern TmcMainLoopData				g_mainLoopData;

/** @cond PRIVATE_API */

SYSTEM_STATUS RNC_MAIN_RequestInitialise(void);
SYSTEM_STATUS RNC_MAIN_RequestPrepare(void);
SYSTEM_STATUS RNC_MAIN_RequestActive(void);
SYSTEM_STATUS RNC_MAIN_Term(void);

#if 0 /* tmp not used. only for non fusion projects... */
/*===========================================================================*/
/**  @brief Initialize the TMC main module.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MAIN_Init(void);

/*===========================================================================*/
/**  @brief Terminate the TMC main module.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MAIN_Term(void);
#endif


#endif /*RNC_MAIN_H_*/
