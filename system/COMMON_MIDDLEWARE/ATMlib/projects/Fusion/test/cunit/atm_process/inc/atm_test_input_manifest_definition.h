/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#ifndef ATM_TEST_INPUT_MANIFEST_DEFINITION_H_
#define ATM_TEST_INPUT_MANIFEST_DEFINITION_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "atm_test_input_manifest.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns1[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1, 1},						/* campaign #1 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns1_Promo[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_PROMO, 1},			    /* campaign #1 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns2[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1, 10},					/* campaign #1 appears 10 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns3[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_4, 1},						/* campaign #4 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns4[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3, 501},					/* campaign #4 appears 501 times for instances overflow (more than 1500 assets)*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1, 1},						/* campaign #1 should still be processed but not booked */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 1},		/* Live-Campaign 5 should still be processed and booked */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns5[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_6  , NUM_CAMPS_FOR_TEST_INPUT_CAMPAIGN_NUM_6}, /* Create a manifest based on BaseCampaign_6 (which contains quota management) that contains 5 campaign instatnces. */
    {ATM_TEST_INPUT_CAMPAIGN_NUM_1, 1},                                         /* campaign #1 with no quota, should be processed */        
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END,                                      0U}  /* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns6[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_6, 501},					/* campaign #6 appears 501 times for instances overflow (more than 1500 assets)*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1, 1},						/* campaign #1 should still be processed and booked because one of its asset is already present in the DB */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 1},		/* Live-Campaign 5 should still be processed and booked */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns7[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 4},	    /* LIVE campaign appears 4 times with quota*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
    
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns1_RoundRobinCopyRotation[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_ROUND_ROBIN_COPY_ROTATION, 1},	/* campaign #1 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					        /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns1_CappedCopyRotation[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_CAPPED_COPY_ROTATION, 1},  /* campaign #1 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					  /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns1_DateTimeCopyRotation[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_DATETIME_COPY_ROTATION, 1},	/* campaign #1 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					    /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns3_ParentChildCampaign[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_CAMPAIGN, 1},	    /* campaign #1 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN, 1},      /* campaign #3 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns_MultipleChildCampaign[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_CAMPAIGN, 1},	    /* campaign #1 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_1_CHILD_CAMPAIGN, 2},      /* campaign #1 appears twice*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns3_ParentChildCampaignWithQuota[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 3},	               /* campaign #5 appears thrice*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_CAMPAIGN, 1},                /* campaign #1 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN_WITH_QUOTA, 1},      /* campaign #3 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					           /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns3_ParentWithNoQuotaChildCampaignWithQuota[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 3},	               /* campaign #5 appears thrice*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_NOQUOTA_CAMPAIGN, 1},                /* campaign #1 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN_WITH_QUOTA, 1},      /* campaign #3 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					           /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns3_MultipleModule[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_3_MULTIPLE_MODULE, 5}, /* campaign #3 appears five times*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}                /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns3_WithQuota[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 1},	              /* campaign #5 appears once*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}                              /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEFINITION_campaigns3_MultipleModuleWithQuota[] = {
    {ATM_TEST_INPUT_CAMPAIGN_NUM_3_MULTIPLE_MODULE_WITH_QUOTA, 5}, /* campaign #3 appears five times*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}                              /* Last Row */
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#endif /* ATM_TEST_INPUT_MANIFEST_DEFINITION_H_ */
