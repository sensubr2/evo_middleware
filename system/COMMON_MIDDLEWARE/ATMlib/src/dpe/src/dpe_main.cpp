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
#include "nds/xstd.h"

/* project include files */
#include "atmlib_common.h"
#include "dpe_api.h"
#include "atmlib_api.h"
#include "dpe_common.h"
#include "dpe_benchmark.h"
#include "evaluator.h"
#include "profile_holder.h"
#include "pam_manager.h"
#include "tpm_parser.h"
#include "carman.h"
#include "carman_mgr.h"
#include "atmlib_mpl_profile_message.h"
#include "atmlib_mpl_carousel.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
extern          "C" {
#endif
/* Declare DPE Component id for debug logs */
ATM_DEFINE_LOGGING_ID
#ifdef __cplusplus
}
#endif

#define E_DPE_MSG_TYPE_INVALID					0
#define	E_DPE_MSG_TYPE_RUN_LEVEL_INIT			1
#define E_DPE_MSG_TYPE_RUN_LEVEL_ACTIVE			2
#define	E_DPE_MSG_TYPE_RUN_LEVEL_PVR			3
#define	E_DPE_MSG_TYPE_RUN_LEVEL_SHUTDOWN		4

#define	E_DPE_MSG_TYPE_ALLOCATE_RESOURCES		5
#define	E_DPE_MSG_TYPE_RELEASE_RESOURCES		6

#define E_DPE_RESOURCE_STATE_NONE 				0
#define E_DPE_RESOURCE_STATE_REQUESTED			1
#define E_DPE_RESOURCE_STATE_ALLOCATED			2

#define DEFAULT_PAM_PROCESSING_ENABLED	false /* pam processing is disabled by defaulet */
#define DEFAULT_CA_PROCESSING_ENABLED	true /* ca processing is enabled by defaulet */
#define DEFAULT_PROFILE_BIT_OFFSET_ENABLED	false /* profile bit offset field is disabled by defaulet */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define DEFAULT_MAX_TPT_DESCRIPTORS	10U /* maximum number of TPT descriptors in TPM message */
#define DEFAULT_PAM_PROCESSING_ENABLED	false /* pam processing is disabled by defaulet */
#define DEFAULT_MAX_QUOTA_TABLE_ENTRIES  0xFF
#define DEFAULT_TPM_PARSER_INTERVAL     500U /* default TPM parser interval in milliseconds */


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int DpeActiveRunLevel       = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
static uint8_t DpeRunLevelHandle;
static uint8_t AllocationState     = E_DPE_RESOURCE_STATE_NONE;
static uint32_t MaxTptDescriptors  = DEFAULT_MAX_TPT_DESCRIPTORS;
static bool PamProcessingEnabled   = DEFAULT_PAM_PROCESSING_ENABLED;
uint32_t cfgMaxQuotaTableEntries   = DEFAULT_MAX_QUOTA_TABLE_ENTRIES;
static uint32_t cfgTpmParserInterval = DEFAULT_TPM_PARSER_INTERVAL;

/*memory pool for allocating dynamic buffers (mainly for MPL's use)*/
static MEMMAN_API_MemoryPoolHandle* DPE_MemPool = NULL;
static bool CaProcessingEnabled = DEFAULT_CA_PROCESSING_ENABLED;
static bool ProfileBitoffsetEnabled = DEFAULT_PROFILE_BIT_OFFSET_ENABLED;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void* DPE_main( void *pData);

#ifdef DPE_CONFIG_DEBUG_ON
static void DPE_RunTest( uint32_t test_number);
#endif

static SYSTEM_STATUS RunLevelRequestInitialise(void);
static SYSTEM_STATUS RunLevelRequestActive(void);
static SYSTEM_STATUS RunLevelRequestShutdown(void);

static void HandleRunlevelMsg(const ATMLIB_MSG *msg);
static void HandleResourceMsg(const ATMLIB_MSG *msg);

static void HandleInitRequest(void);
static void HandleActiveRequest(void);
static void HandleShutdownRequest(void);
static void HandleResourceAllocation(void);
static void HandleResourceRelease(void);

static void ReadDpeMainParamsFromCfgFile(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS DPE_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE new_state, uint8_t handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_RunLevelRequest)
	SYSTEM_STATUS	status = DPE_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("Start, new_state = 0x%x", new_state);
	DpeRunLevelHandle = handle;

	DpeActiveRunLevel = new_state;

	switch (new_state)
	{
		case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
			status = RunLevelRequestInitialise();
			status = DPE_STATUS_ASYNC;
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
			status = RunLevelRequestActive();
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
			status = RunLevelRequestShutdown();
			break;

		default :
			break;
	}

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPE_ChangeEnableState(bool is_enabled)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_ChangeEnableState)
	SYSTEM_STATUS status = DPE_STATUS_OK;
	ATMLIB_MSG	  msg;

	ATM_LOG_LOW_REPORT_1("Start, is_enabled = %d",is_enabled);

	msg.msg_class = E_DPE_MSG_CLASS_RESOURCES;
	if(is_enabled == true)
	{
		ATM_XERR_GO(((DpeActiveRunLevel==E_ATM_RUN_LEVEL_REQUEST_STATE_PVR) || (DpeActiveRunLevel==E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER) || (DpeActiveRunLevel==E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE)));
		msg.type = E_DPE_MSG_TYPE_ALLOCATE_RESOURCES;
	}
	else
	{
		msg.type = E_DPE_MSG_TYPE_RELEASE_RESOURCES;
	}
	status = DPE_SendMsg(&msg);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
bool DPE_GetPamProcessEnabledState(void)
{
	return PamProcessingEnabled;
}

/*===========================================================================*/
bool DPE_GetCaProcessEnabledState(void)
{
	return CaProcessingEnabled;
}

/*===========================================================================*/
bool DPE_GetProfileBitoffsetEnabledState(void)
{
	return ProfileBitoffsetEnabled;
}


/*===========================================================================*/
SYSTEM_STATUS DPE_SendMsg(const ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_SendMsg)
	SYSTEM_STATUS status;

	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_DPE, msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	return ((status == ATM_STATUS_OK) ? DPE_STATUS_OK : DPE_STATUS_ERROR);
}

/*===========================================================================*/
MEMMAN_API_MemoryPoolHandle *DPE_GetMemPool(void)
{
	return DPE_MemPool;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

static SYSTEM_STATUS RunLevelRequestInitialise(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestInitialise)
	SYSTEM_STATUS	status;
	ATMLIB_MSG	  	msg;

	ATM_LOG_LOW_REPORT_0("Start the DPE task");
	status = ATMLIB_OS_WL_CreateThread(E_ATMLIB_COMP_ID_DPE, DPE_main);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);

	DPE_InitProfileUpdateCallbackService();

	msg.msg_class = E_DPE_MSG_CLASS_RUN_LEVEL;
	msg.type = E_DPE_MSG_TYPE_RUN_LEVEL_INIT;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_DPE, &msg);

	ATM_EXIT_POINT
	return(status);
}

static SYSTEM_STATUS RunLevelRequestActive(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestActive)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	ATM_LOG_LOW_REPORT_0("Start");

	msg.msg_class = E_DPE_MSG_CLASS_RUN_LEVEL;
	msg.type = E_DPE_MSG_TYPE_RUN_LEVEL_ACTIVE;
	status = DPE_SendMsg(&msg);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Close the DPE modules and terminate the DPE task
    @return none
*/
static SYSTEM_STATUS RunLevelRequestShutdown(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestShutdown)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

    msg.msg_class = E_DPE_MSG_CLASS_RUN_LEVEL;
    msg.type = E_DPE_MSG_TYPE_RUN_LEVEL_SHUTDOWN;
    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_DPE, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	/* terminate the DPE task */
	status = ATMLIB_OS_WL_TerminateThread(E_ATMLIB_COMP_ID_DPE);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	return ((status == ATM_STATUS_OK) ? DPE_STATUS_OK : DPE_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
/** @brief Handles Shutdown tasks
    @return none
*/
static void HandleShutdownRequest(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleShutdownRequest)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	if(AllocationState == E_DPE_RESOURCE_STATE_ALLOCATED)
	{
		status = DPE_MGR_Term();
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	AllocationState = E_DPE_RESOURCE_STATE_NONE;

	ATM_LOG_LOW_REPORT_0("in shutdown process");

	 /* static memory should be reset when emulating shutdown at test environment */
	ProfileHolder::FreeInstance();
	PamManager::FreeInstance();
	TpmParser::FreeInstance();

	/* Send message to terminate the DPE task */
	msg.msg_class = E_DPE_MSG_CLASS_TERMINATION;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_DPE, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/** @brief This is the main function of this task
    @param[in] pData not used
    @return none
*/
static void* DPE_main( void *pData)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(DPE_main)
    ATMLIB_MSG		msg;
	SYSTEM_STATUS	status;
	PamManager		*pam_manager = NULL;
	TpmParser		*tpm_parser;
	ProfileHolder	*profile_holder;
	bool			loop = true;

	ATM_LOG_FN_ENTRY();
	ATM_LOG_LOW_REPORT_0("Start running DPE main...");

	status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_DPE, &DPE_MemPool);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	/* Read DPE related Configuration parameters */
	ReadDpeMainParamsFromCfgFile();

	/* create singleton objects */
	if (DPE_GetPamProcessEnabledState() == true)
	{
		pam_manager = PamManager::GetInstance();
	}

	tpm_parser = TpmParser::GetInstance();
	status = tpm_parser->Init(DPE_MemPool, MaxTptDescriptors);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

	profile_holder = ProfileHolder::GetInstance();

	while (loop == true)
	{
		msg.msg_class = E_DPE_MSG_CLASS_INVALID;
		status = ATMLIB_OS_WL_GetMsg(E_ATMLIB_COMP_ID_DPE, &msg);
		ATM_ASSERT(status == ATM_STATUS_OK);

		switch (msg.msg_class)
		{
			case E_DPE_MSG_CLASS_PAM_MANAGER:
				if (pam_manager != NULL)
				{
					pam_manager->HandleMessage(&msg);
				}
				break;

			case E_DPE_MSG_CLASS_MANAGER:
				DPE_MGR_HandleMessage(&msg);
				break;

			case E_DPE_MSG_CLASS_RUN_LEVEL:
				HandleRunlevelMsg(&msg);
				break;

			case E_DPE_MSG_CLASS_RESOURCES:
				HandleResourceMsg(&msg);
				break;

			case E_DPE_MSG_CLASS_TERMINATION:
				loop = false;
				break;

#ifdef DPE_CONFIG_DEBUG_ON
			case E_DPE_MSG_CLASS_BENCHMARK:
				ATM_LOG_LOW_REPORT_1("Run test %d", msg.info.l[0]);
				DPE_BENCHMARK_RunTest(msg.info.l[0]);
				break;
#endif

			default:
				ATM_LOG_WARNING_1("Message class unknown (%d)", msg.msg_class);
				break;
		}
	}

	ATM_LOG_LOW_REPORT_0("Terminating DPE main...");
	return (NULL);
}

#ifdef DPE_CONFIG_DEBUG_ON
/*---------------------------------------------------------------------------*/
/** @brief run a certain test on the archive manager
    @param[in] test_id the test id
    @return None
*/
static void DPE_RunTest( uint32_t test_number)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(DPE_RunTest)
	ATMLIB_MSG msg;
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_1("Run test number %d", test_number);
	msg.msg_class = E_DPE_MSG_CLASS_BENCHMARK;
	msg.info.l[0] = test_number;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_DPE, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
}
#endif

/*---------------------------------------------------------------------------*/
/** @brief Handle the run level messages
    @param[in] msg
    @return none
*/
static void HandleRunlevelMsg(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleRunlevelMsg)

	ATM_XERR_GO_P(msg->msg_class, E_DPE_MSG_CLASS_RUN_LEVEL);
	ATM_LOG_LOW_REPORT_1("New run level - %d", msg->type);
	switch (msg->type)
	{
		case E_DPE_MSG_TYPE_RUN_LEVEL_INIT:
			DpeActiveRunLevel = E_ATM_RUN_LEVEL_REQUEST_STATE_INIT;
			HandleInitRequest();
			ATMLIB_NotifyRunLevelChanged(E_ATM_RUN_LEVEL_REQUEST_STATE_INIT, DpeRunLevelHandle, ATM_STATUS_OK);
			break;

		case E_DPE_MSG_TYPE_RUN_LEVEL_ACTIVE:
			HandleActiveRequest();
			ATMLIB_NotifyRunLevelChanged(E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE, DpeRunLevelHandle, ATM_STATUS_OK);
			break;

		case E_DPE_MSG_TYPE_RUN_LEVEL_SHUTDOWN:
			HandleShutdownRequest();
			ATMLIB_NotifyRunLevelChanged(E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN, DpeRunLevelHandle, ATM_STATUS_OK);
			break;

		default :
			ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief Handle the resource allocation messages
    @param[in] msg
    @return none
*/
static void HandleResourceMsg(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleResourceMsg)

	ATM_XERR_GO_P(msg->msg_class, E_DPE_MSG_CLASS_RESOURCES);

	switch (msg->type)
	{
	case E_DPE_MSG_TYPE_ALLOCATE_RESOURCES:
		HandleResourceAllocation();
		break;

	case E_DPE_MSG_TYPE_RELEASE_RESOURCES:
		HandleResourceRelease();
		break;

	default:
		ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
		break;
	}

	ATM_EXIT_POINT
	return;
}


/*---------------------------------------------------------------------------*/
static void HandleInitRequest(void)
{
	ATM_DEBUG_DEFINE_FUNC(HandleInitRequest)

	ATM_LOG_LOW_REPORT_0("Start");

	NumericAttribute::SetMaxLength();
}


/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static void HandleActiveRequest(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleActiveRequest)
    SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_0("Start");

	if(DPE_GetCaProcessEnabledState() == false)
	{
		/* CA is not processed, Dynamic Enablre Bit is irrelevant.
		   DPE loads regardless of Enable bit being set */
		status = DPE_ChangeEnableState(true);
		if(!SYSTEM_STATUS_IS_OK(status))
		{
		    ATM_LOG_ERROR_0("DPE_ChangeEnableState failed.");
		}
	}
	else if (AllocationState == E_DPE_RESOURCE_STATE_REQUESTED)
	{
		status = DPE_ChangeEnableState(true);
		if(!SYSTEM_STATUS_IS_OK(status))
		{
		    ATM_LOG_ERROR_0("DPE_ChangeEnableState failed.");
		}
	}
    else
    {
        ATM_LOG_LOW_REPORT_0("DPE_ChangeEnableState unchanged.");
    }
}


/*---------------------------------------------------------------------------*/
/** @brief Allocate resources
    @return none
*/
static void HandleResourceAllocation(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleResourceAllocation)
	SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_0("start");

	if (AllocationState != E_DPE_RESOURCE_STATE_ALLOCATED)
	{
		if( (DpeActiveRunLevel != E_ATM_RUN_LEVEL_REQUEST_STATE_PVR) &&
			(DpeActiveRunLevel != E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER) &&
			(DpeActiveRunLevel != E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) )
		{
			AllocationState = E_DPE_RESOURCE_STATE_REQUESTED;
		}
		else
		{
			status = DPE_MGR_Init();
			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

			AllocationState = E_DPE_RESOURCE_STATE_ALLOCATED;
		}
	}
}

/*---------------------------------------------------------------------------*/
/** @brief Release resources
    @return none
*/
static void HandleResourceRelease(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleResourceRelease)
	SYSTEM_STATUS  status;

	ATM_LOG_LOW_REPORT_0("start");

	if(AllocationState == E_DPE_RESOURCE_STATE_ALLOCATED)
	{
		status = DPE_MGR_HandleDynamicDisable();
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}
	AllocationState = E_DPE_RESOURCE_STATE_NONE;

}

/*---------------------------------------------------------------------------*/
static void ReadDpeMainParamsFromCfgFile(void)
{
	ATM_DEBUG_DEFINE_FUNC(ReadDpeMainParamsFromCfgFile)
	SYSTEM_STATUS status      = ATMLIB_MPL_PM_STATUS_OK;
	SYSTEM_STATUS file_status = ATMLIB_MPL_PM_STATUS_OK;
	SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	/* Open config file */
	file_status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);

	if (!SYSTEM_STATUS_IS_OK(file_status))
	{
	    ATM_LOG_ERROR_0("Cannot open file");
	}
	else
	{
    	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
    										  "DPE_CONFIGURATION",
    									      "ENABLE_PAM_PROCESSING",
    									      &PamProcessingEnabled);

      	if (!SYSTEM_STATUS_IS_OK(status))
      	{
      		ATM_LOG_WARNING_0("Cannot get ENABLE_PAM_PROCESSING. Setting to false.");
      		PamProcessingEnabled = DEFAULT_PAM_PROCESSING_ENABLED;
      	}
	    ATM_LOG_LOW_REPORT_1("is_pam_enabled:[%d]", PamProcessingEnabled);


	    status = SYSTEMCONFIG_GetBooleanValue(file_handle,
    		   								  "DPE_CONFIGURATION",
    									      "ENABLE_CA_PROCESSING",
    									      &CaProcessingEnabled);

	    if (!SYSTEM_STATUS_IS_OK(status))
	    {
    		ATM_LOG_WARNING_0("Cannot get ENABLE_CA_PROCESSING. Setting to true.");
    		CaProcessingEnabled = DEFAULT_CA_PROCESSING_ENABLED;
    	}

	    ATM_LOG_LOW_REPORT_1("is_ca_enabled:[%d]", CaProcessingEnabled);


    	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
    										  "DPE_CONFIGURATION",
    									      "ENABLE_PROFILE_BIT_OFFSET_PROCESSING",
    									      &ProfileBitoffsetEnabled);

	    if (!SYSTEM_STATUS_IS_OK(status))
	    {
		    ATM_LOG_WARNING_0("Cannot get ENABLE_PROFILE_BIT_OFFSET_PROCESSING. Setting to false.");
		    ProfileBitoffsetEnabled = DEFAULT_PROFILE_BIT_OFFSET_ENABLED;
	    }
        ATM_LOG_LOW_REPORT_1("is_profile_bit_offset_enabled:[%d]", ProfileBitoffsetEnabled);

    	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                      "DPE_CONFIGURATION",
    								  "MAX_TPT_DESCRIPTORS",
									  &MaxTptDescriptors);

	    if (!SYSTEM_STATUS_IS_OK(status))
	    {
		    ATM_LOG_WARNING_0("failed to read MAX_TPT_DESCRIPTORS from config, using default");
		    MaxTptDescriptors = DEFAULT_MAX_TPT_DESCRIPTORS;
	    }

		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                      "DPE_CONFIGURATION",
                                      "MAX_QUOTA_TABLE_ENTRIES",
                                      &cfgMaxQuotaTableEntries);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_WARNING_0("failed to read MAX_QUOTA_TABLE_ENTRIES from config, using default");
            cfgMaxQuotaTableEntries = DEFAULT_MAX_QUOTA_TABLE_ENTRIES;
        }
	    ATM_LOG_LOW_REPORT_1("Max allowed Quota Management Table entries %u.", cfgMaxQuotaTableEntries);

		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                      "DPE_CONFIGURATION",
                                      "TPM_PARSER_INTERVAL_DELAY_MS",
                                      &cfgTpmParserInterval);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            cfgTpmParserInterval = DEFAULT_TPM_PARSER_INTERVAL;
            ATM_LOG_WARNING_1("failed to read TPM_PARSER_INTERVAL_DELAY_MS from config, using default %ums", cfgTpmParserInterval);
        }
	    ATM_LOG_LOW_REPORT_1("TPM Parser interval delay %ums.", cfgTpmParserInterval);

	    if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	    {
		    (void)SYSTEMCONFIG_CloseFile(file_handle);
	    }
	}
	return;
}

uint32_t DPE_GetTpmParserIntervalDelay(void)
{
    return cfgTpmParserInterval;
}

