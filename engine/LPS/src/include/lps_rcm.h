/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_rcm.h
 *  \brief LPS RESOURCE CONFLICT MANAGEMENT.
 *
 *  Interfaces to LPS internal modules for accessing the conflict management
 *  services
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_RCM_H_
#define _LPS_RCM_H_


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

/*******************************************************************************/
/* Function: LPSRCM_InitGlobals                                                */
/*                                                                             */
/* Description: Function To Initialize Unitialized global variables            */
/*                                                                             */
/* Returns:                                                                    */
/*                                                                             */
/*Parameters:                                                                  */
/*                                                                             */
/*******************************************************************************/
void LPSRCM_InitGlobals(void);

/********************************************************************************/
/*                                                                              */
/*  Function Name   : LPSRCM_Init                                               */
/*  Description     : Initalization of RCM Module                               */
/*                                                                              */
/*  Parameters      : None                                                      */
/*                                                                              */
/*  Returns         : STATUS value                                              */
/*                                                                              */
/********************************************************************************/
XSTATUS LPSRCM_Init(void);

/********************************************************************************/
/*                                                                              */
/*  Function Name   : LPSRCM_DeInit                                             */
/*  Description     : Uninitalization of RCM Module                             */
/*                                                                              */
/*  Parameters      : None                                                      */
/*                                                                              */
/*  Returns         : STATUS value                                              */
/*                                                                              */
/********************************************************************************/
XSTATUS LPSRCM_DeInit(void);
#endif /* _LPS_RCM_H_ */

