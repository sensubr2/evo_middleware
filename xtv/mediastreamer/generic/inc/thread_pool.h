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

/** @addtogroup thread_pool thread_pool
 * @{
 */
/**
 * 
 * @file   thread_pool.h
 * @author Amiel Fisher
 * @date   Tue Jun  1 21:41:33 2010
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/thread_pool.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/


/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/


/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup thread_pool
 */

#ifndef THREAD_POOL_H
#define THREAD_POOL_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "ms_types.h"
#include "ms_port.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _THREAD_POOL_NOTIFY_TYPE
{
    E_THREAD_POOL_NOTIFY_TYPE_INVALID,
    E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED,
    E_THREAD_POOL_NOTIFY_TYPE_LAST
} THREAD_POOL_NOTIFY_TYPE;

typedef struct _THREAD_POOL_NFY_REQUESTED_DATA
{
    void *p_user_data;
    void *p_arg;
    int  arg_size;
}THREAD_POOL_NFY_REQUESTED_DATA;

typedef struct _THREAD_POOL_NFY_DATA
{
    THREAD_POOL_NOTIFY_TYPE 		type; /* type is needed just to let the client the ability to verify that the
						 msg he got is really from the thread type */       
    THREAD_POOL_NFY_REQUESTED_DATA    	nfy_requested_data;

}THREAD_POOL_NFY_DATA;

typedef void (*THREAD_POOL_NFY_FUNC)(THREAD_POOL_NFY_DATA data);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** 
 * @brief Initialize the THREAD_POOL threads
 * @pre  
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 * @temporal synchronous
 * @sa 
 */

PUBFUNC MS_STATUS THREAD_POOL_Init(void);

/** 
 * @brief Requests from the client to switch to a slave thread.
 * @pre  
 * @param nfy_func - the notification function of the client to be called on the slave thread context
 * @param pool_id type of thread the client want to switch to
 (e.g Network type or any other type defined in this file)
 * @param p_user_data pointer to GIGO of the client
 * @param p_arg pointer to an extra argument that will be returned to the client 
 at the callback function
 * @param arg_size the size of the extra param (needed for the copying of the param)
 * @param p_watchdog_op_name pointer to static string of name of operation, used 
 * for watchdog debug purpose. 
 * Note : we assume that the string location will be valid also after context switch.
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 * @temporal synchronous
 * @sa 
 */
PUBFUNC void THREAD_POOL_SwitchToThread(
    _in_  THREAD_POOL_NFY_FUNC	 nfy_func,
    _in_  THREAD_POOL_TYPE       pool_type,
    _in_  void              	*p_user_data,
    _in_  void              	*p_arg, 
    _in_  unsigned int           arg_size,
    _in_  const char            *p_watchdog_op_name);



/** 
 * @brief Requests from the client to switch to a slave thread. No watchdog registered for operation
 * @pre  
 * @param nfy_func - the notification function of the client to be called on the slave thread context
 * @param pool_id type of thread the client want to switch to
 (e.g Network type or any other type defined in this file)
 * @param p_user_data pointer to GIGO of the client
 * @param p_arg pointer to an extra argument that will be returned to the client 
 at the callback function
 * @param arg_size the size of the extra param (needed for the copying of the param)
 * @param p_watchdog_op_name pointer to static string of name of operation, used 
 * for watchdog debug purpose. 
 * Note : we assume that the string location will be valid also after context switch.
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 * @temporal synchronous
 * @sa 
 */
PUBFUNC void THREAD_POOL_SwitchToThreadNoWatchdog(
    _in_  THREAD_POOL_NFY_FUNC	 nfy_func,
    _in_  THREAD_POOL_TYPE       pool_type,
    _in_  void              	*p_user_data,
    _in_  void              	*p_arg, 
    _in_  unsigned int           arg_size,
    _in_  const char            *p_watchdog_op_name);


/** 
 * @brief Terminates the THREAD_POOL  and deallocates all resources
 * @pre  init must be called before this function is called 
 * @return MS_STATUS_OK, MS_STATUS_ERROR
 * @temporal synchronous
 * @sa 
 */
PUBFUNC void THREAD_POOL_Term(void);

#endif /*  THREAD_POOL_H */
