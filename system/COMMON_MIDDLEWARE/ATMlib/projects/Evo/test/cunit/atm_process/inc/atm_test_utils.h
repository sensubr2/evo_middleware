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

#ifndef ATM_TEST_UTILS_H_
#define ATM_TEST_UTILS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATM_TEST_UTILS_PAM_TYPE_1			0
#define ATM_TEST_UTILS_PAM_TYPE_MAX			1

#define ATM_TEST_UTILS_CA_DATA_TYPE_1		0
#define ATM_TEST_UTILS_CA_DATA_TYPE_2		1
#define ATM_TEST_UTILS_CA_DATA_TYPE_MAX		2

#define ATM_TEST_UTILS_TPM_TYPE_1			0
#define ATM_TEST_UTILS_TPM_TYPE_2			1
#define ATM_TEST_UTILS_TPM_TYPE_MAX			2

#define ATM_TEST_UTILS_MANIFEST_TYPE_1		0
#define ATM_TEST_UTILS_MANIFEST_TYPE_2		1
#define ATM_TEST_UTILS_MANIFEST_TYPE_3		2
#define ATM_TEST_UTILS_MANIFEST_TYPE_4		3
#define ATM_TEST_UTILS_MANIFEST_TYPE_5		4
#define ATM_TEST_UTILS_MANIFEST_TYPE_6		5
#define ATM_TEST_UTILS_MANIFEST_TYPE_7		6
#define ATM_TEST_UTILS_MANIFEST_TYPE_8		7
#define ATM_TEST_UTILS_MANIFEST_TYPE_9		8
#define ATM_TEST_UTILS_MANIFEST_TYPE_10		9
#define ATM_TEST_UTILS_MANIFEST_TYPE_11		10	
#define ATM_TEST_UTILS_MANIFEST_TYPE_12		11	
#define ATM_TEST_UTILS_MANIFEST_TYPE_13		12
#define ATM_TEST_UTILS_MANIFEST_TYPE_14 	13
#define ATM_TEST_UTILS_MANIFEST_TYPE_15     14
#define ATM_TEST_UTILS_MANIFEST_TYPE_16     15
#define ATM_TEST_UTILS_MANIFEST_TYPE_17     16
#define ATM_TEST_UTILS_MANIFEST_TYPE_18     17
#define ATM_TEST_UTILS_MANIFEST_TYPE_19     18
#define ATM_TEST_UTILS_MANIFEST_TYPE_20     19

#define ATM_TEST_UTILS_MANIFEST_TYPE_MAX	20

#define ATM_TEST_UTILS_LIMIT_CHANGE_NONE			0x0
#define ATM_TEST_UTILS_LIMIT_CHANGE_MAX_CAP			0x1
#define ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP		0x2
#define ATM_TEST_UTILS_LIMIT_CHANGE_END_TIME		0x4
#define ATM_TEST_UTILS_LIMIT_CHANGE_SPACING			0x8
#define ATM_TEST_UTILS_LIMIT_CHANGE_MAX				0x10



typedef struct ATM_TEST_UTILS_LIMIT_CHANGE_ 
{						  
	uint16_t									spacing;
	uint16_t									max_cap;
	uint16_t									daily_cap;
	uint8_t										end_time[5];  
}ATM_TEST_UTILS_LIMIT_CHANGE;


/******************************************************************************/
/** @brief Return state of API*/
typedef enum ATM_TEST_UTILS_PROJECT_SETUP_
{
	E_ATM_TEST_UTILS_PROJECT_SETUP_UNDEF = 0,
	E_ATM_TEST_UTILS_PROJECT_SETUP_ADSMART,
	E_ATM_TEST_UTILS_PROJECT_SETUP_CANALD,
	E_ATM_TEST_UTILS_PROJECT_SETUP_LAST 		/*last */	
}ATM_TEST_UTILS_PROJECT_SETUP;


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
 * @brief send a PAM message according to given type. Cannot exceed PAM_TYPE_MAX.
 * @param[in] type 		given type
 * @return None
 */
void ATM_TEST_UTILS_SendPAM(uint8_t type);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a ca data according to given type. Cannot exceed CA_DATA_TYPE_MAX.
 * @param[in] type 		given type
 * @return None
 */
void ATM_TEST_UTILS_SendCaData(uint8_t type);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a TPM message according to given type. Cannot exceed TPM_TYPE_MAX.
 * @param[in] type 		given type
 * @return None
 */
void ATM_TEST_UTILS_SendTPM(uint8_t type);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a campaign manifest according to given type. Cannot exceed MANIFEST_TYPE_MAX.
 * @param[in] type 		given type
 * @return None
 */
void ATM_TEST_UTILS_SendManifest(uint8_t type,bool set_ad_in_pcat);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Clean campaign DB.
 * @return None
 */
void ATM_TEST_UTILS_CleanCampaignDB(void);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Configure whethr to use cfg file of launch 1 or 2
 * @param[in] set_launch1 	if true - use launch 1 config file
 * @return None
*/
void ATM_TEST_UTILS_SetConfigLaunch2(bool set_launch1);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a limitations campaign manifest. Cannot exceed MANIFEST_TYPE_MAX.
 * @param[in] type 		given type
 * @return None
 */
void ATM_TEST_UTILS_SendLimitationsManifest(uint8_t     type, 
                                            uint32_t    campaign_id,
											uint8_t     limitation_type, 
											ATM_TEST_UTILS_LIMIT_CHANGE *limitation_data,
											bool set_ad_in_pcat);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief sets matching project configuration file.
 * @param[in] project_setup		project setup enum value
 * @return None
 */
void ATM_TEST_UTILS_Set_Project_Configuration(ATM_TEST_UTILS_PROJECT_SETUP project_setup);
/*===========================================================================*/


#endif /* ATM_TEST_UTILS_H_ */

