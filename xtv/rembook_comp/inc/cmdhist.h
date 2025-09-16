/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  BgBook - Background Booking
*  File Name           :  cmdhidt.h
*  Author              :  Michal Kastner
*  Originated          :  22/06/04
*  Description         :
*					   :
*                      :
******************************************************************************/
#ifndef _CMDHIST_H_
#define _CMDHIST_H_

/******************************************************************************/

/******************************************************************************\
\Definitions	
\******************************************************************************/

typedef XULONG  CMDHIST_COMMAND_ID;
typedef XULONG  CMDHIST_EXPIRATION;

#define CMDHIST_SCHEMA   0	/* CmdHist schema version */

/*===========================================================================*/
PUBFUNC XSTATUS CMDHIST_Init(void);
/*!<
  \Description: Initializes the CMDHIST module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS CMDHIST_Term(void);
/*!<
\Description: Shuts off the CMDHIST module
\Parameters:  None
\Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CMDHIST_FindCommand( _in_ CMDHIST_COMMAND_ID command_id, _in_ CMDHIST_EXPIRATION expiration, _out_ XBOOL *found);
/*!<
  \Description: Finds a non-expired command in the CMDHIST DB
  \Parameters:
      \- command_id :   the command to search
      \- found :        XTRUE if command found, XFALSE otherwise
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CMDHIST_AddCommand( _in_ CMDHIST_COMMAND_ID command_id, _in_ CMDHIST_EXPIRATION expiration);
/*!<
  \Description: Adds a command to the CMDHIST DB
  \Parameters:
      \- command_id :   the command to be added
      \- expiration :        the expiration of the added command
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/


#endif
