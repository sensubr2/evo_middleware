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
#include "string.h"

/* project include files */
#include "atm_test_debug.h" 
#include "atm_test_input_tpm.h"
#include "atm_test_input_pam.h"
#include "atm_test_input_ca_data.h"
#include "atm_test_input_manifest.h"
#include "atm_test_utils_definition.h"
#include "atm_test_utils.h"
#include "atmlib_mpl_cat.h"
#include "atm_test_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*defines of cfg file names*/
#define     ATMLIB_CONFIG_NAME             "/NDS/config/bsysconfig.bin"
#define     ATMLIB_CONFIG_NAME_LAUNCH1     "/NDS/config/bsysconfig.bin.launch1"
#define     ATMLIB_CONFIG_NAME_CANALD      "/NDS/config/bsysconfig.bin.CanalD"
#define     ATMLIB_CONFIG_NAME_TMP         "/NDS/config/bsysconfig.bin.backup"


/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static uint8_t PamVersion = 0;

/*****************************************************************************\
  \Function prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Function bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_UTILS_SendPAM(uint8_t type)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_UTILS_SendPAM)

	switch(type)
	{
	case ATM_TEST_UTILS_PAM_TYPE_1:
		ATM_TEST_INPUT_PAM_SendPam(PAM_DEF_Pam, PamVersion);
		break;

	default :
		ATM_TEST_LOG_ERROR_1("PAM type [%d] unknown", type);
		break;
	}
}

/*===========================================================================*/
void ATM_TEST_UTILS_SendCaData(uint8_t type)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_UTILS_SendCaData)

	switch(type)
	{
	case ATM_TEST_UTILS_CA_DATA_TYPE_1:
		ATM_TEST_INPUT_CA_DATA_SendCaData(CA_DATA_SERVICE_IDS_DEF_data, CA_DATA_REGION_BITS_DEF_data);
		break;

	case ATM_TEST_UTILS_CA_DATA_TYPE_2:
		ATM_TEST_INPUT_CA_DATA_SendCaData(CA_DATA_SERVICE_IDS_DEF_data, CA_DATA_REGION_BITS_DEF_data2);
		break;
		
	default :
		ATM_TEST_LOG_ERROR_1("PAM type [%d] unknown", type);
		break;
	}
}

/*===========================================================================*/
void ATM_TEST_UTILS_SendTPM(uint8_t type)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_UTILS_SendTPM)

	ATM_TEST_INPUT_TPM_VERSIONS	tpm_versions = {true,true,false};
			
	switch(type)
	{
	case ATM_TEST_UTILS_TPM_TYPE_1:
		ATM_TEST_INPUT_TPM_SendTpm(ADT_DEF_RecordList, TPT_DEF_RecordList, NULL, &tpm_versions);
		break;

	default:
		ATM_TEST_LOG_ERROR_1("TPM type [%d] unknown", type);
		break;
	}
}

/*===========================================================================*/
void ATM_TEST_UTILS_SendManifest(uint8_t type,bool set_ad_in_pcat)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_UTILS_SendManifest)

	switch(type)
	{
	case ATM_TEST_UTILS_MANIFEST_TYPE_1:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_2:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns2,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_3:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns3,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_4:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns4,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_5:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns5,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_6:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns6,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_7:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns7,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_8:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns8,false,false);
		break;

	case ATM_TEST_UTILS_MANIFEST_TYPE_9:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns9,false,false);
		break;
		
	case ATM_TEST_UTILS_MANIFEST_TYPE_10:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns10,false,false);
		break;	
		
	case ATM_TEST_UTILS_MANIFEST_TYPE_11:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns11,false,false);
		break;	

	case ATM_TEST_UTILS_MANIFEST_TYPE_12:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns12,false,false);
		break;	
		
	case ATM_TEST_UTILS_MANIFEST_TYPE_13:
		ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns13,false,false);
		break;	

    case ATM_TEST_UTILS_MANIFEST_TYPE_14:
        ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns14,false,false);
        break;
        
    case ATM_TEST_UTILS_MANIFEST_TYPE_15:
        ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns15,false,false);
        break;        
    case ATM_TEST_UTILS_MANIFEST_TYPE_16:
        ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns16,false,false);
        break;        
    case ATM_TEST_UTILS_MANIFEST_TYPE_17:
        ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns17,false,false);
        break;       
    case ATM_TEST_UTILS_MANIFEST_TYPE_18:
        ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns18,false,false);
        break;       
    case ATM_TEST_UTILS_MANIFEST_TYPE_19:
        ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns19,false,false);
        break;       
    case ATM_TEST_UTILS_MANIFEST_TYPE_20:
        ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEF_campaigns20,false,false);
        break;       
    default :
		ATM_TEST_LOG_ERROR_1("Manifest type [%d] unknown", type);
		break;
	}
}
/*===========================================================================*/
void ATM_TEST_UTILS_SendLimitationsManifest(uint8_t type,
                                            uint32_t    campaign_id,
											uint8_t limitation_type, 
											ATM_TEST_UTILS_LIMIT_CHANGE *limitation_data,
											bool set_ad_in_pcat)
{											
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_UTILS_SendLimitationsManifest)

	switch(type)
	{		
	case ATM_TEST_UTILS_MANIFEST_TYPE_10:
		ATM_TEST_INPUT_MANIFEST_SendLimitationManifest(MANIFEST_DEF_campaigns10, 
                                                       campaign_id,
													   limitation_type,
													   limitation_data,
													   set_ad_in_pcat);
		break;	

	default :
		ATM_TEST_LOG_ERROR_1("Manifest type [%d] unknown", type);
		break;
	}		
}	
/*===========================================================================*/
void ATM_TEST_UTILS_CleanCampaignDB(void)
{
	SYSTEM_STATUS status;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE SelectSpec = ATMLIB_MPL_CAT_HANDLE_INVALID;

	/* set select to all */
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &SelectSpec);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	/* delete all tables */
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
									   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE,
									   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
										   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN,
										   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
								   	   	   ATMLIB_MPL_CAT_OBJECT_TYPE_CAI,
								   	   	   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
										   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS,
										   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
										   ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,
										   SelectSpec);
	CU_ASSERT((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
    
	/* free the SelectSpec */
	status = ATMLIB_MPL_CAT_FreeSelectSpec(SelectSpec);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
}
/*===========================================================================*/
void ATM_TEST_UTILS_Set_Project_Configuration(ATM_TEST_UTILS_PROJECT_SETUP project_setup)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_UTILS_Set_Project_Configuration)
    int  ret_val;
	 
	static ATM_TEST_UTILS_PROJECT_SETUP cur_project_setup = E_ATM_TEST_UTILS_PROJECT_SETUP_ADSMART;

	if (project_setup != cur_project_setup)
	{
		if (project_setup == E_ATM_TEST_UTILS_PROJECT_SETUP_CANALD)
		{
			/* backup current Adsmart config file */
			ret_val = rename (ATMLIB_CONFIG_NAME, ATMLIB_CONFIG_NAME_TMP);
			ATM_TEST_LOG_REPORT_1("backup atmlib config file returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);
			(void)unlink(ATMLIB_CONFIG_NAME);
			/*set CanalD config file  */
			ret_val = rename(ATMLIB_CONFIG_NAME_CANALD, ATMLIB_CONFIG_NAME);
			ATM_TEST_LOG_REPORT_1("rename config returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);
		}
		else
		{
			/*revert*/
			ret_val = rename (ATMLIB_CONFIG_NAME, ATMLIB_CONFIG_NAME_CANALD);
			ATM_TEST_LOG_REPORT_1("backup atmlib config file returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);
			(void)unlink(ATMLIB_CONFIG_NAME);
			/*set Adsmart Configuration  */
			ret_val = rename(ATMLIB_CONFIG_NAME_TMP, ATMLIB_CONFIG_NAME);
			ATM_TEST_LOG_REPORT_1("rename config returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);		
		}
		cur_project_setup = project_setup;
	}
}
/*===========================================================================*/

void ATM_TEST_UTILS_SetConfigLaunch2(bool set_launch2)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_UTILS_SetConfigLaunch2)
    int  ret_val;

	/*default value is as in launch2 (pam_processing=T, blacklist_processing=T) */
	static bool is_launch2 = true;

	if (set_launch2 != is_launch2)
	{
		if (set_launch2 == false)
		{
			/* backup current config files */
			ret_val = rename (ATMLIB_CONFIG_NAME, ATMLIB_CONFIG_NAME_TMP);
			ATM_TEST_LOG_REPORT_1("backup atmlib config file returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);

			(void)unlink(ATMLIB_CONFIG_NAME);

			/*set PAM process enabled  */
			ret_val = rename(ATMLIB_CONFIG_NAME_LAUNCH1, ATMLIB_CONFIG_NAME);
			ATM_TEST_LOG_REPORT_1("rename config returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);

			is_launch2 = false;
		}
		else
		{
			/*revert*/
			ret_val = rename (ATMLIB_CONFIG_NAME, ATMLIB_CONFIG_NAME_LAUNCH1);
			ATM_TEST_LOG_REPORT_1("backup atmlib config file returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);

			(void)unlink(ATMLIB_CONFIG_NAME);

			/*set PAM process enabled  */
			ret_val = rename(ATMLIB_CONFIG_NAME_TMP, ATMLIB_CONFIG_NAME);
			ATM_TEST_LOG_REPORT_1("rename config returned:[%d] ", ret_val);
			CU_ASSERT(ret_val==0);

			is_launch2 = true;
		}
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


