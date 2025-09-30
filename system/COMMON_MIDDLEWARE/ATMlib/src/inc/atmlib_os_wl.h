/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef ATMLIB_OS_WL_H
#define ATMLIB_OS_WL_H

#define DISABLE_SYSINIT_DEPENDENCIES
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "systemutil_handle.h"
#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "sysinit_common.h"
#endif
#include "memman_api.h"
#include "nds/xstd.h"

/* project include files */


#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#if defined(__LP64__)
/** @brief Message info */
typedef union ATMLIB_MSG_INFO_ {
	char		c[32];
	uint16_t	s[16];
	uintptr_t	l[4];
	void*		vfp[4];
} ATMLIB_MSG_INFO ;
#else
/** @brief Message info */
typedef union ATMLIB_MSG_INFO_ {
	char		c[16];
	uint16_t	s[8];
	uint32_t	l[4];
	void*		vfp[4];
} ATMLIB_MSG_INFO ;
#endif

/** @brief Message structure */
typedef struct ATMLIB_MSG_
{
	uint16_t		msg_class;
	uint16_t		type;
	ATMLIB_MSG_INFO	info;
} ATMLIB_MSG;

/** @brief ATMLIB's sub-components id's */
typedef enum ATMLIB_COMP_ID_
{
    E_ATMLIB_COMP_ID_ATMLIB = 0,
    E_ATMLIB_COMP_ID_DPE,
    E_ATMLIB_COMP_ID_CAMPMAN,
    E_ATMLIB_COMP_ID_CARMAN,
    E_ATMLIB_COMP_ID_LAST
}ATMLIB_COMP_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  
    @return none 
*/
void ATMLIB_OS_WL_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @param[in] comp_id  
    @param[in] start_routine  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_OS_WL_CreateThread(ATMLIB_COMP_ID comp_id, void *(*start_routine) (void *arg));
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Terminate a thread. This funtion will use Join and will wait for the thread
				start routine to exit. It is the caller responsebility to exit the thread start routine (main loop).
    @param[in] comp_id  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_OS_WL_TerminateThread(ATMLIB_COMP_ID comp_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @param[in] comp_id  
    @param[in] msg  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_OS_WL_SendMsg(ATMLIB_COMP_ID comp_id,const ATMLIB_MSG *msg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @param[in] comp_id  
    @param[out] msg  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_OS_WL_GetMsg(ATMLIB_COMP_ID comp_id,ATMLIB_MSG *msg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Return the handle to the context, per component id
    @param[in] comp_id  			component id
    @param[out] context_handle		handle to context  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_OS_WL_GetContext(ATMLIB_COMP_ID comp_id,SYSTEMUTIL_CTX_Context *context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Returns memory pool handle, per component id
    @param[in] comp_id  		component id
    @param[out] pMemPool		component memory pool handle  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_OS_WL_GetMemPool(ATMLIB_COMP_ID comp_id, MEMMAN_API_MemoryPoolHandle **pMemPool);
/*===========================================================================*/


#ifdef __cplusplus
}
#endif

#endif /* ATMLIB_OS_WL_H */

