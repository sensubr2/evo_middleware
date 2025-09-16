/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _BDLMGR_COMMON_H_
#define _BDLMGR_COMMON_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "type.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"
#include "chunk_stat.h"
#include "xpvr_bdl_types.h"
#include "xpvr_ms_bdl.h"
#include "xpvr_bdlmgr_bdl.h"

#ifdef XTVSER_DAI_BDL_DELIVERY
#include "diag_log.h"
#include "diag_pmon.h"
#endif

#include "apixdbg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define BDLMGR_MAX_OPEN_CES ( XPVR_BDL_MAX_CE_NUMBER * XPVR_BDL_MAX_TE_NUMBER)
/*
#define BDLMGR_MAX_OPEN_TES 2
*/
/*The threshold is 99% of size - in order not to lost precition we make the calculation gradually*/
#define BDLMGR_PARTIAL_THRESHOLD(size) ( (((size*9)/10)*11)/10 ) /*99%*/

typedef XULONG BDLMGR_CE_STATUS; 

#define BDLMGR_CE_STATUS_NOT_READY          0x00000000
#define BDLMGR_CE_STATUS_CONTENT_REQUESTED  0x00000001
#define BDLMGR_CE_STATUS_CONTENT_PARTIAL    0x00000002
#define BDLMGR_CE_STATUS_CONTENT_SUSPENDED  0x00000004
#define BDLMGR_CE_STATUS_CONTENT_FAILED     0x00000008
#define BDLMGR_CE_STATUS_CONTENT_ACQUIRED   0x00000010
#define BDLMGR_CE_STATUS_CA_REQUESTED       0x00000020
#define BDLMGR_CE_STATUS_CA_STOPPED         0x00000040
#define BDLMGR_CE_STATUS_CA_ACQUIRED        0x00000080
#define BDLMGR_CE_STATUS_INDEX_REQUESTED    0x00000100
#define BDLMGR_CE_STATUS_INDEX_STOPPED      0x00000200
#define BDLMGR_CE_STATUS_INDEX_ACQUIRED     0x00000400
#define BDLMGR_CE_STATUS_CATALOG_REQUESTED  0x00000800
#define BDLMGR_CE_STATUS_CATALOG_STOPPED    0x00001000
#define BDLMGR_CE_STATUS_CATALOG_ACQUIRED   0x00002000
#define BDLMGR_CE_STATUS_IMPORT_REQUESTED   0x00004000
#define BDLMGR_CE_STATUS_IMPORT_STOPPED     0x00008000
#define BDLMGR_CE_STATUS_IMPORT_SUCCEED     0x00010000
#define BDLMGR_CE_STATUS_DATA_REQUESTED     0x00020000
#define BDLMGR_CE_STATUS_DATA_ACQUIRED      0x00040000
/*   ********  Update the following defines if you update the bitmask! *******  */
#define BDLMGR_CE_LOADED_ALL                (BDLMGR_CE_STATUS_CONTENT_REQUESTED|BDLMGR_CE_STATUS_CONTENT_ACQUIRED| \
                                             BDLMGR_CE_STATUS_INDEX_REQUESTED|BDLMGR_CE_STATUS_INDEX_ACQUIRED)
                                             
#define BDLMGR_CE_READY_FOR_IMPORT          (BDLMGR_CE_STATUS_CONTENT_REQUESTED|BDLMGR_CE_STATUS_CONTENT_ACQUIRED| \
                                             BDLMGR_CE_STATUS_INDEX_REQUESTED|BDLMGR_CE_STATUS_INDEX_ACQUIRED)
                                             
#define BDLMGR_CE_COMPLETED                 (BDLMGR_CE_STATUS_CONTENT_REQUESTED|BDLMGR_CE_STATUS_CONTENT_ACQUIRED| \
                                             BDLMGR_CE_STATUS_INDEX_REQUESTED|BDLMGR_CE_STATUS_INDEX_ACQUIRED| \
                                             BDLMGR_CE_STATUS_IMPORT_REQUESTED|BDLMGR_CE_STATUS_IMPORT_SUCCEED)
/*This should be use to clean the CE status property except to the peresistent one*/ /*Updated for the case of downloading  second time*/
#define BDLMGR_CE_NOT_PERSISTENT_FLAGS      (BDLMGR_CE_STATUS_CONTENT_SUSPENDED| BDLMGR_CE_STATUS_INDEX_STOPPED| \
											 BDLMGR_CE_STATUS_CA_REQUESTED|BDLMGR_CE_STATUS_CA_STOPPED| \
                                             BDLMGR_CE_STATUS_CA_ACQUIRED|BDLMGR_CE_STATUS_CATALOG_REQUESTED| \
                                             BDLMGR_CE_STATUS_CATALOG_STOPPED|BDLMGR_CE_STATUS_CATALOG_ACQUIRED)
#define LDR_STATUS_LOADING_ABORTED      0
#define LDR_STATUS_LOADED               1
#define LDR_STATUS_RELEASED             2
#define LDR_STATUS_IMPORT_FAILED        3
#define LDR_STATUS_IMPORT_COMPLETED     4

typedef XSTATUS LDR_STATUS;

#define INDEX_OBJECT_FILE_NAME "bdl_md.idx"

typedef struct _CE_INFO 
{
    XUCHAR filepath[XFILE_NAME_MAX_LEN];
    XULONG actual_size;     /*relevant only in the end of recording*/
	XULONG expected_size_kb;      /* most significant word of 64bits content size */
    XULONG expected_size_low;      /* least significant word of 64bits content size */
} CE_INFO;

#ifdef XTVSER_DAI_BDL_DELIVERY
extern DIAG_LOG_uiSegmentId_t BDLM_diag_segment_id;
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PKGFUNC XSTATUS BDM_RetrieveCEInfo(_in_ XCATHANDLE ctlg_handle,_in_ XPROGRAM_ID prog_id,_out_ CE_INFO *ce_info);
PKGFUNC XSTATUS BDM_GetStatus(_in_ XCATHANDLE ctlg_handle,_in_ XPROGRAM_ID prog_id,_out_ BDLMGR_CE_STATUS *status_flag);

#endif /* _BDLMGR_COMMON_H_ */

