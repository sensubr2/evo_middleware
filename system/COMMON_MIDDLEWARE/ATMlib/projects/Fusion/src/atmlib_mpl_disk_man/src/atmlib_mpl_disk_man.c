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
#include "atmlib_mpl_disk_man.h"
#include "systemconfig.h"
#include "pdm_fs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define DEFAULT_PARTITION_NAME			"DATA"

#define CONFIG_FILE_SECTION_NAME		"ATM_MPL_CAT_DB_FILE_CONFIGURATION"
#define CONFIG_FILE_PARTITION_NAME_KEY	"PARTITION_NAME"

#define MAX_PARTITION_NAME_LENGTH		64U

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static PDM_FS_NotifyHandle PdmfsNotifyHandle;
static bool IsInit = false;
static uint8_t		  DiskmanPartitionName[MAX_PARTITION_NAME_LENGTH];
static DISK_MAN_DiskStateListener DiskStateListener;
static int32_t DiskRefCounter;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void ReadPartitionNameFromConfigFile(uint8_t	*partition_name);
static void DiskManNotifyCallback(PDM_FS_NotifyHandle handle, PDM_FS_State fs_state);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Init(DISK_MAN_DiskStateListener listener_func)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_Init)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE_P(IsInit, false ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

	status = PDM_FS_Init();
	ATM_XERR_CHECK_RAISE_P(status, PDM_FS_STATUS_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	ReadPartitionNameFromConfigFile(DiskmanPartitionName);
	
	DiskStateListener=listener_func;
	status = PDM_FS_RegisterStateListener(DiskmanPartitionName, DiskManNotifyCallback, &PdmfsNotifyHandle);
	ATM_XERR_CHECK_RAISE_P(status, PDM_FS_STATUS_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
	IsInit = true;
	DiskRefCounter=0;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_Term)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

	status = PDM_FS_UnregisterStateListener(PdmfsNotifyHandle);
	ATM_XDEBUG_CHECK_P(status, PDM_FS_STATUS_OK);
	
	DiskStateListener=NULL;

	status = PDM_FS_Term();
	ATM_XDEBUG_CHECK_P(status, PDM_FS_STATUS_OK);
	status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
	IsInit = false;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_GetDirtyFlag(bool * is_dirty)
{
	SYSTEM_STATUS status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
	
	status = PDM_FS_GetDirtyFlag(is_dirty);
		
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskRequest(bool requested)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_DiskRequest)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_1("Start, requested = %d", requested);
	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);
	ATM_XERR_CHECK_RAISE(DiskRefCounter>=0 ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);

	if (requested) 
	{
		if (DiskRefCounter==0) 
		{
			status = PDM_FS_SetForcedRequest(PdmfsNotifyHandle, requested);
			ATM_XERR_CHECK_RAISE_P(status, PDM_FS_STATUS_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
		}
		DiskRefCounter++;
	}
	else
	{
            if (DiskRefCounter>0)
            {
                DiskRefCounter--;
                if (DiskRefCounter==0) 
                {
                    status = PDM_FS_SetForcedRequest(PdmfsNotifyHandle, requested);
                    ATM_XERR_CHECK_RAISE_P(status, PDM_FS_STATUS_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
                }
            }
            else
            {
            ATM_LOG_LOW_REPORT_0("DiskRefCounter is equal to  0 ");
            }
	}
	status = ATMLIB_MPL_DISK_MAN_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_IsDiskInActiveState(bool *is_disk_active)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_IsDiskInActiveState)
	SYSTEM_STATUS status;
	PDM_FS_State fs_state;

	ATM_LOG_LOW_REPORT_0("Start.");
	
	*is_disk_active=false;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

	status = PDM_FS_GetCurrentState(DiskmanPartitionName, &fs_state);
	ATM_XERR_CHECK_RAISE_P(status, PDM_FS_STATUS_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	
	if ((fs_state==PDM_FS_StateActive) || (fs_state==PDM_FS_StateComponentActive)) 
	{
		*is_disk_active=true;
	}

	status = ATMLIB_MPL_DISK_MAN_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(ATMLIB_MPL_DISK_MAN_STATE disk_state)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete)
	SYSTEM_STATUS status;
	PDM_FS_State fs_state;

	ATM_LOG_LOW_REPORT_0("Start.");
	
	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT);

	if (disk_state == E_ATMLIB_MPL_DISK_MAN_STATE_IDLE_PENDING)
	{	
		fs_state = PDM_FS_StateIdlePending;
		status = PDM_FS_AcknowledgeStateChange(PdmfsNotifyHandle, fs_state);
		ATM_XERR_CHECK_RAISE_P(status, PDM_FS_STATUS_OK ,status, ATMLIB_MPL_DISK_MAN_STATUS_ERROR);
	}
	
	status = ATMLIB_MPL_DISK_MAN_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[out] partition_name 
    @return  None
*/
static void ReadPartitionNameFromConfigFile(uint8_t	*partition_name)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(ReadPartitionNameFromConfigFile)
	SYSTEM_STATUS		status;
	SYSTEMCONFIG_HANDLE	file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t			len = MAX_PARTITION_NAME_LENGTH;

    ATM_LOG_FN_ENTRY();
	/* Open config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	if (SYSTEM_STATUS_IS_OK(status))
	{
		/* Get partition name */
		status = SYSTEMCONFIG_GetStringValue(file_handle, CONFIG_FILE_SECTION_NAME, CONFIG_FILE_PARTITION_NAME_KEY, 
											 &len, (char*)partition_name);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CONFIG_FILE_SECTION_NAME, CONFIG_FILE_PARTITION_NAME_KEY, status);
			strncpy((char*)partition_name, DEFAULT_PARTITION_NAME, MAX_PARTITION_NAME_LENGTH);
		}

		/* Close config file */
		status = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
	}
	else
	{	/* set the Default values */
		ATM_LOG_WARNING_2("Unable to open atm config file: %s, 0x%x. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
		strncpy((char*)partition_name, DEFAULT_PARTITION_NAME, MAX_PARTITION_NAME_LENGTH);
	}
}

/*---------------------------------------------------------------------------*/
/** @brief called by PDM when FS state is changed
    @return  None
*/
static void DiskManNotifyCallback(PDM_FS_NotifyHandle handle, PDM_FS_State fs_state)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(DiskManNotifyCallback)
	ATMLIB_MPL_DISK_MAN_STATE disk_state;
	
	ATM_LOG_LOW_REPORT_1("Start, fs_state = %d", fs_state);
	
	switch(fs_state)
	{
		case PDM_FS_StateActive:
		case PDM_FS_StateComponentActive:
			disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_ACTIVE;
			break;
		case PDM_FS_StateIdle:
			disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_IDLE;
			break;
		case PDM_FS_StateIdlePending:
			disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_IDLE_PENDING;
			break;	
		case PDM_FS_StateNotMounted:
			disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_NOT_MOUNTED;
			break;
		case PDM_FS_StateFailed:
			disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_FAILED;
			break;			
		default:
			disk_state = E_ATMLIB_MPL_DISK_MAN_STATE_NONE;
			break;
	}
	
	if (DiskStateListener!=NULL) 
	{
		DiskStateListener(disk_state);
	}	

}


