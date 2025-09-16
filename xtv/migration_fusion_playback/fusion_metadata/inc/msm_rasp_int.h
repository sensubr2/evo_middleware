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

#ifndef MSM_RASP_INT_H_
#define MSM_RASP_INT_H_

/******************************************************************************\
  \Include files
\******************************************************************************/

META_STATUS	MSMRaspInit(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MSMRaspSecondInit(void);


/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MSMRaspShutdown(void);


#endif
