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

#ifndef ATM_TEST_UTILS_DEFINITION_H_
#define ATM_TEST_UTILS_DEFINITION_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "atm_test_input_tpm.h"
#include "atm_test_input_pam.h"
#include "atm_test_input_ca_data.h"
#include "atm_test_input_manifest.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Attribute definition tables schema */
/* data_source, data_type, attribute_id, verifier_id, start_location, length,  default_number */
static ATM_TEST_INPUT_ADT_RECORD ADT_DEF_RecordList[] = {
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   1, ATM_TEST_INPUT_CA_REGION_BITS, 16, 8, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,   2, ATM_TEST_INPUT_CA_REGION_BITS, 24, 1, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_INT_8,	  3, ATM_TEST_INPUT_CA_REGION_BITS, 25, 7, 0},
	{ATM_TEST_INPUT_DATA_SOURCE_CA, ATM_TEST_INPUT_DATA_TYPE_ILLEGAL, 0, ATM_TEST_INPUT_CA_REGION_BITS,  0, 0, 0} /* Last Row */
};

/* Target profiles tables schema */
/* a - attribute, b - bool, c - uint8_t(char), s - uint16_t(short), l - uint32_t(long) */
static ATM_TEST_INPUT_TPT_RECORD TPT_DEF_RecordList[] = {
	{  1, "a1 c0 ="},
	{  2, "a2 b0 ="},
	{  3, "a3 c0 ="},
	{  4, "a1 c5 ="},
	{  5, "a2 b1 ="},
	{  6, "a3 c1 ="},
	{  10, "b1"},
	{  11, "b0"},
	{ ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID, ""}		/* Last Row */
};

/* Profile attribute message schema */ /* TBD - add to ADT*/
static ATM_TEST_INPUT_PAM_RECORD PAM_DEF_Pam[] = {
	{100, 0x1},							/* A100 = 1 */
	{101, 0x1},							/* A101 = 1 */
	{102, 0x7},							/* A102 = 7 */
	{ATM_TEST_INPUT_PAM_ILLIGAL_ID, 0}	/* Last Row */
};

/* CA DATA */
static ATM_TEST_INPUT_CA_DATA_SERVICE_IDS_RECORD	CA_DATA_SERVICE_IDS_DEF_data[] = {
	{1000, ATM_TEST_INPUT_CA_DATA_PATTERN_ID_1},
	{0, ATM_TEST_INPUT_CA_DATA_PATTERN_ILLEGAL}
};

static ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD	CA_DATA_REGION_BITS_DEF_data[] = {
/* start_location,	length, val*/
	{16,			8,		5},
	{24,			1,		1},
	{25,			7,		1},
	{0,				0,		0}
};	

static ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD	CA_DATA_REGION_BITS_DEF_data2[] = {
/* start_location,	length, val*/
	{16,			8,		9},
	{24,			1,		9},
	{25,			7,		9},
	{0,				0,		0}
};


/* Manifest schema */
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING, 1},		/* campaign #3 with good encoding */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3, 9},						/* campaign #3 appears 9 times */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns2[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING, 1},		/* campaign #3 with good encoding */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3,49},						/* campaign #3 appears 49 times */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns3[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING, 1},		/* campaign #3 with good encoding */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3,99},						/* campaign #3 appears 99 times */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns4[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING, 1},		/* campaign #3 with good encoding */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3,199},					/* campaign #3 appears 199 times */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns5[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1, 1},						/* campaign #1 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns6[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1, 10},					/* campaign #1 appears 10 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns7[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_4, 1},						/* campaign #4 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns8[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING, 3},		/* campaign #3 with good encoding appears 3 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns9[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3, 1},						/* campaign #3 */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING, 1},		/* campaign #3 with good encoding */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns10[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_LIMITATIONS, 1},		    /* campaign #3 with good encoding and limitations */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns11[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_SYNTAX_ERR, 1},			/* campaign #1 syntax err appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns12[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 1},		/* campaign #5 Live Campaign, no constraints descriptor*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1, 1},						/* campaign #1 appears once*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns13[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING, 1},		/* campaign #3 with good encoding */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3,499},					/* campaign #3 appears 499 times */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns14[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN, 10},		/* campaign #5 Live Campaign, no constraints descriptor*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};

static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns15[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_PROMO, 1},		        /* campaign #1 with promo descriptor */
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns16[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_ROUND_ROBIN_COPY_ROTATION, 1},    /* campaign #3  appears 1 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					         /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns17[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_CAPPED_COPY_ROTATION, 1}, /* campaign #3  appears 1 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					/* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns18[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_3_DATE_TIME_COPY_ROTATION, 1}, /* campaign #3  appears 1 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					    /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns19[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_CAMPAIGN, 1}, /* campaign #1  appears 1 times*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN, 1}, /* campaign #1  appears 1 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					    /* Last Row */
};
static ATM_TEST_INPUT_MANIFEST_RECORD MANIFEST_DEF_campaigns20[] = {
	{ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_CAMPAIGN, 1}, /* campaign #1  appears 1 times*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN, 1}, /* campaign #3  appears 1 times*/
    {ATM_TEST_INPUT_CAMPAIGN_NUM_1_CHILD_CAMPAIGN, 1}, /* campaign #1  appears 1 times*/
	{ATM_TEST_INPUT_CAMPAIGN_NUM_END, 0}					    /* Last Row */
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /* ATM_TEST_UTILS_DEFINITION_H_ */
