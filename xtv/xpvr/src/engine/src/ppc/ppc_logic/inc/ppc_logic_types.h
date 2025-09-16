/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PPC Logic Types include file
			This file for use by PPC Framework to define project-specific
			ppc logic data.

  ===========================================================================
  \File       : ppc_logic_types.h
  \Created    : Dec 18, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _PPC_LOGIC_TYPES_
#define _PPC_LOGIC_TYPES_

#include "xtvtypes.h"

/* 
 * The following number indicates to PPC Services the maximum number of
 * registered services needed by the PPC Logic.
 */
#define PPC_LOGIC_SERVICES_MAX 1
#define PPC_BITRATE_AVARAGE_ENTRIES_MAX 30

/* 
 * The following defines the data type of PPC Logic private data
 * which can be stored by PPC Services for each monitor
 */
typedef struct _PPC_LOGIC_PRIVATE_DATA {
	XBOOL	message_sent;
	XBOOL	meta_data_received;
    XBOOL   is_Pre_T0;
	XI64	TargetResident_Bytes;
	XI64	TargetFuture_Bytes;
	XDURATION FinalDownload_MSec;
  XDURATION  MinPlayDuration_MSec;
  XDURATION  MinPlayFutureDuration_MSec;
	XI64    LastDownloadRate_BPMS[PPC_BITRATE_AVARAGE_ENTRIES_MAX];
	XI64    SumOfLastDownloadRate_BPMS;
	XULONG IndexCounter;
	XDURATION	TimeOfPBNotification;
} PPC_LOGIC_PRIVATE_DATA;
#endif
