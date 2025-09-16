/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Media Session Provider (MSP)
*  File Name			:	mspinc.h
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Common Includes for MSP Component.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef MSPINC_H
#define MSPINC_H

#include "cobject.hpp"
#include "c64.hpp"
#include "clist.hpp"
#include "cloggedobject.hpp"
#include "ctime.hpp"
#include "csemaphore.hpp"
#include "cmutex.hpp"
#include "clock.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef  ENABLE_EMD
#include "system_common.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_api.h"
#endif

#include "msptypes.h"
#include "mspif.h"
#include "xporting.h"
#include "xtvser_common.h"
#include "ip_defs.h"
#include "ctm_control.h"
#include "ctm_listener.h"
#include "impexp.h"
#include "rcm.h"
#include "ctlg_msp.h"
#include "mspinttypes.h"
#include "memhelper.h"
#include "FLM.h"
#include "xsetup.h"

#ifdef ENABLE_SYNC_AND_GO
#include "apicontext.h"
#include "apievent.h"
#include "apiinit.h"
#include "apicommon.h"
#include "content_util.h"
#include "uplayer.h"
#endif

#ifdef __cplusplus
}
#endif

// Avoid inclusion of headers after memhelper.h
// The macros seem to affect standard headers in some cases

#endif
