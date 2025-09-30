/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "systemconfig.h"

/* project include files */
#include "atm_debug.h"
#include "atmlib_mpl_profile_storage.h"
#include "atmlib_mpl_profile_message.h"
#include "prefs_api.h"
#include "prefs_api_session.h"
#include "prefs_api_map.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*When adding a new key (property) to the prefs - increment the version number*/
#define PREFS_SCHEMA_VERSION	 	1

#define PREFS_MAP_NAME		"atmlib_mpl_ps"

/*List of keys in PREFS*/
#define VERSION_KEY_NAME	"atm_version"	/*version of the schema*/
#define PAM_KEY_NAME		"pam"		    /* PAM - Profile attributes message */
#define PAM_LEN_KEY_NAME	"pam_len"		/* PAM - length */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static const char* MapName 			= PREFS_MAP_NAME;

static const char* VersionKeyName	= VERSION_KEY_NAME;
static const char* PAMKeyName  		= PAM_KEY_NAME;
static const char* PAMLenKeyName	= PAM_LEN_KEY_NAME;


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool IsInit = false;
static PREFS_API_SessionHandle	SessionHandle = 0U;
static PREFS_API_MapHandle		MapHandle = 0U;

static uint32_t MaxPAMSize;		/*The array we store in PREFS will always be the maximum size of the PAM, even though we can store different sized arrays, but it is not recommended*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void SetMaxPAMSize(void);
static SYSTEM_STATUS CheckSchemaVersion(void);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  ***********************/
/*****************************************************************************/

/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_PS_PAM_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_PAM_Init)
	SYSTEM_STATUS status;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
	ATM_LOG_LOW_REPORT_0("start");

	SetMaxPAMSize();

	status = CheckSchemaVersion();

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_PS_STATUS_OK : ATMLIB_MPL_PS_STATUS_ERROR;

	ATM_EXIT_POINT
	return(status);
}

SYSTEM_STATUS ATMLIB_MPL_PS_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_Init)
	SYSTEM_STATUS status;

	ATM_XERR_CHECK_RAISE_P(IsInit, false ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
	ATM_LOG_LOW_REPORT_0("start");

	status = PREFS_API_Init();
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_CreateSession(&SessionHandle);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_Session_GetMap(SessionHandle, MapName, &MapHandle);

	if (status == PREFS_API_STATUS_FAILURE)
	{
		status = ATMLIB_MPL_PS_STATUS_ERROR;
		ATM_XERR_GO(0);
	}
	else if (status == PREFS_API_STATUS_NO_MAP)
	{
		status = PREFS_API_Session_CreateMap(SessionHandle, MapName, &MapHandle);
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

		status = PREFS_API_Session_CommitPermanent(SessionHandle);
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);
	}
	else
	{
	    /* Do nothing */
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_PS_STATUS_OK : ATMLIB_MPL_PS_STATUS_ERROR;
	IsInit = true;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_Term)
	SYSTEM_STATUS status;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
	ATM_LOG_LOW_REPORT_0("start");

	status = PREFS_API_DestroySession(SessionHandle);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_Term();
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	SessionHandle = 0U;
	MapHandle = 0U;
	status = ATMLIB_MPL_PS_STATUS_OK;
	IsInit = false;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_StoreByteArray(uint8_t *byte_array, uint32_t array_length)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_StoreByteArray)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_0("start");

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
	ATM_XERR_CHECK_RAISE(array_length <= MaxPAMSize ,status, ATMLIB_MPL_PS_STATUS_OUT_OF_BOUND);

	/*In order to avoid data moves in persistent memory, store buffer[MaxPamSize], even though the buffer size can be changed*/
	status = PREFS_API_Map_SetByteArray(MapHandle, PAMKeyName, byte_array, MaxPAMSize);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_Map_SetUint32(MapHandle, PAMLenKeyName, array_length);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_Session_CommitPermanent(SessionHandle);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = ATMLIB_MPL_PS_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_StoreUint32(const char* keyname, uint32_t value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_StoreUint32)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_0("start");

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
	ATM_XERR_CHECK_RAISE( keyname!=NULL ,status, ATMLIB_MPL_PS_STATUS_ERROR);


	status = PREFS_API_Map_SetUint32(MapHandle, keyname, value);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_Session_CommitPermanent(SessionHandle);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = ATMLIB_MPL_PS_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetByteArray(uint8_t **byte_array, uint32_t *array_length)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_GetByteArray)
	SYSTEM_STATUS status = ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND;
	uint32_t max_pam_size = MaxPAMSize;
	uint32_t actual_pam_size = MaxPAMSize;

	*array_length = 0;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

	status = PREFS_API_Map_GetUint32(MapHandle, PAMLenKeyName, &actual_pam_size);
	if (status == PREFS_API_STATUS_INVALID_PARAM)
	{
		ATM_LOG_LOW_REPORT_0("Prefs Blacklist Table Does Not Exist");
		status = ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND;
	}
	else
	{
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);
		ATM_LOG_LOW_REPORT_1("max size of PAM (of array):[%d]", max_pam_size);
		ATM_LOG_LOW_REPORT_1("size of PAM array(value):[%d]", actual_pam_size);

		/*check that the size does not exceed the size of the store array*/
		ATM_XERR_CHECK_RAISE(actual_pam_size <= max_pam_size, status, ATMLIB_MPL_PS_STATUS_OUT_OF_BOUND);

		*array_length = actual_pam_size;

		status = PREFS_API_Map_GetByteArray(MapHandle, PAMKeyName, *byte_array, &max_pam_size);
		/*key doesn't exist*/
		ATM_XERR_CHECK_RAISE((status!=PREFS_API_STATUS_INVALID_PARAM), status, ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND);
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

		status = ATMLIB_MPL_PS_STATUS_OK;
	}

	ATM_EXIT_POINT
	return(status);
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetUint32(const char* keyname, uint32_t *value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_GetUint32)
	SYSTEM_STATUS status = ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND;


	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE( keyname!=NULL ,status, ATMLIB_MPL_PS_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE( value!=NULL ,status, ATMLIB_MPL_PS_STATUS_ERROR);
    *value = 0u;

	status = PREFS_API_Map_GetUint32(MapHandle, keyname, value);
	if (status == PREFS_API_STATUS_INVALID_PARAM)
	{
		ATM_LOG_LOW_REPORT_0("This integer Does Not Exist in prefs");
		status = ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND;
	}
    else
    {
        ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);
        ATM_LOG_LOW_REPORT_1(" value = %d ",*value);
    }

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_ClearStorage(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_ClearStorage)
	SYSTEM_STATUS	status;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

	ATM_LOG_LOW_REPORT_0("start");

	status = PREFS_API_Map_Remove(MapHandle, PAMKeyName);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_Map_Remove(MapHandle, PAMLenKeyName);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = PREFS_API_Session_CommitPermanent(SessionHandle);
	ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);

	status = ATMLIB_MPL_PS_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

static void SetMaxPAMSize(void)
{
	ATM_DEBUG_DEFINE_FUNC(SetMaxPAMSize)
	SYSTEM_STATUS status = ATMLIB_MPL_PS_STATUS_OK;
	SYSTEM_STATUS file_status;
	SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("start");

	/* Open config file */
	file_status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);

	if (!SYSTEM_STATUS_IS_OK(file_status))
	{
		ATM_LOG_WARNING_1("Cannot open file:[%s]", ATMLIB_CONFIG_FILE_NAME);
	}
	else
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  PM_CONFIG_FILE_SECTION_NAME,
											  "MAX_PAM_SIZE",
										      &MaxPAMSize);
	}

	if ((!SYSTEM_STATUS_IS_OK(file_status) || !SYSTEM_STATUS_IS_OK(status)))
	{
		ATM_LOG_WARNING_1("Cannot get max size, using default size:[%d]", DEFAULT_MAX_PAM_SIZE);
		MaxPAMSize = DEFAULT_MAX_PAM_SIZE;
	}

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		file_status = SYSTEMCONFIG_CloseFile(file_handle);
		status = (SYSTEM_STATUS_IS_OK(file_status)) ? ATMLIB_MPL_PS_STATUS_OK : status;
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_PS_STATUS_OK);
	}
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckSchemaVersion(void)
{
	ATM_DEBUG_DEFINE_FUNC(CheckSchemaVersion)
	SYSTEM_STATUS status = ATMLIB_MPL_PS_STATUS_OK;
	uint8_t ver_array[1];
	uint32_t ver_array_size = 1;
	bool set_version = false;

	/*get version*/
	status = PREFS_API_Map_GetByteArray(MapHandle, VersionKeyName, ver_array, &ver_array_size);
	/*ATM_XERR_GO(status != PREFS_API_STATUS_FAILURE); */

	/*if version is not set at all*/
	if(status == PREFS_API_STATUS_INVALID_PARAM)
	{
		ATM_LOG_LOW_REPORT_0("No PAM DB schema version set.");
		set_version = true;
		ATM_XJMP_GO_S(set_version != true);
	}
    else if (PREFS_API_STATUS_OK != status)
    {        
		ATM_LOG_ERROR_1("Failed to get %s, let's clear the PAM in PREFS",VersionKeyName);
        
        (void)ATMLIB_MPL_PS_ClearStorage();
        status = PREFS_API_Session_CreateMap(SessionHandle, MapName, &MapHandle);
        if (status == PREFS_API_STATUS_NAME_EXISTS)
        {
            ATM_LOG_WARNING_0("Map already created");
        }
        else if (status == PREFS_API_STATUS_OK)
        {
    	    status = PREFS_API_Session_CommitPermanent(SessionHandle);
            ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_PS_STATUS_ERROR);
        }
        else
        {
            ATM_LOG_WARNING_1("Create map: status:0x%x",status);
            
        }

        set_version = true;
        ATM_XJMP_GO_S(set_version != true);
    }

	/*if versions are equal - do nothing*/
	ATM_XJMP_GO_S(ver_array[0] != (uint8_t)PREFS_SCHEMA_VERSION);

	if (ver_array[0] < PREFS_SCHEMA_VERSION)
	{
		/*roll forward*/
		ATM_LOG_LOW_REPORT_2("ROLL FWD:PAM_db schema:[%d], new:[%d]", ver_array[1], PREFS_SCHEMA_VERSION);
	}

	if (ver_array[0] > PREFS_SCHEMA_VERSION)
	{
		/*roll back*/
		ATM_LOG_LOW_REPORT_2("ROLL BACK:PAM_db schema:[%d], new:[%d]", ver_array[1], PREFS_SCHEMA_VERSION);
	}

	set_version = true;

	ATM_EXIT_POINT

	/*key does not exist or versions are different*/
	if (set_version == true)
	{
		ver_array[0] = (uint8_t)PREFS_SCHEMA_VERSION;
		status = PREFS_API_Map_SetByteArray(MapHandle, VersionKeyName, ver_array, 1);
		ATM_LOG_LOW_REPORT_1("set version of PAM_db schema to:[%d]", PREFS_SCHEMA_VERSION);
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_PS_STATUS_OK : ATMLIB_MPL_PS_STATUS_ERROR;

	return status;
}
