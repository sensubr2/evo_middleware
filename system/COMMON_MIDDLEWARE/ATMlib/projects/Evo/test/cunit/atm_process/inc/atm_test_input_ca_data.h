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

#ifndef ATM_TEST_INPUT_CA_DATA_H
#define ATM_TEST_INPUT_CA_DATA_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATM_TEST_INPUT_CA_DATA_REGION_BITMAP_MAX_SIZE	128U /* 4blocks of 32byte*/

#define ATM_TEST_INPUT_CA_DATA_PATTERN_ID_1				0x00
#define ATM_TEST_INPUT_CA_DATA_PATTERN_ID_2				0x01
#define ATM_TEST_INPUT_CA_DATA_PATTERN_ID_3				0x02
#define ATM_TEST_INPUT_CA_DATA_PATTERN_ILLEGAL			0xFF

typedef struct ATM_TEST_INPUT_CA_DATA_SERVICE_IDS_RECORD_
{
	uint32_t	service_id_base;
	uint8_t		service_id_pattern_id;
}ATM_TEST_INPUT_CA_DATA_SERVICE_IDS_RECORD;

typedef struct ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD_
{
	uint16_t	start_location;
	uint8_t		length;
	uint32_t	val;
}ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
 * @brief send a CA DATA message to vgc_api_stub.
 * @param[in] service_ids\	pointer to a service id record (one object) 		
 * @param[in] region_bits	pointer to array of region_bits records	
 * @return None
*/
void ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_INPUT_CA_DATA_SERVICE_IDS_RECORD	*service_id_record,
									   ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD	*region_bits_record);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief sets card to ready and calls the card ready callbacks in the VGC stub.
 * @param[in] is_ready set card to ready if true
 * @return None
*/
void ATM_TEST_INPUT_CA_DATA_SetCardReady(bool is_ready);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief sets card to ready and calls the card paired callbacks in the VGC stub.
 * @param[in] is_paired set card to paired if true
 * @return None
*/
void ATM_TEST_INPUT_CA_DATA_SetCardPaired(bool is_paired);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief set the enabled bit (bit 8) to true / false
 * @param[in] is_enabled set enabled if true
 * @return None
*/
void ATM_TEST_INPUT_CA_DATA_SetEnabled(bool is_enabled);
/*===========================================================================*/


/*===========================================================================*/
/**
 * @brief     - Clear bit 304 to enable incativity capping feature.
 *            - Clear bit 305 to make box the primary for incativity capping feature.
 * @param[in] - None.
 * @return    - None.
*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingEnablePrimaryBox(void);
/*===========================================================================*/


/*===========================================================================*/
/**
 * @brief     - Clear bit 305 to use primary.
 * @param[in] - None.
 * @return    - None.
*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingRuleToUsePrimary(void);
/*===========================================================================*/


/*===========================================================================*/
/**
 * @brief     - Set bit 305 to use secondary rule.
 * @param[in] - None.
 * @return    - None.
*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingRuleToUseSecondary(void);
/*===========================================================================*/


/*===========================================================================*/
/**
 * @brief     - Clear bit 304 to enable incativity capping feature.
 * @param[in] - None.
 * @return    - None.
*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingEnableFeature(void);
/*===========================================================================*/


/*===========================================================================*/
/**
 * @brief     - Set bit 304 to disable incativity capping feature.
 * @param[in] - None.
 * @return    - None.
*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingDisableFeature(void);
/*===========================================================================*/




#endif /* ATM_TEST_INPUT_CA_DATA_H */

