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
*  File Name           :  rembook.h
*  Author              :  Michal Kastner
*  Originated          :  22/06/04
*  Description         :  The REMBOOK interface
******************************************************************************/
#ifndef _REMBOOK_H_
#define _REMBOOK_H_

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_Init(void);
/*!<
  \Description: Initializes the REMBOOK module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS REMBOOK_Term(void);
/*!<
\Description: Shuts off the REMBOOK component
\Parameters:  None
\Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_Start(void);
/*!<
  \Description: Starts the REMBOOK module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_ProcessMsg( _in_ XMSG* p_msg);
/*!<
  \Description: Processes the recieved message
  \Parameters:
      \- p_msg : a pointer to the recieved message
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

#endif
