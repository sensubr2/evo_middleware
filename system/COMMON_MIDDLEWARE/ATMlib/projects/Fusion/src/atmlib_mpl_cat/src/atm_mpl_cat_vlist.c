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
#include "cdb_value_list.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define	EXIT_IF_NOT_INIT		{ATM_XERR_CHECK_RAISE_P(IsCdbVlistInit, true, status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);}

#define MAX_NUM_VLIST				2U

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool			IsCdbVlistInit = false;
static CDB_VLIST	VlistArray[MAX_NUM_VLIST];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static CDB_VLIST*	GetNewVlist(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE		object_type ,
									  ATMLIB_MPL_CAT_VIEW_VALUE_LIST	*value_list)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_VLIST_New)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VLIST		*vlist = NULL;

	EXIT_IF_NOT_INIT

	ATM_XERR_CHECK_RAISE((object_type > ATMLIB_MPL_CAT_OBJECT_TYPE_UNDEF) &&
						 (object_type <= ATMLIB_MPL_CAT_OBJECT_TYPE_CRD), status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	vlist = GetNewVlist();
	ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	vlist->object_type	= object_type;

	switch(object_type)
	{	/* Set the object first prop - depend on the object_type */
		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN:
			vlist->object_first_prop = ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL;
			break;
		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS:
			vlist->object_first_prop = ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL;
			break;
		case ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE:
			vlist->object_first_prop = ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL;
			break;
		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAI:
			vlist->object_first_prop = ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL;
			break;
         case ATMLIB_MPL_CAT_OBJECT_TYPE_CRD:
            vlist->object_first_prop = ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL;
            break;
		default:
			break;
	}

	*value_list = vlist->handle;

	ATM_EXIT_POINT
	if (status != ATMLIB_MPL_CAT_STATUS_OK)
	{ /* free resources */
		if (vlist != NULL)
		{
			vlist->handle = CDB_HANDLE_ILLEGAL;
		}
	}
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistFree(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistFree)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VLIST		*vlist;

	EXIT_IF_NOT_INIT

	vlist = CDB_VLIST_GetVlistFromHandle(value_list);
	ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	vlist->handle = CDB_HANDLE_ILLEGAL;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetLong(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										  ATMLIB_MPL_CAT_PROP				prop,
										  uint32_t							value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_VLIST_SetLong)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VLIST		*vlist;
	uint32_t			indx;

	EXIT_IF_NOT_INIT

	vlist = CDB_VLIST_GetVlistFromHandle(value_list);		ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop >= vlist->object_first_prop,						   status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop < (vlist->object_first_prop + CDB_VLIST_MAX_PROPS), status, ATMLIB_MPL_CAT_STATUS_ERROR);

	indx = prop - vlist->object_first_prop;
	vlist->values_array[indx] = value;
	vlist->values_type_array[indx] = (vlist->values_type_array[indx] & CDB_VLIST_PROP_OPERAND_BIT_MASK) +
											CDB_VLIST_PROP_TYPE_LONG;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetShort(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										   ATMLIB_MPL_CAT_PROP				prop,
										   uint16_t							value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistSetShort)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VLIST		*vlist;
	uint32_t		indx;

	EXIT_IF_NOT_INIT

	vlist = CDB_VLIST_GetVlistFromHandle(value_list);		ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop >= vlist->object_first_prop,						   status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop < (vlist->object_first_prop + CDB_VLIST_MAX_PROPS), status, ATMLIB_MPL_CAT_STATUS_ERROR);

	indx = prop - vlist->object_first_prop;
	vlist->values_array[indx] = value;
	vlist->values_type_array[indx] = (vlist->values_type_array[indx] & CDB_VLIST_PROP_OPERAND_BIT_MASK) +
											CDB_VLIST_PROP_TYPE_SHORT;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetChar(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										  ATMLIB_MPL_CAT_PROP				prop,
										  uint8_t							value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_VLIST_SetChar)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VLIST		*vlist;
	uint32_t		indx;

	EXIT_IF_NOT_INIT

	vlist = CDB_VLIST_GetVlistFromHandle(value_list);		ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop >= vlist->object_first_prop,						   status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop < (vlist->object_first_prop + CDB_VLIST_MAX_PROPS), status, ATMLIB_MPL_CAT_STATUS_ERROR);

	indx = prop - vlist->object_first_prop;
	vlist->values_array[indx] = value;
	vlist->values_type_array[indx] = (vlist->values_type_array[indx] & CDB_VLIST_PROP_OPERAND_BIT_MASK) +
											CDB_VLIST_PROP_TYPE_CHAR;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetBool(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
										  ATMLIB_MPL_CAT_PROP				prop,
										  bool								value)
{
	return (ATMLIB_MPL_CAT_VlistSetChar(value_list, prop, (uint8_t)value));
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetOperand(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list,
											 ATMLIB_MPL_CAT_PROP			prop,
											 ATMLIB_MPL_CAT_OPERAND			operand)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistSetOperand)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_VLIST		*vlist;
	uint8_t			vlist_prop_operand = 0U;
	uint32_t		indx;

	EXIT_IF_NOT_INIT

	vlist = CDB_VLIST_GetVlistFromHandle(value_list);		ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop >= vlist->object_first_prop,						   status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(prop < (vlist->object_first_prop + CDB_VLIST_MAX_PROPS), status, ATMLIB_MPL_CAT_STATUS_ERROR);

	switch(operand)
	{
		case E_ATMLIB_MPL_CAT_OPERAND_NONE:
			vlist_prop_operand = CDB_VLIST_PROP_OPERAND_NONE;
			break;

		case E_ATMLIB_MPL_CAT_OPERAND_INCREMENT:
			vlist_prop_operand = CDB_VLIST_PROP_OPERAND_INCREMENT;
			break;

		case E_ATMLIB_MPL_CAT_OPERAND_DECREMENT:
			vlist_prop_operand = CDB_VLIST_PROP_OPERAND_DECREMENT;
			break;

		default:
			ATM_LOG_ERROR_1("Not defined operand %d", operand);
			status =  ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			ATM_XERR_GO_ZERO("operand not defined");
			break;
	}

	indx = prop - vlist->object_first_prop;
	vlist->values_type_array[indx] = (vlist->values_type_array[indx] & CDB_VLIST_PROP_TYPE_BIT_MASK) +
											vlist_prop_operand;

	ATM_EXIT_POINT
	return(status);
}

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CDB_VLIST_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_VLIST_Init)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	uint8_t i;

	ATM_LOG_LOW_REPORT_0("Start");
	for(i=0U; i<MAX_NUM_VLIST; i++)
	{
		VlistArray[i].handle = CDB_HANDLE_ILLEGAL;
	}

	IsCdbVlistInit = true;

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_VLIST_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_VLIST_Term)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
	IsCdbVlistInit = false;

	return(status);
}

/*===========================================================================*/
CDB_VLIST*	CDB_VLIST_GetVlistFromHandle(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	handle)
{
	CDB_VLIST	*vlist = NULL;
	uint32_t	indx;

	indx = CDB_HANDLE_INDEX(handle);
	if (indx < MAX_NUM_VLIST)
	{
		vlist = &VlistArray[indx];
	}

	return (vlist);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static CDB_VLIST*	GetNewVlist(void)
/*---------------------------------------------------------------------------*/
{
	static uint32_t		handle_base = CDB_HANDLE_INCREMENT;
	CDB_VLIST			*vlist = NULL;
	uint8_t				i = 0U;

	while ( (i<MAX_NUM_VLIST) && (VlistArray[i].handle != CDB_HANDLE_ILLEGAL) )
	{
		i++;
	}

	if (i<MAX_NUM_VLIST)
	{
		memset(&VlistArray[i], 0, sizeof(CDB_VLIST));
		VlistArray[i].handle = handle_base + i;
		handle_base += CDB_HANDLE_INCREMENT;
		if (handle_base >= CDB_HANDLE_MAX_VALUE)
		{
			handle_base = CDB_HANDLE_INCREMENT;
		}

		vlist = &VlistArray[i];
	}

	return(vlist);
}

