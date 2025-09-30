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

/* project include files */
#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_test_utils.h"
#include "atm_test_input_manifest.h"
#include "atm_performance_utils.h"
#include "atmlib_mpl_cat.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_camp.h"
#include "tbl_instances.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID
#define ID_START_IN_CAMPAIGN 0
#define SIZE_FIRST_BYTE 1
#define SIZE_SECOND_BYTE 2
#define NUM_OF_CAMPAIGNS 16
#define FIRST_TEST_PAYLOAD 10
#define LAST_TEST_PAYLOAD 200

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static FILE * PerformanceResults;

static uint8_t campaign_rules_prefix[] =
{
	0x02, 						/* data format (campaign rules)*/
	0xF0,0x55,					/*reserved (1111) + data length (85)*/
    0x00, 						/*version*/
	0x3B, 0x9C, 0xF8, 0x9D, 	/*availId*/
	0x1F, 						/*syntaxVersion + reserved (1111)*/
	0x01, 						/*numSpots*/
	/*Spot I*/
	0x00, 0x1E, 			/*durationSeconds*/
	0x00, 					/*durationFrames*/
	0x0F, 					/*framesPerSecond (3 bits) + excludeLiveCampaign(1 bit) + orderedListEvaluationMode(1 bit) + reserved(3 bits)*/
	0x01, 						/*numSubstitutionOptions*/
	0x01, 						/*numAdsInSpot*/
	0x01						/*numCampaignIds*/
};

static uint8_t campagin_rules_info[] =
{
	0x00, 0x00, 0x00, 0x01, 	/*ndsCampaignId*/
	0x7f, 						/*1st bit: contentIdFlag,(0) bit 2-8: reserved (1111111)*/
	0xf0, 0x00
};

static uint8_t campaign_rules_suffix[] =
{
	0xf0, 0x00, 				/* reserved + sub_descriptor_loop_length */
	0xf0, 0x00, 				/* reserved + spot_descriptor_loop_length */
	0xf0, 0x00,					/*reserved (4 bits) + mainDescriptorLoopLength(12 bits)*/
	/* stream encoding descriptor */
	0x01,						/* data format */
	0xF0,0x06,					/* data length */
	0x01,						/* descriptor tag */
	0x04,						/* descriptor length */
	0x08,0xFF,0x23,0xFE			/* encoding profile */
};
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
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void FillCampaignDB(DB_SETUP db_setup)
{
	switch(db_setup)
	{
		case DB_SETUP_10_cmp_3_inst:
			ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_1,false);
			ATM_TEST_Time_Delay(3, 0);
			break;
		case DB_SETUP_50_cmp_3_inst:
			ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_2,false);
			ATM_TEST_Time_Delay(5, 0);
			break;
		case DB_SETUP_100_cmp_3_inst:
			ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_3,false);
			ATM_TEST_Time_Delay(15, 0);
			break;
		case DB_SETUP_200_cmp_3_inst:
			ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_4,false);
			ATM_TEST_Time_Delay(25, 0);
			break;
		case DB_SETUP_500_cmp_3_inst:
			ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_12,false);
			ATM_TEST_Time_Delay(90, 0);
			break;

		}
}

/*===========================================================================*/
void CreateRulesPayload(uint8_t * rules_payload, uint32_t * rules_size, uint8_t matching_cmp_location)
{
	int i,size;
	uint8_t *pos;
	uint32_t id;

	*rules_size = 0;

	/* copy prefix of rule payload */
	pos = &(rules_payload[*rules_size]);
	memcpy(pos, campaign_rules_prefix, sizeof(campaign_rules_prefix));
	*rules_size += sizeof(campaign_rules_prefix);

	/* update number of options and size according to number of campaigns:
	 * (prefix-3 leading bytes) + (campaign)*matching_cmp_location + 6(suffix) */
	size = (sizeof(campaign_rules_prefix)-3)+(sizeof(campagin_rules_info)*matching_cmp_location)+6;
	rules_payload[SIZE_FIRST_BYTE] = (char)(0xF0 +((size>>8)&0x0F));
	rules_payload[SIZE_SECOND_BYTE] = (char)(size & 0xFF);
	rules_payload[NUM_OF_CAMPAIGNS] = matching_cmp_location;

	/* add the given amount of campaigns */
	for(i=0; i<matching_cmp_location; i++)
	{
		if(i<matching_cmp_location-1)
		{
			id = ATM_TEST_INPUT_MANIFEST_BASE_ID+1+(i%10);
		}
		else /* last campaign is the matching one (first one) */
		{
			id = ATM_TEST_INPUT_MANIFEST_BASE_ID;
		}

		pos = &(rules_payload[*rules_size]);
		memcpy(pos, campagin_rules_info, sizeof(campagin_rules_info));
		/* update campaign ID */
		rules_payload[(*rules_size)+ID_START_IN_CAMPAIGN] = (uint8_t)((id>>24)&0xFF);
		rules_payload[(*rules_size)+ID_START_IN_CAMPAIGN+1] = (uint8_t)((id>>16)&0xFF);
		rules_payload[(*rules_size)+ID_START_IN_CAMPAIGN+2] = (uint8_t)((id>>8)&0xFF);
		rules_payload[(*rules_size)+ID_START_IN_CAMPAIGN+3] = (uint8_t)(id&0xFF);
		*rules_size += sizeof(campagin_rules_info);
	}

	/* add suffix: final 2 bytes of campaigns + stream encoding descriptor */
	pos = &(rules_payload[*rules_size]);
	memcpy(pos, campaign_rules_suffix, sizeof(campaign_rules_suffix));
	*rules_size += sizeof(campaign_rules_suffix);
}

/*===========================================================================*/
void SaveTestResults(int num_cmps_in_db, int matching_cmp_location_in_payload, uint32_t time_in_ms)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SaveTestResults)
	size_t size = 0;
	if(matching_cmp_location_in_payload==FIRST_TEST_PAYLOAD)
	{
		size = fwrite("<tr><th>DB filled with ",1,23,PerformanceResults);
		size += fprintf(PerformanceResults,"%d",num_cmps_in_db);
		size += fwrite(" Campaigns</th>",1,15,PerformanceResults);
	}
	size += fwrite("<td>",1,4,PerformanceResults);
	size += fprintf(PerformanceResults,"%d",time_in_ms);
	size += fwrite("</td>",1,5,PerformanceResults);
	if(matching_cmp_location_in_payload==LAST_TEST_PAYLOAD)
	{
		size += fwrite("</tr>",1,5,PerformanceResults);
	}
	ATM_TEST_LOG_REPORT_1("SaveTestResults: written: %d",size);
}

/*===========================================================================*/
void OpenResultsFile(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CloseResultsFile)
	size_t size = 0;
	PerformanceResults = fopen("PerformanceResults.html","wb");
	if(PerformanceResults==NULL)
	{
		ATM_TEST_LOG_ERROR_0("OpenResultsFile: could not open file");
	}
	size = fwrite("<!DOCTYPE HTML PUBLIC '-//W3C//DTD HTML 4.01 Transitional//EN''http://www.w3.org/TR/html4/loose.dtd'>"
			"<html>"
			"<head>"
			"<title>ATM Performance Test</title>"
			"<style type='text/css'>"
			"body{font:20px arial,sans-serif;}"
			"th{background-color:#6699FF;}"
			"td{background-color:#99CCFF;}"
			"table{margin-left:auto;margin-right:auto;width:80%;}"
			"p{font-size:16px;font-style:italic;margin-left:auto;margin-right:auto;width:40%;}"
			"</style>"
			"</head>"
			"<body>"
			"<table border='1'>"
			"<tr>"
			"<th></th>"
			"<th>10 Rules in Payload</th>"
			"<th>50 Rules in Payload</th>"
			"<th>100 Rules in Payload</th>"
			"<th>150 Rules in Payload</th>"
			"</tr>",1,566,PerformanceResults);
	ATM_TEST_LOG_REPORT_1("SaveTestResults: written: %d",size);
}

/*===========================================================================*/
void CloseResultsFile(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CloseResultsFile)
	size_t size = 0;
	int res;
	size = fwrite("</table>"
			"<p>Time it took to perform rule evaluation in milliseconds</p>"
			"</body>"
			"</html>",1,84,PerformanceResults);
	res = fclose(PerformanceResults);
	if(res!=0)
	{
		ATM_TEST_LOG_ERROR_0("CloseResultsFile: could not close file");
	}
}


