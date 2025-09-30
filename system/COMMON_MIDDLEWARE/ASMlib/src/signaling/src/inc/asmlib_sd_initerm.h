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

/** @addtogroup sd_initerm sd_initerm
 * @{
 */
/**
 * 
 * @file   sd_initerm.h
 * @author Keren Tal
 * @date   Tue Dec  9 20:56:52 2008
 * 
 * @brief  This module is used for synchronize the init and termination of 
 *         SD component's threads.
 * 
 */

#ifndef SD_INITERM_H
#define SD_INITERM_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */						    
#include "asmlib_sd_os_port.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Init
 * 
 * @return XSTATUS_OK uppon success
 *         XSTATUS_ERROR otherwise
 * 
 * @temporal synchronous, long
 * @sa SD_INITERM_Term
 */
SYSTEM_STATUS SD_INITERM_Init(void);

/** 
 * @brief Register creation of new thred
 * @pre SD_INITERM_Init
 * 
 * @param p_module_name thread identifier name
 * 
 * @temporal synchronous, long 
 * @sa SD_INITERM_ThreadIsUp
 */
void SD_INITERM_ThreadCreated(
     const char *p_module_name);

/** 
 * @brief Thread notification that it was creted
 * @pre SD_INITERM_ThreadCreated
 * 
 * @param p_module_name thread identifier name
 * 
 * @temporal synchronous, immediate
 * @sa SD_INITERM_ThreadCreated, SD_INITERM_ThreadIsDown
 */
void SD_INITERM_ThreadIsUp(
     const char *p_module_name);

/** 
 * @brief Thread notification that it is going down
 * @pre SD_INITERM_ThreadIsUp
 * 
 * @param p_module_name thread identifier name
 * 
 * @temporal synchronous, immediate 
 * @sa SD_INITERM_ThreadIsUp
 */
void SD_INITERM_ThreadIsDown(
     const char *p_module_name);

/** 
 * @brief Terminate 
 * @pre SD_INITERM_Init
 * 
 * 
 * @temporal synchronous, immediate 
 * @sa SD_INITERM_Init
 */
void SD_INITERM_Term(void);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* SD_INITERM_H */

/** @} end addtogroup sd_initerm
 */
