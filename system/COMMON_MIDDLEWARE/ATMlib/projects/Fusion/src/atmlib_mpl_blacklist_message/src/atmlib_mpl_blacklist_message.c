/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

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
#include "nds/xstd.h"
#include <string.h>

/* project include files */
#include "atm_debug.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "system_common.h"
#include "atmlib_os_wl.h"
#include "atmlib_mpl_blacklist_message.h"
#include "vgc_ntf.h"
#include "systemutil_thread.h"
#include "prefs_api.h"
#include "prefs_api_session.h"
#include "prefs_api_map.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define BLACKLIST_CONFIG_FILE_SECTION_NAME	 	  "ATM_MPL_BLACKLIST_CONFIGURATION"

#define PREFS_BLACKLIST_SCHEMA_VERSION	1

#define PREFS_BLACKLIST_MAP_NAME	"atmlib_mpl_blacklist"

/*List of keys in PREFS*/
#define BLACKLIST_VERSION_KEY_NAME	"blacklist_version"	/*version of the schema*/
#define BLACKLIST_KEY_NAME		"blacklist"		    /* BLACKLIST message */
#define BLACKLIST_LEN_KEY_NAME	"blacklist_len"		/* Blacklist length */

#define DEFAULT_MAX_EMM_SIZE		   190
#define DEFAULT_MAX_BLACKLIST_ENTRIES	39
#define DEFAULT_BLACKLIST_PROCESSING_ENABLED true

#define BLACKLIST_EMM_ACTION_POS				0 /* VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION */
#define BLACKLIST_EMM_LENGH_POS					1
#define BLACKLIST_EMM_VERSION_POS				2
#define BLACKLIST_EMM_COMMAND_POS				3  /* Blacklist Command - 1 */
#define BLACKLIST_EMM_NUM_OF_CAMPAIGNS_POS		4
#define BLACKLIST_EMM_FIRST_CAMPAIGN_POS		5

/*Lock & unlock (mutex)*/
#define	LOCK_BLACKLIST_DATA(status, is_lock)		       	\
	do{ if ( (is_lock) == false)					    		\
	  {														\
		(status) = LockBlacklist();						  	\
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));			\
		(is_lock) = true;										\
	  }														\
	}while(0)

#define	UNLOCK_BLACKLIST_DATA(status, is_lock)	           	\
	do{ if ( (is_lock) == true)							 	\
	  {													 	\
		(status) = UnLockBlacklist();					      	\
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));		 	\
		if (SYSTEM_STATUS_IS_OK(status)) 					\
		{													\
			(is_lock) = false;								\
		}													\
	  }													 	\
	}while(0)

typedef struct EMM_BLACKLIST_MESSAGE_
{
	uint8_t data[DEFAULT_MAX_EMM_SIZE];
	bool    wasTableUpdatedByEMM;
	bool    isBlacklistAll;
}EMM_BLACKLIST_MESSAGE;

typedef struct BLACKLIST_TABLE_
{
	uint32_t campaignId[DEFAULT_MAX_BLACKLIST_ENTRIES];
	uint8_t  version;
	uint8_t  numOfCampaigns;
	bool     isBlacklistAll;
}BLACKLIST_TABLE;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


static const char* MapName 			= PREFS_BLACKLIST_MAP_NAME;

static const char* VersionKeyName	= BLACKLIST_VERSION_KEY_NAME;
static const char* BLKeyName  		= BLACKLIST_KEY_NAME;
static const char* BLLenKeyName		= BLACKLIST_LEN_KEY_NAME;
static MEMMAN_API_MemoryPoolHandle  *MemPoolHandle = NULL;



/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATM_MPL_BLACKLIST_CALLBACK BlacklistMessageCB = NULL;
static VGC_NTF_Handle	NotifyHandle = 0U;
static SYSTEMUTIL_CTX_Context 		AtmlibContext;			 /*context need for mutex creation*/
static SYSTEMUTIL_THR_Mutex_t  		AtmMplBlacklistMutex;	 /* mutex required to access copy of Blacklist's EMM data */

static bool IsInit = false;
static PREFS_API_SessionHandle	SessionHandle = 0U;
static PREFS_API_MapHandle		MapHandle;


static uint32_t MaxBlacklistEntries = DEFAULT_MAX_BLACKLIST_ENTRIES;
static bool	BlacklistProcessingEnabled = DEFAULT_BLACKLIST_PROCESSING_ENABLED;


static EMM_BLACKLIST_MESSAGE *pLocalEmmBlacklistMessage;
static BLACKLIST_TABLE *pBlacklistTable;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS SetVgcNotification(void);
static VGC_NTF_STATUS NotifyCallback(VGC_NTF_Handle	obj_handle,
									 uint8_t	   *notification,
									 uint32_t		notification_length);
void LockLocalBlacklistEmm(bool *is_lock);
void UnlockLocalBlacklistEmm(bool *is_lock);
static SYSTEM_STATUS LockBlacklist(void);
static SYSTEM_STATUS UnLockBlacklist(void);
static SYSTEM_STATUS CheckBlacklistSchemaVersion(void);
static bool isNewVersionCampaignsBlacklist(const uint8_t *notification);
static void ScanBlacklistTableForBlacklistAll(BLACKLIST_TABLE *pBlacklistTablenotification, bool *isBlacklistAll);
static void UpdateLocalBlacklistEmmFromRam(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Init)
	SYSTEM_STATUS		status = ATMLIB_MPL_BLACKLIST_STATUS_OK;
	SYSTEM_STATUS		tmp_status = ATMLIB_MPL_BLACKLIST_STATUS_OK;
	SYSTEMCONFIG_HANDLE	file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("start");

	/* Open config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
			BLACKLIST_CONFIG_FILE_SECTION_NAME,
			"ENABLE_BLACKLIST_PROCESSING",
			&BlacklistProcessingEnabled);

	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read ENABLE_BLACKLIST_PROCESSING from config, using default ");
		BlacklistProcessingEnabled = DEFAULT_BLACKLIST_PROCESSING_ENABLED;
	}

	if (BlacklistProcessingEnabled == true)
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  BLACKLIST_CONFIG_FILE_SECTION_NAME,
											  "MAX_BLACKLIST_ENTRIES",
											  &MaxBlacklistEntries);
		if ((!SYSTEM_STATUS_IS_OK(status)) || (MaxBlacklistEntries > DEFAULT_MAX_BLACKLIST_ENTRIES) )
		{
			ATM_LOG_LOW_REPORT_0("Max Blacklist Entries undefined or too large. Taking Default");
			MaxBlacklistEntries = DEFAULT_MAX_BLACKLIST_ENTRIES;
		}

		pLocalEmmBlacklistMessage = NULL;
		pBlacklistTable = NULL;

		MemPoolHandle = pMemPool;

		pLocalEmmBlacklistMessage = MEMMAN_API_CallocStaticP(pMemPool, 1, sizeof(EMM_BLACKLIST_MESSAGE));

		ATM_XERR_CHECK_RAISE( pLocalEmmBlacklistMessage != NULL, status, ATMLIB_MPL_BLACKLIST_STATUS_OUT_OF_RESOURCES);

		pBlacklistTable = MEMMAN_API_CallocStaticP(pMemPool, 1, sizeof(BLACKLIST_TABLE));

		ATM_XERR_CHECK_RAISE( pBlacklistTable != NULL, status, ATMLIB_MPL_BLACKLIST_STATUS_OUT_OF_RESOURCES);

		pBlacklistTable->numOfCampaigns = 0;
		pBlacklistTable->version = 0;
		pBlacklistTable->isBlacklistAll = false;

		pLocalEmmBlacklistMessage->wasTableUpdatedByEMM = false;
		pLocalEmmBlacklistMessage->isBlacklistAll = false;

		/* Init VGC interface to receive Blacklist updates via EMM */
		status = VGC_NTF_Init();
		ATM_XERR_AB_P(status, VGC_NTF_STATUS_OK);

		status = PREFS_API_Init();
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

		/* Create Blacklist Mutex */
		ATM_LOG_LOW_REPORT_0("Creating Blacklist Mutex");

		status = ATMLIB_OS_WL_GetContext(E_ATMLIB_COMP_ID_ATMLIB, &AtmlibContext);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		status = SYSTEMUTIL_THR_MutexInit (&AtmMplBlacklistMutex, NULL, AtmlibContext);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));


		/* Init Prefs interface to store Blacklist Table at NVRAM */
		status = PREFS_API_CreateSession(&SessionHandle);
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

		status = PREFS_API_Session_GetMap(SessionHandle, MapName, &MapHandle);
		if (status == PREFS_API_STATUS_FAILURE)
		{
			status = ATMLIB_MPL_BLACKLIST_STATUS_ERROR;
			ATM_XERR_GO(0);
		}
		else if (status == PREFS_API_STATUS_NO_MAP)
		{
			status = PREFS_API_Session_CreateMap(SessionHandle, MapName, &MapHandle);
			ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

			status = PREFS_API_Session_CommitPermanent(SessionHandle);
			ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);
		}
		else
		{
		    /* Do nothing */
		}

		status = CheckBlacklistSchemaVersion();
	}
	else
	{
		ATM_LOG_LOW_REPORT_0("Blacklist processing NOT enabled");
		status = ATMLIB_MPL_BLACKLIST_STATUS_OK;
	}

	IsInit = true;

	ATM_EXIT_POINT;

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		/* Close config file */
		tmp_status = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(tmp_status, SYSTEMCONFIG_STATUS_OK);
	}

	if (IsInit == false)
	{
		/* Free Memory allocated for BL buffers */
		ATM_LOG_LOW_REPORT_0("Blacklist Init Failed. Releasing Blacklist Memory");
		if (pBlacklistTable != NULL)
		{
			tmp_status = MEMMAN_API_FreeStaticP(MemPoolHandle, pBlacklistTable);
			if (!SYSTEM_STATUS_IS_OK(tmp_status))
			{
				ATM_LOG_LOW_REPORT_0("Failed to Release Blacklist Table");
			}

		}
		if (pLocalEmmBlacklistMessage != NULL)
		{
			tmp_status = MEMMAN_API_FreeStaticP(MemPoolHandle, pLocalEmmBlacklistMessage);
			if (!SYSTEM_STATUS_IS_OK(tmp_status))
			{
				ATM_LOG_LOW_REPORT_0("Failed to Release local Blacklist Emm Message");
			}

		}
	}

	return((SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_BLACKLIST_STATUS_OK : ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Term)
	VGC_NTF_STATUS vgcStatus;
	SYSTEM_STATUS  status = ATMLIB_MPL_BLACKLIST_STATUS_ERROR;

	ATM_LOG_LOW_REPORT_0("start");
	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_BLACKLIST_STATUS_NOT_INIT);

	if (BlacklistProcessingEnabled == true)
	{
		/* Terminate VGC interface */
		status = ATMLIB_MPL_Blacklist_UnRegisterCallback(BlacklistMessageCB);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_LOW_REPORT_0("Failed to Unregister Blacklist Callback");
		}

		vgcStatus  = VGC_NTF_Term();
		if (vgcStatus != VGC_NTF_STATUS_OK)
		{
			ATM_LOG_LOW_REPORT_0("Failed to Term VGC NTF");
		}

		/* Free Memory allocated for BL buffers */
		status = MEMMAN_API_FreeStaticP(MemPoolHandle, pBlacklistTable);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_LOW_REPORT_0("Failed to Release Blacklist Table");
		}
		status = MEMMAN_API_FreeStaticP(MemPoolHandle, pLocalEmmBlacklistMessage);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_LOW_REPORT_0("Failed to Release local Blacklist Emm Message");
		}

		/* Destroy Mutex */
		ATM_LOG_LOW_REPORT_0("Destroying Blacklist Mutex");
		status = SYSTEMUTIL_THR_MutexDestroy(&AtmMplBlacklistMutex);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_LOW_REPORT_0("Failed to Destroy Blacklist Mutex");
		}

		/* Terminate Prefs Interface */
		status = PREFS_API_DestroySession(SessionHandle);
		if (status != PREFS_API_STATUS_OK)
		{
			ATM_LOG_LOW_REPORT_0("Failed to Destroy Prefs Session");
		}

		status = PREFS_API_Term();
		if (status != PREFS_API_STATUS_OK)
		{
			ATM_LOG_LOW_REPORT_0("Failed to Terminate PREFS");
		}

	}
	else
	{
		ATM_LOG_LOW_REPORT_0("BlacklistProcessing is NOT enabled");
	}

	SessionHandle = 0U;
	MapHandle = 0U;
	IsInit = false;

	ATM_EXIT_POINT;

	return (ATMLIB_MPL_BLACKLIST_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_RegisterCallback(ATM_MPL_BLACKLIST_CALLBACK callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_RegisterCallback)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_0("start");
	ATM_XERR_CHECK_RAISE(callback != NULL, status, ATM_STATUS_INVALID_PARAMS);

	if (BlacklistProcessingEnabled == false)
	{
		ATM_LOG_LOW_REPORT_0("Blacklist Processing Disabled");
		status = ATM_STATUS_OK;
	}
	else
	{
		status = SetVgcNotification();
		ATM_XERR_GO_P(status, ATM_STATUS_OK);
		BlacklistMessageCB = callback;
	}

	ATM_EXIT_POINT;
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_UnRegisterCallback(ATM_MPL_BLACKLIST_CALLBACK callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_UnRegisterCallback)
	SYSTEM_STATUS  status = ATM_STATUS_OK;
	VGC_NTF_STATUS vgc_status;

	ATM_LOG_LOW_REPORT_0("start");
	ATM_XERR_CHECK_RAISE((callback == BlacklistMessageCB), status, ATM_STATUS_INVALID_PARAMS);


	if (BlacklistProcessingEnabled == true)
	{
		BlacklistMessageCB = NULL;

		vgc_status = VGC_NTF_Filter_DestroyObject(NotifyHandle);
		ATM_XDEBUG_CHECK_P(vgc_status, VGC_NTF_STATUS_OK);
		NotifyHandle = 0U;
	}

	ATM_EXIT_POINT;
	return(status);
}

/*---------------------------------------------------------------------------*/
void LockLocalBlacklistEmm(bool *is_lock)
{
	ATM_DEBUG_DEFINE_FUNC(LockLocalBlacklistEmm)

	SYSTEM_STATUS lock_status = ATM_STATUS_OK;

	LOCK_BLACKLIST_DATA(lock_status, (*is_lock) );

	ATM_EXIT_POINT;

	return;
}

/*---------------------------------------------------------------------------*/
void UnlockLocalBlacklistEmm(bool *is_lock)
{
	ATM_DEBUG_DEFINE_FUNC(UnlockLocalBlacklistEmm)

	SYSTEM_STATUS lock_status = ATM_STATUS_OK;

	UNLOCK_BLACKLIST_DATA(lock_status, (*is_lock) );

	return;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_UpdateTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_UpdateTable)
	bool is_lock = false;
	SYSTEM_STATUS status = ATMLIB_MPL_BLACKLIST_STATUS_OK;

	if (BlacklistProcessingEnabled == true)
	{

		/* Take Blacklist Mutex */
		LockLocalBlacklistEmm(&is_lock);

		/* Update Black List RAM Table */
		pBlacklistTable->version = pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_VERSION_POS];
		pBlacklistTable->numOfCampaigns = pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_NUM_OF_CAMPAIGNS_POS];
		if (pBlacklistTable->numOfCampaigns > MaxBlacklistEntries)
		{
			ATM_LOG_LOW_REPORT_2("Blacklist too long - taking only max size. Max: %u, Actual: %d", MaxBlacklistEntries, pBlacklistTable->numOfCampaigns);
			pBlacklistTable->numOfCampaigns = MaxBlacklistEntries;
		}
		memcpy((uint8_t *)(&pBlacklistTable->campaignId[0]), &pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_FIRST_CAMPAIGN_POS], (pBlacklistTable->numOfCampaigns * sizeof(uint32_t)) );
		/* Release Blacklist Mutex */
		UnlockLocalBlacklistEmm(&is_lock);

		/* Scan new Blacklist Table to check if all campaigns are blacklisted */
		ScanBlacklistTableForBlacklistAll(pBlacklistTable, &pBlacklistTable->isBlacklistAll);

		/* Update Black List Prefs (NVRAM) Table */
		status = ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable();
	}

	return status;
}

/*---------------------------------------------------------------------------*/
bool ATMLIB_MPL_Blacklist_IsCampaignBlacklisted(uint32_t campaignID)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_IsCampaignBlacklisted)
	uint32_t i_ind;
	bool result = false;

	if (BlacklistProcessingEnabled == true)
	{
		ATM_LOG_LOW_REPORT_1("Blacklist Size: %d", pBlacklistTable->numOfCampaigns);

		if (pBlacklistTable->isBlacklistAll == true)
		{
			result = true;
		}
		else
		{
			for (i_ind = 0U; i_ind < pBlacklistTable->numOfCampaigns; i_ind++)
			{
				ATM_LOG_LOW_REPORT_2("Blacklist Entry: %d, Campaign: %d", i_ind, pBlacklistTable->campaignId[i_ind]);
				if (campaignID == pBlacklistTable->campaignId[i_ind])
				{
					result = true;
					break;
				}
			}
		}
	}

	return result;
}

/*===========================================================================*/
/* BLACKLIST NVRAM TABLE STORAGE AT PREFS Functions:						 */
/*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable)

	SYSTEM_STATUS status = ATMLIB_MPL_BLACKLIST_STATUS_OK;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_BLACKLIST_STATUS_NOT_INIT);

	if (BlacklistProcessingEnabled == true)
	{
		/*In order to avoid data moves in persistent memory, always store maximum Blacklist Table size */
		status = PREFS_API_Map_SetByteArray(MapHandle, BLKeyName, (uint8_t *)pBlacklistTable, sizeof(BLACKLIST_TABLE));
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

		status = PREFS_API_Map_SetUint32(MapHandle, BLLenKeyName, sizeof(BLACKLIST_TABLE));
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

		status = PREFS_API_Session_CommitPermanent(SessionHandle);
		ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);

		status = ATMLIB_MPL_BLACKLIST_STATUS_OK;
	}

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable)
	SYSTEM_STATUS status = ATMLIB_MPL_BLACKLIST_STATUS_DATA_NOT_FOUND;
	uint32_t max_blacklist_size = sizeof(BLACKLIST_TABLE);
	uint32_t actual_blacklist_size = sizeof(BLACKLIST_TABLE);

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_BLACKLIST_STATUS_NOT_INIT);

	if (BlacklistProcessingEnabled == true)
	{

		status = PREFS_API_Map_GetUint32(MapHandle, BLLenKeyName, &actual_blacklist_size);
		if (status == PREFS_API_STATUS_INVALID_PARAM)
		{
			ATM_LOG_LOW_REPORT_0("Prefs Blacklist Table Does Not Exist");
			status = ATMLIB_MPL_BLACKLIST_STATUS_DATA_NOT_FOUND;
		}
		else
		{
			ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);
			ATM_LOG_LOW_REPORT_2("Prefs Blacklist Table Size: Max[%d], Actual[%d]",max_blacklist_size, actual_blacklist_size);
			/*check that the size does not exceed the size of the store array*/
			ATM_XERR_CHECK_RAISE(actual_blacklist_size <= max_blacklist_size, status, ATMLIB_MPL_BLACKLIST_STATUS_OUT_OF_BOUND);

			status = PREFS_API_Map_GetByteArray(MapHandle, BLKeyName, (uint8_t *)pBlacklistTable, &actual_blacklist_size);
			ATM_XERR_CHECK_RAISE((status!=PREFS_API_STATUS_INVALID_PARAM), status, ATMLIB_MPL_BLACKLIST_STATUS_DATA_NOT_FOUND);
			ATM_XERR_CHECK_RAISE_P(status, PREFS_API_STATUS_OK, status, ATMLIB_MPL_BLACKLIST_STATUS_ERROR);
			UpdateLocalBlacklistEmmFromRam();

			status = ATMLIB_MPL_BLACKLIST_STATUS_OK;
		}

	}

	ATM_EXIT_POINT

	if ((status != ATMLIB_MPL_BLACKLIST_STATUS_OK) && (BlacklistProcessingEnabled == true))
		/* We might have read partial or garbage data - reset Ram Table */
	{
		pBlacklistTable->numOfCampaigns = 0;
		pBlacklistTable->version = 0;
		pBlacklistTable->isBlacklistAll = false;
	}

	return(status);
}



/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] activation_state the state that cause the activation
    @return none
*/
static SYSTEM_STATUS SetVgcNotification(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(SetVgcNotification)
	VGC_NTF_STATUS	status;
	VGC_NTF_STATUS	status_temp;
	uint8_t			filter[] = {VGC_NTF_ACTION_ARRAY_FILTER_TYPE, VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION };
	bool			is_obj_created = false;

	ATM_LOG_LOW_REPORT_0("start");
	status = VGC_NTF_Filter_CreateObject(&NotifyHandle);
	ATM_XERR_GO_P(status, VGC_NTF_STATUS_OK);
	is_obj_created = true;

	status = VGC_NTF_Filter_Configure(NotifyHandle, VGC_NTF_MW_NOTIFICATION_TYPE, filter, sizeof(filter));
	ATM_XERR_GO_P(status, VGC_NTF_STATUS_OK);

	status = VGC_NTF_Filter_SetClientNotify(NotifyHandle, NotifyCallback);
	ATM_XERR_GO_P(status, VGC_NTF_STATUS_OK);

	ATM_EXIT_POINT;
	if ( (status != VGC_NTF_STATUS_OK) && (is_obj_created == true) )
	{
		status_temp = VGC_NTF_Filter_DestroyObject(NotifyHandle);
		ATM_ASSERT(status_temp == VGC_NTF_STATUS_OK);
		NotifyHandle = 0U;
	}
	return((status == VGC_NTF_STATUS_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] obj_handle
    @param[in] notification
    @param[in] notification_length
    @return none
*/
static VGC_NTF_STATUS NotifyCallback(VGC_NTF_Handle	obj_handle,
									 uint8_t       *notification,
									 uint32_t		notification_length)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(Notifycallback)
	VGC_NTF_STATUS status = VGC_NTF_STATUS_OK;
	bool is_lock = false;
	bool isNewVersion = false;

	ATM_LOG_LOW_REPORT_2("start, [0x%x]Receiving Emm Blacklist message, data length = %d", obj_handle, notification_length);
	ATM_XERR_CHECK_RAISE_P(obj_handle, NotifyHandle, status, VGC_NTF_STATUS_FAIL);
	ATM_XERR_CHECK_RAISE(notification != NULL, status, VGC_NTF_STATUS_FAIL);
	ATM_XJMP_GO(BlacklistMessageCB != NULL);


	/* Take Mutex */
	LockLocalBlacklistEmm(&is_lock);
	if (pLocalEmmBlacklistMessage->wasTableUpdatedByEMM == false)
	{
		memcpy(pLocalEmmBlacklistMessage->data, notification, notification_length);
		pLocalEmmBlacklistMessage->wasTableUpdatedByEMM = true;
		/* Release Mutex */
		UnlockLocalBlacklistEmm(&is_lock);
		ATM_LOG_LOW_REPORT_1("First EMM - Updating Blacklist EMM version to %d", pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_VERSION_POS]);
		BlacklistMessageCB();
	}
	else
	{
		isNewVersion = isNewVersionCampaignsBlacklist(notification);
		if (isNewVersion == true)
		{
			memcpy(pLocalEmmBlacklistMessage->data, notification, notification_length);
			/* Release Mutex */
			UnlockLocalBlacklistEmm(&is_lock);
			ATM_LOG_LOW_REPORT_1("New Version - Updating Blacklist EMM version to %d", pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_VERSION_POS]);
			BlacklistMessageCB();
		}
		else
		{
			/* Release Mutex */
			UnlockLocalBlacklistEmm(&is_lock);
			ATM_LOG_LOW_REPORT_1("Incoming Blacklist EMM of existing version: %d", pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_VERSION_POS]);
		}
	}

	ATM_EXIT_POINT
	return(status);
}
/*---------------------------------------------------------------------------*/

static void UpdateLocalBlacklistEmmFromRam(void)
{
	pLocalEmmBlacklistMessage->wasTableUpdatedByEMM = true;
	pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_VERSION_POS] = pBlacklistTable->version;
	pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_NUM_OF_CAMPAIGNS_POS] = pBlacklistTable->numOfCampaigns;

	memcpy(&pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_FIRST_CAMPAIGN_POS], (uint8_t *)(&pBlacklistTable->campaignId[0]), (pBlacklistTable->numOfCampaigns * sizeof(uint32_t)) );

	return;
}


/*---------------------------------------------------------------------------*/
static bool isNewVersionCampaignsBlacklist(const uint8_t *notification)
{
	bool isNewVersion = true;

	/* Version is different if campaigns entries are different
	  (even if entries are the same but in different order we still consider it a new version) */
	if (pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_NUM_OF_CAMPAIGNS_POS] == notification[BLACKLIST_EMM_NUM_OF_CAMPAIGNS_POS])
	{
		if (0 == memcmp(&pLocalEmmBlacklistMessage->data[BLACKLIST_EMM_FIRST_CAMPAIGN_POS], &notification[BLACKLIST_EMM_FIRST_CAMPAIGN_POS], notification[BLACKLIST_EMM_NUM_OF_CAMPAIGNS_POS]*sizeof(uint32_t)) )
		{
			isNewVersion = false;
		}
	}

	return (isNewVersion);
}

/*---------------------------------------------------------------------------*/
static void ScanBlacklistTableForBlacklistAll(BLACKLIST_TABLE *pBlacklistTablenotification, bool *isBlacklistAll)
{
	ATM_DEBUG_DEFINE_FUNC(ScanBlacklistTableForBlacklistAll)
	uint8_t i_ind = 0;
	uint32_t *pCurCampain = &pBlacklistTablenotification->campaignId[0];

	*isBlacklistAll = false;
	for (i_ind = 0U; i_ind < pBlacklistTablenotification->numOfCampaigns; i_ind++)
	{
		if (0 == (*pCurCampain))
		{
			*isBlacklistAll = true;
			ATM_LOG_LOW_REPORT_1("Blacklist All Campaigns Mark found at entry: %d",i_ind);
			break;
		}
		pCurCampain++;
	}

	return;
}

/*---------------------------------------------------------------------------*/

static SYSTEM_STATUS LockBlacklist(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = SYSTEMUTIL_THR_MutexLock(&AtmMplBlacklistMutex);

	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS UnLockBlacklist(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = SYSTEMUTIL_THR_MutexUnlock(&AtmMplBlacklistMutex);

	return status;
}

/*===========================================================================*/
/* BLACKLIST NVRAM TABLE STORAGE AT PREFS :									 */
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckBlacklistSchemaVersion(void)
{
	ATM_DEBUG_DEFINE_FUNC(CheckBlacklistSchemaVersion)
	SYSTEM_STATUS status = ATMLIB_MPL_BLACKLIST_STATUS_OK;
	uint8_t ver_array[1];
	uint32_t ver_array_size = 1;
	bool set_version = false;

	/*get version*/
	status = PREFS_API_Map_GetByteArray(MapHandle, VersionKeyName, ver_array, &ver_array_size);
	ATM_XERR_GO(status != PREFS_API_STATUS_FAILURE);

	/*if version is not set at all*/
	if(status == PREFS_API_STATUS_INVALID_PARAM)
	{
		ATM_LOG_LOW_REPORT_0("No Blacklist Table schema version set.");
	}
	else
	{
		/*if versions are equal - do nothing*/
		ATM_XJMP_GO_S(ver_array[0] != (uint8_t)PREFS_BLACKLIST_SCHEMA_VERSION);

		if (ver_array[0] < PREFS_BLACKLIST_SCHEMA_VERSION)
		{
			/*roll forward*/
			ATM_LOG_LOW_REPORT_2("ROLL FWD:Blacklist Table schema:[%d], new:[%d]", ver_array[1], PREFS_BLACKLIST_SCHEMA_VERSION);
		}

		if (ver_array[0] > PREFS_BLACKLIST_SCHEMA_VERSION)
		{
			/*roll back*/
			ATM_LOG_LOW_REPORT_2("ROLL BACK:Blacklist Table schema:[%d], new:[%d]", ver_array[1], PREFS_BLACKLIST_SCHEMA_VERSION);
		}
	}

	set_version = true;

	ATM_EXIT_POINT

	/*key does not exist or versions are different*/
	if (set_version == true)
	{
		ver_array[0] = (uint8_t)PREFS_BLACKLIST_SCHEMA_VERSION;
		status = PREFS_API_Map_SetByteArray(MapHandle, VersionKeyName, ver_array, 1);
		ATM_LOG_LOW_REPORT_1("Setting version of Blacklist Table schema to:[%d]", PREFS_BLACKLIST_SCHEMA_VERSION);
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_BLACKLIST_STATUS_OK : ATMLIB_MPL_BLACKLIST_STATUS_ERROR;

	return status;
}
