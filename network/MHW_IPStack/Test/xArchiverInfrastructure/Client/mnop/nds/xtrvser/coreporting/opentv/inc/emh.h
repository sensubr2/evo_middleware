/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

/*****************************************************************************/
#ifndef _EMH_H_
#define _EMH_H_

PKGFUNC XSTATUS EMH_Init (void);

PKGFUNC XSTATUS EMH_ReceiveMessage (_in_  XMSG  *msg);

XSTATUS XMW_SEMS_GetEventHandle(_in_ const XLOCATOR_EVENT *event_ref,
								 	  _out_ MW_SEMS_HANDLE *pMw_event_handle);

XSTATUS XMW_SEMS_GetEventLocator(_in_ MW_SEMS_HANDLE	 mw_event_handle,
								  _out_ XLOCATOR_EVENT *pEvent_ref);

#endif /* _EMH_H_ */
