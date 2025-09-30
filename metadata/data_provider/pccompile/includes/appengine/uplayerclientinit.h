/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  unified player related interfaces                   *
*  File Name           :  uplayerclientinit.h                                 *
*  Author              :  Guruprasad Jois                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Unified Player           *
*                                                                             *
*                      :                                                      *
******************************************************************************/
#ifdef FEATURE_CONTENT_STREAMING

#ifndef _UPLAYERCLIENTINIT_H_
#define _UPLAYERCLIENTINIT_H_

/*********************************************************************/
/* Function: XPLAYERCLIENTINIT_Init                                  */
/*                                                                   */
/* Description:  function to initialise the XTV unified player       */
/*                                                                   */
/* Returns:      PLAYER_STATUS_OK if success                         */
/*               else other player errors                            */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS UPLAYERCLIENTINIT_Init(void);


/*********************************************************************/
/* Function: XPLAYERCLIENTINIT_Term                                  */
/*                                                                   */
/* Description:  function to terminate the XTV unified player        */
/*                                                                   */
/* Returns:      PLAYER_STATUS_OK if success                         */
/*               else other player errors                            */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS UPLAYERCLIENTINIT_Term(void);

#endif

#endif /* FEATURE_CONTENT_STREAMING */