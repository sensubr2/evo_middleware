#ifndef _PPCSR_H
#define _PPCSR_H
/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "ppc_types.h"
#include "ppc_source_key.h"

/* For PpcMON: Source Monitoring API */
PKGFUNC XSTATUS PpcSR_MonitorSources(PPC_SOURCE_LIST source_list,
									 PPC_SOURCE_KEY source_key);

PKGFUNC XSTATUS PpcSR_UnmonitorSources(PPC_SOURCE_LIST source_list,
									   PPC_SOURCE_KEY source_key);

#endif
