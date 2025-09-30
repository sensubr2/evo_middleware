/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef _PANORAMA_MWF_H_
#define _PANORAMA_MWF_H_


/** 
* @addtogroup  PANORAM_MWF
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/

#include "sysinit_common.h"


/*****************************************************************************\
Definitions
\*****************************************************************************/

/*****************************************************************************\
Definitions
\*****************************************************************************/

/*****************************************************************************\
Functions prototypes
\*****************************************************************************/

/** @brief	Initialises the PANORAMA_MWF interface.
*  @retval Returns #PANORAMA_MWF_STATUS_OK if successful
*  @retval Other return value #PANORAMA_MWF_STATUS_FAILURE
*  
*/

SYSTEM_STATUS PANORAMA_MWF_Init(void);
SYSTEM_STATUS PANORAMA_MWF_InitTheCb(void);
SYSTEM_STATUS PANMW_UAM_Init(void);

/**@brief	Terminates the PANORAMA_MWF interface
*/
void PANORAMA_MWF_Terminate(void);
void PANORAMA_MWF_TerminateTheCb(void);
void PANMW_UAM_Term(void);

/* @} */

#endif /* _PANORAMA_MWF_H_ */
