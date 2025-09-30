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

/* project include files */
#include "atm_test_debug.h"
#include "atm_test_input_ca_data.h"
#include "vgc_api_stub.h"
#include "stdbool.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DEFAULT_BASE_DIFFERENCE 256

#define DEFAULT_INACTIVITY_CAPPING_ENABLED_SC_BIT 471U  /* Default smart card bit location. */
#define DEFAULT_INACTIVITY_CAPPING_RULE_SC_BIT    470U  /* Default smart card bit location. */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

static const uint8_t ServiceIdBitmap_1[ATM_TEST_VGC_MAX_BITMAP_SIZE] = {
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00, 
	0xff, 0xff, 0xff, 0xff,  0xff, 0xff, 0xff, 0xff,
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00
};

static const uint8_t ServiceIdBitmap_2[ATM_TEST_VGC_MAX_BITMAP_SIZE] = {
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00
};

static const uint8_t ServiceIdBitmap_3[ATM_TEST_VGC_MAX_BITMAP_SIZE] = {
	0xff, 0xff, 0xff, 0xff,  0xff, 0xff, 0xff, 0xff, 
	0xff, 0xff, 0xff, 0xff,  0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff,  0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff,  0xff, 0xff, 0xff, 0xff
};

static const uint8_t	*ServiceIdBitmap_default = ServiceIdBitmap_1;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static uint8_t	CaRegionBitmap[ATM_TEST_INPUT_CA_DATA_REGION_BITMAP_MAX_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static const uint8_t* GetServiceIdBitmap(uint8_t pattern_id);
static void	SetCaRegionBitmap(uint8_t *bitmap, uint8_t max_bitmap_size, ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD *region_bits_record);
static void	WriteBit(uint8_t *data, uint8_t *pos, uint8_t *bit_pos, uint8_t bit);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_SetCardReady(bool is_ready)
{
	VGC_API_STUB_NotifyCardReady(is_ready);
}

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_SetCardPaired(bool is_paired)
{
	VGC_API_STUB_NotifyCardPaired(is_paired);
}

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_SetEnabled(bool is_enabled)
{
	VGC_API_STUB_SetEnableBit(is_enabled);
	VGC_API_STUB_NotifyRegionChange();
}


/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingEnablePrimaryBox(void)
{
    VGC_API_STUB_RegionBitClear(DEFAULT_INACTIVITY_CAPPING_ENABLED_SC_BIT);
    VGC_API_STUB_RegionBitClear(DEFAULT_INACTIVITY_CAPPING_RULE_SC_BIT);
    VGC_API_STUB_NotifyRegionChange();
}

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingRuleToUsePrimary(void)
{
    VGC_API_STUB_RegionBitClear(DEFAULT_INACTIVITY_CAPPING_RULE_SC_BIT);
    VGC_API_STUB_NotifyRegionChange();
}

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingRuleToUseSecondary(void)
{
    VGC_API_STUB_RegionBitSet(DEFAULT_INACTIVITY_CAPPING_RULE_SC_BIT);
    VGC_API_STUB_NotifyRegionChange();
}

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingEnableFeature(void)
{
    VGC_API_STUB_RegionBitClear(DEFAULT_INACTIVITY_CAPPING_ENABLED_SC_BIT);
    VGC_API_STUB_NotifyRegionChange();
}

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_IncatCappingDisableFeature(void)
{
    VGC_API_STUB_RegionBitSet(DEFAULT_INACTIVITY_CAPPING_ENABLED_SC_BIT);
    VGC_API_STUB_NotifyRegionChange();
}

/*===========================================================================*/
void ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_INPUT_CA_DATA_SERVICE_IDS_RECORD	*service_id_record,
									   ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD	*region_bits_record)
{
	const uint8_t	*new_bitmap;
	uint8_t i = 0;
	uint32_t max_id = 0;

	VGC_API_STUB_StartBitmapGroupUpdate();

	/* parse service IDs per slot */
	while(service_id_record[i].service_id_pattern_id != ATM_TEST_INPUT_CA_DATA_PATTERN_ILLEGAL)
	{
		new_bitmap = GetServiceIdBitmap(service_id_record[i].service_id_pattern_id);
		VGC_API_STUB_UpdateBaseServiceID(i, service_id_record[i].service_id_base); 
		VGC_API_STUB_UpdateBitmap(i, new_bitmap);
		max_id = (max_id > service_id_record[i].service_id_base) ? max_id : service_id_record[i].service_id_base;
		i++;
	}
	/* complete rest of slots with default values */
	while(i < ATM_TEST_VGC_NUM_BITMAP_SLOTS)
	{
		max_id += DEFAULT_BASE_DIFFERENCE;
		new_bitmap = GetServiceIdBitmap(ATM_TEST_INPUT_CA_DATA_PATTERN_ID_2);
		VGC_API_STUB_UpdateBaseServiceID(i, max_id);
		VGC_API_STUB_UpdateBitmap(i, new_bitmap);
		i++;
	}

	SetCaRegionBitmap(CaRegionBitmap, ATM_TEST_INPUT_CA_DATA_REGION_BITMAP_MAX_SIZE, region_bits_record);
	VGC_API_STUB_UpdateRegionBitBlocks(CaRegionBitmap, ATM_TEST_INPUT_CA_DATA_REGION_BITMAP_MAX_SIZE);

	VGC_API_STUB_NotifyRegionChange();
	VGC_API_STUB_NotifySubscriptionChange();
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static const uint8_t* GetServiceIdBitmap(uint8_t pattern_id)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(GetServiceIdBitmap)
	const uint8_t *new_bitmap;

	switch (pattern_id)
	{
		case ATM_TEST_INPUT_CA_DATA_PATTERN_ID_1:
			new_bitmap = ServiceIdBitmap_1;
			break;

		case ATM_TEST_INPUT_CA_DATA_PATTERN_ID_2:
			new_bitmap = ServiceIdBitmap_2;
			break;

		case ATM_TEST_INPUT_CA_DATA_PATTERN_ID_3:
			new_bitmap = ServiceIdBitmap_3;
			break;

		default :
			new_bitmap = ServiceIdBitmap_default;
			ATM_TEST_LOG_ERROR_1("pattern_id [%d] unknown", pattern_id);
			break;
	}
	return(new_bitmap);
}

/*---------------------------------------------------------------------------*/
static void	SetCaRegionBitmap(uint8_t *bitmap, uint8_t max_bitmap_size, ATM_TEST_INPUT_CA_DATA_REGION_BITS_RECORD *region_bits_record)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SetCaRegionBitmap)
	uint8_t i=0;
	uint8_t j;
	uint8_t bit;
	uint8_t last_byte;
	uint8_t	pos;
	uint8_t	bit_pos;

	memset(bitmap, 0, max_bitmap_size);
	while(region_bits_record[i].length != 0)
	{
		last_byte = (region_bits_record[i].start_location + region_bits_record[i].length - 1) / 8; /* last byte need to be read */
		if (last_byte >= max_bitmap_size)
		{/* TBD handle error whan last_byte >= max_bitmap_size*/
			ATM_TEST_LOG_ERROR_2("Error: last_byte[%d] >= max_bitmap_size[%d]", max_bitmap_size, last_byte);
			return;
		}

		pos = region_bits_record[i].start_location / 8;
		bit_pos = region_bits_record[i].start_location % 8;

		for (j=region_bits_record[i].length; j>0; j--)
		{
			bit = (region_bits_record[i].val >> (j-1)) & 0x01;
			WriteBit(bitmap, &pos, &bit_pos, bit);
		}
		i++;
	}
}

/*---------------------------------------------------------------------------*/
static void	WriteBit(uint8_t *data, uint8_t *pos, uint8_t *bit_pos, uint8_t bit)
{
	uint8_t mask = 0;

	mask = bit << (*bit_pos);
	data[(*pos)] = data[(*pos)] | mask;
	if (*bit_pos >= 7)
	{
		*bit_pos = 0;
		(*pos)++;
	}
	else
	{
		(*bit_pos)++;
	}
}


