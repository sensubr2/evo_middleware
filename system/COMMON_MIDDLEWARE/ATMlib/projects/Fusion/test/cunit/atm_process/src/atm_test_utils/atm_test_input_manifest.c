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

#include "systemconfig.h"
/* project include files */
#include "atm_internal.h"
#include "carman_common.h"
#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_test_input_manifest.h"
#include "mhc_stub.h"
#include "pcat_cat.h"
#include "atm_test_input_pcat.h"
#include "atm_test_input_manifest_definition.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_MANIFEST_PAYLOAD      80000U
#define MANIFEST_SIZE_POS             0U
#define CAMPAIGN_ID_START_POS         4U
#define INSTANCE_ID_START_POS        20U/* The position of 1st instance_id in BaseCampaign_1/2/3 manifest payload */
#define AD_ID_START_POS              43U/* The position of 1st ad_id in BaseCampaign_1/2/3 manifest payload */
#define INSTANCE2_ID_START_POS       47U/* The position of 2nd instance_id in BaseCampaign_3 manifest payload */
#define AD2_ID_START_POS             70U/* The position of 2nd ad_id in BaseCampaign_3 manifest payload */
#define INSTANCE3_ID_START_POS       74U/* The position of 3rd instance_id in BaseCampaign_3 manifest payload */
#define AD3_ID_START_POS             97U/* The position of 3rd ad_id in BaseCampaign_3 manifest payload */
#define INSTANCE4_ID_START_POS		101U/* The position of 4th instance_id in BaseCampaign_4 manifest payload */
#define AD4_ID_START_POS			124U/* The position of 4th ad_id in BaseCampaign_4 manifest payload */
#define DAILY_CAP_POS				115U/* The position of daily cap in BaseCampaign_3_Limitations payload */ 
#define MAX_CAP_POS					117U/* The position of max cap in BaseCampaign_3_Limitations payload */ 
#define SPACING_POS					119U/* The position of spacing in BaseCampaign_3_Limitations payload */ 
#define START_TIME_POS               13U/* The position of start time in BaseCampaign_3_Limitations payload */ 
#define END_TIME_POS                 18U/* The position of end time in BaseCampaign_3_Limitations payload */
#define QMT_QUOTA_ID_POS            155U/* The position of the quota id in the quota management table. */

#define PROMO_ID_START_POS          66U/* Position of the promo id in BaseCampaign_1_Promo */
#define END_TIME_SIZE 5U

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static uint8_t  ManifestPayload[MAX_MANIFEST_PAYLOAD];
static uint32_t ManifestSize = 0;
static uint32_t ModuleVersion = 1;

static int ManifestStartIndex = 0;
static int ManifestEndIndex = 0;

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_1[] = {
		0x10, 0x3E, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x01, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x0D, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_2[] = {
		0x10, 0x59, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x02, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x0D, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00 /* timePeriodInDays */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3[] = {
		0x10, 0x74, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x03, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x0D, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00 /* timePeriodInDays */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_goodEncoding[] = {
		0x10, 0x74, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x03, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x0D, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00 /* timePeriodInDays */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_Limitations[] = {
		0x10, 0x78, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x03, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x11, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
        0x13, /* operator signaling descriptor */
        0x02, /* descriptor length */
        0xC0,
        0x00
};

static uint8_t BaseCampaign_4[] ={
		0x10, 0x97, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x1E, 0x7B, 0x65, 0xBD, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /* start time - 1/1/1990 */
		0xE5, 0xE1, 0x01, 0x01, 0x01, /* end time - 1/1/2020 */
		0x04, /* num of content instances */
		0x16, 0x7F, 0x99, 0x15, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0x04, 0x02, 0x20, /* encodingProfile */
		0x00, 0x00, 0x00, 0x23, /* duration seconds */
		0x14, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x04, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x39, 0xA0, 0x66, 0xF3, /* contentId */
		0x01, 0xD4, 0x40, 0x70, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0x03, 0x01, 0xA4, /* encodingProfile */
		0x00, 0x00, 0x00, 0x1E, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x04, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x39, 0xA0, 0x66, 0xF3, /* contentId */
		0x01, 0xD4, 0x40, 0x71, /* UPID */
		0xF0, 0x15,  /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0x04, 0x02, 0x20, /* encodingProfile */
		0x00, 0x00, 0x00, 0x23, /* duration seconds */
		0x14, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x04, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x39, 0xA0, 0x66, 0xF4, /* contentId */
		0x01, 0xD4, 0x40, 0x73, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0x03, 0x01, 0xA4, /* encodingProfile */
		0x00, 0x00, 0x00, 0x1E, /* duration seconds */
		0x19, /* duration frames */
		0x5F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x04, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x39, 0xA0, 0x66, 0xF4, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x15, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x01, /* targetProfileId */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x02, /* targetProfileId */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x04, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00 /* timePeriodInDays */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_1_Syntax_Error[] = {
		0x00, 0x3E, /* syntaxVersion ERROR + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x01, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x0D, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00 /* timePeriodInDays */

};


/* Campaign: Version = 0, Application Id = 1, Collection ID  = 1234567890,  */
/* Extension Class Id  = 1, num_of_content_instances = 0 */
/* Rules: 1 (bool)*/
/* Testing Live Campaign Type - No playoutConstraintDescriptor (Default Limitations) */
static uint8_t BaseCampaign_5_LiveCampaign[] = {
		0x10, 0x1D,                     /* syntaxVersion + length (4,12) */
		0x00,                           /* version */
		0x01,                           /* application ID */
		0x49, 0x96, 0x02, 0xD2,         /* collection ID */
		0x01,                           /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01,   /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01,   /*end time - 1/1/2020*/
		0x00,                           /* num of content instances */
		0xF0, 0x00,                     /* reserved + main_descriptor_Length (4,12) */
		0x20, 0x0D,                     /* campaignType + campaign_descriptor_Length (4,12) */
		0x05,                           /* descriptor_tag  = targetProfileDescriptor */
		0x02,                           /* descriptor_length */
		0x00, 0x0A,                     /* targetProfileId */
        0x15,                           /* descriptor_tag  = quotaDescriptor */
        0x01,                           /* descriptor_length */
        0x01,                           /* quotaId pos=155*/		
};

/* Based on 4. */
static uint8_t BaseCampaign_6[] ={
    0x10, 0x9A,                  /* syntaxVersion + length (4,12) */
    0x00,                        /* version */
    0x01,                        /* application ID */
    0x1E, 0x7B, 0x65, 0xBD,      /* collection ID */
    0x01,                        /* extension class ID */
    0xBB, 0x14, 0x14, 0x01, 0x01,/* start time - 1/1/1990 */
    0xE5, 0xE1, 0x01, 0x01, 0x01,/* end time - 1/1/2020 */
    0x04,                        /* num of content instances (assests), a, b, c, & d*/

    0x16, 0x7F, 0x99, 0x15,          /* UPID, or asset id (a) */
    0xF0, 0x15,                      /* reserved + content_descriptor_length (4,12) */
    0x01,                            /* avContentInstance */
    0x0A,                            /* descriptor_length */
    0x00, 0x04, 0x02, 0x20,              /* encodingProfile */
    0x00, 0x00, 0x00, 0x23,              /* duration seconds */
    0x14,                                /* duration frames */
    0x3F,                                /* frame rate + reserved (3,5) */
    0x08,                                /* Content Identifier Descriptor */
    0x07,                                /* descriptor_length */
    0xF1,                                /* reserved + numberOfIdentifiers (4,4) */
    0x04,                                    /* idLength */
    0x0F,                                    /* identifierType + reserved (4,4) */
    0x39, 0xA0, 0x66, 0xF3,                  /* contentId */

    0x01, 0xD4, 0x40, 0x70,          /* UPID, or asset id (b) */
    0xF0, 0x15,                      /* reserved + content_descriptor_length (4,12) */
    0x01,                            /* avContentInstance */
    0x0A,                            /* descriptor_length */
    0x00, 0x03, 0x01, 0xA4,              /* encodingProfile */
    0x00, 0x00, 0x00, 0x1E,              /* duration seconds */
    0x19,                                /* duration frames */
    0x3F,                                /* frame rate + reserved (3,5) */
    0x08,                                /* Content Identifier Descriptor */
    0x07,                                /* descriptor_length */
    0xF1,                                /* reserved + numberOfIdentifiers (4,4) */
    0x04,                                    /* idLength */
    0x0F,                                    /* identifierType + reserved (4,4) */
    0x39, 0xA0, 0x66, 0xF3,                  /* contentId */

    0x01, 0xD4, 0x40, 0x71,          /* UPID, or asset id (c) */
    0xF0, 0x15,                      /* reserved + content_descriptor_length (4,12) */
    0x01,                            /* avContentInstance */
    0x0A,                            /* descriptor_length */
    0x00, 0x04, 0x02, 0x20,              /* encodingProfile */
    0x00, 0x00, 0x00, 0x23,              /* duration seconds */
    0x14,                                /* duration frames */
    0x3F,                                /* frame rate + reserved (3,5) */
    0x08,                                /* Content Identifier Descriptor */
    0x07,                                /* descriptor_length */
    0xF1,                                /* reserved + numberOfIdentifiers (4,4) */
    0x04,                                    /* idLength */
    0x0F,                                    /* identifierType + reserved (4,4) */
    0x39, 0xA0, 0x66, 0xF4,                  /* contentId */

    0x01, 0xD4, 0x40, 0x73,          /* UPID, or asset id (d) */
    0xF0, 0x15,                      /* reserved + content_descriptor_length (4,12) */
    0x01,                            /* avContentInstance */
    0x0A,                            /* descriptor_length */
    0x00, 0x03, 0x01, 0xA4,              /* encodingProfile */
    0x00, 0x00, 0x00, 0x1E,              /* duration seconds */
    0x19,                                /* duration frames */
    0x5F,                                /* frame rate + reserved (3,5) */
    0x08,                                /* Content Identifier Descriptor */
    0x07,                                /* descriptor_length */
    0xF1,                                /* reserved + numberOfIdentifiers (4,4) */
    0x04,                                    /* idLength */
    0x0F,                                    /* identifierType + reserved (4,4) */
    0x39, 0xA0, 0x66, 0xF4,                  /* contentId pos=124*/

    0xF0, 0x00,                  /* reserved + main_descriptor_Length (4,12) */
                                    /* Currently empty. */

                                 /* If "extension class ID" == 1 the following exists. */
        0x10, 0x18,                  /* campaignType + campaign_descriptor_Length (4,12) */
            0x05,                        /* descriptor_tag  = targetProfileDescriptor */
            0x02,                        /* descriptor_length */
            0x00, 0x0A,                  /* targetProfileId */
            
            0x05,                        /* descriptor_tag  = targetProfileDescriptor */
            0x02,                        /* descriptor_length */
            0x00, 0x0A,                  /* targetProfileId */
            
            0x05,                        /* descriptor_tag  = targetProfileDescriptor */
            0x02,                        /* descriptor_length */
            0x00, 0x0A,                  /* targetProfileId */
            
            0x0A,                        /* descriptor_tag = playoutConstraintDescriptor */
            0x07,                        /* descriptor_length */
            0x00, 0x00,                  /* maxImpressionsInTimePeriod */
            0x00, 0x00,                  /* maxImpressions */
            0x00, 0x00,                  /* separation */
            0x00,                        /* timePeriodInDays */

            0x15,                        /* descriptor_tag  = quotaDescriptor */
            0x01,                        /* descriptor_length */
            0x01,                        /* quotaId pos=155*/
};

/* PROMOS */
/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_1_Promo[] = {
		0x10, 0x42, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x01, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x01, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x04, 0xD2, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x11, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
		0x14, /* descriptor tag = promo descriptor */
        0x02, /* descriptor_length */
        0x01, 0x03 /* Promo Id */
};
/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 2
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_1_RoundRobinCopyRotation[] = {
		0x10, 0x47, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x02, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x01, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x03, 0xE8, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x16, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x07, /* descriptor_length */
        0x00, /* Rotation Method */
        0x01, /* Ad Order */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
};
/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 2
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_1_CappedCopyRotation[] = {
		0x10, 0x49, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x02, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x01, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x03, 0xE8, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x18, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x09, /* descriptor_length */
        0x01, /* Rotation Method */
        0x01, /* Ad Order */
        0x00, 0x02,/* Number of Impressions */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
};
/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 2
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_1_DateTimeCopyRotation[] = {
		0x10, 0x4F, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x02, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x01, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x03, 0xE8, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x1E, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x0F, /* descriptor_length */
        0x02, /* Rotation Method */
        0xBB, 0x14, 0x14, 0x01, 0x01, /*Start date time*/
        0xE5, 0xE1, 0x01, 0x01, 0x01, /*End date time */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_RoundRobinCopyRotation[] = {
		0x10, 0x93, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x02, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x03, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x03, 0xE8, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x0B, 0xB8, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x17, 0x70, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x2C, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
        0x13, /* operator signaling descriptor */
        0x02, /* descriptor length */
        0xC0,
        0x00,
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x07, /* descriptor_length */
        0x00, /* Rotation Method */
        0x01, /* Ad Order */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x07, /* descriptor_length */
        0x00, /* Rotation Method */
        0x02, /* Ad Order */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x0B, 0xB8, /* contentId */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x07, /* descriptor_length */
        0x00, /* Rotation Method */
        0x03, /* Ad Order */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x17, 0x70, /* contentId */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_CappedCopyRotation[] = {
		0x10, 0x99, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x02, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x03, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x03, 0xE8, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x0B, 0xB8, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x17, 0x70, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x32, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
        0x13, /* operator signaling descriptor */
        0x02, /* descriptor length */
        0xC0,
        0x00,
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x09, /* descriptor_length */
        0x01, /* Rotation Method */
        0x01, /* Ad Order */
        0x00, 0x01, /* Number of Impressions */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x09, /* descriptor_length */
        0x01, /* Rotation Method */
        0x02, /* Ad Order */
        0x00, 0x01, /* Number of Impressions */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x0B, 0xB8, /* contentId */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x09, /* descriptor_length */
        0x01, /* Rotation Method */
        0xFF, /* Ad Order */
        0x00, 0x01, /* Number of Impressions */
        0x00, /* EnforceAllCopy */
        0x00, 0x00, 0x17, 0x70, /* contentId */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_DateTimeCopyRotation[] = {
		0x10, 0xAB, /* syntaxVersion + length (4,12) */
		0x00, /* version */
		0x01, /* application ID */
		0x49, 0x96, 0x02, 0xD2, /* collection ID */
		0x02, /* extension class ID */
		0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
		0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
		0x03, /* num of content instances */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x03, 0xE8, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x0B, 0xB8, /* contentId */
		0x00, 0x00, 0x16, 0x2E, /* UPID */
		0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
		0x01, /* avContentInstance */
		0x0A, /* descriptor_length */
		0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
		0x00, 0x00, 0x75, 0x30, /* duration seconds */
		0x19, /* duration frames */
		0x3F, /* frame rate + reserved (3,5) */
		0x08, /* Content Identifier Descriptor */
		0x07, /* descriptor_length */
		0xF1, /* reserved + numberOfIdentifiers (4,4) */
		0x00, /* idLength */
		0x0F, /* identifierType + reserved (4,4) */
		0x00, 0x00, 0x17, 0x70, /* contentId */
		0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
		0x10, 0x44, /* campaignType + campaign_descriptor_Length (4,12) */
		0x05, /* descriptor_tag  = targetProfileDescriptor */
		0x02, /* descriptor_length */
		0x00, 0x0A, /* targetProfileId */
		0x0A, /* descriptor_tag = playoutConstraintDescriptor */
		0x07, /* descriptor_length */
		0x00, 0x00, /* maxImpressionsInTimePeriod */
		0x00, 0x00, /* maxImpressions */
		0x00, 0x00, /* separation */
		0x00, /* timePeriodInDays */
        0x13, /* operator signaling descriptor */
        0x02, /* descriptor length */
        0xC0,
        0x00,
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x0F, /* descriptor_length */
        0x02, /* Rotation Method */
        0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
        0x00, 0x00, 0x00, 0x00, 0x00, /*end time - Null*/
        0x00, 0x00, 0x03, 0xE8, /* contentId */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x0F, /* descriptor_length */
        0x02, /* Rotation Method */
        0xBB, 0x14, 0x15, 0x01, 0x01, /*start time - 1/1/1990*/
        0x00, 0x00, 0x00, 0x00, 0x00, /*end time - Null*/
        0x00, 0x00, 0x0B, 0xB8, /* contentId */
        0x07, /* descriptor_tag  = copyRotationDescriptor */        
        0x0F, /* descriptor_length */
        0x02, /* Rotation Method */
        0xBB, 0x14, 0x16, 0x01, 0x01, /*start time - 1/1/1990*/
        0x00, 0x00, 0x00, 0x00, 0x00, /*end time - Null*/
        0x00, 0x00, 0x17, 0x70, /* contentId */
};

/* Campaign: Version = 0, Application Id = 1, Collection ID  = 1234567890,  */
/* Extension Class Id  = 1, num_of_content_instances = 0 */
/* Rules: 1 (bool)*/
/* Testing Parent Campaign Type - No Target Profile Descriptor*/
static uint8_t BaseCampaign_5_ParentCampaign[] = {
    0x10, 0x34, /* syntaxVersion + length (4,12) */
    0x00, /* version */
    0x01, /* application ID */
    0x49, 0x96, 0x02, 0xD3, /* collection ID */
    0x02, /* extension class ID */
    0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
    0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
    0x01, /* num of content instances */
    0x00, 0x00, 0x00, 0x00, /* UPID */
    0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
    0x01, /* avContentInstance */
    0x0A, /* descriptor_length */
    0x00, 0x00, 0x00, 0x00, /* encodingProfile */
    0x00, 0x00, 0x00, 0x00, /* duration seconds */
    0x00, /* duration frames */
    0x00, /* frame rate + reserved (3,5) */
    0x08, /* Content Identifier Descriptor */
    0x07, /* descriptor_length */
    0xF1, /* reserved + numberOfIdentifiers (4,4) */
    0x00, /* idLength */
    0x0F, /* identifierType + reserved (4,4) */
    0x00, 0x00, 0x00, 0x00, /* contentId */
    0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
    0x70, 0x03, /* campaignType + campaign_descriptor_Length (4,12) */
    0x15,       /* descriptor_tag  = quotaDescriptor */
    0x01,       /* descriptor_length */
    0x01,      /* quotaId pos=155*/	
};
/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 2
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_1_ChildCampaign[] = {
        0x10, 0x44, /* syntaxVersion + length (4,12) */
        0x00, /* version */
        0x01, /* application ID */
        0x49, 0x96, 0x02, 0xD3, /* collection ID */
        0x02, /* extension class ID */
        0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
        0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
        0x01, /* num of content instances */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
        0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
        0x60, 0x13, /* campaignType + campaign_descriptor_Length (4,12) */
        0x05, /* descriptor_tag  = targetProfileDescriptor */
        0x02, /* descriptor_length */
        0x00, 0x0A, /* targetProfileId */
        0x0A, /* descriptor_tag = playoutConstraintDescriptor */
        0x07, /* descriptor_length */
        0x00, 0x00, /* maxImpressionsInTimePeriod */
        0x00, 0x00, /* maxImpressions */
        0x00, 0x00, /* separation */
        0x00, /* timePeriodInDays */
        0x16, /* descriptor_tag  = ParentCampaignDescriptor */
        0x04, /* descriptor_length */
        0x00, 0x00, 0x27, 0x10, /* Parent Campaign ID */
};
/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_ChildCampaign[] = {
        0x10, 0x7D, /* syntaxVersion + length (4,12) */
        0x00, /* version */
        0x01, /* application ID */
        0x49, 0x96, 0x02, 0xD2, /* collection ID */
        0x02, /* extension class ID */
        0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
        0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
        0x03, /* num of content instances */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x0B, 0xB8, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x17, 0x70, /* contentId */
        0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
        0x60, 0x16, /* campaignType + campaign_descriptor_Length (4,12) */
        0x05, /* descriptor_tag  = targetProfileDescriptor */
        0x02, /* descriptor_length */
        0x00, 0x0A, /* targetProfileId */
        0x0A, /* descriptor_tag = playoutConstraintDescriptor */
        0x07, /* descriptor_length */
        0x00, 0x00, /* maxImpressionsInTimePeriod */
        0x00, 0x00, /* maxImpressions */
        0x00, 0x00, /* separation */
        0x00, /* timePeriodInDays */
        0x16, /* descriptor_tag  = ParentCampaignDescriptor */
        0x04, /* descriptor_length */
        0x00, 0x00, 0x27, 0x10, /* Parent Campaign ID */
        0x15,       /* descriptor_tag  = quotaDescriptor */
        0x01,       /* descriptor_length */
        0x01,      /* quotaId pos=155*/
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_ChildCampaignWithQuota[] = {
        0x10, 0x7D, /* syntaxVersion + length (4,12) */
        0x00, /* version */
        0x01, /* application ID */
        0x49, 0x96, 0x02, 0xD2, /* collection ID */
        0x02, /* extension class ID */
        0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
        0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
        0x03, /* num of content instances */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x03, 0xE8, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x0B, 0xB8, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x17, 0x70, /* contentId */
        0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
        0x60, 0x16, /* campaignType + campaign_descriptor_Length (4,12) */
        0x05, /* descriptor_tag  = targetProfileDescriptor */
        0x02, /* descriptor_length */
        0x00, 0x0A, /* targetProfileId */
        0x0A, /* descriptor_tag = playoutConstraintDescriptor */
        0x07, /* descriptor_length */
        0x00, 0x00, /* maxImpressionsInTimePeriod */
        0x00, 0x00, /* maxImpressions */
        0x00, 0x00, /* separation */
        0x00, /* timePeriodInDays */
        0x16, /* descriptor_tag  = ParentCampaignDescriptor */
        0x04, /* descriptor_length */
        0x00, 0x00, 0x27, 0x13, /* Parent Campaign ID */
        0x15,       /* descriptor_tag  = quotaDescriptor */
        0x01,       /* descriptor_length */
        0x01,      /* quotaId pos=155*/
};

/* Campaign: Version = 0, Application Id = 1, Collection ID  = 1234567890,  */
/* Extension Class Id  = 1, num_of_content_instances = 0 */
/* Rules: 1 (bool) quotaid =0*/
/* Testing Parent Campaign Type - No Target Profile Descriptor*/
static uint8_t BaseCampaign_5_ParentNoQuotaCampaign[] = {
    0x10, 0x34, /* syntaxVersion + length (4,12) */
    0x00, /* version */
    0x01, /* application ID */
    0x49, 0x96, 0x02, 0xD3, /* collection ID */
    0x02, /* extension class ID */
    0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
    0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
    0x01, /* num of content instances */
    0x00, 0x00, 0x00, 0x00, /* UPID */
    0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
    0x01, /* avContentInstance */
    0x0A, /* descriptor_length */
    0x00, 0x00, 0x00, 0x00, /* encodingProfile */
    0x00, 0x00, 0x00, 0x00, /* duration seconds */
    0x00, /* duration frames */
    0x00, /* frame rate + reserved (3,5) */
    0x08, /* Content Identifier Descriptor */
    0x07, /* descriptor_length */
    0xF1, /* reserved + numberOfIdentifiers (4,4) */
    0x00, /* idLength */
    0x0F, /* identifierType + reserved (4,4) */
    0x00, 0x00, 0x00, 0x00, /* contentId */
    0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
    0x70, 0x03, /* campaignType + campaign_descriptor_Length (4,12) */
    0x15,       /* descriptor_tag  = quotaDescriptor */
    0x01,       /* descriptor_length */
    0x00,      /* quotaId pos=155*/	
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_MultipleModule[] = {
        0x10, 0x74, /* syntaxVersion + length (4,12) */
        0x00, /* version */
        0x01, /* application ID */
        0x49, 0x96, 0x02, 0xD2, /* collection ID */
        0x01, /* extension class ID */
        0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
        0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
        0x03, /* num of content instances */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x04, 0xD2, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x04, 0xD2, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x04, 0xD2, /* contentId */
        0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
        0x10, 0x0D, /* campaignType + campaign_descriptor_Length (4,12) */
        0x05, /* descriptor_tag  = targetProfileDescriptor */
        0x02, /* descriptor_length */
        0x00, 0x0A, /* targetProfileId */
        0x0A, /* descriptor_tag = playoutConstraintDescriptor */
        0x07, /* descriptor_length */
        0x00, 0x00, /* maxImpressionsInTimePeriod */
        0x00, 0x00, /* maxImpressions */
        0x00, 0x00, /* separation */
        0x00 /* timePeriodInDays */
};

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BaseCampaign_3_MultipleModuleWithQuota[] = {
        0x10, 0x77, /* syntaxVersion + length (4,12) */
        0x00, /* version */
        0x01, /* application ID */
        0x49, 0x96, 0x02, 0xD2, /* collection ID */
        0x01, /* extension class ID */
        0xBB, 0x14, 0x14, 0x01, 0x01, /*start time - 1/1/1990*/
        0xE5, 0xE1, 0x01, 0x01, 0x01, /*end time - 1/1/2020*/
        0x03, /* num of content instances */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x04, 0xD2, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x00, 0xB4, 0x40, 0x00, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x04, 0xD2, /* contentId */
        0x00, 0x00, 0x16, 0x2E, /* UPID */
        0xF0, 0x15, /* reserved + content_descriptor_length (4,12) */
        0x01, /* avContentInstance */
        0x0A, /* descriptor_length */
        0x08, 0xFF, 0x23, 0xFE, /* encodingProfile */
        0x00, 0x00, 0x75, 0x30, /* duration seconds */
        0x19, /* duration frames */
        0x3F, /* frame rate + reserved (3,5) */
        0x08, /* Content Identifier Descriptor */
        0x07, /* descriptor_length */
        0xF1, /* reserved + numberOfIdentifiers (4,4) */
        0x00, /* idLength */
        0x0F, /* identifierType + reserved (4,4) */
        0x00, 0x00, 0x04, 0xD2, /* contentId */
        0xF0, 0x00, /* reserved + main_descriptor_Length (4,12) */
        0x10, 0x10, /* campaignType + campaign_descriptor_Length (4,12) */
        0x05, /* descriptor_tag  = targetProfileDescriptor */
        0x02, /* descriptor_length */
        0x00, 0x0A, /* targetProfileId */
        0x0A, /* descriptor_tag = playoutConstraintDescriptor */
        0x07, /* descriptor_length */
        0x00, 0x00, /* maxImpressionsInTimePeriod */
        0x00, 0x00, /* maxImpressions */
        0x00, 0x00, /* separation */
        0x00, /* timePeriodInDays */
        0x15,/* descriptor_tag  = quotaDescriptor */
        0x01,/* descriptor_length */
        0x01,/* quotaId pos=155*/
};

static uint8_t quotaIdsForBaseCampaign_6[NUM_CAMPS_FOR_TEST_INPUT_CAMPAIGN_NUM_6] = {1U,1U,1U,2U,2U};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void AddCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);
static void AddCampaignPromo (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);

static void AddCampaign2(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
											   uint32_t ad2_id, uint32_t instance2_id);
static void AddCampaign3(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
											   uint32_t ad2_id, uint32_t instance2_id,
											   uint32_t ad3_id, uint32_t instance3_id);
static void AddCampaign3_goodEncoding(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
														    uint32_t ad2_id, uint32_t instance2_id,
														    uint32_t ad3_id, uint32_t instance3_id);
static void AddCampaign3_limitations(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
														    uint32_t ad2_id, uint32_t instance2_id,
														    uint32_t ad3_id, uint32_t instance3_id);															
static void AddCampaign4(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
		uint32_t ad2_id, uint32_t instance2_id,
		uint32_t ad3_id, uint32_t instance3_id,
		uint32_t ad4_id, uint32_t instance4_id);
static void AddCampaign1_SyntaxError (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);		
static void AddLiveCampaign (uint32_t campaign_id);

static void AddCampaignsByAppearances(int appearances, uint8_t *campaign,bool set_ad_in_pcat);
static void SetManifest(ATM_TEST_INPUT_MANIFEST_RECORD * campaigns,bool set_ad_in_pcat);
static void ChangeLimitationManifest(uint8_t limitation_type, ATM_TEST_UTILS_LIMIT_CHANGE *limitation_data);

static void	LongToBytes(uint8_t *target, uint32_t source);
static void	ShortToBytes(uint8_t *target, uint16_t source);
static void SetCampaignId(uint32_t campaign_id);
static void SetPromoId(uint16_t promo_id);

static void AddCampaign6(uint32_t quota_id,
                         uint32_t campaign_id,
                         uint32_t ad1_id,      uint32_t instance1_id,
                         uint32_t ad2_id,      uint32_t instance2_id,
                         uint32_t ad3_id,      uint32_t instance3_id,
                         uint32_t ad4_id,      uint32_t instance4_id);

static void AddCampaign1_RoundRobinCopyRotation (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);
static void AddCampaign1_CappedCopyRotation (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);
static void AddCampaign1_DateTimeCopyRotation (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);
static void AddCampaign3_RoundRobinCopyrotation(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
														    uint32_t ad2_id, uint32_t instance2_id,
														    uint32_t ad3_id, uint32_t instance3_id);
static void AddCampaign3_CappedCopyrotation(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                      uint32_t ad2_id, uint32_t instance2_id,
                                                      uint32_t ad3_id, uint32_t instance3_id);
static void AddCampaign3_DateTimeCopyrotation(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                        uint32_t ad2_id, uint32_t instance2_id,
                                                        uint32_t ad3_id, uint32_t instance3_id);


static void ReadMaxModuleSize(uint32_t *max_module_size);
static void AddInstanceInPCAT(int instance_id);

static void AddCampaign1_ParentCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);
static void AddCampaign1_ParentNoquotaCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);
static void AddCampaign1_ChildCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id);
static void AddCampaign3_ChildCampaign(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                uint32_t ad2_id, uint32_t instance2_id,
                                                uint32_t ad3_id, uint32_t instance3_id);
static void AddCampaign3_ChildCampaignWithQuota(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                            uint32_t ad2_id, uint32_t instance2_id,
                                                            uint32_t ad3_id, uint32_t instance3_id);

static void AddCampaign3_MultipleModule(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                uint32_t ad2_id, uint32_t instance2_id,
                                                uint32_t ad3_id, uint32_t instance3_id);

static void AddCampaign3_MultipleModuleWithQuota(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                           uint32_t ad2_id, uint32_t instance2_id,
                                                           uint32_t ad3_id, uint32_t instance3_id);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		Public functions 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_INPUT_MANIFEST_SendManifest(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def,bool set_ad_in_pcat, bool expected_to_fail)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_MANIFEST_SendManifest)
    MHC_API_MODULE_DATA data;
    int					client_id = MHC_STUB_CLIENT_ID_CAMPMAN;	/* define ID as defined in the MHC stub */
        bool module_status;

    ATM_TEST_LOG_REPORT_0("Start");
    /* reset id indices */
    ManifestStartIndex = 0;
    ManifestEndIndex = 0;

    module_status=MHC_STUB_GetModuleRequestedStatus(client_id);
    ATM_TEST_LOG_REPORT_1("module_status =%d",module_status);

    if (module_status)
    {
        SetManifest(manifest_def,set_ad_in_pcat);

        /* create a data structure to send via MHC stub */
        data.data = ManifestPayload;
        data.data_length.msb = 0;
        data.data_length.lsb = ManifestSize;
        
        MHC_STUB_SendModuleOpened(client_id, &data);
    }

    ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
    /* send version change notification */
    data.version = ModuleVersion++;
    MHC_STUB_SendModlueVersionChanged(client_id, &data);
 
    SetManifest(manifest_def,set_ad_in_pcat);

    MHC_STUB_SandAppFound();
       
    /* create a data structure to send via MHC stub */
    data.data = ManifestPayload;
    data.data_length.msb = 0;
    data.data_length.lsb = ManifestSize;
    
    MHC_STUB_SendModuleOpened(client_id, &data);

    if (ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName, 5U, 1U) != ATM_STATUS_OK)
    {
        if (expected_to_fail)
        {
            ATM_TEST_LOG_WARNING_0("expected_to_fail");
        }
        else
        {
            ATM_TEST_LOG_WARNING_0("Expected ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName to have been called once");
        }
    }
    
	ATM_TEST_LOG_REPORT_0("End");
}

/*===========================================================================*/
void ATM_TEST_INPUT_MANIFEST_SendManifestMultipleModule(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def,bool set_ad_in_pcat, bool expected_to_fail,uint8_t manifest_record_type)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_MANIFEST_SendManifestMultipleModule)
    MHC_API_MODULE_DATA data;
    int					client_id = MHC_STUB_CLIENT_ID_CAMPMAN_MULTIPLE_MODULE;	/* define ID as defined in the MHC stub */

    ATM_TEST_LOG_REPORT_0("Start");
    /* reset id indices */
    ManifestStartIndex = 0;
    ManifestEndIndex = 0;

    ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
    /* send version change notification */
    data.version = ModuleVersion++;
    MHC_STUB_SendModlueVersionChanged(client_id, &data);
 
    SetManifest(manifest_def,set_ad_in_pcat);

    MHC_STUB_SandAppFound();
       
    /* create a data structure to send via MHC stub */
    data.data = ManifestPayload;
    data.data_length.msb = 0;
    data.data_length.lsb = ManifestSize;
    
    MHC_STUB_SendModuleOpened(client_id, &data);

    /*This case is to handle the new abort scenario added in the middleware code. 
    According the changes, if an AC version update comes when module open request is send to MHC but MHC has not yet responded back with MODULE_OPENED message, 
    then wait for the module to be opened and once the module is opened abort it and open the CMP first and then CMP_EXT_1. 
    For the cases when AC version update comes after MHC is responded back with MODULE_OPENED message, then the second API is not required.In that case rejecting the second call to open is handled inside this API.
    In case the module requested for opening is CMP_EXT_1 module when an AC update comes, then after aborting, CMP module is processed first before CMP_EXT_1 according to the requirement*/
    if(manifest_record_type==1)
    {
        SetManifest(MANIFEST_DEFINITION_campaigns1,set_ad_in_pcat);
        /* create a data structure to send via MHC stub */
        data.data = ManifestPayload;
        data.data_length.msb = 0;
        data.data_length.lsb = ManifestSize;
        MHC_STUB_SendModuleOpened(MHC_STUB_CLIENT_ID_CAMPMAN, &data);
    }
    else if(manifest_record_type==2)
    {
        SetManifest(MANIFEST_DEFINITION_campaigns3_ParentChildCampaignWithQuota,set_ad_in_pcat);
        /* create a data structure to send via MHC stub */
        data.data = ManifestPayload;
        data.data_length.msb = 0;
        data.data_length.lsb = ManifestSize;
        MHC_STUB_SendModuleOpened(MHC_STUB_CLIENT_ID_CAMPMAN, &data);
    }
    else
    {}

    /*For new CMP_EXT_1 module*/
    SetManifest(manifest_def,set_ad_in_pcat);
    /* create a data structure to send via MHC stub */
    data.data = ManifestPayload;
    data.data_length.msb = 0;
    data.data_length.lsb = ManifestSize;
    MHC_STUB_SendModuleOpened(client_id, &data);

    if (ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName, 5U, 1U) != ATM_STATUS_OK)
    {
        if (expected_to_fail)
        {
            ATM_TEST_LOG_WARNING_0("expected_to_fail");
        }
        else
        {
            ATM_TEST_LOG_WARNING_0("Expected ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName to have been called once");
        }
    }
    
	ATM_TEST_LOG_REPORT_0("End");
}

/*===========================================================================*/
void ATM_TEST_INPUT_MANIFEST_SendManifestPromo(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def,uint16_t promo_id,bool set_ad_in_pcat, bool expected_to_fail)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_MANIFEST_SendManifestPromo)
    MHC_API_MODULE_DATA data;
    int					client_id = MHC_STUB_CLIENT_ID_CAMPMAN;	/* define ID as defined in the MHC stub */
        bool module_status;

    ATM_TEST_LOG_REPORT_0("Start");
    /* reset id indices */
    ManifestStartIndex = 0;
    ManifestEndIndex = 0;

    module_status=MHC_STUB_GetModuleRequestedStatus(client_id);
    ATM_TEST_LOG_REPORT_1("module_status =%d",module_status);

    if (module_status)
    {
        SetManifest(manifest_def,set_ad_in_pcat);

        /* create a data structure to send via MHC stub */
        data.data = ManifestPayload;
        data.data_length.msb = 0;
        data.data_length.lsb = ManifestSize;
        
        MHC_STUB_SendModuleOpened(client_id, &data);
    }

    ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
    /* send version change notification */
    data.version = ModuleVersion++;

    MHC_STUB_SendModlueVersionChanged(client_id, &data);

    SetManifest(manifest_def,set_ad_in_pcat);

    SetPromoId(promo_id);  

    MHC_STUB_SandAppFound();

    /* create a data structure to send via MHC stub */
    data.data = ManifestPayload;
    data.data_length.msb = 0;
    data.data_length.lsb = ManifestSize;
    MHC_STUB_SendModuleOpened(client_id, &data);

    if (ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName, 5U, 1U) != ATM_STATUS_OK)
    {
        if (expected_to_fail)
        {
            ATM_TEST_LOG_WARNING_0("expected_to_fail");
        }
        else
        {
            ATM_TEST_LOG_WARNING_0("Expected ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName to have been called once");
        }
    }

	ATM_TEST_LOG_REPORT_0("End");
}

/*===========================================================================*/
void ATM_TEST_INPUT_MANIFEST_SendLargeManifest(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def, uint32_t processManifestDelaySec,bool set_ad_in_pcat, bool expected_to_fail)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_MANIFEST_SendLargeManifest)
    MHC_API_MODULE_DATA data;
    int					client_id = MHC_STUB_CLIENT_ID_CAMPMAN;	/* define ID as defined in the MHC stub */
    bool module_status;

    ATM_TEST_LOG_REPORT_0("Start");
    /* reset id indices */
    ManifestStartIndex = 0;
    ManifestEndIndex = 0;

    module_status=MHC_STUB_GetModuleRequestedStatus(client_id);
    ATM_TEST_LOG_REPORT_1("module_status =%d",module_status);

    if (module_status)
    {
        SetManifest(manifest_def,set_ad_in_pcat);

        /* create a data structure to send via MHC stub */
        data.data = ManifestPayload;
        data.data_length.msb = 0;
        data.data_length.lsb = ManifestSize;
        
        MHC_STUB_SendModuleOpened(client_id, &data);
    }

    ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
	/* send version change notification */
	data.version = ModuleVersion++;
    
	MHC_STUB_SendModlueVersionChanged(client_id, &data);
	
    SetManifest(manifest_def,set_ad_in_pcat);
    
    MHC_STUB_SandAppFound();

    data.data = ManifestPayload;
    data.data_length.msb = 0;
    data.data_length.lsb = ManifestSize;
    MHC_STUB_SendModuleOpened(client_id, &data);

    if (ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName, processManifestDelaySec, 1U) != ATM_STATUS_OK)
    {
        if (expected_to_fail)
        {
            ATM_TEST_LOG_WARNING_0("expected_to_fail");
        }
        else
        {
            ATM_TEST_LOG_WARNING_0("Expected ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName to have been called once");
        }
    }

	ATM_TEST_LOG_REPORT_0("End");
}

/*===========================================================================*/
void ATM_TEST_INPUT_MANIFEST_SendOverSizedModuleManifest(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def, uint32_t processManifestDelaySec,bool set_ad_in_pcat)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_MANIFEST_SendOverSizedModuleManifest)
	MHC_API_MODULE_DATA data;
	int					client_id = MHC_STUB_CLIENT_ID_CAMPMAN;	/* define ID as defined in the MHC stub */
    uint32_t            max_module_size=0;

	ATM_TEST_LOG_REPORT_0("Start");

    ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
    ReadMaxModuleSize(&max_module_size);
	ATM_TEST_LOG_REPORT_1("max_module_size:%u",max_module_size);
    
	/* reset id indices */
	ManifestStartIndex = 0;
	ManifestEndIndex = 0;

    

	/* send version change notification */
	data.version = ModuleVersion++;
    
	MHC_STUB_SendModlueVersionChanged(client_id, &data);
    
    SetManifest(manifest_def,set_ad_in_pcat);
    MHC_STUB_SandAppFound();
    /* create a data structure to send via MHC stub */

    data.data = ManifestPayload;
    data.data_length.msb = 0;
    data.data_length.lsb = max_module_size+1;    
    MHC_STUB_SendModuleOpened(client_id, &data);
    
    
    if (ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName, processManifestDelaySec, 1U) != ATM_STATUS_OK)
    {
        ATM_TEST_LOG_WARNING_0("Expected ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName to have been called once");
    }

	data.data_length.lsb = ManifestSize;
	/* send version change notification */
	data.version = ModuleVersion++;
    ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
    
	MHC_STUB_SendModlueVersionChanged(client_id, &data);
    
    MHC_STUB_SendModuleOpened(client_id, &data);

    if (ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName, processManifestDelaySec, 1U) != ATM_STATUS_OK)
    {
        ATM_TEST_LOG_WARNING_0("Expected ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName to have been called once");
    }

	ATM_TEST_LOG_REPORT_0("End");
}


/*===========================================================================*/
void ATM_TEST_INPUT_MANIFEST_ReSendManifest(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_MANIFEST_ReSendManifest)
	MHC_API_MODULE_DATA data;
	int					client_id = MHC_STUB_CLIENT_ID_CAMPMAN;	/* define ID as defined in the MHC stub */

	ATM_TEST_LOG_REPORT_0("Start");

	/* create a data structure to send via MHC stub */
	data.version = ModuleVersion;
	data.data = ManifestPayload;
	data.data_length.msb = 0;
	data.data_length.lsb = ManifestSize;
	MHC_STUB_SendModuleOpened(client_id, &data);
	ATM_TEST_Time_Delay(5, 0);

	ATM_TEST_LOG_REPORT_0("End");
}
/*===========================================================================*/
void ATM_TEST_INPUT_MANIFEST_SendLimitationManifest(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def,
                                                    uint32_t    campaign_id,
													uint8_t     limitation_type, 
													ATM_TEST_UTILS_LIMIT_CHANGE *limitation_data,
													bool set_ad_in_pcat)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_MANIFEST_SendLimitationManifest)
	
	MHC_API_MODULE_DATA data;
	int					client_id = MHC_STUB_CLIENT_ID_CAMPMAN;	/* define ID as defined in the MHC stub */

	ATM_TEST_LOG_REPORT_0("Start");
    ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName);
	CU_ASSERT(manifest_def[0].campaign_num == ATM_TEST_INPUT_CAMPAIGN_NUM_3_LIMITATIONS);
	if (manifest_def[0].campaign_num != ATM_TEST_INPUT_CAMPAIGN_NUM_3_LIMITATIONS)
	{
		ATM_TEST_LOG_ERROR_0("This function support only limitation manifest");
		return;	
	}
	/* reset id indices */
	ManifestStartIndex = 0;
	ManifestEndIndex = 0;

	/* send version change notification */
	data.version = ModuleVersion++;
   
    MHC_STUB_SendModlueVersionChanged(client_id, &data);

    /*copy initial manifest data in the case there are no limitations */
    if (limitation_data == NULL)
    {
        
        SetManifest(manifest_def,set_ad_in_pcat);
    }

    if (campaign_id != 0)
    {
        SetCampaignId(campaign_id);
    }
    
    ChangeLimitationManifest(limitation_type, limitation_data);
    MHC_STUB_SandAppFound();

    /* create a data structure to send via MHC stub */
    data.data = ManifestPayload;
    data.data_length.msb = 0;
    data.data_length.lsb = ManifestSize;
 
    MHC_STUB_SendModuleOpened(client_id, &data);
    
    if (ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName, 5U, 1U) != ATM_STATUS_OK)
    {
        ATM_TEST_LOG_WARNING_0("Expected ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName to have been called once");
    }

	ATM_TEST_LOG_REPORT_0("End");
}
/*===========================================================================*/

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief Read the max module size ATM can handle.
 *  @param[out] max_module_size		max module size
 *  @return None
*/
static void ReadMaxModuleSize(uint32_t *max_module_size)
{    
	ATM_TEST_DEBUG_DEFINE_FUNC(ReadMaxModuleSize)
	SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	SYSTEM_STATUS		 status;
        
	/* read from config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_TEST_LOG_ERROR_1("failed to open %s config file",ATMLIB_CONFIG_FILE_NAME);
	}
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										 "CARMAN_MEMORY_SECTION", 
										 CARMAN_CONFIG_MAX_MODULE_SIZE_KEYWORD,
										 max_module_size);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_TEST_LOG_ERROR_0("failed to read MAX_MODULE_SIZE from config, using default");
	}
    ATM_TEST_LOG_REPORT_1("Max module size :%u",*max_module_size);
    if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        status = SYSTEMCONFIG_CloseFile(file_handle);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_TEST_LOG_ERROR_0("failed to close config file");
        }
    }
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #1 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_1, sizeof(BaseCampaign_1));
	ManifestSize += sizeof(BaseCampaign_1);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #1 promo with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaignPromo (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_1_Promo, sizeof(BaseCampaign_1_Promo));
	ManifestSize += sizeof(BaseCampaign_1_Promo);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */
}


/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #1 with syntax error and given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign1_SyntaxError (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_1_Syntax_Error, sizeof(BaseCampaign_1_Syntax_Error));
	ManifestSize += sizeof(BaseCampaign_1_Syntax_Error);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */
}
/*---------------------------------------------------------------------------*/
/** @brief Adds Live Campaign #5 to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @return None
*/
static void AddLiveCampaign (uint32_t campaign_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_5_LiveCampaign, sizeof(BaseCampaign_5_LiveCampaign));
	ManifestSize += sizeof(BaseCampaign_5_LiveCampaign);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
}
/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #2 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new 1st ad ID
 *  @param[in] instance_id			new 1st instance ID
 *  @param[in] ad2_id				new 2nd ad ID
 *  @param[in] instance2_id			new 2nd instance ID
 *  @return None
*/
static void AddCampaign2(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
											   uint32_t ad2_id, uint32_t instance2_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_2, sizeof(BaseCampaign_2));
	ManifestSize += sizeof(BaseCampaign_2);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
	LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
	LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new 1st ad ID
 *  @param[in] instance_id			new 1st instance ID
 *  @param[in] ad2_id				new 2nd ad ID
 *  @param[in] instance2_id			new 2nd instance ID
 *  @param[in] ad3_id				new 3rd ad ID
 *  @param[in] instance3_id			new 3rd instance ID
 *  @param[in] campaign				the campaign
 *  @return None
*/
static void AddCampaign3(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
											   uint32_t ad2_id, uint32_t instance2_id,
											   uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_3, sizeof(BaseCampaign_3));
	ManifestSize += sizeof(BaseCampaign_3);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
	LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
	LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
	LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
	LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new 1st ad ID
 *  @param[in] instance_id			new 1st instance ID
 *  @param[in] ad2_id				new 2nd ad ID
 *  @param[in] instance2_id			new 2nd instance ID
 *  @param[in] ad3_id				new 3rd ad ID
 *  @param[in] instance3_id			new 3rd instance ID
 *  @param[in] campaign				the campaign
 *  @return None
*/
static void AddCampaign3_goodEncoding(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
														    uint32_t ad2_id, uint32_t instance2_id,
														    uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_3_goodEncoding, sizeof(BaseCampaign_3_goodEncoding));
	ManifestSize += sizeof(BaseCampaign_3_goodEncoding);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
	LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
	LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
	LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
	LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new 1st ad ID
 *  @param[in] instance_id			new 1st instance ID
 *  @param[in] ad2_id				new 2nd ad ID
 *  @param[in] instance2_id			new 2nd instance ID
 *  @param[in] ad3_id				new 3rd ad ID
 *  @param[in] instance3_id			new 3rd instance ID
 *  @param[in] campaign				the campaign
 *  @return None
*/
static void AddCampaign3_MultipleModule(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                uint32_t ad2_id, uint32_t instance2_id,
                                                uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
    uint8_t *pos;

    /* add given campaign to manifest */
    pos = &(ManifestPayload[ManifestSize]);
    memcpy(pos, BaseCampaign_3_MultipleModule, sizeof(BaseCampaign_3_MultipleModule));
    ManifestSize += sizeof(BaseCampaign_3_MultipleModule);

    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
    LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
    LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
    LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
    LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
    LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
    LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new 1st ad ID
 *  @param[in] instance_id			new 1st instance ID
 *  @param[in] ad2_id				new 2nd ad ID
 *  @param[in] instance2_id			new 2nd instance ID
 *  @param[in] ad3_id				new 3rd ad ID
 *  @param[in] instance3_id			new 3rd instance ID
 *  @param[in] campaign				the campaign
 *  @return None
*/
static void AddCampaign3_MultipleModuleWithQuota(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                           uint32_t ad2_id, uint32_t instance2_id,
                                                           uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
    uint8_t *pos;

    /* add given campaign to manifest */
    pos = &(ManifestPayload[ManifestSize]);
    memcpy(pos, BaseCampaign_3_MultipleModuleWithQuota, sizeof(BaseCampaign_3_MultipleModuleWithQuota));
    ManifestSize += sizeof(BaseCampaign_3_MultipleModuleWithQuota);

    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
    LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
    LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
    LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
    LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
    LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
    LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}

static void AddCampaign3_RoundRobinCopyrotation(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
														    uint32_t ad2_id, uint32_t instance2_id,
														    uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_3_RoundRobinCopyRotation, sizeof(BaseCampaign_3_RoundRobinCopyRotation));
	ManifestSize += sizeof(BaseCampaign_3_RoundRobinCopyRotation);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
	LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
	LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
	LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
	LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}

static void AddCampaign3_CappedCopyrotation(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                      uint32_t ad2_id, uint32_t instance2_id,
                                                      uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
    uint8_t *pos;

    /* add given campaign to manifest */
    pos = &(ManifestPayload[ManifestSize]);
    memcpy(pos, BaseCampaign_3_CappedCopyRotation, sizeof(BaseCampaign_3_CappedCopyRotation));
    ManifestSize += sizeof(BaseCampaign_3_CappedCopyRotation);

    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
    LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
    LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
    LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
    LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
    LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
    LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}

static void AddCampaign3_DateTimeCopyrotation(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                      uint32_t ad2_id, uint32_t instance2_id,
                                                      uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
    uint8_t *pos;

    /* add given campaign to manifest */
    pos = &(ManifestPayload[ManifestSize]);
    memcpy(pos, BaseCampaign_3_DateTimeCopyRotation, sizeof(BaseCampaign_3_DateTimeCopyRotation));
    ManifestSize += sizeof(BaseCampaign_3_DateTimeCopyRotation);

    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
    LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
    LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
    LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
    LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
    LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
    LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new 1st ad ID
 *  @param[in] instance_id			new 1st instance ID
 *  @param[in] ad2_id				new 2nd ad ID
 *  @param[in] instance2_id			new 2nd instance ID
 *  @param[in] ad3_id				new 3rd ad ID
 *  @param[in] instance3_id			new 3rd instance ID
 *  @param[in] campaign				the campaign
 *  @return None
*/
static void AddCampaign3_limitations(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
														    uint32_t ad2_id, uint32_t instance2_id,
														    uint32_t ad3_id, uint32_t instance3_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_3_Limitations, sizeof(BaseCampaign_3_Limitations));
	ManifestSize += sizeof(BaseCampaign_3_Limitations);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
	LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
	LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
	LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
	LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
}
/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new 1st ad ID
 *  @param[in] instance_id			new 1st instance ID
 *  @param[in] ad2_id				new 2nd ad ID
 *  @param[in] instance2_id			new 2nd instance ID
 *  @param[in] ad3_id				new 3rd ad ID
 *  @param[in] instance3_id			new 3rd instance ID
 *  @param[in] ad4_id				new 4th ID
 *  @param[in] instance4_id			new 4th instance ID
 *  @param[in] campaign				the campaign
 *  @return None
 */
static void AddCampaign4(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
		uint32_t ad2_id, uint32_t instance2_id,
		uint32_t ad3_id, uint32_t instance3_id,
		uint32_t ad4_id, uint32_t instance4_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_4, sizeof(BaseCampaign_4));
	ManifestSize += sizeof(BaseCampaign_4);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set 1st ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set 1st instance id */
	LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);					/* Set 2nd ad id */
	LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);		/* Set 2nd instance id */
	LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);					/* Set 3rd ad id */
	LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);		/* Set 3rd instance id */
	LongToBytes(&(pos[AD4_ID_START_POS]), ad4_id);					/* Set 4th ad id */
	LongToBytes(&(pos[INSTANCE4_ID_START_POS]), instance4_id);		/* Set 4th instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds 4 campaigns of type #6 with given parameters to manifest
           payload givig each instance a different id.
 *  @param[in] campaign_id          new ID to the campaign
 *  @param[in] ad1_id               new 1st ad ID
 *  @param[in] instance1_id         new 1st instance ID
 *  @param[in] ad2_id               new 2nd ad ID
 *  @param[in] instance2_id         new 2nd instance ID
 *  @param[in] ad3_id               new 3rd ad ID
 *  @param[in] instance3_id         new 3rd instance ID
 *  @param[in] ad4_id               new 4th ID
 *  @param[in] instance4_id         new 4th instance ID
 *  @param[in] campaign             the campaign
 *  @return None
 */
static void AddCampaign6(uint32_t quota_id,
                         uint32_t campaign_id,
                         uint32_t ad1_id,      uint32_t instance1_id,
                         uint32_t ad2_id,      uint32_t instance2_id,
                         uint32_t ad3_id,      uint32_t instance3_id,
                         uint32_t ad4_id,      uint32_t instance4_id)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(AddCampaign6)
    uint8_t *pos;

    /* Add given campaigns to manifest */
    pos = &(ManifestPayload[ManifestSize]);
    memcpy(pos, BaseCampaign_6, sizeof(BaseCampaign_6));
    ManifestSize += sizeof(BaseCampaign_6);

    /* Beware, this method of indexing the campaign pos relies on the array not having addtional elements added. */
    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]),  campaign_id);       /* Set campaign_id     */
    
    LongToBytes(&(pos[AD_ID_START_POS]),        ad1_id);            /* Set 1st ad id       */
    LongToBytes(&(pos[INSTANCE_ID_START_POS]),  instance1_id);      /* Set 1st instance id */

    LongToBytes(&(pos[AD2_ID_START_POS]),       ad2_id);            /* Set 2nd ad id       */
    LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);      /* Set 2nd instance id */

    LongToBytes(&(pos[AD3_ID_START_POS]),       ad3_id);            /* Set 3rd ad id       */
    LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);      /* Set 3rd instance id */

    LongToBytes(&(pos[AD4_ID_START_POS]),       ad4_id);            /* Set 4th ad id       */
    LongToBytes(&(pos[INSTANCE4_ID_START_POS]), instance4_id);      /* Set 4th instance id */


    pos[QMT_QUOTA_ID_POS] = quota_id;
}
/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #1 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign1_RoundRobinCopyRotation (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_1_RoundRobinCopyRotation, sizeof(BaseCampaign_1_RoundRobinCopyRotation));
	ManifestSize += sizeof(BaseCampaign_1_RoundRobinCopyRotation);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #1 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign1_CappedCopyRotation (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
/*---------------------------------------------------------------------------*/
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_1_CappedCopyRotation, sizeof(BaseCampaign_1_CappedCopyRotation));
	ManifestSize += sizeof(BaseCampaign_1_CappedCopyRotation);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #1 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign1_DateTimeCopyRotation (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
{
	uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_1_DateTimeCopyRotation, sizeof(BaseCampaign_1_DateTimeCopyRotation));
	ManifestSize += sizeof(BaseCampaign_1_DateTimeCopyRotation);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */
}
/*---------------------------------------------------------------------------*/
/** @brief Adds Parent campaign #1 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
/*---------------------------------------------------------------------------*/
static void AddCampaign1_ParentCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
{

    ATM_TEST_DEBUG_DEFINE_FUNC(AddCampaign1_ParentCampaign)

    uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_5_ParentCampaign, sizeof(BaseCampaign_5_ParentCampaign));
	ManifestSize += sizeof(BaseCampaign_5_ParentCampaign);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */

    ATM_TEST_LOG_REPORT_0("Parent campaign adding");

}

/*---------------------------------------------------------------------------*/
/** @brief Adds Parent campaign #1 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
/*---------------------------------------------------------------------------*/
static void AddCampaign1_ParentNoquotaCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
{

    ATM_TEST_DEBUG_DEFINE_FUNC(AddCampaign1_ParentNoquotaCampaign)

    uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_5_ParentNoQuotaCampaign, sizeof(BaseCampaign_5_ParentNoQuotaCampaign));
	ManifestSize += sizeof(BaseCampaign_5_ParentNoQuotaCampaign);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */

    ATM_TEST_LOG_REPORT_0("Parent campaign with no quota adding");

}

/*---------------------------------------------------------------------------*/
/** @brief Adds Child campaign #1 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign1_ChildCampaign (uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id)
{

    ATM_TEST_DEBUG_DEFINE_FUNC(AddCampaign1_ChildCampaign)

    uint8_t *pos;

	/* add given campaign to manifest */
	pos = &(ManifestPayload[ManifestSize]);
	memcpy(pos, BaseCampaign_1_ChildCampaign, sizeof(BaseCampaign_1_ChildCampaign));
	ManifestSize += sizeof(BaseCampaign_1_ChildCampaign);

	LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);		/* Set campaign_id */
	LongToBytes(&(pos[AD_ID_START_POS]), ad_id);					/* Set ad id */
	LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);		/* Set instance id */

    ATM_TEST_LOG_REPORT_0("child campaign adding");

}
/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign3_ChildCampaign(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                uint32_t ad2_id, uint32_t instance2_id,
                                                uint32_t ad3_id, uint32_t instance3_id)
{
    uint8_t *pos;

    /* add given campaign to manifest */
    pos = &(ManifestPayload[ManifestSize]);
    memcpy(pos, BaseCampaign_3_ChildCampaign, sizeof(BaseCampaign_3_ChildCampaign));
    ManifestSize += sizeof(BaseCampaign_3_ChildCampaign);

    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);        /* Set campaign_id */
    LongToBytes(&(pos[AD_ID_START_POS]), ad_id);                    /* Set 1st ad id */
    LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);        /* Set 1st instance id */
    LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);                  /* Set 2nd ad id */
    LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);      /* Set 2nd instance id */
    LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);                  /* Set 3rd ad id */
    LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);      /* Set 3rd instance id */
}

/*---------------------------------------------------------------------------*/
/** @brief Adds campaign #3 with given parameters to manifest payload.
 *  @param[in] campaign_id			new ID to the campaign
 *  @param[in] ad_id				new ad ID
 *  @param[in] instance_id			new instance ID
 *  @return None
*/
static void AddCampaign3_ChildCampaignWithQuota(uint32_t campaign_id, uint32_t ad_id,  uint32_t instance_id,
                                                            uint32_t ad2_id, uint32_t instance2_id,
                                                            uint32_t ad3_id, uint32_t instance3_id)
{
    uint8_t *pos;

    /* add given campaign to manifest */
    pos = &(ManifestPayload[ManifestSize]);
    memcpy(pos, BaseCampaign_3_ChildCampaignWithQuota, sizeof(BaseCampaign_3_ChildCampaignWithQuota));
    ManifestSize += sizeof(BaseCampaign_3_ChildCampaignWithQuota);

    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);        /* Set campaign_id */
    LongToBytes(&(pos[AD_ID_START_POS]), ad_id);                    /* Set 1st ad id */
    LongToBytes(&(pos[INSTANCE_ID_START_POS]), instance_id);        /* Set 1st instance id */
    LongToBytes(&(pos[AD2_ID_START_POS]), ad2_id);                  /* Set 2nd ad id */
    LongToBytes(&(pos[INSTANCE2_ID_START_POS]), instance2_id);      /* Set 2nd instance id */
    LongToBytes(&(pos[AD3_ID_START_POS]), ad3_id);                  /* Set 3rd ad id */
    LongToBytes(&(pos[INSTANCE3_ID_START_POS]), instance3_id);      /* Set 3rd instance id */
}
/*---------------------------------------------------------------------------*/
/**
 * @brief adds a given amount of campaigns to the manifest payload.
 * @param[in] appearances			number of appearances campaign should be added
 * @param[in] campaign				campaign to be added
 * @return None
*/
static void AddCampaignsByAppearances(int appearances, uint8_t *campaign,bool set_ad_in_pcat)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(AddCampaignsByAppearances)
	int i=ManifestStartIndex;
	int end=ManifestEndIndex;
	int base_instance_id = 100;
	int instance_id_delta = 200;

	if (appearances > 200)
	{
		instance_id_delta = 500;
	}

	for(i+=appearances; i>end; i--)
	{
		/* set campaign info according to given campaign */
		if(campaign == BaseCampaign_1)
		{
			AddCampaign(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
		}
		else if(campaign == BaseCampaign_1_Promo)
		{
			AddCampaignPromo(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
		}
		else if(campaign == BaseCampaign_2)
		{
			AddCampaign2(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1);
		}
		else if(campaign == BaseCampaign_3)
		{
			AddCampaign3(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
		}
		else if(campaign == BaseCampaign_3_goodEncoding)
		{
			AddCampaign3_goodEncoding(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
		}
		else if(campaign == BaseCampaign_4)
		{
			AddCampaign4(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1, 9000+i-1, 900+i-1);
		}
		else if(campaign == BaseCampaign_3_Limitations)
		{
			AddCampaign3_limitations(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
		}
		else if(campaign == BaseCampaign_1_Syntax_Error)
		{
			AddCampaign1_SyntaxError(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
		}	
		else if(campaign == BaseCampaign_5_LiveCampaign)
		{
			AddLiveCampaign(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1);
		}
		else if(campaign == BaseCampaign_6)
		{
            ATM_TEST_LOG_REPORT_2("Camp id %u, quota id %d", ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, quotaIdsForBaseCampaign_6[appearances-i]);
            ATM_TEST_LOG_REPORT_8("ad id %u, asset id %u, ad id %u, asset id %u, ad id %u, asset id %u, ad id %u, asset id %u", 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1, 9000+i-1, 900+i-1);
            
			AddCampaign6(quotaIdsForBaseCampaign_6[((appearances - i) % NUM_CAMPS_FOR_TEST_INPUT_CAMPAIGN_NUM_6)], 
                         ATM_TEST_INPUT_MANIFEST_BASE_ID + i - 1U,
                         1000U + i - 1U,   base_instance_id + i - 1U,
                         3000U + i - 1U,   base_instance_id + instance_id_delta      + i - 1U,
                         6000U + i - 1U,   100U + base_instance_id + instance_id_delta * 2U + i - 1U,
                         9000U + i - 1U,   900U + i - 1U);
            if (set_ad_in_pcat == true)
            {
                AddInstanceInPCAT(base_instance_id + i - 1U);
                AddInstanceInPCAT(base_instance_id + instance_id_delta + i - 1U);
                AddInstanceInPCAT(100U + base_instance_id + instance_id_delta * 2U + i - 1U);
                AddInstanceInPCAT(900U + i - 1U);
            }
		}
        else if (campaign == BaseCampaign_1_RoundRobinCopyRotation)
        {
             AddCampaign1_RoundRobinCopyRotation(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
        }
        else if (campaign == BaseCampaign_3_RoundRobinCopyRotation)
        {
            AddCampaign3_RoundRobinCopyrotation(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
        }
        else if (campaign == BaseCampaign_1_CappedCopyRotation)
        {
             AddCampaign1_CappedCopyRotation(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
        }
        else if (campaign == BaseCampaign_1_DateTimeCopyRotation)
        {
             AddCampaign1_DateTimeCopyRotation(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
        }
        else if (campaign == BaseCampaign_3_CappedCopyRotation)
        {
             AddCampaign3_CappedCopyrotation(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
        }
        else if (campaign == BaseCampaign_3_DateTimeCopyRotation)
        {
             AddCampaign3_DateTimeCopyrotation(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
        }
        else if (campaign == BaseCampaign_5_ParentCampaign)
        {
             AddCampaign1_ParentCampaign(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
        }
        else if (campaign == BaseCampaign_5_ParentNoQuotaCampaign)
        {
             AddCampaign1_ParentNoquotaCampaign(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
        }
        else if (campaign == BaseCampaign_1_ChildCampaign)
        {
             AddCampaign1_ChildCampaign(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1);
        }
        else if (campaign == BaseCampaign_3_ChildCampaign)
        {
            AddCampaign3_ChildCampaign(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
        }
        else if (campaign == BaseCampaign_3_ChildCampaignWithQuota)
        {
            AddCampaign3_ChildCampaignWithQuota(ATM_TEST_INPUT_MANIFEST_BASE_ID+i-1, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
        }
        else if(campaign == BaseCampaign_3_MultipleModule)
        {
            AddCampaign3_MultipleModule(ATM_TEST_INPUT_MANIFEST_BASE_ID+i, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
        }
        else if(campaign == BaseCampaign_3_MultipleModuleWithQuota)
        {
            AddCampaign3_MultipleModuleWithQuota(ATM_TEST_INPUT_MULTIPLE_MANIFEST_BASE_ID+i, 1000+i-1, base_instance_id+i-1, 3000+i-1, base_instance_id+instance_id_delta+i-1, 6000+i-1, 100+base_instance_id+instance_id_delta*2+i-1);
        }
	}
	end += appearances;
	i += appearances;
	ManifestStartIndex = i;
	ManifestEndIndex = end;
}

/*---------------------------------------------------------------------------*/
static void AddInstanceInPCAT(int instance_id)
{
	PCAT_ENTRY pcat_entry;

	pcat_entry.ad_instance_id = instance_id;
	pcat_entry.duration = 30000; 						  
	pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F); 				          
	pcat_entry.out_pts = i32_to_xint64_t(0, 700000); 						  
	pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;						
	pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;	
	pcat_entry.keep_status = true;		
	ATM_TEST_INPUT_PCAT_InsertEntryIfNotInPCAT(&pcat_entry);    
}


/*---------------------------------------------------------------------------*/
/**
 * @brief Sets manifest payload according to given definitions.
 * @param[in] campaigns			given definition.
 *  @return None
*/
static void SetManifest(ATM_TEST_INPUT_MANIFEST_RECORD * campaigns,bool set_ad_in_pcat)
/*---------------------------------------------------------------------------*/
{
	int j=0;

	ManifestSize = 4U; /* size of manifest */
	ManifestStartIndex = 0;
	ManifestEndIndex = 0;
	while(campaigns[j].campaign_num != ATM_TEST_INPUT_CAMPAIGN_NUM_END)
	{
		switch(campaigns[j].campaign_num)
		{
			case ATM_TEST_INPUT_CAMPAIGN_NUM_1:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_1,set_ad_in_pcat);
				break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_1_PROMO:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_1_Promo,set_ad_in_pcat);
                break;      
			case ATM_TEST_INPUT_CAMPAIGN_NUM_2:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_2,set_ad_in_pcat);
				break;
			case ATM_TEST_INPUT_CAMPAIGN_NUM_3:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3,set_ad_in_pcat);
				break;
			case ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_goodEncoding,set_ad_in_pcat);
				break;
			case ATM_TEST_INPUT_CAMPAIGN_NUM_4:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_4,set_ad_in_pcat);
				break;
			case ATM_TEST_INPUT_CAMPAIGN_NUM_3_LIMITATIONS:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_Limitations,set_ad_in_pcat);
				break;		
			case ATM_TEST_INPUT_CAMPAIGN_NUM_1_SYNTAX_ERR:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_1_Syntax_Error,set_ad_in_pcat);
				break;
			case ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN:
				AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_5_LiveCampaign,set_ad_in_pcat);
				break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_6:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_6,set_ad_in_pcat);
                break;  
            case ATM_TEST_INPUT_CAMPAIGN_NUM_1_ROUND_ROBIN_COPY_ROTATION:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_1_RoundRobinCopyRotation,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_3_ROUND_ROBIN_COPY_ROTATION:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_RoundRobinCopyRotation,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_1_CAPPED_COPY_ROTATION:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_1_CappedCopyRotation,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_1_DATETIME_COPY_ROTATION:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_1_DateTimeCopyRotation,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_3_CAPPED_COPY_ROTATION:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_CappedCopyRotation,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_3_DATE_TIME_COPY_ROTATION:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_DateTimeCopyRotation,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_CAMPAIGN:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_5_ParentCampaign,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_NOQUOTA_CAMPAIGN:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_5_ParentNoQuotaCampaign,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_1_CHILD_CAMPAIGN:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_1_ChildCampaign,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_ChildCampaign,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN_WITH_QUOTA:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_ChildCampaignWithQuota,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_3_MULTIPLE_MODULE:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_MultipleModule,set_ad_in_pcat);
                break;
            case ATM_TEST_INPUT_CAMPAIGN_NUM_3_MULTIPLE_MODULE_WITH_QUOTA:
                AddCampaignsByAppearances(campaigns[j].appearances, BaseCampaign_3_MultipleModuleWithQuota,set_ad_in_pcat);
                break;
			default:
				break;
		}
		j++;
	}
	ManifestPayload[MANIFEST_SIZE_POS] =   (uint8_t)((ManifestSize-4)>>24) & 0xFF;
	ManifestPayload[MANIFEST_SIZE_POS+1] = (uint8_t)((ManifestSize-4)>>16) & 0xFF;
	ManifestPayload[MANIFEST_SIZE_POS+2] = (uint8_t)((ManifestSize-4)>>8) & 0xFF;
	ManifestPayload[MANIFEST_SIZE_POS+3] = (uint8_t)((ManifestSize-4)) & 0xFF;
}

static void SetCampaignId(uint32_t campaign_id)
{
    uint8_t *pos;

    pos = &(ManifestPayload[4]);
    LongToBytes(&(pos[CAMPAIGN_ID_START_POS]), campaign_id);        /* Set campaign_id */
}
static void SetPromoId(uint16_t promo_id)
{
    uint8_t *pos;

    pos = &(ManifestPayload[4]);
    ShortToBytes(&(pos[PROMO_ID_START_POS]), promo_id);        /* Set campaign_id */

}
/*---------------------------------------------------------------------------*/
/** @brief 
 *  @param[in] target	
 *  @param[in] source
 *  @return None
*/
static void	LongToBytes(uint8_t *target, uint32_t source)
/*---------------------------------------------------------------------------*/
{
	target[0] = (uint8_t)((source >> 24) & 0xFF);
	target[1] = (uint8_t)((source >> 16) & 0xFF);
	target[2] = (uint8_t)((source >> 8) & 0xFF);
	target[3] = (uint8_t)(source & 0xFF);
}
/*---------------------------------------------------------------------------*/
/** @brief 
 *  @param[in] target	
 *  @param[in] source
 *  @return None
*/
static void	ShortToBytes(uint8_t *target, uint16_t source)
/*---------------------------------------------------------------------------*/
{
	target[0] = (uint8_t)((source >> 8) & 0xFF);
	target[1] = (uint8_t)(source & 0xFF);
}
/*---------------------------------------------------------------------------*/
static void ChangeLimitationManifest(uint8_t limitation_type, ATM_TEST_UTILS_LIMIT_CHANGE *limitation_data)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ChangeLimitationManifest)
	
	uint8_t *pos;
	
	ATM_TEST_LOG_REPORT_0("Start");
	
	pos = &(ManifestPayload[0]);
	if (limitation_type&ATM_TEST_UTILS_LIMIT_CHANGE_MAX_CAP)
	{
		ShortToBytes(&(pos[MAX_CAP_POS]), limitation_data->max_cap);
	}
	if (limitation_type&ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP)
	{
		ShortToBytes(&(pos[DAILY_CAP_POS]), limitation_data->daily_cap);
	}
	if (limitation_type&ATM_TEST_UTILS_LIMIT_CHANGE_END_TIME)
	{
		memcpy(&(pos[END_TIME_POS]), &(limitation_data->end_time[0]), END_TIME_SIZE);
	}
	if (limitation_type&ATM_TEST_UTILS_LIMIT_CHANGE_SPACING)
	{
		ShortToBytes(&(pos[SPACING_POS]), limitation_data->spacing);
	}	

	ATM_TEST_LOG_REPORT_0("End");
}
/*---------------------------------------------------------------------------*/

