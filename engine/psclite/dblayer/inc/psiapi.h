/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*****************************************************************************
*                                                                             *
*  Project Name        :  PSC Lite                                            *
*  Task/Module Name    :                                                      *
*  File Name           :  psiapi.h                                            *
*  Author              :  Ravikumara Siddappa                                 *
*  Originated          :  21/01/2014                                          *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#ifndef _PSIAPI_H_
#define _PSIAPI_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#ifdef FEATURE_LIVE_DB_SUPPORT

/*===========================================================================*/
/** @brief Function to register callback.
*/
/*===========================================================================*/
void PSCLITE_SI_INFO_RegisterServiceTypeClbk(_in_ PSC_SrvcTypeFrmSrvcRef callback);
#endif
#endif
