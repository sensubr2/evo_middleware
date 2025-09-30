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

#ifndef ATM_TEST_INPUT_MANIFEST_H
#define ATM_TEST_INPUT_MANIFEST_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "atm_test_utils.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATM_TEST_INPUT_MANIFEST_BASE_ID             10000U
#define ATM_TEST_INPUT_MULTIPLE_MANIFEST_BASE_ID    10004U

#define ATM_TEST_INPUT_CAMPAIGN_NUM_END                             0x00
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1                               0x01 /* 1 instance, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_2                               0x02 /* 2 instances, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3                               0x03 /* 3 instances, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_GOOD_ENCODING                 0x04
#define ATM_TEST_INPUT_CAMPAIGN_NUM_4                               0x05
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_LIMITATIONS                   0x06
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_SYNTAX_ERR                    0x07
#define ATM_TEST_INPUT_CAMPAIGN_NUM_5_LIVE_CAMPAIGN                 0x08
#define ATM_TEST_INPUT_CAMPAIGN_NUM_6                               0x09
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_PROMO                         0x0A
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_ROUND_ROBIN_COPY_ROTATION     0x0B /* 1 instances, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_CAPPED_COPY_ROTATION          0x0D /* 1 instance, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_DATETIME_COPY_ROTATION        0x0E /* 1 instances, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_ROUND_ROBIN_COPY_ROTATION     0x0C /* 3 instances, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_CAPPED_COPY_ROTATION          0x0F /* 3 instances, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_DATE_TIME_COPY_ROTATION       0x10 /* 3 instances, rules: 1 (true) */
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_CAMPAIGN               0x11
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_CHILD_CAMPAIGN                0x12
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN                0x13
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_CHILD_CAMPAIGN_WITH_QUOTA     0x14
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_MULTIPLE_MODULE               0x15
#define ATM_TEST_INPUT_CAMPAIGN_NUM_3_MULTIPLE_MODULE_WITH_QUOTA    0x16
#define ATM_TEST_INPUT_CAMPAIGN_NUM_1_PARENT_NOQUOTA_CAMPAIGN       0x17

#define NUM_CAMPS_FOR_TEST_INPUT_CAMPAIGN_NUM_6         5U

typedef struct ATM_TEST_INPUT_MANIFEST_RECORD_
{
	uint32_t	campaign_num;
	uint32_t	appearances;
}ATM_TEST_INPUT_MANIFEST_RECORD;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
 * @brief send a manifest message to mhc_stub.
 * @param[in] manifest_def 	array of campaign records
 * @param[in] set_ad_in_pcat if true the ad should be added to PCAT if not already held
 * @param[in] expected_to_fail if true indicates that the module open action is expected to fail, thus the wait for mock timeout on module open is expected
 * @return None
*/
void ATM_TEST_INPUT_MANIFEST_SendManifest(ATM_TEST_INPUT_MANIFEST_RECORD * manifest_def,bool set_ad_in_pcat, bool expected_to_fail);
/*===========================================================================*/
/*===========================================================================*/
/**
 * @brief send a manifest message to mhc_stub.
 * @param[in] manifest_def 	array of campaign records
 * @param[in] set_ad_in_pcat if true the ad should be added to PCAT if not already held
 * @param[in] expected_to_fail if true indicates that the module open action is expected to fail, thus the wait for mock timeout on module open is expected
 * @return None
*/
void ATM_TEST_INPUT_MANIFEST_SendManifestPromo(ATM_TEST_INPUT_MANIFEST_RECORD * manifest_def,uint16_t promo_id,bool set_ad_in_pcat, bool expected_to_fail);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a large manifest message to mhc_stub with extra processing delay. 
 * @param[in] manifest_def 	array of campaign records
 * @param[in] processManifestDelaySec 	extra test delay for processing in seconds
 * @param[in] set_ad_in_pcat if true the ad should be added to PCAT if not already held
 * @param[in] expected_to_fail if true indicates that the module open action is expected to fail, thus the wait for mock timeout on module open is expected
 * @return None
*/
void ATM_TEST_INPUT_MANIFEST_SendLargeManifest(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def, uint32_t processManifestDelaySec,bool set_ad_in_pcat, bool expected_to_fail);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send the last manifest that was sent by ATM_TEST_INPUT_MANIFEST_SendManifest to mhc_stub.
 * @return None
*/
void ATM_TEST_INPUT_MANIFEST_ReSendManifest(void);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief used to send limitations manifest only. Can also change the limitations in the ATM_TEST_INPUT_CAMPAIGN_NUM_3_LIMITATIONS payload.
 * @return None
*/
void ATM_TEST_INPUT_MANIFEST_SendLimitationManifest(ATM_TEST_INPUT_MANIFEST_RECORD *manifest_def,
                                                    uint32_t    campaign_id,
													uint8_t     limitation_type, 
													ATM_TEST_UTILS_LIMIT_CHANGE *limitation_data,
													bool set_ad_in_pcat);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a multiple module manifest message to mhc_stub.
 * @param[in] manifest_def 	array of campaign records
 * @param[in] set_ad_in_pcat if true the ad should be added to PCAT if not already held
 * @param[in] expected_to_fail if true indicates that the module open action is expected to fail, thus the wait for mock timeout on module open is expected
 * @return None
*/
void ATM_TEST_INPUT_MANIFEST_SendManifestMultipleModule(ATM_TEST_INPUT_MANIFEST_RECORD * manifest_def,bool set_ad_in_pcat, bool expected_to_fail,uint8_t manifest_record_type);
/*===========================================================================*/

#endif /* ATM_TEST_INPUT_MANIFEST_H */



