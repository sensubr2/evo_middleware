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
*  File Name           :  rembook_hist.h
*  Author              :  Michal Kastner
*  Originated          :  22/06/04
*  Description         :  The REMBOOK's History Interface
******************************************************************************/
#ifndef _REMBOOK_HIST_H_
#define _REMBOOK_HIST_H_

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdHistInit(void);
/*!<
  \Description: Initializes the rembook_hist module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS REMBOOK_CmdHistTerm(void);

/*!<
\Description: Shuts off the CmdHist module of the REMBOOK component
\Parameters:  None
\Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdHistFind( _in_ REMBOOK_COMMAND_ID command_id,
                                     _in_ REMBOOK_CMD_EXPIRY_DATE comman_expiry,
                                     _out_ XBOOL *found);
/*!<
  \Description: Finds a command in the command history DB, the key is command_id + expiration
  \Parameters:
      \- command_id :       The command to look for
      \- command_expiry :   The expiration to look for
      \- found :        XTRUE if the command was found, XFALSE otherwise
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdHistAdd( _in_ REMBOOK_COMMAND_ID command_id, _in_ REMBOOK_CMD_EXPIRY_DATE expiration);
/*!<
  \Description: Adds a command to the command history DB
  \Parameters:
      \- command_id :   The command to add
      \- expiration :   The expiration time of the command
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

#endif
