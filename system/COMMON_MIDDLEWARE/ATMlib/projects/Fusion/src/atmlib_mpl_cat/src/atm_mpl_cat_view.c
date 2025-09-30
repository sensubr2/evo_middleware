/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This component is an implementation for campaign
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT)

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h"
#include "string.h"

/* project include files */
#include "atmlib_mpl_cat.h"
#include "cdb_view.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define	EXIT_IF_NOT_INIT			{ATM_XERR_CHECK_RAISE_P(IsCdbViewInit, true, status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);}

#define MAX_NUM_VIEW_OBJECTS				18U


typedef struct _CDB_VIEW
{
	uint32_t					handle;
	ATMLIB_MPL_CAT_SORT_TYPE	sort;
	ATMLIB_MPL_CAT_FILTER_TYPE	filter;
	bool						is_spec;
}CDB_VIEW;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool		IsCdbViewInit = false;
static CDB_VIEW	ViewsArray[MAX_NUM_VIEW_OBJECTS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static CDB_VIEW*	GetNewView(void);
static CDB_VIEW*	GetViewFromHandle(uint32_t	handle);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CreateEmptyViewspec (ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE *view_spec)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CreateEmptyViewspec)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW		*view_obj = NULL;

	EXIT_IF_NOT_INIT

	view_obj = GetNewView();
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	ATM_LOG_LOW_REPORT_1("[handle: 0x%x] Create new view spec", view_obj->handle);
	view_obj->is_spec = true;
	view_obj->filter = ATMLIB_MPL_CAT_FILTER_TYPE_UNDEF;
	view_obj->sort = ATMLIB_MPL_CAT_SORT_TYPE_UNDEF;
	*view_spec = view_obj->handle;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeViewspec(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE	view_spec)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_FreeViewspec)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW		*view_obj;

	EXIT_IF_NOT_INIT

	view_obj = GetViewFromHandle(view_spec);
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(view_obj->is_spec, true, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	ATM_LOG_LOW_REPORT_1("[handle: 0x%x] Free the view object", view_spec);
	view_obj->handle = CDB_HANDLE_ILLEGAL;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SetViewFilterType(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE	view_spec ,
											   ATMLIB_MPL_CAT_FILTER_TYPE		filter )
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SetViewFilterType)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW		*view_obj;

	EXIT_IF_NOT_INIT

	view_obj = GetViewFromHandle(view_spec);
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	view_obj->filter = filter;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SetViewSortType(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE	view_spec ,
											 ATMLIB_MPL_CAT_SORT_TYPE			sort )
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SetViewSortType)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW		*view_obj;

	EXIT_IF_NOT_INIT

	view_obj = GetViewFromHandle(view_spec);
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	view_obj->sort = sort;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_NewView(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE	view_spec ,
									 ATMLIB_MPL_CAT_VIEW_HANDLE			*view)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_NewView)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW	  *view_obj;
	CDB_VIEW	  *view_spec_obj;

	EXIT_IF_NOT_INIT

	view_spec_obj = GetViewFromHandle(view_spec);
	ATM_XERR_CHECK_RAISE(view_spec_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(view_spec_obj->is_spec, true, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	view_obj = GetNewView();
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	view_obj->is_spec = false;
	view_obj->filter = view_spec_obj->filter;
	view_obj->sort = view_spec_obj->sort;
	*view = view_obj->handle;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeView(ATMLIB_MPL_CAT_VIEW_HANDLE	view)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_FreeView)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW		*view_obj;

	EXIT_IF_NOT_INIT

	view_obj = GetViewFromHandle(view);
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(view_obj->is_spec, false, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	ATM_LOG_LOW_REPORT_1("[handle: 0x%x] Free the view object", view);
	view_obj->handle = CDB_HANDLE_ILLEGAL;

	ATM_EXIT_POINT
	return(status);
}

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CDB_VIEW_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_VIEW_Init)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	uint8_t i;

	ATM_LOG_LOW_REPORT_0("Start");

	for (i=0U; i<MAX_NUM_VIEW_OBJECTS; i++)
	{
		ViewsArray[i].handle = CDB_HANDLE_ILLEGAL;
	}
	IsCdbViewInit = true;

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_VIEW_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_VIEW_Term)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
	IsCdbViewInit = false;

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_VIEW_GetFilterType(ATMLIB_MPL_CAT_VIEW_HANDLE	handle,
									 ATMLIB_MPL_CAT_FILTER_TYPE *filter_type)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_VIEW_GetFilterType)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW	  *view_obj;

	view_obj = GetViewFromHandle(handle);
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(view_obj->is_spec, false, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	*filter_type = view_obj->filter;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_VIEW_GetSortType(ATMLIB_MPL_CAT_VIEW_HANDLE	handle,
								   ATMLIB_MPL_CAT_SORT_TYPE		*sort_type)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_VIEW_GetSortType)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VIEW	  *view_obj;

	view_obj = GetViewFromHandle(handle);
	ATM_XERR_CHECK_RAISE(view_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(view_obj->is_spec, false, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	*sort_type = view_obj->sort;

	ATM_EXIT_POINT
	return(status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static CDB_VIEW*	GetNewView(void)
/*---------------------------------------------------------------------------*/
{
	static uint32_t		handle_base = CDB_HANDLE_INCREMENT;
	CDB_VIEW			*view = NULL;
	uint8_t					i = 0U;

	while ( (i<MAX_NUM_VIEW_OBJECTS) && (ViewsArray[i].handle != ATMLIB_MPL_CAT_HANDLE_INVALID) )
	{
		i++;
	}

	if (i<MAX_NUM_VIEW_OBJECTS)
	{
		memset(&ViewsArray[i], 0, sizeof(CDB_VIEW));
		ViewsArray[i].handle = handle_base + i;
		handle_base += CDB_HANDLE_INCREMENT;
		if (handle_base >= CDB_HANDLE_MAX_VALUE)
		{
			handle_base = CDB_HANDLE_INCREMENT;
		}

		view = &ViewsArray[i];
	}

	return(view);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static CDB_VIEW*	GetViewFromHandle(uint32_t	handle)
/*---------------------------------------------------------------------------*/
{
	CDB_VIEW	*view = NULL;
	uint32_t	indx;

	indx = CDB_HANDLE_INDEX(handle);
	if (indx < MAX_NUM_VIEW_OBJECTS)
	{
		view = &ViewsArray[indx];
	}

	return (view);
}



