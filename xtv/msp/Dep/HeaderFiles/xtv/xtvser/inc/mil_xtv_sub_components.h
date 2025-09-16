/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV component ids for milestones include header file

  ===========================================================================

  Written by Ilan Cohen
  12/1/2007
\*****************************************************************************/

#ifndef _MIL_XTV_SUB_COMPONENTS_H_
#define _MIL_XTV_SUB_COMPONENTS_H_

#ifdef XDEBUG_MILESTONES

#include "mil_debug_api.h"
#include "mil_components.h"
#ifndef MS_COMPONENTS_ID
#define MS_COMPONENTS_ID MS_COMP_XTV
#endif


typedef enum {
	/* _MIL_G_PSC, */
	/* _MIL_G_CTLG = 1, *//*
	_MIL_G_XSET,
*/	_MIL_G_PSCM = 1,
	_MIL_G_PVR, /*
	_MIL_G_PANL,
*/	_MIL_G_RCM,
	_MIL_G_MDI,/*
	_MIL_G_OCP,
	_MIL_G_BRIG,
	_MIL_G_XUTL,
*/	_MIL_G_XPSH,/*
	_MIL_G_BDOM,
*/	_MIL_G_CRID,
	_MIL_G_REMB,
	_MIL_G_XDB, /*
	_MIL_G_XOS,
*/	_MIL_G_XDEV,
	_MIL_G_SERS,/*
	_MIL_G_XFS,
	_MIL_G_HIST,
*/	_MIL_G_DBG, /*,
	_MIL_G_SSP,
	_MIL_G_XTVP,
	_MIL_G_XBGT,
	_MIL_G_XCLT, */
	_MIL_G_XRPC /*
	_MIL_G_STB,
	_MIL_G_RIPC */

} _COMP_GROUP;
#endif /* XDEBUG_MILESTONES */

#endif                                  /* _MIL_XTV_SUB_COMPONENTS_H_ */
