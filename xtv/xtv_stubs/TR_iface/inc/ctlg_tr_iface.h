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

#ifndef _ctlg_tr_iface_h_
#define _ctlg_tr_iface_h_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "ctype.h"
#include "xerror.h"
#include "xgeneral.h"
#include "xtvser_common.h"
#include "xtvser_comp_ids.h"
#include "x37_common.h"
#include "x37_common_version.h"
#include "x37_ctlg.h"
#include "xinfo.h"

#include "TestResource_test_support.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _XCATALOG_VIEW_RES
{
	XCATHANDLE m_hCatalog;
	int m_nItemsCount;
	filterFUNC	m_filter;
	sortFUNC	m_sort;
	int			m_nViewUniqueID;
}XCATALOG_VIEW_RES;

typedef struct _XCATALOG_RECORD_RES
{
	XPROGHANDLE m_hProgram;
	int m_nRowUniqueID;
	XBOOL m_bDeleted;
	XBOOL m_bRBItem;
	XULONG m_nProgramSize;
}XCATALOG_RECORD_RES;

typedef enum _XCAT_RES_PROP_TYPE
{
	E_XCAT_RES_PROP_TYPE_NONE,
	E_XCAT_RES_PROP_TYPE_LONG,
	E_XCAT_RES_PROP_TYPE_BOOL,
	E_XCAT_RES_PROP_TYPE_DATA,

	E_XCAT_RES_PROP_TYPE_LAST
}XCAT_RES_PROP_TYPE;

typedef union _XCAT_RES_PROP_UNION
{
	XULONG m_nULong;
	XBOOL m_bBool;
	int m_nDataUniqueID;
}XCAT_RES_PROP_UNION;

typedef struct _XCATALOG_PROP_RES
{
	XCATALOG_PROP m_nPropID;
	XCAT_RES_PROP_TYPE m_ePropType;
	XCAT_RES_PROP_UNION m_Value;
}XCATALOG_PROP_RES;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XCAT_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC void XCAT_RES_TestsFree(void);

/*===========================================================================*/
PUBFUNC XSTATUS XCAT_RES_Lock();

/*===========================================================================*/
PUBFUNC XSTATUS XCAT_RES_Unlock();

/*===========================================================================*/
PUBFUNC XCATALOG_VIEW_RES* XCAT_RES_FindCatalog(XCATHANDLE hCatalog, void** ppPos);

/*===========================================================================*/
PUBFUNC XCATALOG_RECORD_RES* XCAT_RES_FindRecord(XPROGHANDLE hProgram, void** ppPos);

/*===========================================================================*/
PUBFUNC XCATALOG_PROP_RES* XCAT_RES_FindProp(int nRow, XCATALOG_PROP nPropId, void** ppPos);

/*===========================================================================*/
PUBFUNC XUCHAR* XCAT_RES_FindData(int nUniqueID, int* pSize, void** ppPos);

/*===========================================================================*/
PUBFUNC XBOOL XCAT_RES_FindProgHandle(XPROGHANDLE hProgram, int viewId, void** ppPos);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XCAT_RES_GetCatalogCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XCAT_RES_GetViewTypeID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XCAT_RES_GetRecordTypeID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XCAT_RES_GetDataTypeID(void);

/*===========================================================================*/
PUBFUNC XSTATUS	XCAT_RES_SORT(XCATALOG_VIEW_RES* pCat);

/*===========================================================================*/
PUBFUNC XSTATUS	XCAT_RES_SORT_PROG(XCATALOG_VIEW_RES* pCat, XPROGHANDLE prog_handle);

/*===========================================================================*/
PUBFUNC XSTATUS XCAT_RES_REFRESH_VIEWS(XPROGHANDLE prog_handle);

#endif /*_ctlg_tr_iface_h_*/
