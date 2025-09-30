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
#include <stdio.h>
#include <string.h>
//#include "xstd.h"
#include "systemalarm.h"
#include "pdm_fs.h"

/* project include files */
#include "Basic.h"

#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_api.h"
#include "dpg_api.h"
#include "dpg_parser.h"
#include "atm_common.h"
#include "atmlib_mpl_cat.h"
#include "atmlib_mpl_content.h"
#include "campman.h"
#include "atm_test_input_pcat.h"
#include "pcat_cat.h"
#include "atm_test_input_ca_data.h"
#include "atm_test_input_tpm.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_camp.h"
#include "tbl_instances.h"
#include "atm_test_utils.h"
#include "atmlib_mpl_report.h"
#include "vgc_ntf_stub.h"
#include "prefs_api.h"
#include "prefs_api_session.h"
#include "prefs_api_map.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define DPG_TEST_PRE		"[14.0]  Set Blacklist CMP 10000 at Prefs"
#define API_TEST_0			"[14.01] Init the atm (set run level to active)"
#define API_TEST_97			"[14.97] Init Post ATM components on API tests"
#define API_TEST_98			"[14.98] Term Post ATM components on API tests"
#define API_TEST_99			"[14.99] Shutdown the atm (set run level to Shutdown)"

#define DPG_TEST_1			"[14.1] Init ATM_API"
#define DPG_TEST_2			"[14.2] Enable / Disable"
#define DPG_TEST_3			"[14.3] Test ATM_API_EvaluateRulesData with Payload1, full DB (ad in 1st cmp)"
#define DPG_TEST_4			"[14.4] Test ATM_API_EvaluateRulesData with Payload1, full DB (ad in 2nd cmp)"
#define DPG_TEST_5			"[14.5] Test ATM_API_ReleaseInstance"
#define DPG_TEST_6			"[14.6] Test ATM_API_EvaluateRulesData with inactivity_descriptor rule processing"
#define DPG_TEST_7			"[14.7] Test ATM_API_EvaluateRulesData Aborts"
#define DPG_TEST_8			"[14.8] Test ATM_API_EvaluateRulesData with errors in Payload1"
#define DPG_TEST_9			"[14.9] Test ATM_API_EvaluateRulesData with wrong spot duration"
#define DPG_TEST_10			"[14.10] Test ATM_API_EvaluateRulesData with clash rules in Payload2"
#define DPG_TEST_11			"[14.11] Test ATM_API_EvaluateRulesData with live clash"
#define DPG_TEST_12			"[14.12] Test ATM_API_EvaluateRulesData with Blacklisted Campaigns"
#define DPG_TEST_13			"[14.13] Test ATM_API_EvaluateRulesData with changed global limitations"
#define DPG_TEST_14			"[14.14] Test ATM_API_EvaluateRulesData with changed local limitations"
#define DPG_TEST_15			"[14.15] Test ATM_API_ChangeContextType"
#define DPG_TEST_16			"[14.16] Test EvaluateRulesData, Payload5, multi Subst Opt and Ads Per Slot)"
#define DPG_TEST_17			"[14.17] Test EvaluateRulesData and Report for Live Campaign"
#define DPG_TEST_18         "[14.18] Test ATM_API_EvaluateRulesData with internal campaign selection of Round Robin Copy Rotation Campaigns"
#define DPG_TEST_19         "[14.19] Test ATM_API_EvaluateRulesData with internal campaign selection of Capped Copy Rotation Campaigns"
#define DPG_TEST_20         "[14.20] Test ATM_API_EvaluateRulesData with Round Robin Copy Rotation Campaigns"
#define DPG_TEST_21         "[14.21] Test ATM_API_EvaluateRulesData with Capped Copy Rotation Campaigns"
#define DPG_TEST_22         "[14.22] Test ATM_API_EvaluateRulesData with Capped Copy Rotation Campaigns edge case"
#define DPG_TEST_23         "[14.23] Test ATM_API_EvaluateRulesData with Date Time Copy Rotation Campaigns"
#define DPG_TEST_24         "[14.24] Test ATM_API_EvaluateRulesData with Child Campaign"
#define DPG_TEST_25			"[14.25] Term ATM_API"
#define DPG_TEST_26         "[14.26] Errors in DPG APIs"

#define MAX_AD_ARRAY_SIZE		20		/*CAMPMAN_MAX_ADS_INSTANCE_PER_INUSE_NOTIFY*/

#define PAYLOAD1_SYNTAX_VERSION_LOCATION	8
#define PAYLOAD1_NUM_SPOTS_LOCATION			9
#define PAYLOAD1_FRAME_RATE_LOCATION		13
#define PAYLOAD1_DATA_FORMAT_LOCATION		0
#define PAYLOAD1_DURATION_SECONDS_LOCATION	10

#define NUM_OF_CONTEXTS	(5)

#define INVALID_HANDLE_VALUE	0xffffffffU
#define MAX_CLASH_GROUPS_OBJECTS		4U

#define BREAK_ID_INDEX_PAYLOAD_2 69
#define BREAK_ID_INDEX_PAYLOAD_3 37

#define DEFAULT_MAX_BLACKLIST_ENTRIES 39

typedef struct CAMPAIGN_INFO_{
	uint32_t campaign_id;
	uint8_t campaign_type;
	uint32_t ad_id;		/*currently, there is one ad per campaign. If there will be more than one, change this to an array*/
} CAMPAIGN_INFO;

typedef struct AD_INSTANCE_INFO_{
	uint32_t ad_instance_id;
	uint32_t encoding_profile;
	uint32_t availablity_status;
} AD_INSTANCE_INFO;
	
typedef struct AD_CB_CAMPAIGN_INFO_RESULTS_{
      uint32_t campaign_id;
      uint32_t ad_instance_id;
      uint32_t ad_id;
} AD_CB_CAMPAIGN_INFO_RESULTS;


typedef struct AD_CB_RESULTS_{
      uint16_t    avail_id;
      uint16_t                      campaign_array_size;
      AD_CB_CAMPAIGN_INFO_RESULTS   campaign_arr[MAX_AD_ARRAY_SIZE];
} AD_CB_RESULTS;

typedef struct BLACKLIST_TABLE_STUB
{	
	uint32_t campaignId[DEFAULT_MAX_BLACKLIST_ENTRIES];
	uint8_t  version;
	uint8_t  numOfCampaigns;
	bool     isBlacklistAll;
}BLACKLIST_TABLE_STUB;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATM_COMMON_HANDLE ContextHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE CursorHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE LocalContextHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE LocalCursorHandle = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE LocalContextHandle2 = ATM_COMMON_HANDLE_INVALID;
static ATM_COMMON_HANDLE LocalCursorHandle2 = ATM_COMMON_HANDLE_INVALID;

static unsigned char Payload1[] =
{/*campaign rules*/
	0x02,					/*data format*/
	0xF0, 0x22,				/* data length */
	0x00, 					/*version*/ 
	0xFF, 0x00, 0x00, 0x01, /*availId*/
	0x1F, 					/*syntaxVersion (4 bits)+ reserved (4 bits)*/
	0x01, 					/*numSpots*/
	0x00, 0x1E, 			/*durationSeconds*/
	0x00, 					/*durationFrames*/
	0x0F, 					/*framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 					/*numSubstitutionOptions*/
	0x01, 					/*numAdsInSpot*/
	0x02, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x11, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/*reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/*reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/ 
	0xF0, 0x00,				/*reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/ 
 /*encoding profile*/
	0x01,					/*data format*/ 
	0xF0, 0x06,				/*data length*/
	0x01,					/*descriptor tag*/ 
	0x04,					/*descriptor length*/ 
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};

static unsigned char Payload2[] =
{/*campaign rules*/
	0x02,					/*data format*/
	0xF0, 0x43,				/* data length */
	0x00, 					/*version*/
	0x00, 0x00, 0x00, 0x01, /*availId*/
	0x1F, 					/*syntaxVersion (4 bits)+ reserved (4 bits)*/
	0x01, 					/*numSpots*/
	0x00, 0x1E, 			/*durationSeconds*/
	0x00, 					/*durationFrames*/
	0x0F, 					/*framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 					/*numSubstitutionOptions*/
	0x01, 					/*numAdsInSpot*/
	0x03, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x0A, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x41,				/*clashGroup (12 bits) + clashCount (bits 4)*/	
	/* ClashDescriptor */
	0x03,					/*descriptorTag*/
	0x04,					/*descriptorLength*/
	0x00, 0x31,				/*clashGroup (12 bits) + clashCount (bits 4)*/
	0x00, 0x11,				/*clashGroup (12 bits) + clashCount (bits 4)*/	
	0x00, 0x00, 0x27, 0x11, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x04, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x11,				/*clashGroup (12 bits) + clashCount (bits 4)*/	
	0x00, 0x00, 0x27, 0x12, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x04, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x21,				/*clashGroup (12 bits) + clashCount (bits 4)*/
	0xF0, 0x00, 			/*reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/*reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/
	0xF0, 0x08,				/*reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor (Live Clash) */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x12,				/*clashGroup (12 bits) + clashCount (bits 4)*/
	/* BreakIdDescriptor */
	0x02,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x07,				/*breakId*/
 /*encoding profile*/
	0x01,					/*data format*/
	0xF0, 0x06,				/*data length*/
	0x01,					/*descriptor tag*/
	0x04,					/*descriptor length*/
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};

static unsigned char Payload3[] =
{/*campaign rules*/
	0x02,					/*data format*/
	0xF0, 0x23,				/* data length */
	0x00, 					/*version*/
	0x00, 0x00, 0x00, 0x01, /*availId*/
	0x1F, 					/*syntaxVersion (4 bits)+ reserved (4 bits)*/
	0x01, 					/*numSpots*/
	0x00, 0x1E, 			/*durationSeconds*/
	0x00, 					/*durationFrames*/
	0x0F, 					/*framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 					/*numSubstitutionOptions*/
	0x01, 					/*numAdsInSpot*/
	0x01, 					/*numCampaignIds*/
	0x00, 0x00, 0x00, 0x04, /*campaignId*/
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/*reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/*reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/
	0xF0, 0x08,				/*reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor (Live Clash) */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x11,				/*clashGroup (12 bits) + clashCount (bits 4)*/
	/* BreakIdDescriptor */
	0x02,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x07,				/*breakId*/
 /*encoding profile*/
	0x01,					/*data format*/
	0xF0,0x06,				/*data length*/
	0x01,					/*descriptor tag*/
	0x04,					/*descriptor length*/
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};

/* Based on payload3, added inactivity_descriptor. */
static unsigned char Payload4[] =
{/*campaign rules*/
	0x02,					/* data format               (     8 bits) */
	0xF0, 0x29,				/* reserved & length,        (4 + 12 bits) */
	0x00, 					/* version                   (     8 bits) */
	0x00, 0x00, 0x00, 0x01, /* availId                   (    32 bits) */
	0x1F, 					/* syntaxVersion & reserved, (4 +  4 bits) */
	0x01, 					/* numSpots*/
	0x00, 0x1E, 			/* durationSeconds*/
	0x00, 					/* durationFrames*/
	0x0F, 					/* framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 					/* numSubstitutionOptions*/
	0x01, 					/* numAdsInSpot*/
	0x01, 					/* numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /* campaignId*/
	0x7F, 					/* contentIdFlag + reserved*/
	0xF0, 0x00, 			/* reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/* reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/* reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/
	0xF0, 0x0E,				/* reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor (Live Clash) */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x11,				/*clashGroup (12 bits) + clashCount (bits 4)*/
	/* BreakIdDescriptor */
	0x02,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x07,				/*breakId*/
    /* inactivity_descriptor */
    0x04,                   /*descriptor_tag*/
    0x04,                   /*descriptor_length*/
    0x00, 0x05,             /*inactivityPeriod_Primary   - 5s */
    0x00, 0x0C,             /*inactivityPeriod_Secondary - 12s */
 /*encoding profile*/
	0x01,					/*data format*/
	0xF0,0x06,				/*data length*/
	0x01,					/*descriptor tag*/
	0x04,					/*descriptor length*/
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};

/* Based on payload4, inactivity_descriptor disabled. */
static unsigned char Payload6[] =
{/*campaign rules*/
	0x02,					/* data format               (     8 bits) */
	0xF0, 0x29,				/* reserved & length,        (4 + 12 bits) */
	0x00, 					/* version                   (     8 bits) */
	0x00, 0x00, 0x00, 0x01, /* availId                   (    32 bits) */
	0x1F, 					/* syntaxVersion & reserved, (4 +  4 bits) */
	0x01, 					/* numSpots*/
	0x00, 0x1E, 			/* durationSeconds*/
	0x00, 					/* durationFrames*/
	0x0F, 					/* framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 					/* numSubstitutionOptions*/
	0x01, 					/* numAdsInSpot*/
	0x01, 					/* numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /* campaignId*/
	0x7F, 					/* contentIdFlag + reserved*/
	0xF0, 0x00, 			/* reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/* reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/* reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/
	0xF0, 0x0E,				/* reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor (Live Clash) */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x11,				/*clashGroup (12 bits) + clashCount (bits 4)*/
	/* BreakIdDescriptor */
	0x02,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x07,				/*breakId*/
    /* inactivity_descriptor */
    0x04,                   /*descriptor_tag*/
    0x04,                   /*descriptor_length*/
    0xFF, 0xFF,             /*inactivityPeriod_Primary   - Disabled */
    0x00, 0x00,             /*inactivityPeriod_Secondary - 6s       */
 /*encoding profile*/
	0x01,					/*data format*/
	0xF0,0x06,				/*data length*/
	0x01,					/*descriptor tag*/
	0x04,					/*descriptor length*/
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};

/* Based on payload3, added inactivity_descriptor. */
static unsigned char Payload7[] =
{/*campaign rules*/
	0x02,					/* data format               (     8 bits) */
	0xF0, 0x29,				/* reserved & length,        (4 + 12 bits) */
	0x00, 					/* version                   (     8 bits) */
	0x00, 0x00, 0x00, 0x01, /* availId                   (    32 bits) */
	0x1F, 					/* syntaxVersion & reserved, (4 +  4 bits) */
	0x01, 					/* numSpots*/
	0x00, 0x1E, 			/* durationSeconds*/
	0x00, 					/* durationFrames*/
	0x0F, 					/* framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 					/* numSubstitutionOptions*/
	0x01, 					/* numAdsInSpot*/
	0x01, 					/* numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /* campaignId*/
	0x7F, 					/* contentIdFlag + reserved*/
	0xF0, 0x00, 			/* reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/* reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/* reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/
	0xF0, 0x0E,				/* reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/
	/* ClashDescriptor (Live Clash) */
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x11,				/*clashGroup (12 bits) + clashCount (bits 4)*/
	/* BreakIdDescriptor */
	0x02,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x07,				/*breakId*/
    /* inactivity_descriptor */
    0x04,                   /*descriptor_tag*/
    0x04,                   /*descriptor_length*/
    0x00, 0x0B,             /*inactivityPeriod_Primary   - 11s */
    0x00, 0x06,             /*inactivityPeriod_Secondary - 6s */
 /*encoding profile*/
	0x01,					/*data format*/
	0xF0,0x06,				/*data length*/
	0x01,					/*descriptor tag*/
	0x04,					/*descriptor length*/
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};


static unsigned char ClashDescriptor[] = 
{
	0x03,					/*descriptorTag*/
	0x02,					/*descriptorLength*/
	0x00, 0x41,				/*clashGroup (12 bits) + clashCount (bits 4)*/
};

static unsigned char ClashDescriptorInvalid[] = 
{
	0x06,					/*wrong descriptor tag*/
	0x02,					/*descriptorLength*/
	0x00, 0x41,				/*clashGroup (12 bits) + clashCount (bits 4)*/
};	
/*******************************************/
/* Multi Subst Options, Multi Ads per Spot */
/*******************************************/
/* This Payload simulates a 100 seconds break.
   It contains 2 Substitution Options (SO):

   SO1: 
   ****
   numAdsInSpot = 2 : SO1 Fails 
                      first campaign (600) in Ad1 is 30sec 
                      first campaign (601) in Ad2 is 40sec. 
  					  30 + 40 = 70sec << 100sec ==> Fail
  
   SO2: 
   ****
   numAdsInSpot = 3 : SO2 Succeeds
                      first campaign (600) in Ad1 is 30sec 
                      first campaign (602) in Ad2 is 30sec. 
                      first campaign (601) in Ad3 is 40sec. 
  					  30 + 30 + 40 = 100sec ==> OK
*/
static unsigned char Payload5[] =
{/*campaign rules*/
	0x02,					/*data format*/
	0xF0, 0x68,				/* data length */
	0x00, 					/*version*/ 
	0xFF, 0x00, 0x00, 0x01, /*availId*/
	0x1F, 					/*syntaxVersion (4 bits)+ reserved (4 bits)*/
	0x01, 					/*numSpots*/
	0x00, 0x64, 			/*durationSeconds = 100 seconds = 2x30sec + 1x40sec Ads*/
	0x00, 					/*durationFrames*/
	0x0F, 					/*framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x02, 					/*numSubstitutionOptions*/
	/* Substitute Option 1 => 600 selected as Ad1, 601 selected as Ad2 total duration 70 sec => FAIL */
	0x02, 					/*numAdsInSpot 2*/
	0x02, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /*campaignId 600 30sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x11, /*campaignId 601 40sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x02, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x11, /*campaignId 601 40sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x10, /*campaignId 600 30sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/*reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	/* Substitute Option 2 => 600 selected as Ad1, 602 selected as Ad2, 601 selected as Ad3. total duration 100 sec => SUCCESS  */
	0x03, 					/*numAdsInSpot 3*/
	0x02, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x10, /*campaignId 600 30sec */ /* SELECTED !! */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x11, /*campaignId 601 40sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x03, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x12, /*campaignId 602 30sec */ /* SELECTED !! */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x11, /*campaignId 601 40 sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x10, /*campaignId 600 30 sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x02, 					/*numCampaignIds*/
	0x00, 0x00, 0x27, 0x11, /*campaignId 601 40sec */ /* SELECTED !! */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0x00, 0x00, 0x27, 0x10, /*campaignId 600 30sec */
	0x7F, 					/*contentIdFlag + reserved*/
	0xF0, 0x00, 			/*reserved (4 bits) + cmpDescriptorLoopLength(12 bits)*/
	0xF0, 0x00, 			/*reserved (4 bits) + subDescriptorLoopLength(12 bits)*/
	0xF0, 0x00,				/*reserved (4 bits) + spotDescriptorLoopLength(12 bits)*/ 
	0xF0, 0x00,				/*reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/ 
 /*encoding profile*/
	0x01,					/*data format*/ 
	0xF0, 0x06,				/*data length*/
	0x01,					/*descriptor tag*/ 
	0x04,					/*descriptor length*/ 
	0x08, 0xFF, 0x23, 0xFE	/*encoding profile (pseudo value)*/
};

/*********************************/
/* BLACKLIST EMMs				 */
/*********************************/
static unsigned char BlacklistEMM0[] =
{/* NULL Blacklist EMM*/
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x03,					/*data length*/
	0x00, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x00, 					/*Number of Campaigns = 0*/
};

static unsigned char BlacklistEMM1[] =
{/* Blacklist EMM : CMP10000 */
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x07,					/*data length*/
	0x01, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x01, 					/*Number of Campaigns = 1*/
	0x10, 0x27, 0x00, 0x00,	/*CampaignID 10000*/
};


static unsigned char BlacklistEMM2[] =
{/* NULL Blacklist EMM*/
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x03,					/*data length*/
	0x02, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x00, 					/*Number of Campaigns = 0*/
};

static unsigned char BlacklistEMM3[] =
{/* Blacklist All Cmapaigns! */
	0x01,					/*Action Type = VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION*/
	0x07,					/*data length*/
	0x01, 					/*version*/ 
	0x01,				    /*command = Black List*/
	0x03, 					/*Number of Campaigns = 3*/
	0x10, 0x27, 0x00, 0x00,	/*CampaignID 10000*/
	0x00, 0x00, 0x00, 0x00,	/*CampaignID 0 = Blacklist All Campaigns*/
	0x11, 0x27, 0x00, 0x00,	/*CampaignID 10001*/
};


static AD_CB_RESULTS AdCBResults;
static uint8_t BreakID = 1;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int Init_PrintTestName(void);

static void CallAtmApiInit(void);
static void CallAtmApiTerm(void);
static void CallCreateGlobalContext(void);
static void CallCreateLocalContext(void);
static void CallCreateLocalContext2(void);
static void CallCreateGlobalEvaluationCursor(void);
static void CallCreateLocalEvaluationCursor(void);
static void CallCreateLocalEvaluationCursor2(void);
static void CallDestroyGlobalEvaluationCursor(void);
static void CallDestroyGlobalContext(void);
static void CallDestroyLocalEvaluationCursor(void);
static void CallDestroyLocalEvaluationCursor2(void);
static void CallDestroyLocalContext(void);
static void CallDestroyLocalContext2(void);

static void SendManifest1(void);
static void SendManifest2(void);
static void SendManifest3(void);
static void SendManifestLiveCampaign(void);
static void SendManifestCopyRotationCampaign(void);
static void SendManifestCappedCopyRotationCampaign(void);
static void SendManifestDateTimeCopyRotationCampaign(void);
static void SendManifestParentChildCampaign(void);
static void SendManifestMultipleChildCampaign(void);
static void AddEntryInPCAT(void);
static void AddCopyRotationEntryInPCAT(void);
static void AddDifferentLengthEntriesInPCAT(void);
static void AddChildCampaignEntryInPCAT(void);
static void CleanCampaignDB(void);
static void RemoveEntriesFromPCAT(void);

static void CallDPGEvalRulesDataPayload2ClashRules(void);
static void CallDPGEvalRulesDataPayload3ClashRules(void);
static void CallDPGEvalRulesDataPayload1FullDB(void);
static void CallDPGEvalRulesDataPayload1CopyRotation(void);
static void CallDPGEvalRulesDataPayload1FullDBLocal(void);
static void CallDPGEvalRulesDataDifferentLocalContext(void);
static void CallDPGEvalRulesDataPayload1Disabled(void);
static void CallDPGEvalRulesDataPayload1ErrVersion(void);
static void CallDPGEvalRulesDataPayload1ErrNoSpots(void);
static void CallDPGEvalRulesDataPayload1ErrFrameRate(void);
static void CallDPGEvalRulesDataPayload1ErrDataFormat(void);
static void CallDPGEvalRulesDataPayload1ErrWrongDuration(void);
static void CallDPGEvalRulesDataPayload5FullDB(void);

static void CallERDEvalRulesDataCallAbort(void);
static void CallERDSeveralTimesCallImmediateAbort(void);
static void CallERDCallAbortInvalidParams(void);
static void CallERDInvalidParams(void);
static void CallDPGEvalRulesDataAndCheckInUse(void);
static void CallDPGEvalRulesDataLiveCampaign(void);
static void CallDPGEvalRulesDataPayload4InactivityDescriptor5sec(void);
static void CallDPGEvalRulesDataPayload4InactivityDescriptor11sec(void);
static void CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped(void);
static void CallDPGEvalRulesDataPayload4InactivityDescriptorDisabled(void);
static void CallDPGEvalRulesDataPayload4InactivityDescriptorValueZero(void);
static void IncativityCappingCaEnablePrimary(void);
static void IncativityCappingCaRuleToUsePrimary(void);
static void IncativityCappingCaRuleToUseSecondary(void);
static void IncativityCappingCaEnableFeature(void);
static void IncativityCappingCaDisableFeature(void);
static void Sleep6sForInactivityCappingTest(void);
static void Sleep5sForInactivityCappingTest(void);

static void Sleep10sForInactivityCappingTest(void);


static void CallReleaseInstance(void);

static void SetExpectedCBValues1(void);
static void SetExpectedCBValues2(void);
static void SetExpectedCBValues3(void);
static void SetExpectedCBValues4(void);
static void SetExpectedCBValuesPayload5(void);
static void SetExpectedCBValues1Payload1(void);
static void SetExpectedCBValues2Payload1(void);
static void SetExpectedCBValues3Payload1(void);
static void SetExpectedCBValues4Payload1(void);
static void SetExpectedCBValuesChildCampaign(void);

static void SetExpectedCBValuesLiveCampaign(void);


static void EvalRulesDataCallback(ATM_COMMON_HANDLE playlist_handle,
								  ATM_COMMON_AD_ENTRY_DATA * ad_array,
								  uint16_t array_size,
								  ATM_COMMON_REQUEST_STATE request_state);
static void EvalRulesDataCallbackError(ATM_COMMON_HANDLE playlist_handle,
								  ATM_COMMON_AD_ENTRY_DATA * ad_array,
								  uint16_t array_size,
								  ATM_COMMON_REQUEST_STATE request_state);
static void EvalRulesDataCallbackAbort(ATM_COMMON_HANDLE playlist_handle,
									   ATM_COMMON_AD_ENTRY_DATA * ad_array,
								       uint16_t array_size,
									   ATM_COMMON_REQUEST_STATE request_state);	
static void EvalRulesDataCallbackSuccess(ATM_COMMON_HANDLE playlist_handle,
										 ATM_COMMON_AD_ENTRY_DATA * ad_array,
										 uint16_t array_size,
										 ATM_COMMON_REQUEST_STATE request_state);
static void EvalRulesDataCallbackSuccessAndCheckInUse(ATM_COMMON_HANDLE playlist_handle,
										 ATM_COMMON_AD_ENTRY_DATA * ad_array,
										 uint16_t array_size,
										 ATM_COMMON_REQUEST_STATE request_state);	

static void EvalRulesDataCallbackCopyRotation(ATM_COMMON_HANDLE playlist_handle,
                                                      ATM_COMMON_AD_ENTRY_DATA * ad_array,
                                                      uint16_t array_size,
                                                      ATM_COMMON_REQUEST_STATE request_state);

static void ReportEventsTest(ATM_COMMON_VIEWING_EVENT_TYPE event_type,	/* Start/Stop/"Speed Change" */
							 ATM_COMMON_ASSET_TYPE	asset_type, /* Main/SA */
							 ATM_COMMON_REPORT_SESSION_TYPE	session_type /* Live/Playback */);

static void ReportSessionEventsTest(ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType, /* Start/Stop Session */
									ATM_COMMON_REPORT_SESSION_TYPE			sessionType,	  /* Live/Playback */
									ATM_COMMON_SESSION_HANDLE				sessionHandle     /* Session Handle passed from ASM */);

/*Util functions*/					  
static void PrintAds(ATM_COMMON_AD_ENTRY_DATA * ad_array, uint16_t array_size);
static void PrintAdData(ATM_COMMON_AD_ENTRY_DATA *ad_data);
static void CheckInUseValue(uint32_t ad_instance_id,
							uint32_t in_use_val);
static void SetDisabled(void);
static void SetEnabled(void);
static void SetCaData(void);
static void SetupTPMAndCAData(void);
static void UpdateBreakID(void);

static void ChangeMaxCapAndResendManifest(void);
static void ChangeMaxAndDailyCapAndResendManifest(void);
static void ChangeDailyCapAndResendManifest(void);
static void ChangeDailyCapAndSpacingAndResendManifest(void);
static void ChangeDailyCapMaxCapSpacingAndEndtimeAndResendManifest(void);
static void ChangeEndtimeAndResendManifest(void);
static void ReportStartSAPlayback(void);
static void ReportStartSAPlaybackonPlaybacksession(void);
static void ReportImpression(void);
static void ReportStartStopSAPlayback(void);
static void ReportEvents(void);
static void WaitSpacingTime(void);
static void ResetDailyCaps(void);
static void SetDiskStateActive(void);
static void SetDiskStateInactive(void);
static void SetDiskInactivePending(void);

static void CallChangeContextTypeGlobalToLocal(void);
static void CallChangeContextTypeLocalToGlobal(void);
static void SendNullBlacklistEmm0(void);
static void SendBlacklistEmm1(void);
static void SendNullBlacklistEmm2(void);
static void SendBlacklistAllEmm3(void);
static void CreateBlacklistAtPrefs(void);

static void ContextErrors(void);
static void ClashGroupsErrors(void);
static void ParserErrors(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/


static CU_TestInfo TestArray_BlacklistAtPrefs[] = {
	{ "[1] Set Blacklist at Prefs for CMP 10000",			CreateBlacklistAtPrefs},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Init[] = {
	{ "[1] Call ATM_API_Init",								CallAtmApiInit},
	{ "[2] Call ATM_API_CreateContext (Global)",			CallCreateGlobalContext},
	{ "[3] Call ATM_API_CreateEvaluationCursor (Global)",	CallCreateGlobalEvaluationCursor},
	{ "[4] Call ATM_API_CreateContext (Local)",				CallCreateLocalContext},
	{ "[5] Call ATM_API_CreateEvaluationCursor (Local)",	CallCreateLocalEvaluationCursor},
	{ "[6] Call ATM_API_CreateContext (Local2)",			CallCreateLocalContext2},
	{ "[7] Call ATM_API_CreateEvaluationCursor (Local2)",	CallCreateLocalEvaluationCursor2},
	{ "[8] Set CA data - card ready and paired, enabled",	SetCaData},
	{ "[9] Set TPM and CA data to receive manifests",	 	SetupTPMAndCAData},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_EnableDisable[] = {
	{ "[1] Clean Campaign DB (just in case)",				CleanCampaignDB},
	{ "[2] Add campaigns only to DB",						SendManifest1},
	{ "[3] Disable",										SetDisabled},
	{ "[4] Call DPG_EvalRulesData when system disabled",	CallDPGEvalRulesDataPayload1Disabled},
	{ "[5] Enable",											SetEnabled},
	{ "[6] Clean Campaign DB",								CleanCampaignDB},
	{ "[7] Set TPM and CA data to receive manifests",	 	SetupTPMAndCAData},
	CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_Payload1_FullDB_FirstCmp[] = {
	{ "[1] Add campaigns and instances to DB",			SendManifest1},
	{ "[2] Set expected results of call back",			SetExpectedCBValues2},  /* Expected Result Cmp10001 because Cmp10000 was blacklisted in Prefs */
	{ "[3] Add entries to PCAT",						AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1",		CallDPGEvalRulesDataPayload1FullDB},
	{ "[5] Report All Event Types  to AMS",				ReportEvents},
	{ "[6] Send Null Blacklist EMM (empty list) Ver0",	SendNullBlacklistEmm0},  /* Send Null Blacklist EMM to clean Blacklist Table*/
	{ "[7] Clean Campaign DB",							CleanCampaignDB},
	{ "[8] Remove all entries from PCAT",				RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_FullDB_SecondCmp[] = {
	{ "[1] Add campaigns and instances to DB",			SendManifest2},
	{ "[2] Set expected results of call back",			SetExpectedCBValues2},
	{ "[3] Add entries to PCAT",						AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1",	    CallDPGEvalRulesDataPayload1FullDB},
	{ "[5] Clean Campaign DB",							CleanCampaignDB},
	{ "[6] Remove all entries from PCAT",				RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_ReleaseInstance[] = {
	{ "[1] Add campaigns and instances to DB",					SendManifest1},
	{ "[2] Set expected results of call back",					SetExpectedCBValues1},
	{ "[3] Add entries to PCAT",								AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData and check in use updated",	CallDPGEvalRulesDataAndCheckInUse},
	{ "[5] Call TestsArray_Payload1_ReleaseInstance",	    	CallReleaseInstance},
	{ "[6] Clean Campaign DB",									CleanCampaignDB},
	{ "[7] Remove all entries from PCAT",						RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_InactivityCapping[] = {
	{ "[1] Add campaigns and instances to DB",					SendManifest1},
	{ "[2] Set expected results of call back",					SetExpectedCBValues1},
	{ "[3] Add entries to PCAT",								AddEntryInPCAT},
    /*********************** BASIC SCENARIO test the primary inactivity desccripor *************************/
    /* Set Region bits on smart card - enable primary box.                                                 */
    { "[4] Smart card - enable primary box",            IncativityCappingCaEnablePrimary},
    /* Live session start, new tStart Value.                                                               */
    { "[5] Call CallChangeContextTypeLocalToGlobal",    CallChangeContextTypeLocalToGlobal},
    /* Send 1st SCTE35 inactivity_descriptor with primary of 5s.[pre-capping state],check we are not capped yet */
    { "[6] Call DPG_EvalRulesData with Payload4",       CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},
    /* Sleep to allow inactivity time to elapse.                                                            */
    { "[7] Call Sleep6sForInactivityCappingTest",       Sleep6sForInactivityCappingTest},
    /* Send 2nd SCTE35 inactivity_descriptor check we are capped. triggering capped state]                  */
    { "[8] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped},
    /*********************************************************************************************************/

    /*********************** BASIC SCENARIO test the second inactivity desccripor *************************/
    /* Test secondary rule change.                                                                        */
    { "[9] Call IncativityCappingCaRuleToUseSecondary",IncativityCappingCaRuleToUseSecondary}, 
    /* Live session start, new tStart Value.                                                              */
    { "[10] Call CallChangeContextTypeLocalToGlobal",CallChangeContextTypeLocalToGlobal},
     /* Send inactivity descripor, check we are not capped yet                                            */
    { "[11] Call DPG_EvalRulesData with Payload4",      CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},
     /* Sleep 6 second we should NOT be capped as we are using the secondary rule                         */
    { "[12] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Send inactivity descripor, check we are not capped yet                                             */
    { "[13] Call DPG_EvalRulesData with Payload4",      CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},        
    /* Sleep another 6 second we should be capped now                                                     */
    { "[14] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Send 2nd SCTE35 inactivity_descriptor. check we are capped                                         */
    { "[15] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped},
    /*********************************************************************************************************/
   
    /******************* TEST that changing inactivity descriptor is ignored within a session *************/
    /* Set Region bits on smart card - enable primary box.                                                */
    { "[16] Smart card - enable primary box",       IncativityCappingCaEnablePrimary},
    /* Live session start, new tStart Value.                                                              */
    { "[17] Call CallChangeContextTypeLocalToGlobal",CallChangeContextTypeLocalToGlobal},
    /* Send 1st SCTE35 inactivity_descriptor with primary of 5s. [pre-capping state]                      */
    { "[18] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},
    /* Test that the secondary rule change is ignored as we are in the same session                       */
    { "[19] Call IncativityCappingCaRuleToUseSecondary",IncativityCappingCaRuleToUseSecondary}, 
    /* Send 1st SCTE35 inactivity_descriptor with primary of 5s.[pre-capping state],check we aren't capped*/
    { "[20] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},       
    /* sleep only enough to be sure we use the primaray rule                                              */
    { "[21] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Send 2nd SCTE35 inactivity_descriptor we should be capped as the primary descriptor should have been used*/
    { "[22] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped},    
    /* Test that disable feature is ignored as we are still in the same session                            */
    { "[23] Call IncativityCappingCaDisableFeature",IncativityCappingCaDisableFeature}, 
    /* Send 2nd SCTE35 inactivity_descriptor.we should still be capped                                     */
    { "[24] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped},
    /*********************************************************************************************************/
    
    /*********************** TEST that a 2nd inactivity descriptor is ignored within a session ******************/
    /* Set Region bits on smart card - enable primary box.                                                      */
    { "[25] Smart card - enable primary box",       IncativityCappingCaEnablePrimary},
    /* Live session start, new tStart Value.                                                                    */
    { "[26] Call CallChangeContextTypeLocalToGlobal",CallChangeContextTypeLocalToGlobal},
    /* Send 1st SCTE35 inactivity_descriptor with primary of 11s. [pre-capping state]                           */
    { "[27] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor11sec},
    /* Send 1st SCTE35 inactivity_descriptor with primary of 5s this should be ignored                          */
    { "[28] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},
    /* Sleep 5 seconds, it should be 6 really but there are 1s sleep in the previous functions                                                                                          */
    { "[29] Call Sleep6sForInactivityCappingTest",  Sleep5sForInactivityCappingTest},
    /* Send 1st SCTE35 inactivity_descriptor  this should be ignored and we should not be capped                */
    { "[30] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},
    /* Sleep 6 second                                                                                           */
    { "[31] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Send 2nd SCTE35 inactivity_descriptor.we should  be capped                                               */
    { "[32] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped},
    /************************************************************************************************************/

    /*********************** TEST that the 0xFFFF value disables the inactivity capping  *************************/
    /* Set Region bits on smart card - enable primary box.                                                       */
    { "[33] Smart card - enable primary box",       IncativityCappingCaEnablePrimary},
    /* Live session start, new tStart Value.                                                                     */
    { "[34] Call CallChangeContextTypeLocalToGlobal",CallChangeContextTypeLocalToGlobal},
    /* Send 3nd SCTE35 inactivity_descriptor.[disabled state]                                                    */
    { "[35] Call DPG_EvalRulesData with Payload6",  CallDPGEvalRulesDataPayload4InactivityDescriptorDisabled},
    /* Sleep 12 second and check the inactivity feature is disabled                                              */
    { "[36] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Sleep to allow inactivity time to elapse.                                                                 */
    { "[37] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Send 1st SCTE35 inactivity_descriptor with primary of 5s, we should not be capped this should be ignored  */
    { "[38] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},   
    /*************************************************************************************************************/

    /*********************** TEST that the 0 value descriptor enables capping straight away ********************/
    /* Test that the secondary rule change is ignored as we are in the same session                            */
    { "[39] Call IncativityCappingCaRuleToUseSecondary",IncativityCappingCaRuleToUseSecondary}, 
    /* Live session start, new tStart Value.                                                                   */
    { "[40] Call CallChangeContextTypeLocalToGlobal",CallChangeContextTypeLocalToGlobal},
    /* Send 3nd SCTE35 inactivity_descriptor. it should immedialtely be capped [disabled state]                */
    { "[41] Call DPG_EvalRulesData with Payload6",  CallDPGEvalRulesDataPayload4InactivityDescriptorValueZero},
    /* Send 2nd SCTE35 inactivity_descriptor.we shouls  be capped [triggering capped state]                    */
    { "[42] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped},      
     /*********************************************************************************************************/

    /***************************************** Disable feature. ************************************************/
    { "[43] Call IncativityCappingCaDisableFeature",IncativityCappingCaDisableFeature}, 
    /* Live session start, new tStart Value.                                                                   */
    { "[44] Call CallChangeContextTypeLocalToGlobal",CallChangeContextTypeLocalToGlobal},
    /* Send 1st SCTE35 inactivity_descriptor with primary of 5s. [pre-capping state]                           */
    { "[45] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},
    /* Sleep 12 second and check the inactivity feature is disabled                                            */
    { "[46] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Sleep to allow inactivity time to elapse.                                                               */
    { "[47] Call Sleep6sForInactivityCappingTest",  Sleep6sForInactivityCappingTest},
    /* Check we are not capped .                    [triggering capped state]                                  */
    { "[48] Call DPG_EvalRulesData with Payload4",  CallDPGEvalRulesDataPayload4InactivityDescriptor5sec},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_Aborts[] = {
	{ "[1] Add campaigns and instances to DB",								SendManifest1},
	{ "[2] Set expected results of call back",						   		SetExpectedCBValues1},
	{ "[3] Add entries to PCAT",											AddEntryInPCAT},
	/* The 2 tests below are working fine on PC but not on STB. The scheduler is different on STB. It let the evaluate rule process to be completed before any abort takes place. 
	   TBD: need to think of way to let abort run before all evaluation reuqests completed on STB. maybe create a different thread with different scheduling attributes to run this test.
	{ "[4] Call DPG_EvalRulesData and call abort",	    					CallERDEvalRulesDataCallAbort},
	{ "[5] Call DPG_EvalRulesData multiple times, call abort on last time",	CallERDSeveralTimesCallImmediateAbort},*/
	{ "[6] Call DPG_EvalRulesData abort with invalid params",				CallERDCallAbortInvalidParams},
	{ "[7] Call DPG_EvalRulesData with invalid params",						CallERDInvalidParams},
	{ "[8] Clean Campaign DB",												CleanCampaignDB},
	{ "[9] Remove all entries from PCAT",									RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_Errors[] = {
	{ "[1] Call DPG_EvalRulesData with Payload1 - error in version",		CallDPGEvalRulesDataPayload1ErrVersion},
	{ "[2] Call DPG_EvalRulesData with Payload1 - error - no spots",	    CallDPGEvalRulesDataPayload1ErrNoSpots},
	{ "[3] Call DPG_EvalRulesData with Payload1 - error in frame rate",		CallDPGEvalRulesDataPayload1ErrFrameRate},
	{ "[4] Call DPG_EvalRulesData with Payload1 - error in data format",	CallDPGEvalRulesDataPayload1ErrDataFormat},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_WrongSpotDuration[] = {
	{ "[1] Add campaigns and instances to DB",							SendManifest1},
	{ "[2] Set expected results of call back",							SetExpectedCBValues4},
	{ "[3] Add entries to PCAT",										AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1 wrong duration",		CallDPGEvalRulesDataPayload1ErrWrongDuration},
	{ "[5] Clean Campaign DB",											CleanCampaignDB},
	{ "[6] Remove all entries from PCAT",								RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_CheckBlacklist[] = {
	{ "[1] Add campaigns and instances to DB",							SendManifest1},
	{ "[2] Set expected results of call back cmp10000",					SetExpectedCBValues1},   /* Blacklist Table Empty - expecting CMP10000 */
	{ "[3] Add entries to PCAT",										AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[5] Send Blacklist EMM CMP 10000 Ver1 ",							SendBlacklistEmm1},      /* Send Blacklist EMM CMP 10000 */
	{ "[6] Set expected results of call back cmp10001",					SetExpectedCBValues2},   /* Now Expecting CMP 10001 */
	{ "[7] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[8] Send Blacklist EMM CMP 10000 Ver1 Again",					SendBlacklistEmm1},      /* Send Blacklist EMM CMP 10000 Again*/
	{ "[9] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[10] Send Blacklist-All EMM Ver3",								SendBlacklistAllEmm3},  /* Send Blacklist-All EMM! */
	{ "[11] Set expected results of call back cmp10000",				SetExpectedCBValues4},	 /* Now expecting No Campaign Selected */
	{ "[12] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[13] Send Null Blacklist EMM (empty list) Ver2",					SendNullBlacklistEmm2},  /* Send Null Blacklist EMM */
	{ "[14] Set expected results of call back cmp10000",				SetExpectedCBValues1},	 /* Now expecting CMP10000 */
	{ "[15] Call DPG_EvalRulesData with Payload1",						CallDPGEvalRulesDataPayload1FullDB},
	{ "[16] Clean Campaign DB",											CleanCampaignDB},
	{ "[17] Remove all entries from PCAT",								RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload2_ClashGroup1[] = {
	{ "[0] Get a new break ID for this suite",									UpdateBreakID},
	{ "[1] Add campaigns and instances to DB",									SendManifest1},
	{ "[2] Add entries to PCAT",												AddEntryInPCAT},
	{ "[3] Set expected results to 1st campaign",								SetExpectedCBValues1},
	{ "[4] Call DPG_EvalRulesData with Payload2",	    						CallDPGEvalRulesDataPayload2ClashRules},
	{ "[5] Set expected results to 3rd campaign (because of clash group)",	   	SetExpectedCBValues3},
	{ "[6] Call DPG_EvalRulesData with Payload2",	    						CallDPGEvalRulesDataPayload2ClashRules},
	{ "[7] Clean Campaign DB",													CleanCampaignDB},
	{ "[8] Remove all entries from PCAT",										RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload2_ClashGroup2[] = {
	{ "[0] Get a new break ID for this suite",										UpdateBreakID},
	{ "[1] Add campaigns and instances to DB",										SendManifest1},
	{ "[2] Add entries to PCAT",													AddEntryInPCAT},
	{ "[3] Change expected results to none (live is chosen)",										SetExpectedCBValues4},
	{ "[4] Call DPG_EvalRulesData with Payload3 (campaign ID not in manifest)",	    CallDPGEvalRulesDataPayload3ClashRules},
	{ "[5] Change expected results to 3rd campaign (because of live clash)",	    SetExpectedCBValues3},
	{ "[6] Call DPG_EvalRulesData with Payload2",	    							CallDPGEvalRulesDataPayload2ClashRules},
	{ "[7] Clean Campaign DB",														CleanCampaignDB},
	{ "[8] Remove all entries from PCAT",											RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_CheckGlobalLimitations[] = {
	{ "[1] Add campaigns and instances to DB",						SendManifest3},                     		/*send basic manifest with no limitations*/
	{ "[2] Set expected results of call back",						SetExpectedCBValues1},
	{ "[3] Add entries to PCAT",									AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1 first time",		CallDPGEvalRulesDataPayload1FullDB}, 
	{ "[5] Report start SA playback for first evaluation",			ReportStartSAPlayback},
	{ "[6] Report stop SA playback for first evaluation",			ReportImpression},					
	{ "[7] Change max cap in manifest and resend",					ChangeMaxCapAndResendManifest},     		/*send manifest with max impressions=2*/
	{ "[8] Call DPG_EvalRulesData with Payload1 second time",		CallDPGEvalRulesDataPayload1FullDB}, 
	{ "[9] Report start and stop SA playback within 1 sec.",	ReportStartStopSAPlayback},/* report start and stop within 1 sec s.t. impression is not increased and eval. succeeds. */
	{ "[10] Call DPG_EvalRulesData with Payload1 first time",		CallDPGEvalRulesDataPayload1FullDB},
	{ "[11] Report start SA playback for second evaluation",		ReportStartSAPlayback},					
	{ "[12] Set expected results of call back",						SetExpectedCBValues4},	/* impression should be already updated even that stop report is not called yet */
	{ "[13] Call DPG_EvalRulesData with Payload1 third time",		CallDPGEvalRulesDataPayload1FullDB}, 		/*evaluation should  Fail since max impressions=2 and used impressions=2*/	
	{ "[14] Report stop SA playback for second evaluation",			ReportImpression},
	{ "[15] Change max and daily cap in manifest and resend",		ChangeMaxAndDailyCapAndResendManifest}, 	/*send manifest with max impressions=4 and daily cap =3*/
	{ "[16] Set expected results of call back",						SetExpectedCBValues1},
	{ "[17] Call DPG_EvalRulesData with Payload1 fourth time",		CallDPGEvalRulesDataPayload1FullDB},
	{ "[18] Report start SA playback for second evaluation",		ReportStartSAPlayback},
	{ "[19] Report stop SA playback for second evaluation",			ReportImpression},		
	{ "[20] Set expected results of call back",						SetExpectedCBValues4},	
	{ "[21] Call DPG_EvalRulesData with Payload1 fifth time",		CallDPGEvalRulesDataPayload1FullDB}, 		/*evaluation should  Fail since daily cap=3 and used daily=3*/	
	{ "[22] Change daily cap and spacing in manifest and resend",	ChangeDailyCapAndSpacingAndResendManifest}, /*send manifest with daily cap =4 and spacing=1m*/
	{ "[23] Call DPG_EvalRulesData with Payload1 sixth time",		CallDPGEvalRulesDataPayload1FullDB}, 		/*evaluation should  Fail on spacing 1m*/
	{ "[24] wait for spacing time",									WaitSpacingTime},
	{ "[25] Set expected results of call back",						SetExpectedCBValues1},	
	{ "[26] Call DPG_EvalRulesData with Payload1 seventh time",		CallDPGEvalRulesDataPayload1FullDB},
	{ "[27] Set expected results of call back",						SetExpectedCBValues4},
	{ "[28] Change daily cap,max cap,spacing and end time",			ChangeDailyCapMaxCapSpacingAndEndtimeAndResendManifest}, /*send manifest with daily cap =6, max cap=6,spacing=0, end time =1995*/
	{ "[29] Call DPG_EvalRulesData with Payload1 eighth time",		CallDPGEvalRulesDataPayload1FullDB},
	{ "[30] Set expected results of call back",						SetExpectedCBValues1},
	{ "[31] Change daily cap,max cap,spacing and end time",			ChangeEndtimeAndResendManifest}, /*send manifest with end time =2020*/
	{ "[32] Call DPG_EvalRulesData with Payload1 ninth time",		CallDPGEvalRulesDataPayload1FullDB},	
	{ "[33] Change daily cap",										ChangeDailyCapAndResendManifest}, /*send manifest with max_daily_caps=3*/
	{ "[34] Report start SA playback for second evaluation",		ReportStartSAPlayback},
	{ "[35] Report stop SA playback for second evaluation",			ReportImpression},		
	{ "[36] Set expected results of call back",						SetExpectedCBValues4}, 
	{ "[37] Call DPG_EvalRulesData with Payload1 tenth time",		CallDPGEvalRulesDataPayload1FullDB}, /* evaluation should fail because max_daily_caps=3 and daily_caps=4 */
	{ "[38] Set disk_state=inactive ",								SetDiskStateInactive}, 
	{ "[39] Reset daily caps",	 									ResetDailyCaps}, /* don't really reset daily_caps because disk is sleeping */
	{ "[40] Call DPG_EvalRulesData with Payload1 eleventh time",	CallDPGEvalRulesDataPayload1FullDB}, /* still didn't reset caps - evaluation should fail because max_daily_caps=3 and daily_caps=4 */
	{ "[41] Set disk_state=active ",								SetDiskStateActive}, 
	{ "[42] Report start SA playback for second evaluation",		ReportStartSAPlayback},
	{ "[43] Report stop SA playback for second evaluation",			ReportImpression},	
	{ "[44] Set expected results of call back",						SetExpectedCBValues1},
	{ "[45] Call DPG_EvalRulesData with Payload1 twelfth time",		CallDPGEvalRulesDataPayload1FullDB}, 
	{ "[46] Set disk_state=inactive_pending ",						SetDiskInactivePending}, 
	{ "[47] Clean Campaign DB",										CleanCampaignDB},
	{ "[48] Remove all entries from PCAT",							RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_CheckLocalLimitations[] = {
	{ "[1] Add campaigns and instances to DB",						SendManifest3},                     		/*send basic manifest with no limitations*/
	{ "[2] Set expected results of call back",						SetExpectedCBValues1},
	{ "[3] Add entries to PCAT",									AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload1 first time",		CallDPGEvalRulesDataPayload1FullDBLocal}, 			
	{ "[5] Change max cap in manifest and resend",					ChangeMaxCapAndResendManifest},     		/*send manifest with max impressions=2*/
	{ "[6] Call DPG_EvalRulesData with Payload1 second time",		CallDPGEvalRulesDataPayload1FullDBLocal}, 
	{ "[7] Set expected results of call back",						SetExpectedCBValues4},	
	{ "[8] Call DPG_EvalRulesData with Payload1 third time",		CallDPGEvalRulesDataPayload1FullDBLocal}, 		/*evaluation should  Fail since max impressions=2 and used impressions=2*/	
	{ "[9] Change max and daily cap in manifest and resend",		ChangeMaxAndDailyCapAndResendManifest}, 	/*send manifest with max impressions=4 and daily cap =3*/
	{ "[10] Set expected results of call back",						SetExpectedCBValues1},
	{ "[11] Call DPG_EvalRulesData with Payload1 fourth time",		CallDPGEvalRulesDataPayload1FullDBLocal},
	{ "[12] Set expected results of call back",						SetExpectedCBValues4},	
	{ "[13] Call DPG_EvalRulesData with Payload1 fifth time",		CallDPGEvalRulesDataPayload1FullDBLocal}, 		/*evaluation should  Fail since daily cap=3 and used daily=3*/	
	{ "[14] Change daily cap and spacing in manifest and resend",	ChangeDailyCapAndSpacingAndResendManifest}, /*send manifest with daily cap =4 and spacing=1m*/
	{ "[15] Call DPG_EvalRulesData with Payload1 sixth time",		CallDPGEvalRulesDataPayload1FullDBLocal}, 		/*evaluation should  Fail on spacing 1m*/
	{ "[16] Report SA Start to set DB last impression",				ReportStartSAPlayback},
	{ "[17] Call DPG_EvalRulesData with Diffrent Context",			CallDPGEvalRulesDataDifferentLocalContext}, 	/* Different Context Local limiattions checked on DB - evaluation should  Fail on spacing 1m */
	{ "[18] wait for spacing time",									WaitSpacingTime},
	{ "[19] Set expected results of call back",						SetExpectedCBValues1},	
	{ "[20] Call DPG_EvalRulesData with Payload1 seventh time",		CallDPGEvalRulesDataPayload1FullDBLocal},
	{ "[21] Call DPG_EvalRulesData with Diffrent Context",			CallDPGEvalRulesDataDifferentLocalContext}, 	/* Different Context Local limiattions checked on DB - evaluation should be successful now */
	{ "[22] Set expected results of call back",						SetExpectedCBValues4},
	{ "[23] Change daily cap,max cap,spacing and end time",			ChangeDailyCapMaxCapSpacingAndEndtimeAndResendManifest}, /*send manifest with daily cap =6, max cap=6,spacing=0, end time =1995*/
	{ "[24] Call DPG_EvalRulesData with Payload1 eighth time",		CallDPGEvalRulesDataPayload1FullDBLocal},
	{ "[25] Set expected results of call back",						SetExpectedCBValues1},
	{ "[26] Change daily cap,max cap,spacing and end time",			ChangeEndtimeAndResendManifest}, /*send manifest with end time =2020*/
	{ "[27] Call DPG_EvalRulesData with Payload1 ninth time",		CallDPGEvalRulesDataPayload1FullDBLocal},	
	{ "[28] Clean Campaign DB",										CleanCampaignDB},
	{ "[29] Remove all entries from PCAT",							RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_ChangeContextType[] = {
	{ "[0] Call ATM_API_ChangeContextType (Global to Local)",		CallChangeContextTypeGlobalToLocal},
	{ "[1] Call ATM_API_ChangeContextType (Local to Global)",		CallChangeContextTypeLocalToGlobal},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Term[] = {
	{ "[0] Call ATM_API_DestroyEvaluationCursor (Global)",		CallDestroyGlobalEvaluationCursor},
	{ "[1] Call ATM_API_DestroyContext (Global)",				CallDestroyGlobalContext},
	{ "[2] Call ATM_API_DestroyEvaluationCursor (Local)",		CallDestroyLocalEvaluationCursor},
	{ "[3] Call ATM_API_DestroyContext (Local)",				CallDestroyLocalContext},
	{ "[4] Call ATM_API_DestroyEvaluationCursor (Local)",		CallDestroyLocalEvaluationCursor2},
	{ "[5] Call ATM_API_DestroyContext (Local)",				CallDestroyLocalContext2},
	{ "[6] Call ATM_API_Term",									CallAtmApiTerm},/*in case we call ATM_API_EvaluateRulesData*/
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload5_MulSubstOpt_MulAdsPerSpot[] = {
	{ "[1] Add campaigns and instances to DB",			SendManifest1},
	{ "[2] Set expected results of call back",			SetExpectedCBValuesPayload5},
	{ "[3] Add entries to PCAT",						AddDifferentLengthEntriesInPCAT},
	{ "[4] Call DPG_EvalRulesData with Payload5",		CallDPGEvalRulesDataPayload5FullDB},
	{ "[5] Clean Campaign DB",							CleanCampaignDB},
	{ "[6] Remove all entries from PCAT",				RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo PrefsSuitesArray[] = {
  { DPG_TEST_PRE,	Init_PrintTestName,	ATM_TEST_NULL, 	TestArray_BlacklistAtPrefs},
  CU_SUITE_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_Live_Campaign[] = {
	{ "[1] Add campaigns and instances to DB",			SendManifestLiveCampaign},
	{ "[2] Set expected results of call back",			SetExpectedCBValuesLiveCampaign},
	{ "[3] Add entries to PCAT",						AddEntryInPCAT},
	{ "[4] Call DPG_EvalRulesData for Live Campaign",	CallDPGEvalRulesDataLiveCampaign},
	{ "[5] Clean Campaign DB",							CleanCampaignDB},
	{ "[6] Remove all entries from PCAT",				RemoveEntriesFromPCAT},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DPGErrors[] = {
	 { "[1] Call ATM_API_Init",				CallAtmApiInit},
	 { "[2] DPG context errors",			ContextErrors},
	 { "[3] DPG clash groups errors",		ClashGroupsErrors},
	 { "[4] DPG parser errors",				ParserErrors},
	 { "[5] Call ATM_API_Term",				CallAtmApiTerm},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_InternalRoundRobinCopyRotationCampaign[] = {
    { "[1] Add Round Robin Copy Rotation Campaign",	                             SendManifestCopyRotationCampaign},
    { "[2] Set expected results of call back for first asset",			         SetExpectedCBValues1Payload1},
    { "[3] Add all asset entries to PCAT",						                 AddCopyRotationEntryInPCAT},
    { "[4] Call ATM_API_ChangeContextType (Global to Local)",		CallChangeContextTypeGlobalToLocal},
    { "[5] Call DPG_EvalRulesData with Payload1 to select first asset",	         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[6] Set expected results of call back for second asset",                  SetExpectedCBValues2Payload1},
    { "[7] Call DPG_EvalRulesData with Payload1 to select second asset",         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[8] Set expected results of call back of third asset",                    SetExpectedCBValues3Payload1},
    { "[9] Call DPG_EvalRulesData with Payload1 to select third asset",	         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[10] Set expected results of call back for first asset",                  SetExpectedCBValues1Payload1},
    { "[11] Call DPG_EvalRulesData with Payload1 for loop back verification",    CallDPGEvalRulesDataPayload1CopyRotation},
    { "[12] Report start SA playback for second evaluation",                     ReportStartSAPlayback},
    { "[13] Clean Campaign DB",							                         CleanCampaignDB},
    { "[14] Remove all entries from PCAT",				                         RemoveEntriesFromPCAT},
    { "[15] Call ATM_API_ChangeContextType (Local to Global)",		CallChangeContextTypeLocalToGlobal},
    CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_Payload1_InternalCappedCopyRotationCampaign[] = {
    { "[1] Add Capped Copy Rotation Campaign",                                  SendManifestCappedCopyRotationCampaign},
    { "[2] Set expected results of call back for first asset",                  SetExpectedCBValues1Payload1},
    { "[3] Add all asset entries to PCAT",                                      AddCopyRotationEntryInPCAT},
    { "[4] Call ATM_API_ChangeContextType (Global to Local)",		CallChangeContextTypeGlobalToLocal},
    { "[5] Call DPG_EvalRulesData with Payload1 to select first asset",         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[6] Set expected results of call back for second asset",                 SetExpectedCBValues2Payload1},
    { "[7] Call DPG_EvalRulesData with Payload1 to select second asset",        CallDPGEvalRulesDataPayload1CopyRotation},
    { "[8] Set expected results of call back of third asset",                   SetExpectedCBValues3Payload1},
    { "[9] Call DPG_EvalRulesData with Payload1 to select third asset",         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[10] Set expected results of call back for first asset",                 SetExpectedCBValues1Payload1},
    { "[11] Call DPG_EvalRulesData with Payload1 for loop back verification",   CallDPGEvalRulesDataPayload1CopyRotation},
    { "[12] Report start SA playback for second evaluation",                    ReportStartSAPlayback},
    { "[13] Clean Campaign DB",                                                 CleanCampaignDB},
    { "[14] Remove all entries from PCAT",                                      RemoveEntriesFromPCAT},
    { "[15] Call ATM_API_ChangeContextType (Local to Global)",		CallChangeContextTypeLocalToGlobal},
     CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_Payload1_RoundRobinCopyRotationCampaign[] = {
    { "[1] Add Round Robin Copy Rotation Campaign",	                             SendManifestCopyRotationCampaign},
    { "[2] Set expected results of call back for first asset",			         SetExpectedCBValues1Payload1},
    { "[3] Add all asset entries to PCAT",						                 AddCopyRotationEntryInPCAT},
    { "[4] Call DPG_EvalRulesData with Payload1 to select first asset",	         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[5] Report start SA playback for second evaluation",                      ReportStartSAPlayback},
    { "[6] Set expected results of call back for second asset",                  SetExpectedCBValues2Payload1},
    { "[7] Call DPG_EvalRulesData with Payload1 to select second asset",         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[8] Report start SA playback for second evaluation",                      ReportStartSAPlayback},
    { "[9] Set expected results of call back of third asset",                    SetExpectedCBValues3Payload1},
    { "[10] Call DPG_EvalRulesData with Payload1 to select third asset",	     CallDPGEvalRulesDataPayload1CopyRotation},
    { "[11] Report start SA playback for second evaluation",                     ReportStartSAPlayback},
    { "[12] Set expected results of call back for first asset",                  SetExpectedCBValues1Payload1},
    { "[13] Call DPG_EvalRulesData with Payload1 for loop back verification",    CallDPGEvalRulesDataPayload1CopyRotation},
    { "[14] Report start SA playback for second evaluation",                     ReportStartSAPlayback},
    { "[15] Clean Campaign DB",							                         CleanCampaignDB},
    { "[16] Remove all entries from PCAT",				                         RemoveEntriesFromPCAT},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_CappedCopyRotationCampaign[] = {
    { "[1] Add Capped Copy Rotation Campaign",                                  SendManifestCappedCopyRotationCampaign},
    { "[2] Set expected results of call back for first asset",                  SetExpectedCBValues1Payload1},
    { "[3] Add all asset entries to PCAT",                                      AddCopyRotationEntryInPCAT},
    { "[4] Call DPG_EvalRulesData with Payload1 to select first asset",         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[5] Report start SA playback for second evaluation",                     ReportStartSAPlayback},
    { "[6] Set expected results of call back for second asset",                 SetExpectedCBValues2Payload1},
    { "[7] Call DPG_EvalRulesData with Payload1 to select second asset",        CallDPGEvalRulesDataPayload1CopyRotation},
    { "[8] Report start SA playback for second evaluation",                     ReportStartSAPlayback},
    { "[9] Set expected results of call back of third asset",                   SetExpectedCBValues3Payload1},
    { "[10] Call DPG_EvalRulesData with Payload1 to select third asset",        CallDPGEvalRulesDataPayload1CopyRotation},
    { "[11] Report start SA playback for second evaluation",                    ReportStartSAPlayback},
    { "[12] Set expected results of call back for first asset",                 SetExpectedCBValues1Payload1},
    { "[13] Call DPG_EvalRulesData with Payload1 for loop back verification",   CallDPGEvalRulesDataPayload1CopyRotation},
    { "[14] Report start SA playback for second evaluation",                    ReportStartSAPlayback},
    { "[15] Clean Campaign DB",                                                 CleanCampaignDB},
    { "[16] Remove all entries from PCAT",                                      RemoveEntriesFromPCAT},
     CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_CappedCopyRotationCampaignEdgecase[] = {
    { "[1] Add Capped Copy Rotation Campaign",                                  SendManifestCappedCopyRotationCampaign},
    { "[2] Set expected results of call back for first asset",                  SetExpectedCBValues1Payload1},
    { "[3] Add all asset entries to PCAT",                                      AddCopyRotationEntryInPCAT},
    { "[4] Call ATM_API_ChangeContextType (Global to Local)",                   CallChangeContextTypeGlobalToLocal},
    { "[5] Call DPG_EvalRulesData with Payload1 to select first asset",         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[6] Set expected results of call back for second asset",                 SetExpectedCBValues2Payload1},
    { "[7] Call DPG_EvalRulesData with Payload1 to select second asset",        CallDPGEvalRulesDataPayload1CopyRotation},
    { "[8] Set expected results of call back of third asset",                   SetExpectedCBValues3Payload1},
    { "[9] Call DPG_EvalRulesData with Payload1 to select third asset",         CallDPGEvalRulesDataPayload1CopyRotation},
    { "[10] Set expected results of viewing report for first asset",            SetExpectedCBValues1Payload1},
    { "[11] Report start SA playback for first evaluation",                     ReportStartSAPlaybackonPlaybacksession},
    { "[12] Call DPG_EvalRulesData with Payload1 for loop back verification",   CallDPGEvalRulesDataPayload1CopyRotation},
    { "[13] Set expected results of viewing report for second asset",           SetExpectedCBValues2Payload1},
    { "[14] Report start SA playback for second evaluation",                    ReportStartSAPlaybackonPlaybacksession},
    { "[15] Set expected results of viewing report of third asset",             SetExpectedCBValues3Payload1},
    { "[16] Report start SA playback for third evaluation",                     ReportStartSAPlaybackonPlaybacksession},
    { "[17] Set expected results of viewing report for first asset",            SetExpectedCBValues4Payload1},
    { "[18] Report start SA playback for fourth evaluation",                    ReportStartSAPlaybackonPlaybacksession},
    { "[19] Clean Campaign DB",                                                 CleanCampaignDB},
    { "[20] Remove all entries from PCAT",                                      RemoveEntriesFromPCAT},
    { "[21] Call ATM_API_ChangeContextType (Local to Global)",                  CallChangeContextTypeLocalToGlobal},
     CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_DateTimeCopyRotationCampaign[] = {
    { "[1] Add Date Time Copy Rotation Campaign",                                  SendManifestDateTimeCopyRotationCampaign},
    { "[9] Set expected results of call back of third asset",                      SetExpectedCBValues3Payload1},
    { "[2] Add all asset entries to PCAT",                                         AddCopyRotationEntryInPCAT},
    { "[3] Call DPG_EvalRulesData with Payload1 to select first asset",            CallDPGEvalRulesDataPayload1CopyRotation},
    { "[4] Report start SA playback for second evaluation",                        ReportStartSAPlayback},
    { "[5] Clean Campaign DB",                                                     CleanCampaignDB},
    { "[6] Remove all entries from PCAT",                                          RemoveEntriesFromPCAT},
     CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Payload1_ChildCampaign[] = {
    { "[1] Add Parent and Child Campaign",	                                     SendManifestParentChildCampaign},
    { "[2] Set expected results of call back",                                   SetExpectedCBValuesChildCampaign},
    { "[3] Add all asset entries to PCAT",                                       AddEntryInPCAT},
    { "[4] Call DPG_EvalRulesData with Payload1",                                CallDPGEvalRulesDataPayload1FullDBLocal},
    { "[5] Add Multiple Child Campaigns",                                        SendManifestMultipleChildCampaign},
    { "[6] Set expected results of call back",                                   SetExpectedCBValuesChildCampaign},
    { "[7] Call DPG_EvalRulesData with Payload1",                                CallDPGEvalRulesDataPayload1FullDBLocal},
    { "[8] Clean Campaign DB",                                                   CleanCampaignDB},
    { "[9] Remove all entries from PCAT",                                        RemoveEntriesFromPCAT},
    CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { DPG_TEST_1,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Init},
  { DPG_TEST_2,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_EnableDisable},
  { DPG_TEST_3,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_FullDB_FirstCmp},
  { DPG_TEST_4,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_FullDB_SecondCmp},
  { DPG_TEST_5,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_ReleaseInstance},
  { DPG_TEST_6, Init_PrintTestName,	ATM_TEST_NULL, TestsArray_InactivityCapping},
  { DPG_TEST_7,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_Aborts},
  { DPG_TEST_8,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_Errors},
  { DPG_TEST_9, Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_WrongSpotDuration},  
  { DPG_TEST_10,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload2_ClashGroup1},
  { DPG_TEST_11,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload2_ClashGroup2}, 
  { DPG_TEST_12,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_CheckBlacklist},
  { DPG_TEST_13,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_CheckGlobalLimitations},
  { DPG_TEST_14,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_CheckLocalLimitations}, 
  { DPG_TEST_15,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_ChangeContextType},
  { DPG_TEST_16,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload5_MulSubstOpt_MulAdsPerSpot},
  { DPG_TEST_17,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Payload1_Live_Campaign},
  { DPG_TEST_18,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload1_InternalRoundRobinCopyRotationCampaign},
  { DPG_TEST_19,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload1_InternalCappedCopyRotationCampaign},
  { DPG_TEST_20,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload1_RoundRobinCopyRotationCampaign},
  { DPG_TEST_21,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload1_CappedCopyRotationCampaign},
  { DPG_TEST_22,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload1_CappedCopyRotationCampaignEdgecase},
  { DPG_TEST_23,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload1_DateTimeCopyRotationCampaign},
  { DPG_TEST_24,Init_PrintTestName, ATM_TEST_NULL, TestsArray_Payload1_ChildCampaign},
  { DPG_TEST_25,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Term},
  { DPG_TEST_26,Init_PrintTestName,	ATM_TEST_NULL, TestsArray_DPGErrors},
    CU_SUITE_INFO_NULL,
};

static const char *TestsNames[] = {
 DPG_TEST_1,
 DPG_TEST_2,
 DPG_TEST_3,
 DPG_TEST_4,
 DPG_TEST_5,
 DPG_TEST_6,
 DPG_TEST_7,
 DPG_TEST_8,
 DPG_TEST_9,
 DPG_TEST_10,
 DPG_TEST_11,
 DPG_TEST_12,
 DPG_TEST_13,
 DPG_TEST_14,
 DPG_TEST_15,
 DPG_TEST_16,
 DPG_TEST_17,
 DPG_TEST_18,
 DPG_TEST_19,
 DPG_TEST_20,
 DPG_TEST_21,
 DPG_TEST_22,
 DPG_TEST_23,
 DPG_TEST_24,
 DPG_TEST_25,
  DPG_TEST_26,
 NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Dpg(void)
{
	/* Create Blacklist for CMP 10000 at "Prefs" */
	CU_register_suites(PrefsSuitesArray); 

	/* init the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(API_TEST_0, 4, ATM_TEST_RUN_LEVEL_INIT,
													  ATM_TEST_RUN_LEVEL_PREPARE,
													  ATM_TEST_RUN_LEVEL_ACTIVE,
													  ATM_TEST_RUN_LEVEL_PVR);

	//not sure we need this
	/*set post ATM components (in this case: stubbed SBM) to required runlevel*/
	ATM_TEST_OtherCompsSuite(API_TEST_97,1,4);
	
	/* run API tests: currentl testing only ATM_API_EvaluateRulesData()*/
	CU_register_suites(SuitesArray); 
	
	//not sure we need this
	//ATM_TEST_OtherCompsSuite("DpgTermCompsPostATM",1,5);
	ATM_TEST_OtherCompsSuite(API_TEST_98,1,5);

	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(API_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
static int Init_PrintTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
	static int i=0;
 
	if (TestsNames[i] != NULL)
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNames[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return(0);
}

/*---------------------------------------------------------------------------*/
static void CallAtmApiInit(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = ATM_API_Init();
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_INPUT_PCAT_Init();
}

/*---------------------------------------------------------------------------*/
static void CallAtmApiTerm(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ATM_TEST_Time_Delay(1, 0);
	status = ATM_API_Term();
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_INPUT_PCAT_Term();
	ATM_TEST_Time_Delay(3, 0);
}

/*---------------------------------------------------------------------------*/
static void CallCreateGlobalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateGlobalContext)
	SYSTEM_STATUS			status;
	ATM_COMMON_CONTEXT_INFO	context_info;

	context_info.context_type = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL;
	status = ATM_API_CreateContext(&ContextHandle, &context_info);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateLocalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateLocalContext)
	SYSTEM_STATUS			status;
	ATM_COMMON_CONTEXT_INFO	context_info;

	context_info.context_type = E_ATM_COMMON_CONTEXT_TYPE_LOCAL;
	status = ATM_API_CreateContext(&LocalContextHandle, &context_info);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateLocalContext2(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateLocalContext2)
	SYSTEM_STATUS			status;
	ATM_COMMON_CONTEXT_INFO	context_info;

	context_info.context_type = E_ATM_COMMON_CONTEXT_TYPE_LOCAL;
	status = ATM_API_CreateContext(&LocalContextHandle2, &context_info);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateGlobalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateGlobalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_CreateEvaluationCursor(&CursorHandle, ContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateLocalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateLocalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_CreateEvaluationCursor(&LocalCursorHandle, LocalContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallCreateLocalEvaluationCursor2(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallCreateLocalEvaluationCursor2)
	SYSTEM_STATUS status;

	status = ATM_API_CreateEvaluationCursor(&LocalCursorHandle2, LocalContextHandle2);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/

static void CallDestroyGlobalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyGlobalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyEvaluationCursor(CursorHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyLocalEvaluationCursor(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyLocalEvaluationCursor)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyEvaluationCursor(LocalCursorHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallDestroyLocalEvaluationCursor2(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyLocalEvaluationCursor2)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyEvaluationCursor(LocalCursorHandle2);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyGlobalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyGlobalContext)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyContext(ContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void CallDestroyLocalContext(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyLocalContext)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyContext(LocalContextHandle);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void CallDestroyLocalContext2(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDestroyLocalContext2)
	SYSTEM_STATUS status;

	status = ATM_API_DestroyContext(LocalContextHandle2);
	ATM_TEST_CU_CHECK_P(status, ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void SetDisabled(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(false);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void SetEnabled(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void SetCaData(void)
{
	ATM_TEST_INPUT_CA_DATA_SetCardReady(true);
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(true);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void SetupTPMAndCAData(void)
{
	ATM_TEST_UTILS_SendCaData(ATM_TEST_UTILS_CA_DATA_TYPE_1);
	ATM_TEST_UTILS_SendTPM(ATM_TEST_UTILS_TPM_TYPE_1);
	ATM_TEST_Time_Delay(5, 0);
}

/*---------------------------------------------------------------------------*/
static void UpdateBreakID(void)
{
	Payload2[BREAK_ID_INDEX_PAYLOAD_2] = BreakID;
	Payload3[BREAK_ID_INDEX_PAYLOAD_3] = BreakID;
	BreakID++;
}

/*---------------------------------------------------------------------------*/
static void SendManifest1(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifest1)
	ATM_TEST_LOG_REPORT_0("start");
	/*campaign #1, #2 and #3 each have three ads which have 1 instance each with a matching encoding profile (ad_instance #3),
	 * only instance #3 in cmp #1 will be chosen */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_8,false);
}

/*---------------------------------------------------------------------------*/
static void SendManifest2(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifest2)
	ATM_TEST_LOG_REPORT_0("start");
	/*campaign #1 & #2 each have three ads. Only #2 has an instance with a matching encoding profile (ad_instance #3),
	 * only instance #3 in cmp #2 will be chosen */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_9,false);
}
/*---------------------------------------------------------------------------*/
static void SendManifest3(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifest3)
	ATM_TEST_LOG_REPORT_0("start");

	/*same as SendManifest1, but will be changed to check limitations (capping,daily cap. start\end time, spacing) */
	ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10,
	                                        0,
											ATM_TEST_UTILS_LIMIT_CHANGE_NONE, 
											NULL,
											false);
}
/*---------------------------------------------------------------------------*/
static void SendManifestLiveCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifestLiveCampaign)
	ATM_TEST_LOG_REPORT_0("start");
    /* Live Campaign #5 with no instances followed by campaign #1 with a single instance */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_12,false);
}
/*---------------------------------------------------------------------------*/
static void SendManifestCopyRotationCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifestCopyRotationCampaign)
	ATM_TEST_LOG_REPORT_0("start Round Robin Copy Rotation Campaign");
	/*campaign #1 with single ad instance */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_16,false);
}

/*---------------------------------------------------------------------------*/
static void SendManifestCappedCopyRotationCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifestCappedCopyRotationCampaign)
	ATM_TEST_LOG_REPORT_0("start Capped Copy Rotation Campaign");
	/*campaign #1 with single ad instance */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_17,false);
}

/*---------------------------------------------------------------------------*/
static void SendManifestDateTimeCopyRotationCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifestDateTimeCopyRotationCampaign)
	ATM_TEST_LOG_REPORT_0("start Date Time Copy Rotation Campaign");
	/*campaign #1 with single ad instance */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_18,false);
}
/*---------------------------------------------------------------------------*/
static void SendManifestParentChildCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifestParentChildCampaign)
	ATM_TEST_LOG_REPORT_0("start Parent Child Campaign");
	/*campaign #1 with single ad instance */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_19,false);
}

/*---------------------------------------------------------------------------*/
static void SendManifestMultipleChildCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendManifestMultipleChildCampaign)
	ATM_TEST_LOG_REPORT_0("start Multiple Child Campaign");
	/*campaign #1 with single ad instance */
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_20,false);
}

/*---------------------------------------------------------------------------*/
static void SetExpectedCBValues1(void)
{
	AdCBResults.campaign_array_size = 1;
	AdCBResults.campaign_arr[0].campaign_id = 10000;
	AdCBResults.campaign_arr[0].ad_instance_id = 600;
}

/*---------------------------------------------------------------------------*/
static void SetExpectedCBValues2(void)
{
	AdCBResults.campaign_array_size = 1;
	AdCBResults.campaign_arr[0].campaign_id = 10001;
	AdCBResults.campaign_arr[0].ad_instance_id = 601;
}

/*---------------------------------------------------------------------------*/
static void SetExpectedCBValues3(void)
{
	AdCBResults.campaign_array_size = 1;
	AdCBResults.campaign_arr[0].campaign_id = 10002;
	AdCBResults.campaign_arr[0].ad_instance_id = 602;
}

/*---------------------------------------------------------------------------*/
static void SetExpectedCBValues4(void)
{
	AdCBResults.campaign_array_size = 0;
}

/*---------------------------------------------------------------------------*/
static void SetExpectedCBValuesPayload5(void)
{
	AdCBResults.campaign_array_size = 3;
	AdCBResults.campaign_arr[0].campaign_id = 10000;
	AdCBResults.campaign_arr[0].ad_instance_id = 600;
	AdCBResults.campaign_arr[1].campaign_id = 10002;
	AdCBResults.campaign_arr[1].ad_instance_id = 602;
	AdCBResults.campaign_arr[2].campaign_id = 10001;
	AdCBResults.campaign_arr[2].ad_instance_id = 601;
}
/*---------------------------------------------------------------------------*/
static void SetExpectedCBValuesLiveCampaign(void)
{
	AdCBResults.campaign_array_size = 1;
	AdCBResults.campaign_arr[0].campaign_id = 10000;
	AdCBResults.campaign_arr[0].ad_instance_id = 0;
}

static void SetExpectedCBValues1Payload1(void)
{
    AdCBResults.campaign_array_size = 1;
    AdCBResults.campaign_arr[0].campaign_id = 10000;
    AdCBResults.campaign_arr[0].ad_instance_id = 100;
    AdCBResults.campaign_arr[0].ad_id = 1000;
    AdCBResults.avail_id=1;

}

static void SetExpectedCBValues2Payload1(void)
{
    AdCBResults.campaign_array_size = 1;
    AdCBResults.campaign_arr[0].campaign_id = 10000;
    AdCBResults.campaign_arr[0].ad_instance_id = 300;
    AdCBResults.campaign_arr[0].ad_id = 3000;
    AdCBResults.avail_id=2;

}

static void SetExpectedCBValues3Payload1(void)
{
    AdCBResults.campaign_array_size = 1;
    AdCBResults.campaign_arr[0].campaign_id = 10000;
    AdCBResults.campaign_arr[0].ad_instance_id = 600;
    AdCBResults.campaign_arr[0].ad_id = 6000;
    AdCBResults.avail_id=3;

}

static void SetExpectedCBValues4Payload1(void)
{
    AdCBResults.campaign_array_size = 1;
    AdCBResults.campaign_arr[0].campaign_id = 10000;
    AdCBResults.campaign_arr[0].ad_instance_id = 100;
    AdCBResults.campaign_arr[0].ad_id = 1000;
    AdCBResults.avail_id=4;
}
static void SetExpectedCBValuesChildCampaign(void)
{
    AdCBResults.campaign_array_size = 1;
    AdCBResults.campaign_arr[0].campaign_id = 10000;
    AdCBResults.campaign_arr[0].ad_instance_id = 601;
}
/*---------------------------------------------------------------------------*/
static void AddEntryInPCAT(void)
{
	PCAT_ENTRY pcat_entry;

	pcat_entry.ad_instance_id = 600;
	pcat_entry.duration = 30000; 						  
	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);  /* check wrap arround of PTSs in this test*/ 				          
	pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 						  
	pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;						
	pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;	
	pcat_entry.keep_status = true;		
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);
	
	pcat_entry.ad_instance_id = 601;
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);

	pcat_entry.ad_instance_id = 602;
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);	
}

/*---------------------------------------------------------------------------*/
static void AddCopyRotationEntryInPCAT(void)
{
	PCAT_ENTRY pcat_entry;

	pcat_entry.ad_instance_id = 100;
	pcat_entry.duration = 30000; 						  
	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);  /* check wrap arround of PTSs in this test*/ 				          
	pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 						  
	pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;						
	pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;	
	pcat_entry.keep_status = true;		
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);
	
	pcat_entry.ad_instance_id = 300;
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);

	pcat_entry.ad_instance_id = 600;
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);	
}

static void AddChildCampaignEntryInPCAT(void)
{
    PCAT_ENTRY pcat_entry;

    pcat_entry.ad_instance_id = 101;
    pcat_entry.duration = 30000; 						  
    pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);  /* check wrap arround of PTSs in this test*/ 				          
    pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 						  
    pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;						
    pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;	
    pcat_entry.keep_status = true;		
    ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);
}

/*---------------------------------------------------------------------------*/
static void AddDifferentLengthEntriesInPCAT(void)
{
	PCAT_ENTRY pcat_entry;

	/* AD 600 is 30 Sec */
	pcat_entry.ad_instance_id = 600;
	pcat_entry.duration = 30000; 						  
	/* 2700000 Ticks = 30 Sec */
	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);  /* 2000000 Ticks to Wrap */ 				          
	pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 	/* 700000 Ticks After Wrap */					  

	pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;						
	pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;	
	pcat_entry.keep_status = true;		
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);
	

	/* AD 601 is 40 Sec */
	pcat_entry.ad_instance_id = 601;
	pcat_entry.duration = 40000; 						  
	/* 2700000 Ticks = 40 Sec */
	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);  /* 2000000 Ticks to Wrap */ 				          
	pcat_entry.out_pts = i32_to_xint64_t(0, 1600000); 	/* 1600000 Ticks After Wrap */					  
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);

	/* AD 602 is 30 Sec */
	pcat_entry.ad_instance_id = 602;
	pcat_entry.duration = 30000; 						  
	/* 2700000 Ticks = 30 Sec */
	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);  /* 2000000 Ticks to Wrap */ 				          
	pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 	/* 700000 Ticks After Wrap */					  
	ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);	
}


/*---------------------------------------------------------------------------*/
static void CleanCampaignDB(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CleanCampaignDB)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	TBL_ADS_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
	TBL_CAI_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
	TBL_CAMP_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
	TBL_INSTANCES_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER);
	CU_ASSERT(status == ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void RemoveEntriesFromPCAT(void)
{
	ATM_TEST_INPUT_PCAT_DeleteAllEntries();
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload2ClashRules(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;

	status = ATM_API_EvaluateRulesData(ContextHandle,
									   CursorHandle,
									   Payload2,
									  sizeof(Payload2),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);

	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload3ClashRules(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;

	status = ATM_API_EvaluateRulesData(ContextHandle,
									   CursorHandle,
									   Payload3,
									  sizeof(Payload3),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle, NULL);

	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1FullDB(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);
								   
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1CopyRotation(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallbackCopyRotation,
								      &playlist_handle,NULL);
								   
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(0, 0);
}



/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataLiveCampaign(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;

	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);
								   
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(1, 0);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	/* Verify Event Type is Live Campaign */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN, mpl_report_ad_info.viewingEventType);
	CU_ASSERT_EQUAL_FATAL(10000, mpl_report_ad_info.nCampaignID);

	ATM_TEST_Time_Delay(1, 0);

}


/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload5FullDB(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload5,
									  sizeof(Payload5),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);
								   
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1FullDBLocal(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	status = ATM_API_EvaluateRulesData(LocalContextHandle, 
									   LocalCursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);
								   
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataDifferentLocalContext(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	status = ATM_API_EvaluateRulesData(LocalContextHandle2, 
									   LocalCursorHandle2,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);
								   
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}


/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1Disabled(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;

	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);

	CU_ASSERT(status == ATM_STATUS_DISABLED);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1ErrVersion(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	uint8_t org_val;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	/*change version to illegal value*/
	org_val = Payload1[PAYLOAD1_SYNTAX_VERSION_LOCATION];
	
	Payload1[PAYLOAD1_SYNTAX_VERSION_LOCATION] = 0x00;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallbackError,
								      &playlist_handle,NULL);
									  
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
	Payload1[PAYLOAD1_SYNTAX_VERSION_LOCATION] = org_val;
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1ErrNoSpots(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	uint8_t org_val;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	
	org_val = Payload1[PAYLOAD1_NUM_SPOTS_LOCATION];
	
	Payload1[PAYLOAD1_NUM_SPOTS_LOCATION] = 0x0;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallbackError,
								      &playlist_handle,NULL);
									  
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
	Payload1[PAYLOAD1_NUM_SPOTS_LOCATION] = org_val;
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1ErrFrameRate(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	uint8_t org_val;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	org_val = Payload1[PAYLOAD1_FRAME_RATE_LOCATION];
	
	/*frame rate is 3 MSB - change to 5*/
	Payload1[PAYLOAD1_FRAME_RATE_LOCATION] = 0xBF;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallbackError,
								      &playlist_handle,NULL);
									  
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
	Payload1[PAYLOAD1_FRAME_RATE_LOCATION] = org_val;
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1ErrDataFormat(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	uint8_t org_val;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	org_val = Payload1[PAYLOAD1_DATA_FORMAT_LOCATION];
	
	/*data format is either 0 (direct rules), 1 (encoding profile) or  3(campaign rules)*/ 
	Payload1[PAYLOAD1_DATA_FORMAT_LOCATION] = 0x03;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallbackError,
								      &playlist_handle,NULL);
									  
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
	Payload1[PAYLOAD1_DATA_FORMAT_LOCATION] = org_val;
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload1ErrWrongDuration(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	uint8_t org_val;
	uint8_t org_val1;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	org_val = Payload1[PAYLOAD1_DURATION_SECONDS_LOCATION];
	org_val1 = Payload1[PAYLOAD1_DURATION_SECONDS_LOCATION+1];
	
	/*set spot duration of 20 sec*/ 
	Payload1[PAYLOAD1_DURATION_SECONDS_LOCATION] = 0x00;
	Payload1[PAYLOAD1_DURATION_SECONDS_LOCATION+1] = 0x14;
	
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallback,
								      &playlist_handle,NULL);
									  
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
	Payload1[PAYLOAD1_DURATION_SECONDS_LOCATION] = org_val;
	Payload1[PAYLOAD1_DURATION_SECONDS_LOCATION+1] = org_val1;
}

/*---------------------------------------------------------------------------*/
static void CallERDEvalRulesDataCallAbort(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallERDEvalRulesDataCallAbort)
	
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	bool is_abort = false;
	
	ATM_TEST_LOG_REPORT_0("Start");
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									  sizeof(Payload1),
									  ad_array,
								      MAX_AD_ARRAY_SIZE,
								      EvalRulesDataCallbackAbort,
								      &playlist_handle,NULL );
								   
	CU_ASSERT(playlist_handle != ATM_COMMON_HANDLE_INVALID);								
	CU_ASSERT(status == ATM_STATUS_OK);
	status = ATM_API_AbortRulesDataEvaluation(playlist_handle, &is_abort);
	ATM_TEST_LOG_REPORT_1("is_abort:[%d]", is_abort);
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void CallERDSeveralTimesCallImmediateAbort(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallERDSeveralTimesCallImmediateAbort)
	
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle_array[5U];
	bool is_abort = false;
	int i = 0;
	
	ATM_TEST_LOG_REPORT_0("Start");
	for (i=0; i<5U; i++)
	{
		status = ATM_API_EvaluateRulesData(ContextHandle, 
										   CursorHandle,
										   Payload1,
										   sizeof(Payload1),
										   ad_array,
										   MAX_AD_ARRAY_SIZE,
									       EvalRulesDataCallbackSuccess,
										   &(playlist_handle_array[i]),
										   NULL);
	}
	/*abort the last request, it should abort immediately since it probably has not begun processing*/
	status = ATM_API_AbortRulesDataEvaluation(playlist_handle_array[4U], &is_abort);
	CU_ASSERT(is_abort == true);
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(5, 0);		
}

/*---------------------------------------------------------------------------*/
static void CallERDCallAbortInvalidParams(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallERDCallAbortInvalidParams)
	
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	bool is_abort = false;
	
	ATM_TEST_LOG_REPORT_0("Start");
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									   sizeof(Payload1),
									   ad_array,
								       MAX_AD_ARRAY_SIZE,
								       EvalRulesDataCallbackSuccess,
								       &playlist_handle,NULL);
								   
	CU_ASSERT(playlist_handle != ATM_COMMON_HANDLE_INVALID);								
	CU_ASSERT(status == ATM_STATUS_OK);
	/* check abort with invalid_handle*/
	status = ATM_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE_INVALID, &is_abort);
	CU_ASSERT(status == ATM_STATUS_HANDLE_NOT_EXIST);
	/*check abort with is_abort is NULL*/
	status = ATM_API_AbortRulesDataEvaluation(playlist_handle, NULL);
	CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);	
	ATM_TEST_Time_Delay(2, 0);		
}

/*---------------------------------------------------------------------------*/
static void CallERDInvalidParams(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallERDInvalidParams)
	
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	ATM_TEST_LOG_REPORT_0("Start");
	
	/*payload is null*/
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   NULL,
									   sizeof(Payload1),
									   ad_array,
									   MAX_AD_ARRAY_SIZE,
									   EvalRulesDataCallbackSuccess,
									   &playlist_handle,NULL);
	CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);	
	/*ad_array is null*/
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									   sizeof(Payload1),
									   NULL,
								       MAX_AD_ARRAY_SIZE,
								       EvalRulesDataCallbackSuccess,
								       &playlist_handle,NULL);
	CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);	
	/*callback is null*/
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									   sizeof(Payload1),
									   ad_array,
								       MAX_AD_ARRAY_SIZE,
								       NULL,
								       &playlist_handle,NULL);
	CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);	
	/*playlist handle is null*/
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									   sizeof(Payload1),
									   ad_array,
								       MAX_AD_ARRAY_SIZE,
								       EvalRulesDataCallbackSuccess,
								       NULL,NULL);
	CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);		
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataAndCheckInUse(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallDPGEvalRulesDataAndCheckInUse)
	
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
	ATM_COMMON_HANDLE playlist_handle = ATM_COMMON_HANDLE_INVALID;
	
	ATM_TEST_LOG_REPORT_0("Start");
	status = ATM_API_EvaluateRulesData(ContextHandle, 
									   CursorHandle,
									   Payload1,
									   sizeof(Payload1),
									   ad_array,
								       MAX_AD_ARRAY_SIZE,
								       EvalRulesDataCallbackSuccessAndCheckInUse,
								       &playlist_handle,NULL);
	CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(2, 0);
}


static void CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CallDPGEvalRulesDataPayload4InactivityDescriptor5secCheckCapped)
    SYSTEM_STATUS            status                      = ATM_STATUS_OK;
    ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
    ATM_COMMON_HANDLE        playlist_handle             = ATM_COMMON_HANDLE_INVALID;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;    

    ATM_TEST_LOG_REPORT_0("Sending Payload4.");

    status = ATM_API_EvaluateRulesData(ContextHandle, 
                                       CursorHandle,
                                       Payload4,
                                       sizeof(Payload4),
                                       ad_array,
                                       MAX_AD_ARRAY_SIZE,
                                       EvalRulesDataCallbackSuccess,
                                       &playlist_handle,NULL);

    CU_ASSERT(status == ATM_STATUS_OK);
	ATM_TEST_Time_Delay(1, 0);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

    ATM_TEST_LOG_REPORT_3("event_type:[%d],asset_type:[%d],session_type:[%d]", mpl_report_ad_info.viewingEventType,mpl_report_ad_info.assetType,mpl_report_ad_info.reportSessionType);
    CU_ASSERT(mpl_report_ad_info.viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED);
       
    ATM_TEST_Time_Delay(2, 0);
}


/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload4InactivityDescriptor5sec(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CallDPGEvalRulesDataPayload4InactivityDescriptor5sec)
    SYSTEM_STATUS            status                      = ATM_STATUS_OK;
    ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
    ATM_COMMON_HANDLE        playlist_handle             = ATM_COMMON_HANDLE_INVALID;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_ASSET_TYPE		asset_type;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
    

    ATM_TEST_LOG_REPORT_0("Sending Payload4.");

  	asset_type = ATM_COMMON_ASSET_TYPE_SA;

    status = ATM_API_EvaluateRulesData(ContextHandle, 
                                       CursorHandle,
                                       Payload4,
                                       sizeof(Payload4),
                                       ad_array,
                                       MAX_AD_ARRAY_SIZE,
                                       EvalRulesDataCallbackSuccess,
                                       &playlist_handle,NULL);

    CU_ASSERT(status == ATM_STATUS_OK);
    ATM_TEST_Time_Delay(1, 0);

	ATM_API_ViewingReport( asset_type, 
							&ad_info,
							E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
							ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
							&playback_info);	
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);
    
    ATM_TEST_LOG_REPORT_3("event_type:[%d],asset_type:[%d],session_type:[%d]", mpl_report_ad_info.viewingEventType,mpl_report_ad_info.assetType,mpl_report_ad_info.reportSessionType);

	/* Verify Event Type is Start */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, mpl_report_ad_info.viewingEventType);
	/* Verify Asset Type is SA */
	CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
	/* Verify Session Type is Live */
	CU_ASSERT_EQUAL_FATAL(ATM_COMMON_REPORT_SESSION_TYPE_LIVE, mpl_report_ad_info.reportSessionType);
    
    /*ATM_TEST_Time_Delay(2, 0);*/
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload4InactivityDescriptor11sec(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CallDPGEvalRulesDataPayload4InactivityDescriptor5sec)
    SYSTEM_STATUS            status                      = ATM_STATUS_OK;
    ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
    ATM_COMMON_HANDLE        playlist_handle             = ATM_COMMON_HANDLE_INVALID;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_ASSET_TYPE		asset_type;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
    

    ATM_TEST_LOG_REPORT_0("Sending Payload4.");

  	asset_type = ATM_COMMON_ASSET_TYPE_SA;    

    status = ATM_API_EvaluateRulesData(ContextHandle, 
                                       CursorHandle,
                                       Payload7,
                                       sizeof(Payload7),
                                       ad_array,
                                       MAX_AD_ARRAY_SIZE,
                                       EvalRulesDataCallbackSuccess,
                                       &playlist_handle,NULL);

    CU_ASSERT(status == ATM_STATUS_OK);
    ATM_TEST_Time_Delay(1, 0);

	ATM_API_ViewingReport( asset_type, 
							&ad_info,
							E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
							ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
							&playback_info);	
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

    
    ATM_TEST_LOG_REPORT_3("event_type:[%d],asset_type:[%d],session_type:[%d]", mpl_report_ad_info.viewingEventType,mpl_report_ad_info.assetType,mpl_report_ad_info.reportSessionType);

	/* Verify Event Type is Start */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, mpl_report_ad_info.viewingEventType);
	/* Verify Asset Type is SA */
	CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
	/* Verify Session Type is Live */
	CU_ASSERT_EQUAL_FATAL(ATM_COMMON_REPORT_SESSION_TYPE_LIVE, mpl_report_ad_info.reportSessionType);
    
    /*ATM_TEST_Time_Delay(2, 0);*/
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload4InactivityDescriptorDisabled(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CallDPGEvalRulesDataPayload4InactivityDescriptorDisabled)
    SYSTEM_STATUS            status                       = ATM_STATUS_OK;
    ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
    ATM_COMMON_HANDLE        playlist_handle              = ATM_COMMON_HANDLE_INVALID;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_ASSET_TYPE		asset_type;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
    
    

    ATM_TEST_LOG_REPORT_0("Sending Payload6.");

  	asset_type = ATM_COMMON_ASSET_TYPE_SA;    

    status = ATM_API_EvaluateRulesData(ContextHandle, 
                                       CursorHandle,
                                       Payload6,
                                       sizeof(Payload6),
                                       ad_array,
                                       MAX_AD_ARRAY_SIZE,
                                       EvalRulesDataCallbackSuccess,
                                       &playlist_handle,NULL);
                                   
    CU_ASSERT(status == ATM_STATUS_OK);
    ATM_TEST_Time_Delay(1, 0);

	ATM_API_ViewingReport( asset_type, 
							&ad_info,
							E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
							ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
							&playback_info);	
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

    ATM_TEST_LOG_REPORT_3("event_type:[%d],asset_type:[%d],session_type:[%d]", mpl_report_ad_info.viewingEventType,mpl_report_ad_info.assetType,mpl_report_ad_info.reportSessionType);

	/* Verify Event Type is Start */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, mpl_report_ad_info.viewingEventType);
	/* Verify Asset Type is SA */
	CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
	/* Verify Session Type is Live */
	CU_ASSERT_EQUAL_FATAL(ATM_COMMON_REPORT_SESSION_TYPE_LIVE, mpl_report_ad_info.reportSessionType);
    
    ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void CallDPGEvalRulesDataPayload4InactivityDescriptorValueZero(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CallDPGEvalRulesDataPayload4InactivityDescriptorValueZero)
    SYSTEM_STATUS            status                       = ATM_STATUS_OK;
    ATM_COMMON_AD_ENTRY_DATA ad_array[MAX_AD_ARRAY_SIZE];
    ATM_COMMON_HANDLE        playlist_handle              = ATM_COMMON_HANDLE_INVALID;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;    
    

    ATM_TEST_LOG_REPORT_0("Sending Payload6.");

    status = ATM_API_EvaluateRulesData(ContextHandle, 
                                       CursorHandle,
                                       Payload6,
                                       sizeof(Payload6),
                                       ad_array,
                                       MAX_AD_ARRAY_SIZE,
                                       EvalRulesDataCallbackSuccess,
                                       &playlist_handle,NULL);
                                   
    CU_ASSERT(status == ATM_STATUS_OK);
    ATM_TEST_Time_Delay(1, 0);

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

    ATM_TEST_LOG_REPORT_3("event_type:[%d],asset_type:[%d],session_type:[%d]", mpl_report_ad_info.viewingEventType,mpl_report_ad_info.assetType,mpl_report_ad_info.reportSessionType);
    CU_ASSERT(mpl_report_ad_info.viewingEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED);
    
    ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void IncativityCappingCaEnablePrimary(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(IncativityCappingCaEnablePrimary)
    ATM_TEST_INPUT_CA_DATA_IncatCappingEnablePrimaryBox();
}

/*---------------------------------------------------------------------------*/
static void IncativityCappingCaRuleToUsePrimary(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(IncativityCappingCaRuleToUsePrimary)
    ATM_TEST_INPUT_CA_DATA_IncatCappingRuleToUsePrimary();
}

/*---------------------------------------------------------------------------*/
static void IncativityCappingCaRuleToUseSecondary(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(IncativityCappingCaRuleToUseSecondary)
    ATM_TEST_INPUT_CA_DATA_IncatCappingRuleToUseSecondary();
}

/*---------------------------------------------------------------------------*/
static void IncativityCappingCaEnableFeature(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(IncativityCappingCaEnableFeature)
    ATM_TEST_INPUT_CA_DATA_IncatCappingEnableFeature();
}

/*---------------------------------------------------------------------------*/
static void IncativityCappingCaDisableFeature(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(IncativityCappingCaDisableFeature)
    ATM_TEST_INPUT_CA_DATA_IncatCappingDisableFeature();
}

/*---------------------------------------------------------------------------*/
static void Sleep6sForInactivityCappingTest(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Sleep6sForInactivityCappingTest)
	ATM_TEST_Time_Delay(6, 0);
}

/*---------------------------------------------------------------------------*/
static void Sleep5sForInactivityCappingTest(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Sleep6sForInactivityCappingTest)
	ATM_TEST_Time_Delay(5, 0);
}

/*---------------------------------------------------------------------------*/
static void Sleep10sForInactivityCappingTest(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Sleep10sForInactivityCappingTest)
	ATM_TEST_Time_Delay(10, 0);
}

/*---------------------------------------------------------------------------*/
static void CallReleaseInstance(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallReleaseInstance)
	
	SYSTEM_STATUS status = ATM_STATUS_OK;
	
	ATM_TEST_LOG_REPORT_0("Start");
	/*wait for previous evaluation callback to be handled*/
	ATM_TEST_Time_Delay(5, 0);
	
	status = ATM_API_ReleaseInstance(AdCBResults.campaign_arr[0].ad_instance_id);								  
	CU_ASSERT(status == ATM_STATUS_OK);
	/* wait for in use msg to be handled */
	ATM_TEST_Time_Delay(2, 0);
	/*check in use was updated to '0'*/
	CheckInUseValue(AdCBResults.campaign_arr[0].ad_instance_id,	0U);
}

/*---------------------------------------------------------------------------*/
static void EvalRulesDataCallback(ATM_COMMON_HANDLE playlist_handle,
											   ATM_COMMON_AD_ENTRY_DATA * ad_array,
											   uint16_t array_size,
										       ATM_COMMON_REQUEST_STATE request_state)
{
	int i_ind = 0;

	ATM_TEST_DEBUG_DEFINE_FUNC(EvalRulesDataCallback)
	ATM_TEST_LOG_REPORT_1("playlist handle:[0x%x]", playlist_handle);
	
	if (array_size != AdCBResults.campaign_array_size)
	{
		i_ind++;
	}

	CU_ASSERT(array_size == AdCBResults.campaign_array_size);
	CU_ASSERT(request_state == E_ATM_COMMON_REQUEST_STATE_SUCCESS);


	if(array_size > 0)
	{
		for (i_ind=0; i_ind < array_size; i_ind++)
		{
			if (ad_array[i_ind].ad_type == E_ATM_COMMON_AD_TYPE_SUBSTITUTION)
			{
				/* SA Campaign */
				CU_ASSERT(ad_array[i_ind].campaign_id == AdCBResults.campaign_arr[i_ind].campaign_id);
				CU_ASSERT(ad_array[i_ind].ad_instance_id == AdCBResults.campaign_arr[i_ind].ad_instance_id);
                ATM_TEST_LOG_REPORT_3("Substitution campaign_id:[%d], ad_id:[%d], ad_instance_id:[%d]", ad_array[i_ind].campaign_id,
																					   ad_array[i_ind].ad_id,
																					   ad_array[i_ind].ad_instance_id);
			}
			else
			{
				/* Live Campaign */
				CU_ASSERT(ad_array[i_ind].ad_type == E_ATM_COMMON_AD_TYPE_LIVE);
				CU_ASSERT(ad_array[i_ind].campaign_id == AdCBResults.campaign_arr[i_ind].campaign_id);
				ATM_TEST_LOG_REPORT_1("Live campaign_id:[%d]", ad_array[i_ind].campaign_id);
			}
		}
		PrintAds(ad_array, array_size);
	}

}

/*---------------------------------------------------------------------------*/
static void EvalRulesDataCallbackCopyRotation(ATM_COMMON_HANDLE playlist_handle,
                                                      ATM_COMMON_AD_ENTRY_DATA * ad_array,
                                                      uint16_t array_size,
                                                      ATM_COMMON_REQUEST_STATE request_state)
{
    int i_ind = 0;

    ATM_TEST_DEBUG_DEFINE_FUNC(EvalRulesDataCallback)
    ATM_TEST_LOG_REPORT_1("playlist handle:[0x%x]", playlist_handle);

    if (array_size != AdCBResults.campaign_array_size)
    {
        i_ind++;
    }

    CU_ASSERT(array_size == AdCBResults.campaign_array_size);
    CU_ASSERT(request_state == E_ATM_COMMON_REQUEST_STATE_SUCCESS);

    if(array_size > 0)
    {
        for (i_ind=0; i_ind < array_size; i_ind++)
        {
            if (ad_array[i_ind].ad_type == E_ATM_COMMON_AD_TYPE_SUBSTITUTION)
            {
                /* SA Campaign */
                CU_ASSERT(ad_array[i_ind].campaign_id == AdCBResults.campaign_arr[i_ind].campaign_id);
                CU_ASSERT(ad_array[i_ind].ad_instance_id == AdCBResults.campaign_arr[i_ind].ad_instance_id);
                CU_ASSERT(ad_array[i_ind].ad_id == AdCBResults.campaign_arr[i_ind].ad_id);
                ATM_TEST_LOG_REPORT_3("Substitution campaign_id:[%d], ad_id:[%d], ad_instance_id:[%d]", ad_array[i_ind].campaign_id,
                																	   ad_array[i_ind].ad_id,
                																	   ad_array[i_ind].ad_instance_id);
            }
            else
            {
                /* Live Campaign */
                CU_ASSERT(ad_array[i_ind].ad_type == E_ATM_COMMON_AD_TYPE_LIVE);
                CU_ASSERT(ad_array[i_ind].campaign_id == AdCBResults.campaign_arr[i_ind].campaign_id);
                ATM_TEST_LOG_REPORT_1("Live campaign_id:[%d]", ad_array[i_ind].campaign_id);
            }
        }
        PrintAds(ad_array, array_size);
    }

}

/*---------------------------------------------------------------------------*/		
static void EvalRulesDataCallbackError(ATM_COMMON_HANDLE playlist_handle,
										 ATM_COMMON_AD_ENTRY_DATA * ad_array,
										 uint16_t array_size,
										 ATM_COMMON_REQUEST_STATE request_state)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvalRulesDataCallbackError)
	ATM_TEST_LOG_REPORT_1("playlist handle:[0x%x]", playlist_handle);
	
	/*no instances, we expect to get error*/
	CU_ASSERT(array_size == 0);	
	CU_ASSERT(request_state == E_ATM_COMMON_REQUEST_STATE_ERROR);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void EvalRulesDataCallbackAbort(ATM_COMMON_HANDLE playlist_handle,
									   ATM_COMMON_AD_ENTRY_DATA * ad_array,
								       uint16_t array_size,
									   ATM_COMMON_REQUEST_STATE request_state)
{

	ATM_TEST_DEBUG_DEFINE_FUNC(EvalRulesDataCallbackAbort)
	ATM_TEST_LOG_REPORT_1("playlist handle:[0x%x]\n", playlist_handle);
	
	/*we expect this cb to always be aborted*/
	CU_ASSERT(request_state == E_ATM_COMMON_REQUEST_STATE_ABORTED);
	ATM_TEST_Time_Delay(2, 0);
}

/*---------------------------------------------------------------------------*/
static void EvalRulesDataCallbackSuccess(ATM_COMMON_HANDLE playlist_handle,
										 ATM_COMMON_AD_ENTRY_DATA * ad_array,
										 uint16_t array_size,
										 ATM_COMMON_REQUEST_STATE request_state)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvalRulesDataCallbackSuccess)
	ATM_TEST_LOG_REPORT_1("playlist handle:[0x%x]\n", playlist_handle);
	
	/*we expect this cb to always be successful*/
	CU_ASSERT(request_state == E_ATM_COMMON_REQUEST_STATE_SUCCESS);
}

/*---------------------------------------------------------------------------*/
static void EvalRulesDataCallbackSuccessAndCheckInUse(ATM_COMMON_HANDLE playlist_handle,
										 ATM_COMMON_AD_ENTRY_DATA * ad_array,
										 uint16_t array_size,
										 ATM_COMMON_REQUEST_STATE request_state)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvalRulesDataCallbackSuccessAndCheckInUse)
	ATM_TEST_LOG_REPORT_1("playlist handle:[0x%x]", playlist_handle);
	
	/*check the values in ad_array that we expect to get*/	
	CU_ASSERT(array_size == AdCBResults.campaign_array_size);
	CU_ASSERT(ad_array[0].campaign_id == AdCBResults.campaign_arr[0].campaign_id);
	CU_ASSERT(ad_array[0].ad_instance_id == AdCBResults.campaign_arr[0].ad_instance_id);
	CU_ASSERT(ad_array[0].ad_type == E_ATM_COMMON_AD_TYPE_SUBSTITUTION);
	CU_ASSERT(request_state == E_ATM_COMMON_REQUEST_STATE_SUCCESS);
	ATM_TEST_LOG_REPORT_3("campaign_id:[%d], ad_id:[%d], ad_instance_id:[%d]", ad_array[0].campaign_id, 
																			   ad_array[0].ad_id, 
																			   ad_array[0].ad_instance_id);
	PrintAds(ad_array, array_size);
	/* wait for in use msg to be handled */
	ATM_TEST_Time_Delay(2, 0);
	/*check in use was updated to '1'*/
	CheckInUseValue(AdCBResults.campaign_arr[0].ad_instance_id, 1U);
		
}	

/*---------------------------------------------------------------------------*/
static void CheckInUseValue(uint32_t ad_instance_id,
							uint32_t in_use_val)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CheckInUseValue)
	
	SYSTEM_STATUS					  	status;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;	
	uint32_t actual_in_use_val;

	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);		CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &select_handle);		
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_instance_id);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, &actual_in_use_val);
	CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	
	CU_ASSERT(actual_in_use_val == in_use_val);
	ATM_TEST_LOG_REPORT_2("actual_in_use_val =%d, in_use_val =%d", actual_in_use_val, in_use_val);
	
	if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
		CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	}
	if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(view);
		CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	}
	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	}
	if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_SResultsFree(select_results);
		CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
	}
	
	return;
}
/*---------------------------------------------------------------------------*/			
static void PrintAds(ATM_COMMON_AD_ENTRY_DATA * ad_array, uint16_t array_size)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PrintAds)
	int i;
	
	ATM_TEST_LOG_REPORT_1("array size:[%d]", array_size);
	if (ad_array != NULL)
	{
		for (i=0; i<array_size; i++)
		{
			PrintAdData(&(ad_array[i]));
		}
	}
}

/*---------------------------------------------------------------------------*/
static void PrintAdData(ATM_COMMON_AD_ENTRY_DATA *ad_data)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PrintAdData)
	
	ATM_TEST_LOG_REPORT_0("*** Ad Data ***");
	ATM_TEST_LOG_REPORT_1("ad_id:[%d]", ad_data->ad_id);
	ATM_TEST_LOG_REPORT_1("ad_instance_id:[%d]", ad_data->ad_instance_id);
	ATM_TEST_LOG_REPORT_1("duration:[%d]", ad_data->duration);
	ATM_TEST_LOG_REPORT_1("syslocator_handle:[%d]", ad_data->syslocator_handle);
	ATM_TEST_LOG_REPORT_1("ad_type:[%d]", ad_data->ad_type);
	ATM_TEST_LOG_REPORT_2("out_pts:[0x%x, 0x%x]", 
							xint64_t_high(&(ad_data->out_pts)), 
							xint64_t_low(&(ad_data->out_pts)));
	ATM_TEST_LOG_REPORT_2("in_pts:[0x%x, 0x%x]", 
							xint64_t_high(&(ad_data->in_pts)), 
							xint64_t_low(&(ad_data->in_pts)));
}
/*---------------------------------------------------------------------------*/
static void ChangeMaxCapAndResendManifest(void)
{	
	ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;

	limitation_data.max_cap = 2;
	ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10, 
                                            0,
											ATM_TEST_UTILS_LIMIT_CHANGE_MAX_CAP, 
											&limitation_data,false);
}
/*---------------------------------------------------------------------------*/
static void ChangeMaxAndDailyCapAndResendManifest(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ChangeMaxAndDailyCapAndResendManifest)
	
	ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;
	
	limitation_data.max_cap = 4;
	limitation_data.daily_cap = 3;
	ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10, 
                                            0,
											ATM_TEST_UTILS_LIMIT_CHANGE_MAX_CAP|ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP, 
											&limitation_data,
											false);
}

/*---------------------------------------------------------------------------*/
static void ChangeDailyCapAndResendManifest(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ChangeDailyCapAndResendManifest)
	
	ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;
	
	limitation_data.daily_cap = 3;
	ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10, 
                                            0,
											ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP, 
											&limitation_data,
											false);
}
/*---------------------------------------------------------------------------*/
static void ChangeDailyCapAndSpacingAndResendManifest(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ChangeDailyCapAndSpacingAndResendManifest)
	
	ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;
	
	limitation_data.spacing = 1;
	limitation_data.daily_cap = 4;
	
	ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10, 
                                            0,
											ATM_TEST_UTILS_LIMIT_CHANGE_SPACING|ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP, 
											&limitation_data,
											false);
}
/*---------------------------------------------------------------------------*/
static void ChangeDailyCapMaxCapSpacingAndEndtimeAndResendManifest(void)

{
	ATM_TEST_DEBUG_DEFINE_FUNC(ChangeDailyCapMaxCapSpacingAndEndtimeAndResendManifest)
	
	ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;
	
	limitation_data.spacing = 0;
	limitation_data.daily_cap = 6; /* 4 */
	limitation_data.max_cap = 6;
	limitation_data.end_time[0] = 0xC3;
	limitation_data.end_time[1] = 0x50;
	limitation_data.end_time[2] = 0x1;
	limitation_data.end_time[3] = 0x1;
	limitation_data.end_time[4] = 0x1;
	
	ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10, 
                                            0,
											ATM_TEST_UTILS_LIMIT_CHANGE_SPACING|ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP|ATM_TEST_UTILS_LIMIT_CHANGE_MAX_CAP|ATM_TEST_UTILS_LIMIT_CHANGE_END_TIME, 
											&limitation_data,
											false);
}
/*---------------------------------------------------------------------------*/
static void ChangeEndtimeAndResendManifest(void)

{
	ATM_TEST_DEBUG_DEFINE_FUNC(ChangeEndtimeAndResendManifest)
	
	ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;
	
	limitation_data.end_time[0] = 0xE5;
	limitation_data.end_time[1] = 0xE1;
	limitation_data.end_time[2] = 0x1;
	limitation_data.end_time[3] = 0x1;
	limitation_data.end_time[4] = 0x1;
	
	ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10, 
                                            0,
											ATM_TEST_UTILS_LIMIT_CHANGE_END_TIME, 
											&limitation_data,
											false);
}

/*---------------------------------------------------------------------------*/
static void ReportStartSAPlayback(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportStartSAPlayback)
	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_ASSET_TYPE		asset_type;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	
	
	ad_info.campaign_id = AdCBResults.campaign_arr[0].campaign_id;  
	ad_info.ad_id = AdCBResults.campaign_arr[0].ad_id;    
	ad_info.ad_instance_id = AdCBResults.campaign_arr[0].ad_instance_id; 
	ad_info.avail_id = 0;

	asset_type = ATM_COMMON_ASSET_TYPE_SA;
	
	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 0U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	
	
	ATM_API_ViewingReport( asset_type, 
							&ad_info,
							E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
							ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
							&playback_info);	
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	/* Verify Event Type is Start */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, mpl_report_ad_info.viewingEventType);
	/* Verify Asset Type is SA */
	CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
	/* Verify Session Type is Live */
	CU_ASSERT_EQUAL_FATAL(ATM_COMMON_REPORT_SESSION_TYPE_LIVE, mpl_report_ad_info.reportSessionType);
	/* Verify Other SA information */
	CU_ASSERT_EQUAL_FATAL(ad_info.campaign_id, mpl_report_ad_info.nCampaignID);
	CU_ASSERT_EQUAL_FATAL(ad_info.ad_instance_id, mpl_report_ad_info.nAdInstanceID);
	CU_ASSERT_EQUAL_FATAL(ad_info.avail_id, mpl_report_ad_info.nAvailID);
	CU_ASSERT_EQUAL_FATAL(playback_info.offset, mpl_report_ad_info.nAssetStartOffset);
    CU_ASSERT_EQUAL_FATAL(49152, mpl_report_ad_info.nOperatorSignaling);
	ATM_TEST_LOG_REPORT_1("Received notification of start SA play %d", mpl_report_ad_info.nAdInstanceID);						
	ATM_TEST_Time_Delay(2, 0);	
}

/*---------------------------------------------------------------------------*/
static void ReportStartSAPlaybackonPlaybacksession(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportStartSAPlaybackonPlaybacksession)
	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_ASSET_TYPE		asset_type;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	
	ad_info.campaign_id = AdCBResults.campaign_arr[0].campaign_id;  
	ad_info.ad_id = AdCBResults.campaign_arr[0].ad_id;    
	ad_info.ad_instance_id = AdCBResults.campaign_arr[0].ad_instance_id; 
	ad_info.avail_id = AdCBResults.avail_id;

	asset_type = ATM_COMMON_ASSET_TYPE_SA;
	
	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 0U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	
	
	ATM_API_ViewingReport( asset_type, 
							&ad_info,
							E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
							ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK,
							&playback_info);	
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	/* Verify Event Type is Start */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, mpl_report_ad_info.viewingEventType);
	/* Verify Asset Type is SA */
	CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
	/* Verify Session Type is Playback */
	CU_ASSERT_EQUAL_FATAL(ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK, mpl_report_ad_info.reportSessionType);
	/* Verify Other SA information */
	CU_ASSERT_EQUAL_FATAL(ad_info.campaign_id, mpl_report_ad_info.nCampaignID);
	CU_ASSERT_EQUAL_FATAL(ad_info.ad_instance_id, mpl_report_ad_info.nAdInstanceID);
	CU_ASSERT_EQUAL_FATAL(ad_info.avail_id, mpl_report_ad_info.nAvailID);
	CU_ASSERT_EQUAL_FATAL(playback_info.offset, mpl_report_ad_info.nAssetStartOffset);
    CU_ASSERT_EQUAL_FATAL(49152, mpl_report_ad_info.nOperatorSignaling);
	ATM_TEST_LOG_REPORT_1("Received notification of start SA play %d", mpl_report_ad_info.nAdInstanceID);						
	ATM_TEST_Time_Delay(2, 0);	
}
/*---------------------------------------------------------------------------*/
static void ReportImpression(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportImpression)
	
	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_ASSET_TYPE		asset_type;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ad_info.campaign_id = AdCBResults.campaign_arr[0].campaign_id;  
	ad_info.ad_id = AdCBResults.campaign_arr[0].ad_id;    
	ad_info.ad_instance_id = AdCBResults.campaign_arr[0].ad_instance_id; 
	ad_info.avail_id = 0;

	asset_type = ATM_COMMON_ASSET_TYPE_SA;

	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 2000U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	
	
	ATM_API_ViewingReport( asset_type,
							&ad_info,
							E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP,
							ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
							&playback_info);	

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	/* Verify Event/Asset/Session */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, mpl_report_ad_info.viewingEventType);
	CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
	CU_ASSERT_EQUAL_FATAL(ATM_COMMON_REPORT_SESSION_TYPE_LIVE, mpl_report_ad_info.reportSessionType);

															
	ATM_TEST_Time_Delay(2, 0);
}
/*---------------------------------------------------------------------------*/
static void ReportStartStopSAPlayback(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportStartStopSAPlayback)

	ATM_COMMON_AD_INFO 			ad_info;
	ATM_COMMON_ASSET_TYPE		asset_type;
	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;


	ad_info.campaign_id = AdCBResults.campaign_arr[0].campaign_id;  
	ad_info.ad_id = AdCBResults.campaign_arr[0].ad_id;    
	ad_info.ad_instance_id = AdCBResults.campaign_arr[0].ad_instance_id; 
	ad_info.avail_id = 0;

	asset_type = ATM_COMMON_ASSET_TYPE_SA;

	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 0U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	

	ATM_API_ViewingReport(asset_type, 
		&ad_info,
		E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
		ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
		&playback_info);	

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	CU_ASSERT_EQUAL_FATAL(ad_info.campaign_id, mpl_report_ad_info.nCampaignID);
	CU_ASSERT_EQUAL_FATAL(ad_info.ad_instance_id, mpl_report_ad_info.nAdInstanceID);
	CU_ASSERT_EQUAL_FATAL(ad_info.avail_id, mpl_report_ad_info.nAvailID);
	CU_ASSERT_EQUAL_FATAL(playback_info.offset, mpl_report_ad_info.nAssetStartOffset);

	ATM_TEST_LOG_REPORT_1("Received notification of start SA play %d", mpl_report_ad_info.nAdInstanceID);	

	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 900U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	

	ATM_API_ViewingReport(asset_type, 
		&ad_info,
		E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP,
		ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
		&playback_info);	

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	/* Verify Event/Asset/Session */
	CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, mpl_report_ad_info.viewingEventType);
	CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
	CU_ASSERT_EQUAL_FATAL(ATM_COMMON_REPORT_SESSION_TYPE_LIVE, mpl_report_ad_info.reportSessionType);

	ATM_TEST_Time_Delay(2, 0);	

}

/*---------------------------------------------------------------------------*/
static void ReportEvents(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportEvents)

	/* Reporting Start Live Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START, ATM_COMMON_REPORT_SESSION_TYPE_LIVE, 0);
	/* Start Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Speed Change Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Stop Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Exception Live Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Stop Live Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP, ATM_COMMON_REPORT_SESSION_TYPE_LIVE, 0);
	/* Start Playback Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK, 0);
	/* Start Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Speed Change Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Stop Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Exception Playback Main event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_MAIN, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Stop Playback Session */
	ReportSessionEventsTest(E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK, 0);
	/* Start Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Speed Change Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Stop Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Exception Live SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Start Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_START, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Speed Change Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Stop Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Exceptions Playback SA event */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	/* Live Campaign - Live */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	/* Live Campaign - Playback */
	ReportEventsTest(E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN, ATM_COMMON_ASSET_TYPE_SA, ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);


	ATM_TEST_LOG_REPORT_0("Finished testing all types of events reports");						

}
/*---------------------------------------------------------------------------*/

static void ReportSessionEventsTest(ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType, /* Start/Stop Session */
									ATM_COMMON_REPORT_SESSION_TYPE			sessionType,	  /* Live/Playback */
									ATM_COMMON_SESSION_HANDLE				sessionHandle     /* Session Handle passed from ASM */)

{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportSessionEventsTest)

	ATMLIB_MPL_REPORT_SESSION_EVENT_INFO mplReportSessionInfo;
	
	ATM_API_SessionReport( sessionEventType, sessionType, sessionHandle);
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mplReportSessionInfo), &mplReportSessionInfo);

	CU_ASSERT_EQUAL_FATAL(sessionEventType, mplReportSessionInfo.sessionEventType);
	CU_ASSERT_EQUAL_FATAL(sessionType, mplReportSessionInfo.sessionType);

}
/*---------------------------------------------------------------------------*/
static void ReportEventsTest(ATM_COMMON_VIEWING_EVENT_TYPE event_type,	/* Start/Stop/"Speed Change" */
							 ATM_COMMON_ASSET_TYPE	asset_type, /* Main/SA */
							 ATM_COMMON_REPORT_SESSION_TYPE	session_type /* Live/Playback */)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ReportEventsTest)

	/* Relevant for SA events only */
	ATM_COMMON_AD_INFO 			ad_info;

	ATM_COMMON_AD_PLAYBACK_INFO playback_info;
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO mpl_report_ad_info;
	
	ad_info.campaign_id = AdCBResults.campaign_arr[0].campaign_id;  
	ad_info.ad_id = AdCBResults.campaign_arr[0].ad_id;    
	ad_info.ad_instance_id = AdCBResults.campaign_arr[0].ad_instance_id; 
	ad_info.avail_id = 0;

	playback_info.speed = 1000;			
	playback_info.offset = i32_to_xint64_t(0, 0U);			
	status = SYSTEMTIME_GetTime(&(playback_info.time_sec));	
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	playback_info.time_milli = 0;	

	
	ATM_API_ViewingReport( asset_type, 
							&ad_info,
							event_type,
							session_type,
							&playback_info);	
							
	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_UAM_API_NotifyReport,
		sizeof(mpl_report_ad_info), &mpl_report_ad_info);

	/* Verify Event/Asset/Session */
	if (event_type == E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION)
	/* Exception is reported as Stop to UAM */
	{
		CU_ASSERT_EQUAL_FATAL(E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP, mpl_report_ad_info.viewingEventType);
	}
	else if (event_type == E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN)
	{
		CU_ASSERT_EQUAL_FATAL(event_type, mpl_report_ad_info.viewingEventType);
		CU_ASSERT_EQUAL_FATAL(ad_info.campaign_id, mpl_report_ad_info.nCampaignID);
	}
	else
	{
		CU_ASSERT_EQUAL_FATAL(event_type, mpl_report_ad_info.viewingEventType);
		CU_ASSERT_EQUAL_FATAL(asset_type, mpl_report_ad_info.assetType);
		CU_ASSERT_EQUAL_FATAL(session_type, mpl_report_ad_info.reportSessionType);
	}


}


/*---------------------------------------------------------------------------*/
static void WaitSpacingTime(void)
{
	ATM_TEST_Time_Delay(65, 0);
}
/*---------------------------------------------------------------------------*/
static void SetDiskStateActive(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SetDiskStateActive)

	TEST_STUB_PDM_FS_SetCurrentState(PDM_FS_StateActive);
	ATM_TEST_LOG_REPORT_0("Going to sleep.");
	ATM_TEST_Time_Delay(7, 0);
	ATM_TEST_LOG_REPORT_0("Wake after sleep.");

	return;
}
/*---------------------------------------------------------------------------*/
static void SetDiskStateInactive(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SetDiskStateInactive)

	TEST_STUB_PDM_FS_SetCurrentState(PDM_FS_StateIdle);
	
	return;
}
/*---------------------------------------------------------------------------*/
static void SetDiskInactivePending(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SetDiskInactivePending)

	TEST_STUB_PDM_FS_SetCurrentState(PDM_FS_StateIdlePending);
	ATM_TEST_Time_Delay(5, 0);
	
	return;
}
/*---------------------------------------------------------------------------*/

static void TempAlarmCallback(void)
{
	return;
}

/*---------------------------------------------------------------------------*/
static void ResetDailyCaps(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ResetDailyCaps)

	SYSTEMTIME_CLOCK_CALENDAR		clockcalendar;
	SYSTEM_STATUS			status=CAMPMAN_STATUS_OK;
	SYSTEMTIME_TIMEDATE				system_time;
	SYSTEMTIME_TIMEDATE new_time;

	SYSTEMALARM_ALARM_INFO    temp_alarm_info;
	SYSTEMALARM_ALARM_HANDLE temp_daily_cap_alarm_handle;

	/* calculate today's midnight time */
	status = SYSTEMTIME_GetTime(&system_time);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	new_time = system_time;
	/* add 24h to get next day */
	status=SYSTEMTIME_AddSeconds(&new_time, (int32_t)(24u*SYSTEMTIME_SECS_IN_HOUR));
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	/* set 00:00:00 time */
	status = SYSTEMTIME_ConvertTimeDateToClockCalendar(new_time, &clockcalendar);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	clockcalendar.hour=0u;
	clockcalendar.minute=0u;
	clockcalendar.second=0u;
	status=SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar,&new_time);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	
	
	new_time = new_time - 2;
	status = SYSTEMTIME_ConvertTimeDateToClockCalendar(new_time, &clockcalendar);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	

	ATM_TEST_LOG_REPORT_2("system_time=%d new_time to set=%d",system_time,new_time);

	status=SYSTEMTIME_SetTime(&clockcalendar,0);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	

	status = SYSTEMTIME_GetTime(&system_time);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));	

	ATM_TEST_LOG_REPORT_1("After set: system_time=%d",system_time);

	temp_alarm_info.alarm_data.abs_info.callback = TempAlarmCallback;
	temp_alarm_info.alarm_data.abs_info.timeout = new_time;
	temp_alarm_info.alarm_data.abs_info.user_data = system_time;
	temp_alarm_info.is_absolute = true;
	status = SYSTEMALARM_Set(&temp_alarm_info, &temp_daily_cap_alarm_handle);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

	ATM_TEST_LOG_REPORT_0("Going to sleep.");
	ATM_TEST_Time_Delay(5, 0);
	ATM_TEST_LOG_REPORT_0("Wake after sleep.");
	

}
/*---------------------------------------------------------------------------*/
static void CallChangeContextTypeGlobalToLocal(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallChangeContextTypeGlobalToLocal)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	status  = ATM_API_ChangeContextType(ContextHandle, E_ATM_COMMON_CONTEXT_TYPE_LOCAL);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ATM_TEST_Time_Delay(2, 0);
	return;
}
/*---------------------------------------------------------------------------*/
static void CallChangeContextTypeLocalToGlobal(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CallChangeContextTypeLocalToGlobal)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	status  = ATM_API_ChangeContextType(ContextHandle, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL);
	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ATM_TEST_Time_Delay(2, 0);
	return;
}
/*---------------------------------------------------------------------------*/

static void SendNullBlacklistEmm0(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM0;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM0));
	return;
}

/*---------------------------------------------------------------------------*/

static void SendBlacklistEmm1(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM1;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM1));
	return;
}

/*---------------------------------------------------------------------------*/

static void SendNullBlacklistEmm2(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM2;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM2));
	return;
}

/*---------------------------------------------------------------------------*/

static void SendBlacklistAllEmm3(void)
{
	unsigned char *pBlacklistEmm = BlacklistEMM3;
	VGC_NTF_STUB_DPE_SendBlacklist(pBlacklistEmm, sizeof(BlacklistEMM3));
	return;
}

/*---------------------------------------------------------------------------*/
static void CreateBlacklistAtPrefs(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	PREFS_API_SessionHandle	SessionHandle = 0U;
    PREFS_API_MapHandle		MapHandle;

	char* MapName 			= "atmlib_mpl_blacklist";
	char* VersionKeyName	= "blacklist_version";
	char* BLKeyName  		= "blacklist";
	char* BLLenKeyName		= "blacklist_len";

	BLACKLIST_TABLE_STUB	PrefsBlacktable;

	PrefsBlacktable.version = 5;
	PrefsBlacktable.numOfCampaigns = 1;
	PrefsBlacktable.campaignId[0] = 10000;
	PrefsBlacktable.isBlacklistAll = false;

	/* Init Prefs interface to store Blacklist Table at NVRAM */
	status = PREFS_API_CreateSession(&SessionHandle);
	CU_ASSERT(status==PREFS_API_STATUS_OK);

	status = PREFS_API_Session_CreateMap(SessionHandle, MapName, &MapHandle);
	CU_ASSERT(status==PREFS_API_STATUS_OK);
		
	status = PREFS_API_Session_CommitPermanent(SessionHandle);
	CU_ASSERT(status==PREFS_API_STATUS_OK);


	status = PREFS_API_Map_SetByteArray(MapHandle, BLKeyName, (uint8_t *)&PrefsBlacktable, sizeof(BLACKLIST_TABLE_STUB));
	CU_ASSERT(status==PREFS_API_STATUS_OK);

	status = PREFS_API_Map_SetUint32(MapHandle, BLLenKeyName, sizeof(BLACKLIST_TABLE_STUB));
	CU_ASSERT(status==PREFS_API_STATUS_OK);
	
	status = PREFS_API_Session_CommitPermanent(SessionHandle);
	CU_ASSERT(status==PREFS_API_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void ContextErrors(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	int i;
	ATM_COMMON_HANDLE context_handle_array[NUM_OF_CONTEXTS+1U];
	ATM_COMMON_CONTEXT_INFO context_info;
	CAMPMAN_CAMPAIGN_LIMITATIONS limitations;
	bool is_allowed;
	
	context_info.context_type = E_ATM_COMMON_CONTEXT_TYPE_LOCAL;
	
	for (i=0; i<NUM_OF_CONTEXTS; i++)
	{
		status = DPG_CONTEXT_Create(&context_handle_array[i], &context_info);
		CU_ASSERT(status==DPG_STATUS_OK);
	}
	/*exceed max num of contexts*/
	status = DPG_CONTEXT_Create(&context_handle_array[NUM_OF_CONTEXTS], &context_info);
	CU_ASSERT(status==DPG_STATUS_ERROR);
	
	/*destroy a non existing handle*/
	status = DPG_CONTEXT_Destroy(INVALID_HANDLE_VALUE);
	CU_ASSERT(status==DPG_STATUS_OK);
	
	/*change type of a non existing handle*/
	status = DPG_CONTEXT_ChangeType(INVALID_HANDLE_VALUE, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
	
	/*change to non existing type and check limitations*/
	DPG_CONTEXT_ChangeType(context_handle_array[0], 10U);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
		
	status = DPG_CONTEXT_CheckLimitations(context_handle_array[0], 123U, &limitations, &is_allowed);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);								
	
	/*non existing handle*/
	status = DPG_CONTEXT_BeginTransaction(INVALID_HANDLE_VALUE);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);

	/*false for a branch*/
	status = DPG_CONTEXT_EndTransaction(INVALID_HANDLE_VALUE, false);
	CU_ASSERT(status==DPG_STATUS_OK);
	
	/*non existing handle*/
	status = DPG_CONTEXT_EndTransaction(INVALID_HANDLE_VALUE, true);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
	
	/*non existing handle*/
	status = DPG_CONTEXT_CheckLimitations(INVALID_HANDLE_VALUE, 123U, &limitations, &is_allowed);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
	
	/*non existing handle*/
	status = DPG_CONTEXT_AddLimitations(INVALID_HANDLE_VALUE, 123U, &limitations);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
	
	/*destroy contexts*/
	for (i=0; i<NUM_OF_CONTEXTS; i++)
	{
		status = DPG_CONTEXT_Destroy(context_handle_array[i]);
		CU_ASSERT(status==DPG_STATUS_OK);
	}
}
/*---------------------------------------------------------------------------*/
static void ClashGroupsErrors(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_COMMON_HANDLE clash_groups_handle_array[MAX_CLASH_GROUPS_OBJECTS+1U];
	int i;
	bool is_clashed;
		
	for (i=0; i<MAX_CLASH_GROUPS_OBJECTS; i++)
	{
		status = DPG_CLASH_GROUPS_CreateGroups(&clash_groups_handle_array[i], 123U);
		CU_ASSERT(status==DPG_STATUS_OK);
	}
	
	/*exceed max num of clash groups*/
	status = DPG_CLASH_GROUPS_CreateGroups(&clash_groups_handle_array[MAX_CLASH_GROUPS_OBJECTS], 123U);
	CU_ASSERT(status==DPG_STATUS_ERROR);
	
	/*destroy a non existing handle*/
	status = DPG_CLASH_GROUPS_DestroyGroups(INVALID_HANDLE_VALUE);
	CU_ASSERT(status==DPG_STATUS_OK);
	
	/*non existing handle*/
	status = DPG_CLASH_GROUPS_BeginTransaction(INVALID_HANDLE_VALUE);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);

	/*false for a branch*/
	status = DPG_CLASH_GROUPS_EndTransaction(INVALID_HANDLE_VALUE, false);
	CU_ASSERT(status==DPG_STATUS_OK);
	
	/*non existing handle*/
	status = DPG_CLASH_GROUPS_EndTransaction(INVALID_HANDLE_VALUE, true);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
	
	/*descriptor length 0, no error*/
	status = DPG_CLASH_GROUPS_AddClashDescriptor(INVALID_HANDLE_VALUE, 123U, 0, ClashDescriptor);
	CU_ASSERT(status==DPG_STATUS_OK);
	
	/*non existing handle*/
	status = DPG_CLASH_GROUPS_AddClashDescriptor(INVALID_HANDLE_VALUE, 123U, sizeof(ClashDescriptor), ClashDescriptor);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);

	/*invalid clash group descriptor*/
	status = DPG_CLASH_GROUPS_AddClashDescriptor(clash_groups_handle_array[i], 123U, 
										sizeof(ClashDescriptorInvalid), 
										ClashDescriptorInvalid);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);

	/*descriptor length 0, no error*/
	status = DPG_CLASH_GROUPS_TestClashDescriptor(INVALID_HANDLE_VALUE,123U, 0, ClashDescriptor, &is_clashed);
	CU_ASSERT(status==DPG_STATUS_OK);
	
	/*non existing handle*/
	status = DPG_CLASH_GROUPS_TestClashDescriptor(INVALID_HANDLE_VALUE, 123U, sizeof(ClashDescriptor), ClashDescriptor, &is_clashed);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
	
	status = DPG_CLASH_GROUPS_TestClashDescriptor(INVALID_HANDLE_VALUE, 123U, 
												  sizeof(ClashDescriptorInvalid), 
												  ClashDescriptorInvalid, 
												  &is_clashed);
	CU_ASSERT(status==DPG_STATUS_INVALID_PARAMS);
	
	for (i=0; i<MAX_CLASH_GROUPS_OBJECTS; i++)
	{
		status = DPG_CLASH_GROUPS_DestroyGroups(clash_groups_handle_array[i]);
		CU_ASSERT(status==DPG_STATUS_OK);
	}
}
/*---------------------------------------------------------------------------*/
static void ParserErrors(void)
{
	uint32_t ret_val;
	DPG_PARSER_CAMP_INFO camp_info;
	
	ret_val = DPG_PARSER_ParseCampDescriptor(NULL, &camp_info);
	
}
