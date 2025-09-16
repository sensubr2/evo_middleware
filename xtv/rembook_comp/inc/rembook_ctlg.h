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
*  File Name           :  rembook_ctlg.h
*  Author              :  Michal Kastner
*  Originated          :  22/07/04
*  Description         :  The REMBOOK's Catalog Interface
******************************************************************************/
#ifndef _REMBOOK_CTLG_H_
#define _REMBOOK_CTLG_H_

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CtlgInit(void);
/*!<
  \Description: Initializes the rembook_ctlg module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS REMBOOK_CtlgTerm(void);
/*!<
\Description: Shuts off the rembook_ctlg module
\Parameters:  None
\Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CtlgBook( _in_ REMBOOK_EVENT rembook_event);
/*!<
  \Description: Books an event whic hwas recieved from a remote booking command
  \Parameters:  None
      \- rembook_event : The event to be booked
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

#endif
