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
#include "systemutil_thread.h"

/* project include files */
#include "atmlib_mpl_cat.h"
#include "cdb_sspec.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define	EXIT_IF_NOT_INIT			{ATM_XERR_CHECK_RAISE_P(IsCdbSspecInit, true, status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);}

#define MAX_NUM_SSPEC		3U

/* SELECT_TYPE_ALL */
#define SELECT_ALL__IS_OBSOLETE_POS						0
#define SELECT_ALL__INST_REFERENCE_COUNT_POS			1
#define SELECT_ALL__INST_IN_USE_COUNT_POS				2
#define SELECT_ALL__INST_IS_NEW_POS						3
#define SELECT_ALL__CAMP_LAST_IMPRESSION_DATE_POS		4
#define SELECT_ALL__CAMP_CMP_TYPE               		5

/* SELECT_TYPE_CMP_CAMPAIGN */
#define SELECT_CMP_CAMP__CMP_CAMPAIGN_ID_POS			0
/* SELECT_TYPE_ADS_CAMPAIGN	*/
#define SELECT_ADS_CAMP__ADS_CAMPAIGN_ID_POS			0
#define SELECT_ADS_CAMP__ADS_IS_OBSOLETE_POS			1
/* SELECT_TYPE_ADS_ADS */
#define SELECT_ADS_ADS__ADS_CAMPAIGN_ID_POS				0
#define SELECT_ADS_ADS__ADS_AD_ID_POS					1
/* SELECT_TYPE_INST_INSTANCES */
#define SELECT_INST_INST__INST_AD_INSTANCE_ID_POS		0
#define SELECT_INST_INST__INST_REFERENCE_COUNT_POS		1
#define SELECT_INST_INST__INST_IN_USE_COUNT_POS			2
/* SELECT_TYPE_CAI_CAMPAIGN */
#define SELECT_CAI_CAMP__CAI_CAMPAIGN_ID_POS			0
#define SELECT_CAI_CAMP__CAI_IS_OBSOLETE_POS			1
/* SELECT_TYPE_CAI_INSTANCE*/
#define SELECT_CAI_INST__CAI_CAMPAIGN_ID_POS			0
#define SELECT_CAI_INST__CAI_AD_ID_POS					1
#define SELECT_CAI_INST__CAI_AD_INSTANCE_ID_POS			2
/* SELECT_TYPE_JOIN_CAMPAIGN */
#define SELECT_JOIN_CAMP__INST_ADS_CAMPAIGN_ID_POS		0
#define SELECT_JOIN_CAMP__INST_ENCODING_PROFILE_POS		1
#define SELECT_JOIN_CAMP__INST_REF_COUNT_POS		    2
#define SELECT_JOIN_CAMP__INST_AVAILABILITY_STATUS_POS  3
/* SELECT TYPE Campaign Recovery Data */
#define SELECT_CRD_CAMP__CRD_CAMPAIGN_ID_POS		    0
/* SELECT TYPE Campaign Recovery Data expiration date */
#define SELECT_CRD_CAMP__CRD_EXPIRATION_DATE_POS		0
/* SELECT_TYPE_CMP_COPY_ROTATION */
#define SELECT_CMP_CR__CAMPAIGN_ID_POS	                0
#define SELECT_CMP_CR__IS_COPY_ROTATION_CMP_POS	        1
/* SELECT_TYPE_CAI_CAMPAIGN_ADS*/
#define SELECT_CAI_CAMPADS__CAI_CAMPAIGN_ID_POS         0
#define SELECT_CAI_CAMPADS__CAI_AD_ID_POS               1
/* SELECT_TYPE_CAI_CAMPAIGN_INSTANCE*/
#define SELECT_CAI_CAMPINST__CAI_CAMPAIGN_ID_POS        0
#define SELECT_CAI_CAMPINST__CAI_AD_INSTANCE_ID_POS     1

typedef SYSTEM_STATUS (*CDB_SSPEC_INSERT_PARAM_FUNC)(CDB_SELECT_SPEC			*select_info,
													 ATMLIB_MPL_CAT_PROP		prop,
													 ATMLIB_MPL_CAT_COMPARISON	comparison_type,
													 uint32_t					value);

typedef struct _CDB_SELECT_SPEC_INTERNAL
{
	uint32_t					handle;
	CDB_SSPEC_INSERT_PARAM_FUNC	insert_func;
	uint8_t						num_mandatory_props;
	CDB_SELECT_SPEC				info;
}CDB_SELECT_SPEC_INTERNAL;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool                     IsCdbSspecInit = false;
static CDB_SELECT_SPEC_INTERNAL SspecArray[MAX_NUM_SSPEC];
static SYSTEMUTIL_THR_Mutex_t   SspecLock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static CDB_SELECT_SPEC_INTERNAL*    GetNewSelectSpec(void);
static SYSTEM_STATUS                FreeSelectSpec(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE handle);
static CDB_SELECT_SPEC_INTERNAL*    GetSspecInternalFromHandle(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	handle);

/* Insert Functions */
static SYSTEM_STATUS InsertSelectDataTypeAll		(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeCmpCamp	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeAdsCamp	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeAdsAds		(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeInstInst	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeCaiCamp	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeCaiInst	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeJoinCamp	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeCmpCrd 	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeExpiredCrd 	(CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON	comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeCmpCopyRotation (CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON  comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeCaiCampAds (CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON  comparison_type, uint32_t value);
static SYSTEM_STATUS InsertSelectDataTypeCaiCampInst (CDB_SELECT_SPEC *select_info, ATMLIB_MPL_CAT_PROP prop, ATMLIB_MPL_CAT_COMPARISON  comparison_type, uint32_t value);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE		select_type,
											  ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE *select_spec)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CreateSelectSpec)
	SYSTEM_STATUS				status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_SELECT_SPEC_INTERNAL	*sspec = NULL;

	EXIT_IF_NOT_INIT

	sspec = GetNewSelectSpec();
	ATM_XERR_CHECK_RAISE(sspec != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	sspec->info.select_type = select_type;

	switch(select_type)
	{
		case ATMLIB_MPL_CAT_SELECT_TYPE_ALL:
			sspec->insert_func = InsertSelectDataTypeAll;
			sspec->num_mandatory_props = 0U;
			break;

		case ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN:
			sspec->insert_func = InsertSelectDataTypeCmpCamp;
			sspec->num_mandatory_props = 1U;
			break;

		case ATMLIB_MPL_CAT_SELECT_TYPE_ADS_CAMPAIGN:
			sspec->insert_func = InsertSelectDataTypeAdsCamp;
			sspec->num_mandatory_props = 1U;
			break;

		case ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS:
			sspec->insert_func = InsertSelectDataTypeAdsAds;
			sspec->num_mandatory_props = 2U;
			break;

		case ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES:
			sspec->insert_func = InsertSelectDataTypeInstInst;
			sspec->num_mandatory_props = 1U;
			break;

		case ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN:
			sspec->insert_func = InsertSelectDataTypeCaiCamp;
			sspec->num_mandatory_props = 1U;
			break;

		case ATMLIB_MPL_CAT_SELECT_TYPE_CAI_INSTANCE:
			sspec->insert_func = InsertSelectDataTypeCaiInst;
			sspec->num_mandatory_props = 3U;
			break;

		case ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN:
			sspec->insert_func = InsertSelectDataTypeJoinCamp;
			sspec->num_mandatory_props = 1U;
			break;

        case ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD:
            sspec->insert_func = InsertSelectDataTypeCmpCrd;
            sspec->num_mandatory_props = 1U;
            break;

        case ATMLIB_MPL_CAT_SELECT_TYPE_EXPIRED_CRD:
            sspec->insert_func = InsertSelectDataTypeExpiredCrd;
            sspec->num_mandatory_props = 1U;
            break;

        case ATMLIB_MPL_CAT_SELECT_TYPE_CMP_COPY_ROTATION:
            sspec->insert_func = InsertSelectDataTypeCmpCopyRotation;
            sspec->num_mandatory_props = 2U;
            break;

        case ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_ADS:
            sspec->insert_func = InsertSelectDataTypeCaiCampAds;
            sspec->num_mandatory_props = 2U;
            break;

        case ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_INSTANCE:
            sspec->insert_func = InsertSelectDataTypeCaiCampInst;
            sspec->num_mandatory_props = 2U;
            break;

		default:
			ATM_LOG_ERROR_1("select type [%d] not supported", select_type);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
	}

	*select_spec = sspec->handle;

	ATM_EXIT_POINT

	if ((status != ATMLIB_MPL_CAT_STATUS_OK) && (sspec != NULL))
	{
	    (void)FreeSelectSpec(sspec->handle);
	}
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeSelectSpec(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_FreeSelectSpec)
	SYSTEM_STATUS   status = ATMLIB_MPL_CAT_STATUS_OK;

	EXIT_IF_NOT_INIT

	status = FreeSelectSpec(select_spec);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CAT_STATUS_ERROR);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_AddSelectParam(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec,
											ATMLIB_MPL_CAT_PROP				  prop,
											ATMLIB_MPL_CAT_COMPARISON		  comparison,
											uint32_t						  value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_AddSelectParam)
	SYSTEM_STATUS				status = ATMLIB_MPL_CAT_STATUS_OK;
	CDB_SELECT_SPEC_INTERNAL	*sspec;

	EXIT_IF_NOT_INIT

	sspec = GetSspecInternalFromHandle(select_spec);
	ATM_XERR_CHECK_RAISE(sspec != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = sspec->insert_func(&(sspec->info), prop, comparison, value);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_AddSelectUserFunction(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec,
												   ATMLIB_MPL_CAT_SELECT_USER_FUNC	 select_user_func,
												   uint32_t							 user_data,
												   ATMLIB_MPL_CAT_VIEW_VALUE_LIST	 value_list)
{	/* TBD */
	/*EXIT_IF_NOT_INIT*/

	return(ATMLIB_MPL_CAT_STATUS_OK);
}

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CDB_SSPEC_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(CDB_SSPEC_Init)
    SYSTEM_STATUS   status = ATMLIB_MPL_CAT_STATUS_OK;
    SYSTEM_STATUS   lock_status = SYSTEMUTIL_STATUS_OK;
    uint8_t         i = 0U;

    ATM_LOG_LOW_REPORT_0("Start");

    lock_status = SYSTEMUTIL_THR_MutexLock(&SspecLock);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(lock_status), status, ATMLIB_MPL_CAT_STATUS_ERROR);

    for (i = 0U; i < MAX_NUM_SSPEC; i++)
    {
        SspecArray[i].handle = CDB_HANDLE_ILLEGAL;
    }

    IsCdbSspecInit = true;

    ATM_EXIT_POINT

    if (SYSTEM_STATUS_IS_OK(lock_status))
    {
        lock_status = SYSTEMUTIL_THR_MutexUnlock(&SspecLock);
        ATM_ASSERT(SYSTEM_STATUS_IS_OK(lock_status));
    }

    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_SSPEC_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_SSPEC_Term)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
	IsCdbSspecInit = false;

	return(status);
}

/*===========================================================================*/
CDB_SELECT_SPEC*	CDB_SSPEC_GetSspecFromHandle(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	handle)
{
	CDB_SELECT_SPEC_INTERNAL	*sspec = NULL;

	sspec = GetSspecInternalFromHandle(handle);
	return ((sspec != NULL) ? &(sspec->info) : NULL);
}

/*===========================================================================*/
bool	CDB_SSPEC_IsAllMandatorySet(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	handle)
{
	CDB_SELECT_SPEC_INTERNAL	*sspec = NULL;
	bool						is_all_mandatory_set = false;
	uint8_t							i = 0U;

	sspec = GetSspecInternalFromHandle(handle);
	ATM_XJMP_GO_S(sspec != NULL);
	while ( (i < sspec->num_mandatory_props) && (sspec->info.props_array[i] != E_ATMLIB_MPL_CAT_PROP_UNDEF) )
	{
		i++;
	}

	if (i == sspec->num_mandatory_props)
	{
		is_all_mandatory_set = true;
	}

	ATM_EXIT_POINT
	return (is_all_mandatory_set);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static CDB_SELECT_SPEC_INTERNAL*    GetNewSelectSpec(void)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(GetNewSelectSpec)
    static uint32_t             handle_base = CDB_HANDLE_INCREMENT;
    CDB_SELECT_SPEC_INTERNAL   *sspec = NULL;
    uint8_t                     i = 0U;
    SYSTEM_STATUS               lock_status = SYSTEMUTIL_STATUS_OK;

    lock_status = SYSTEMUTIL_THR_MutexLock(&SspecLock);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(lock_status));

    while ((i < MAX_NUM_SSPEC) && (SspecArray[i].handle != CDB_HANDLE_ILLEGAL))
    {
        i++;
    }

    if (i < MAX_NUM_SSPEC)
    {
        memset(&SspecArray[i], 0, sizeof(CDB_SELECT_SPEC_INTERNAL));
        SspecArray[i].handle = handle_base + i;
        handle_base += CDB_HANDLE_INCREMENT;
        if (handle_base >= CDB_HANDLE_MAX_VALUE)
        {
            handle_base = CDB_HANDLE_INCREMENT;
        }

        sspec = &SspecArray[i];
    }

    ATM_EXIT_POINT

    if (SYSTEM_STATUS_IS_OK(lock_status))
    {
        lock_status = SYSTEMUTIL_THR_MutexUnlock(&SspecLock);
        ATM_ASSERT(SYSTEM_STATUS_IS_OK(lock_status));
    }

    return(sspec);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static bool     IsSspecHandleValid(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE handle)
/*---------------------------------------------------------------------------*/
{
    uint32_t indx = CDB_HANDLE_INDEX(handle);
    return ((indx < MAX_NUM_SSPEC) && (SspecArray[indx].handle == handle));
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static SYSTEM_STATUS    FreeSelectSpec(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE handle)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(FreeSelectSpec)
    uint32_t        indx = CDB_HANDLE_INDEX(handle);
    SYSTEM_STATUS   status = ATMLIB_MPL_CAT_STATUS_ERROR;
    SYSTEM_STATUS   lock_status = SYSTEMUTIL_STATUS_OK;

    lock_status = SYSTEMUTIL_THR_MutexLock(&SspecLock);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(lock_status));

    if (IsSspecHandleValid(handle))
    {
        SspecArray[indx].handle = CDB_HANDLE_ILLEGAL;
        status = ATMLIB_MPL_CAT_STATUS_OK;
    }
    else
    {
        ATM_LOG_ERROR_3("Invalid select spec handle %#x. Existing handle at index %u is %#x",
                handle, indx, (indx < MAX_NUM_SSPEC) ? SspecArray[indx].handle : CDB_HANDLE_ILLEGAL);
    }

    ATM_EXIT_POINT

    if (SYSTEM_STATUS_IS_OK(lock_status))
    {
        lock_status = SYSTEMUTIL_THR_MutexUnlock(&SspecLock);
        ATM_ASSERT(SYSTEM_STATUS_IS_OK(lock_status));
    }

    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static CDB_SELECT_SPEC_INTERNAL*    GetSspecInternalFromHandle(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE handle)
/*---------------------------------------------------------------------------*/

{
    ATM_DEBUG_DEFINE_FUNC(GetSspecInternalFromHandle)
    CDB_SELECT_SPEC_INTERNAL   *sspec = NULL;
    uint32_t                    indx = CDB_HANDLE_INDEX(handle);
    SYSTEM_STATUS               lock_status = SYSTEMUTIL_STATUS_OK;

    lock_status = SYSTEMUTIL_THR_MutexLock(&SspecLock);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(lock_status));

    if (IsSspecHandleValid(handle))
    {
        sspec = &SspecArray[indx];
    }
    else
    {
        ATM_LOG_ERROR_3("Invalid select spec handle %#x. Existing handle at index %u is %#x",
                handle, indx, (indx < MAX_NUM_SSPEC) ? SspecArray[indx].handle : CDB_HANDLE_ILLEGAL);
    }

    ATM_EXIT_POINT

    if (SYSTEM_STATUS_IS_OK(lock_status))
    {
        lock_status = SYSTEMUTIL_THR_MutexUnlock(&SspecLock);
        ATM_ASSERT(SYSTEM_STATUS_IS_OK(lock_status));
    }

    return (sspec);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeAll(CDB_SELECT_SPEC			*select_info,
											 ATMLIB_MPL_CAT_PROP		prop,
											 ATMLIB_MPL_CAT_COMPARISON	comparison_type,
											 uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeAll)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE:
		case E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE:
		case E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE:
			select_info->props_array[SELECT_ALL__IS_OBSOLETE_POS]		= prop;
			select_info->comparisons_array[SELECT_ALL__IS_OBSOLETE_POS]	= comparison_type;
			select_info->values_array[SELECT_ALL__IS_OBSOLETE_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT:
			select_info->props_array[SELECT_ALL__INST_REFERENCE_COUNT_POS]		= prop;
			select_info->comparisons_array[SELECT_ALL__INST_REFERENCE_COUNT_POS]= comparison_type;
			select_info->values_array[SELECT_ALL__INST_REFERENCE_COUNT_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT:
			select_info->props_array[SELECT_ALL__INST_IN_USE_COUNT_POS]		  = prop;
			select_info->comparisons_array[SELECT_ALL__INST_IN_USE_COUNT_POS] = comparison_type;
			select_info->values_array[SELECT_ALL__INST_IN_USE_COUNT_POS]	  = value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_IS_NEW:
			select_info->props_array[SELECT_ALL__INST_IS_NEW_POS]		= prop;
			select_info->comparisons_array[SELECT_ALL__INST_IS_NEW_POS] = comparison_type;
			select_info->values_array[SELECT_ALL__INST_IS_NEW_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE:
			select_info->props_array[SELECT_ALL__CAMP_LAST_IMPRESSION_DATE_POS]		= prop;
			select_info->comparisons_array[SELECT_ALL__CAMP_LAST_IMPRESSION_DATE_POS] = comparison_type;
			select_info->values_array[SELECT_ALL__CAMP_LAST_IMPRESSION_DATE_POS]		= value;
			break;

        case E_ATMLIB_MPL_CAT_PROP_CMP_TYPE:
			select_info->props_array[SELECT_ALL__CAMP_CMP_TYPE]		    = prop;
			select_info->comparisons_array[SELECT_ALL__CAMP_CMP_TYPE]   = comparison_type;
			select_info->values_array[SELECT_ALL__CAMP_CMP_TYPE]		= value;
            break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeCmpCamp(CDB_SELECT_SPEC			*select_info,
												 ATMLIB_MPL_CAT_PROP		prop,
												 ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												 uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeCmpCamp)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID:
			select_info->props_array[SELECT_CMP_CAMP__CMP_CAMPAIGN_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_CMP_CAMP__CMP_CAMPAIGN_ID_POS]= comparison_type;
			select_info->values_array[SELECT_CMP_CAMP__CMP_CAMPAIGN_ID_POS]		= value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeAdsCamp(CDB_SELECT_SPEC			*select_info,
												 ATMLIB_MPL_CAT_PROP		prop,
												 ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												 uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeAdsCamp)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID:
			select_info->props_array[SELECT_ADS_CAMP__ADS_CAMPAIGN_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_ADS_CAMP__ADS_CAMPAIGN_ID_POS]= comparison_type;
			select_info->values_array[SELECT_ADS_CAMP__ADS_CAMPAIGN_ID_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE:
			select_info->props_array[SELECT_ADS_CAMP__ADS_IS_OBSOLETE_POS]		= prop;
			select_info->comparisons_array[SELECT_ADS_CAMP__ADS_IS_OBSOLETE_POS]= comparison_type;
			select_info->values_array[SELECT_ADS_CAMP__ADS_IS_OBSOLETE_POS]		= value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeAdsAds(CDB_SELECT_SPEC				*select_info,
												ATMLIB_MPL_CAT_PROP			prop,
												ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeAdsAds)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID:
			select_info->props_array[SELECT_ADS_ADS__ADS_CAMPAIGN_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_ADS_ADS__ADS_CAMPAIGN_ID_POS]	= comparison_type;
			select_info->values_array[SELECT_ADS_ADS__ADS_CAMPAIGN_ID_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID:
			select_info->props_array[SELECT_ADS_ADS__ADS_AD_ID_POS]		 = prop;
			select_info->comparisons_array[SELECT_ADS_ADS__ADS_AD_ID_POS]= comparison_type;
			select_info->values_array[SELECT_ADS_ADS__ADS_AD_ID_POS]	 = value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeInstInst(CDB_SELECT_SPEC			*select_info,
												  ATMLIB_MPL_CAT_PROP		prop,
												  ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												  uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeInstInst)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID:
			select_info->props_array[SELECT_INST_INST__INST_AD_INSTANCE_ID_POS]		 = prop;
			select_info->comparisons_array[SELECT_INST_INST__INST_AD_INSTANCE_ID_POS]= comparison_type;
			select_info->values_array[SELECT_INST_INST__INST_AD_INSTANCE_ID_POS]	 = value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT:
			select_info->props_array[SELECT_INST_INST__INST_REFERENCE_COUNT_POS]		= prop;
			select_info->comparisons_array[SELECT_INST_INST__INST_REFERENCE_COUNT_POS]= comparison_type;
			select_info->values_array[SELECT_INST_INST__INST_REFERENCE_COUNT_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT:
			select_info->props_array[SELECT_INST_INST__INST_IN_USE_COUNT_POS]		= prop;
			select_info->comparisons_array[SELECT_INST_INST__INST_IN_USE_COUNT_POS]= comparison_type;
			select_info->values_array[SELECT_INST_INST__INST_IN_USE_COUNT_POS]		= value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeCaiCamp(CDB_SELECT_SPEC			*select_info,
												 ATMLIB_MPL_CAT_PROP		prop,
												 ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												 uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeCaiCamp)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID:
			select_info->props_array[SELECT_CAI_CAMP__CAI_CAMPAIGN_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_CAI_CAMP__CAI_CAMPAIGN_ID_POS]= comparison_type;
			select_info->values_array[SELECT_CAI_CAMP__CAI_CAMPAIGN_ID_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE:
			select_info->props_array[SELECT_CAI_CAMP__CAI_IS_OBSOLETE_POS]		= prop;
			select_info->comparisons_array[SELECT_CAI_CAMP__CAI_IS_OBSOLETE_POS]= comparison_type;
			select_info->values_array[SELECT_CAI_CAMP__CAI_IS_OBSOLETE_POS]		= value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeCaiInst(CDB_SELECT_SPEC			*select_info,
												 ATMLIB_MPL_CAT_PROP		prop,
												 ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												 uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeCaiInst)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID:
			select_info->props_array[SELECT_CAI_INST__CAI_CAMPAIGN_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_CAI_INST__CAI_CAMPAIGN_ID_POS]= comparison_type;
			select_info->values_array[SELECT_CAI_INST__CAI_CAMPAIGN_ID_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID:
			select_info->props_array[SELECT_CAI_INST__CAI_AD_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_CAI_INST__CAI_AD_ID_POS]	= comparison_type;
			select_info->values_array[SELECT_CAI_INST__CAI_AD_ID_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID:
			select_info->props_array[SELECT_CAI_INST__CAI_AD_INSTANCE_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_CAI_INST__CAI_AD_INSTANCE_ID_POS]	= comparison_type;
			select_info->values_array[SELECT_CAI_INST__CAI_AD_INSTANCE_ID_POS]		= value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeJoinCamp(CDB_SELECT_SPEC			*select_info,
												  ATMLIB_MPL_CAT_PROP		prop,
												  ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												  uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeJoinCamp)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID:
			select_info->props_array[SELECT_JOIN_CAMP__INST_ADS_CAMPAIGN_ID_POS]		= prop;
			select_info->comparisons_array[SELECT_JOIN_CAMP__INST_ADS_CAMPAIGN_ID_POS]	= comparison_type;
			select_info->values_array[SELECT_JOIN_CAMP__INST_ADS_CAMPAIGN_ID_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE:
			select_info->props_array[SELECT_JOIN_CAMP__INST_ENCODING_PROFILE_POS]		= prop;
			select_info->comparisons_array[SELECT_JOIN_CAMP__INST_ENCODING_PROFILE_POS]	= comparison_type;
			select_info->values_array[SELECT_JOIN_CAMP__INST_ENCODING_PROFILE_POS]		= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT:
			select_info->props_array[SELECT_JOIN_CAMP__INST_REF_COUNT_POS]			= prop;
			select_info->comparisons_array[SELECT_JOIN_CAMP__INST_REF_COUNT_POS]	= comparison_type;
			select_info->values_array[SELECT_JOIN_CAMP__INST_REF_COUNT_POS]			= value;
			break;

		case E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS:
			select_info->props_array[SELECT_JOIN_CAMP__INST_AVAILABILITY_STATUS_POS]		= prop;
			select_info->comparisons_array[SELECT_JOIN_CAMP__INST_AVAILABILITY_STATUS_POS]	= comparison_type;
			select_info->values_array[SELECT_JOIN_CAMP__INST_AVAILABILITY_STATUS_POS]		= value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeCmpCrd(CDB_SELECT_SPEC			    *select_info,
												ATMLIB_MPL_CAT_PROP		    prop,
												ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeCmpCrd)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
		case E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID:
			select_info->props_array[SELECT_CRD_CAMP__CRD_CAMPAIGN_ID_POS]		    = prop;
			select_info->comparisons_array[SELECT_CRD_CAMP__CRD_CAMPAIGN_ID_POS]	= comparison_type;
			select_info->values_array[SELECT_CRD_CAMP__CRD_CAMPAIGN_ID_POS]		    = value;
			break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeExpiredCrd(CDB_SELECT_SPEC			    *select_info,
												ATMLIB_MPL_CAT_PROP		    prop,
												ATMLIB_MPL_CAT_COMPARISON	comparison_type,
												uint32_t					value)
{
	ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeExpiredCrd)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	switch(prop)
	{
       case E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE:
            select_info->props_array[SELECT_CRD_CAMP__CRD_EXPIRATION_DATE_POS]          = prop;
            select_info->comparisons_array[SELECT_CRD_CAMP__CRD_EXPIRATION_DATE_POS]    = comparison_type;
            select_info->values_array[SELECT_CRD_CAMP__CRD_EXPIRATION_DATE_POS]         = value;
            break;

		default:
			ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
		}

	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeCmpCopyRotation(CDB_SELECT_SPEC				*select_info,
                                                                  ATMLIB_MPL_CAT_PROP			prop,
                                                                  ATMLIB_MPL_CAT_COMPARISON	comparison_type,
                                                                  uint32_t					value)
{
    ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeCmpCopyRotation)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    switch(prop)
    {
        case E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID:
            select_info->props_array[SELECT_CMP_CR__CAMPAIGN_ID_POS]		= prop;
            select_info->comparisons_array[SELECT_CMP_CR__CAMPAIGN_ID_POS]	= comparison_type;
            select_info->values_array[SELECT_CMP_CR__CAMPAIGN_ID_POS]		= value;
            break;

        case E_ATMLIB_MPL_CAT_PROP_CMP_IS_COPY_ROTATION_CAMPAIGN:
            select_info->props_array[SELECT_CMP_CR__IS_COPY_ROTATION_CMP_POS]		 = prop;
            select_info->comparisons_array[SELECT_CMP_CR__IS_COPY_ROTATION_CMP_POS]  = comparison_type;
            select_info->values_array[SELECT_CMP_CR__IS_COPY_ROTATION_CMP_POS]	     = value;
            break;
        default:
            ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
            status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
            break;
    }
    return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeCaiCampAds(CDB_SELECT_SPEC				*select_info,
                                                            ATMLIB_MPL_CAT_PROP			prop,
                                                            ATMLIB_MPL_CAT_COMPARISON	comparison_type,
                                                            uint32_t					value)
{
    ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeCaiCampAds)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    switch(prop)
    {
        case E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID:
            select_info->props_array[SELECT_CAI_CAMPADS__CAI_CAMPAIGN_ID_POS]		    = prop;
            select_info->comparisons_array[SELECT_CAI_CAMPADS__CAI_CAMPAIGN_ID_POS]    = comparison_type;
            select_info->values_array[SELECT_CAI_CAMPADS__CAI_CAMPAIGN_ID_POS]         = value;
            break;

        case E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID:
            select_info->props_array[SELECT_CAI_CAMPADS__CAI_AD_ID_POS]         = prop;
            select_info->comparisons_array[SELECT_CAI_CAMPADS__CAI_AD_ID_POS]   = comparison_type;
            select_info->values_array[SELECT_CAI_CAMPADS__CAI_AD_ID_POS]        = value;
            break;
        default:
            ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
            status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
            break;
    }
    return(status);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertSelectDataTypeCaiCampInst(CDB_SELECT_SPEC				*select_info,
                                                            ATMLIB_MPL_CAT_PROP			prop,
                                                            ATMLIB_MPL_CAT_COMPARISON	comparison_type,
                                                            uint32_t					value)
{
    ATM_DEBUG_DEFINE_FUNC(InsertSelectDataTypeCaiCampInst)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    switch(prop)
    {
        case E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID:
            select_info->props_array[SELECT_CAI_CAMPINST__CAI_CAMPAIGN_ID_POS]		    = prop;
            select_info->comparisons_array[SELECT_CAI_CAMPINST__CAI_CAMPAIGN_ID_POS]    = comparison_type;
            select_info->values_array[SELECT_CAI_CAMPINST__CAI_CAMPAIGN_ID_POS]         = value;
            break;

        case E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID:
            select_info->props_array[SELECT_CAI_CAMPINST__CAI_AD_INSTANCE_ID_POS]         = prop;
            select_info->comparisons_array[SELECT_CAI_CAMPINST__CAI_AD_INSTANCE_ID_POS]   = comparison_type;
            select_info->values_array[SELECT_CAI_CAMPINST__CAI_AD_INSTANCE_ID_POS]        = value;
            break;
        default:
            ATM_LOG_ERROR_1("prop type [%d] not supported for this select type", prop);
            status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
            break;
    }
    return(status);
}

