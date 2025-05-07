/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _PCDB_XCATALOG_CONFIG_H_
#define _PCDB_XCATALOG_CONFIG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "Xdebug_ng.h"
#include "X37_ctlg.h"
#include "ctlg_tr_iface.h"
#include "PcdbXCatalogConfig.h"
#include "xtvser_common.h"
#include "Xinfo.h"
#include "Ctlg_tr_iface.h"
#include "Ctlg.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _sXCatEntry_PCSDTest {
	XULONG		start_time;
	XULONG		duration;	
	XULONG      series_id;
	XUCHAR		genre;
	XUCHAR		subgenre;
	XULONG		rating;
	XUCHAR 		stream_def;
    XULONG 		booking_type;
    XBOOL 		IS_PDL;
	XUSHORT 	Booking_Strategy;
	XLOCATOR 	Locator;
}sXCatEntry_PCSDTest;


/*****************************************************************************\
  \Exports
\*****************************************************************************/

extern sXCatEntry_PCSDTest TestEntry[349];	
extern XUCHAR Synopsis_arr[349][255];
extern XUCHAR EvntNam_arr[507][63];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/

void Pcdb_AddItem(XCATHANDLE hCatalog, XCATALOG_RECORD_RES* pRecord,
								XPROGHANDLE* phProgram,  XUSHORT UT_Index);
/*===========================================================================*/

void Pcdb_ClearTestConfig(void);

/*===========================================================================*/

XSTATUS Pcdb_SetTestConfig(void);


/*===========================================================================*/
/**  @brief Adds the common tests to CUnits suites
  *
  *  @param[in] bCheckErrors if set to XTRUE, then the error conditions can be 
				checked. The value should be set to XTRUE only in release mode 
				or  in non-assert mode, because error conditions can cause 
				assertions in the code
  */
#endif /*_PCDB_XCATALOG_CONFIG_H_*/
