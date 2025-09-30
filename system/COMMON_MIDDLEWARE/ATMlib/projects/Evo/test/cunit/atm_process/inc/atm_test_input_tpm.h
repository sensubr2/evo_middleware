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

#ifndef ATM_TEST_INPUT_TPM_H
#define ATM_TEST_INPUT_TPM_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATM_TEST_INPUT_DATA_SOURCE_HE				0x00
#define ATM_TEST_INPUT_DATA_SOURCE_CA				0x01

#define ATM_TEST_INPUT_DATA_TYPE_INT_16				0x02
#define ATM_TEST_INPUT_DATA_TYPE_INT_32 			0x03
#define ATM_TEST_INPUT_DATA_TYPE_INT_8				0x04
#define ATM_TEST_INPUT_DATA_TYPE_BOOL 				0x05
#define ATM_TEST_INPUT_DATA_TYPE_ILLEGAL			0x00

#define ATM_TEST_INPUT_CA_SERVICE_ID				0x01
#define ATM_TEST_INPUT_CA_REGION_BITS				0x04

#define ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID	0xFFFF
#define ATM_TEST_INPUT_MAX_EXPRESSION_SIZE			240


typedef struct ATM_TEST_INPUT_ADT_RECORD_
{
	uint8_t		data_source;
	uint8_t		data_type;
	uint16_t	attribute_id;
	/* CA attribute only */
	uint16_t 	verifier_id;
	uint16_t 	start_location;
	uint8_t 	length;	
	/* HE attribute only */
	uint32_t	default_number;
}ATM_TEST_INPUT_ADT_RECORD;

typedef struct ATM_TEST_INPUT_TPT_RECORD_
{
	uint16_t	target_profile_id;
	char		expression[ATM_TEST_INPUT_MAX_EXPRESSION_SIZE];
	uint8_t		bit_offset;
}ATM_TEST_INPUT_TPT_RECORD;

typedef struct ATM_TEST_INPUT_QMT_RECORD_
{
	bool	 extendedQuotaFlag;
    uint8_t  quotaId;
    uint16_t maxAssets;
    uint16_t maxCampaigns;
}ATM_TEST_INPUT_QMT_RECORD;


typedef struct ATM_TEST_INPUT_TPM_VERSIONS_
{
	bool adt_is_new;
	bool tpt_is_new;
    bool qmt_is_new;
}ATM_TEST_INPUT_TPM_VERSIONS;


typedef enum _ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER 
{
    E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ILLEGAL = 0,
    E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_FIRST,
    E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_IN_BETWEEN,
    E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_LAST,
	E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_LAST
}ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
 * @brief send a TPM message to mhc_stub.
 * @param[in]  adt_def			array of ADT records		
 * @param[in]  tpt_def			array of TPT records
 * @param[in]  qmt_def			array of QMT records
 * @param[out] adt_he_version	the ADT new version
 * @return None
*/
void ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_INPUT_ADT_RECORD   *adt_def,
								ATM_TEST_INPUT_TPT_RECORD   *tpt_def,
								ATM_TEST_INPUT_QMT_RECORD   *qmt_def,
								ATM_TEST_INPUT_TPM_VERSIONS	*tpm_versions);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief send a TPM message with mutlti-TPTs descriptors (ADT in the beginning) to mhc_stub.
 * @param[in] adt_def			array of ADT records		
 * @param[in] tpt_def			array of TPT parts
 * @param[out] adt_he_version	the ADT new version
 * @return None
*/
void ATM_TEST_INPUT_TPM_SendMultiTptTpm(ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER descriptors_order,
										ATM_TEST_INPUT_ADT_RECORD *adt_def,
										ATM_TEST_INPUT_TPT_RECORD **tpt_def_arr,
										uint32_t num_tpts,
										ATM_TEST_INPUT_TPM_VERSIONS	*tpm_versions);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Resend a TPM message to mhc_stub.
  * @return None
*/
void ATM_TEST_INPUT_TPM_ReSendTpm(void);
/*===========================================================================*/

#endif /* ATM_TEST_INPUT_TPM_H */



