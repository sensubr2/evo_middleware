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
*  File Name           :  rembook_ntfy.h
*  Author              :  Michal Kastner
*  Originated          :  22/07/04
*  Description         :  The REMBOOK's Notify Interface
******************************************************************************/
#ifndef _REMBOOK_NTFY_H_
#define _REMBOOK_NTFY_H_

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyInit(void);
/*!<
  \Description: Initializes the rembook_ntfy module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS REMBOOK_NtfyTerm(void);
/*!<
\Description: Shuts off the embook_ntfy module
\Parameters:  None
\Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyStart(void);
/*!<
  \Description: Starts the rembook_ntfy module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyProcessMsg( _in_ XMSG* p_msg);
/*!<
  \Description: Processes the recieved message
  \Parameters:
      \- p_msg : a pointer to the recieved message
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyProcessCmd( _in_ REMBOOK_COMMAND* rembook_cmd);
/*!<
  \Description: Processes a remote booking command
                NOTE - this function is implemented in rembook.c and is
                called by rembook_ntfy.c when needed
  \Parameters:
      \- rembook_cmd : a pointer to the command to be processed
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

#endif



