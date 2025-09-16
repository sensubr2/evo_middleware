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
*/

/**
 * 
 * @file   initerm.h
 * @author Yair Mirsky 
 * @date   Mon Sep  21 13:00:00 2006
 * 
 * @brief  API for the Initerm module which coordinates the initialization
 *         and termination of all Media Streamer modules
 */

#ifndef INITERM_HPP
#define INITERM_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "thread_params.h" /* for thread type */

#ifdef __cplusplus
namespace MSCPP
{

class INITERM
{

public:
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** 
 * @brief Initialize the Initerm module
 *
 * @return MS_STATUS_OK on success. 
 */
static MS_STATUS Init(void);

/** 
 * @brief Enable an MS module to notify its initialization to the 
 * Initerm module. This function must be called from the Event
 * Manager context.
 *
 * @param p_module_name name of the MS module that initiated
 */
static void ThreadCreated(const char *p_module_name);

/** 
 * @brief Enable an MS module to notify its initialization to the 
 * Initerm module
 *
 * @param p_module_name name of the MS module that initiated
 */
static void ThreadIsUp(const char *p_module_name, MS_PORT_THREAD_TYPE thread_type);

/** 
 * @brief Enable an MS module to notify its termination to the 
 * Initerm module
 *
 * @param p_module_name name of the MS module that terminated
 */
static void ThreadIsDown(const char *p_module_name);

/** 
 * @brief Terminate the Initerm module
 */
static void Term(void);


private:

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* 
   semaphore used to protect the MS modules initiaed counter
*/
    static void  *init_sem;

/* 
   semaphore used to coordinate the termination of MS modules
*/
    static void  *term_sem;

/*
  counter used to count the initialized MS modules that should be 
  terminated later on
*/
    static int modules_counter;

};
};
#endif
#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

PUBFUNC void INITERM_ThreadCreated(const char *p_module_name);

PUBFUNC void INITERM_ThreadIsUp(const char *p_module_name, MS_PORT_THREAD_TYPE thread_type);

PUBFUNC void INITERM_ThreadIsDown(const char *p_module_name);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* INITERM_H */
