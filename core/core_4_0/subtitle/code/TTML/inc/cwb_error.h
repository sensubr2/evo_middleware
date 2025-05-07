#ifndef  _CWB_ERROR_H_
#define  _CWB_ERROR_H_

/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
** PROJECT   	:
** PACKAGE  	:
**
** COMPONENT	: CWB
** IDENTIFIER	:
**
** CREATION 	:
** AUTHOR	    :
**
** DESCRIPTION	: 
**   Declarations publiques du type erreur.
*/
 


#include "cwb_friend.h"

/*******************************************************************************
++******************************************************************************
 
TYPE:
   CWB_Error - type representant les erreurs generees par les fonction
               d'allocation
 
DESCRIPTION:
   Cet enumere represente les erreurs generees par les fonction d'allocation.
 
VALEURS PREDEFINIES:
   CWB_SUCCESS
      Aucune erreur.
   CWB_BAD_...
      Une erreur c'est produite, l'explication de l'erreur est particuliere
      pour chaque fonction.
 
--******************************************************************************
*******************************************************************************/
 
typedef enum {
   CWB_SUCCESS = 0,
   CWB_BAD_ALLOC,
   CWB_BAD_FREE,
   CWB_BAD_OBJECT,
   CWB_BAD_STATUS,
   CWB_BAD_USE,
   CWB_BAD_VALUE,
   CWB_BAD_QUEUE,
   CWB_BAD_TYPE,
   CWB_QUEUE_FULL,
   CWB_QUEUE_EMPTY
} CWB_Error;


#endif /*_CWB_ERROR_H_*/
