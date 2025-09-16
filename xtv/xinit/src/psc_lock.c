	/*****************************************************************************/
	/*
	Copyright (c) NDS Limited 2005

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xdebug.h"
#include "xinit.h"
#include "xinit_version.h"
#include "xinit_common.h"
#include "pscser_common.h"
#include "xsetup.h"
#include "xmwinit.h"
#include "xinfo.h"
#include "meta_def.h"
#include "ctlg.h"
#include "xsched.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#include "tdate.h"
#include "type2str.h"
#include "xca.h"
#include "caconvert.h"
#include "ppvman.h"
#include "xutils.h"
#include "xporting.h"
#include "xutils.h"
#include "pvr.h"
#include "play.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "bgtask.h"
#include "pvr_type2str.h"
#include "xinit_int.h"
#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__) /* OpenTv compilation */
#include "ocp.h"
#endif
#include "x37_common.h"
#include "x37_init.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* file name for debug prints */
#define _FILE_NAME_ "PSC_LOCK"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE("psc_lock.c", XINIT)


/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_Lock (void) // replace with pvr_lock (psc_rcm calls)
{
	XDEBUG_DEFINE_FUNC(PSCMAIN_Lock)

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* if PSC is in fatal error don't attempt lock - temporary code for supporting behaviour in fatal error until a more
	 	robust lock solution will be implemented */
	stat = PSC_GetFatalError();
	if (stat != X_OK) {
		return X_OK;
	}
	/* obtain a catalog handle */
	if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
	}
	/* do the actual lock, if the catalog is not available, currently do not lock assuming the psc is in initialization time */
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	} else if (stat == E_CATALOG_NULL_POINTER) {
		stat = X_OK;
	}
	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_Unlock (void)
{
	XDEBUG_DEFINE_FUNC(PSCMAIN_Unlock)

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* if PSC is in fatal error don't attempt lock - temporary code for supporting behaviour in fatal error until a more
	 	robust lock solution will be implemented */
	stat = PSC_GetFatalError();
	if (stat != X_OK) {
		return X_OK;
	}
	/* obtain a catalog handle */
	if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
	}
	/* do the actual unlock, if the catalog is not available, currently do not unlock assuming the psc is in initialization time */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	} else if (stat == E_CATALOG_NULL_POINTER) {
		stat = X_OK;
	}
	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}
