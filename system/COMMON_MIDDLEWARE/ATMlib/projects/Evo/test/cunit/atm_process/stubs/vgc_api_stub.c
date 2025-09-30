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

/* project include files */
#include "Basic.h"
#include <CUnit.h>
#include "atm_test_common.h"
#include "atm_test_debug.h"
#include "vgc_api.h"
#include "vgc_api_stub.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ILLEGAL_INDEX				0xFFFFFFFFU
#define MAX_CA_REGION_BITMAP_MAX	(ATM_TEST_VGC_MAX_BLOCK_NUM * ATM_TEST_VGC_BLOCK_SIZE) /* 4blocks of 32byte =128*/
#define MAX_SUBSCRIPTION_BLOCKS		16U

typedef struct CA_SERVICES_IDS_BITMAP_
{
	uint32_t	base_ca_service_id;
	uint8_t		bitmap[ATM_TEST_VGC_MAX_BITMAP_SIZE];
}CA_SERVICES_IDS_BITMAP;

typedef struct REQUEST_ITEM_{ 
	uint32_t		item_type;
	uint32_t		filter_type;
	uint32_t		filter_num;
}REQUEST_ITEM;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Declare DPE Component id for debug logs */
ATM_TEST_DEFINE_LOGGING_ID

#define MAX_HANDLES		(20)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* array of callbacks, the index of the array +1 is the VGC_API_Handle value */
static VGC_API_ClientNotify		*cacheClientNotify[MAX_HANDLES];
static REQUEST_ITEM				cacheRequests[MAX_HANDLES];
static uint32_t					numHandles = 0U;

static uint8_t					RegionBits[MAX_CA_REGION_BITMAP_MAX];
static CA_SERVICES_IDS_BITMAP	ServicesIds[ATM_TEST_VGC_NUM_BITMAP_SLOTS];
static uint8_t					ActivityBitmap[MAX_SUBSCRIPTION_BLOCKS/8];

/* Group handle which is index of the cacheClientNotify array */
static uint32_t					ServiceIdsGroupHandle = ILLEGAL_INDEX;

static uint32_t					RegionGroupHandle = ILLEGAL_INDEX;

static uint32_t					IsPairedHandle = ILLEGAL_INDEX;


static uint32_t					ViewingCardReady = VGC_YES;
static uint32_t					ViewingCardPaired = VGC_YES;

static bool 					IsEnabled = false;

static uint8_t createObjectErrorCounter = 0;
static uint8_t setItemErrorCounter = 0;
static uint8_t setClientNotifyErrorCounter = 0;
static uint8_t destroyObjectErrorCounter = 0;


extern bool VGC_API_Init_Error;
extern bool VGC_API_Term_Error;
extern bool VGC_API_Cache_CreateObject_Error;
extern bool VGC_API_Cache_SetItem_Error;
extern bool VGC_API_Cache_SetClientNotify_Error;
extern bool VGC_API_Cache_DestroyObject_Error;

extern uint8_t VGC_API_Cache_CreateObject_ErrorAfter;
extern uint8_t VGC_API_Cache_SetItem_ErrorAfter;
extern uint8_t VGC_API_Cache_SetClientNotify_ErrorAfter;
extern uint8_t VGC_API_Cache_DestroyObject_ErrorAfter;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
VGC_API_STATUS VGC_API_Init(void)
{
	uint32_t i;

	if (VGC_API_Init_Error == true)
		return VGC_API_STATUS_FAIL;
	numHandles = 0U;
	for (i = 0U; i < MAX_HANDLES; i++)
	{
		cacheClientNotify[i] = NULL;
	}
	return(VGC_API_STATUS_OK);
}

/*===========================================================================*/
VGC_API_STATUS VGC_API_Term(void)
{
	if (VGC_API_Term_Error == true)
		return VGC_API_STATUS_FAIL;
	CU_ASSERT_FATAL(numHandles == 0U);
	return(VGC_API_STATUS_OK);
}

/*===========================================================================*/
VGC_API_STATUS VGC_API_Cache_CreateObject (VGC_API_Handle *obj_handle)
{
	if (( VGC_API_Cache_CreateObject_Error == true) && (createObjectErrorCounter == VGC_API_Cache_CreateObject_ErrorAfter))
	{
		createObjectErrorCounter = 0;
		return VGC_API_STATUS_FAIL;
	}
	else if ( VGC_API_Cache_CreateObject_Error == true) 
	{
		createObjectErrorCounter++;
	}
	CU_ASSERT_FATAL(numHandles <= MAX_HANDLES);
	numHandles++;
	*obj_handle = numHandles;
	return(VGC_API_STATUS_OK);
}

/*===========================================================================*/
VGC_API_STATUS VGC_API_Cache_DestroyObject (VGC_API_Handle obj_handle)
{
	if (( VGC_API_Cache_DestroyObject_Error == true) && (destroyObjectErrorCounter == VGC_API_Cache_DestroyObject_ErrorAfter))
	{
		destroyObjectErrorCounter = 0;
		return VGC_API_STATUS_FAIL;
	}
	else if ( VGC_API_Cache_DestroyObject_Error == true) 
	{
		destroyObjectErrorCounter++;
	}
	else
	{
		CU_ASSERT_FATAL(obj_handle > 0U);
		CU_ASSERT_FATAL(obj_handle <= MAX_HANDLES);
	}

	numHandles--;
	return(VGC_API_STATUS_OK);
}

/*===========================================================================*/
VGC_API_STATUS VGC_API_Cache_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_Cache_SetClientNotify)
	
	if (( VGC_API_Cache_SetClientNotify_Error == true) && (setClientNotifyErrorCounter == VGC_API_Cache_SetClientNotify_ErrorAfter))
	{
		setClientNotifyErrorCounter = 0;
		return VGC_API_STATUS_FAIL;
	}
	else if ( VGC_API_Cache_SetClientNotify_Error == true) 
	{
		setClientNotifyErrorCounter++;
	}
	
	CU_ASSERT_FATAL(obj_handle > 0U);
	CU_ASSERT_FATAL(obj_handle <= MAX_HANDLES);

	if (pNotify == NULL)
	{
		cacheClientNotify[obj_handle-1U] = NULL;
	}
	else
	{
		ATM_TEST_CU_CHECK_P(cacheClientNotify[obj_handle-1U], NULL);
		cacheClientNotify[obj_handle-1U] = pNotify;
	}
	return(VGC_API_STATUS_OK);
}

/*===========================================================================*/

/*===========================================================================*/
VGC_API_STATUS VGC_API_Cache_SetItem (VGC_API_Handle obj_handle, 
									  uint32_t item_type, 
									  uint32_t *item_filter, 
									  uint32_t item_filter_size)
{
	uint32_t	idx = obj_handle-1;

	if (( VGC_API_Cache_SetItem_Error == true) && (setItemErrorCounter == VGC_API_Cache_SetItem_ErrorAfter))
	{
		setItemErrorCounter = 0;
		return VGC_API_STATUS_FAIL;
	}
	else if ( VGC_API_Cache_SetItem_Error == true) 
	{
		setItemErrorCounter++;
	}
	
	
	CU_ASSERT_FATAL(obj_handle > 0U);
	CU_ASSERT_FATAL(obj_handle <= MAX_HANDLES);
	CU_ASSERT_FATAL(obj_handle <= MAX_HANDLES);

	cacheRequests[idx].item_type = item_type;
	if (item_filter_size > 0U)
	{
		cacheRequests[idx].filter_type = item_filter[0];
		cacheRequests[idx].filter_num = item_filter[1];
	}

	switch (item_type)
	{
	case VGC_API_CACHE_SUBSCRIPTION_BMP_GROUP:
		ServiceIdsGroupHandle = idx;
		break;
	case VGC_API_CACHE_REGION_BLOCK_GROUP:
		RegionGroupHandle = idx;
		break;
	case VGC_API_CACHE_SUBCFG:
		IsPairedHandle = idx;
		break;
	default:
		break;
	}

	return(VGC_API_STATUS_OK);
}


/*===========================================================================*/
VGC_API_STATUS VGC_API_Cache_GetDataProperty(VGC_API_Handle obj_handle, 
											 uint32_t property_id, 
											 uint8_t *data,
											 uint32_t *data_size)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_Cache_GetDataProperty)

	uint32_t	idx = obj_handle-1;
	uint32_t	offset, i;

	CU_ASSERT_FATAL(obj_handle > 0U);
	CU_ASSERT_FATAL(obj_handle <= MAX_HANDLES);

	switch(cacheRequests[idx].item_type)
	{
	case VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT:
			
		if (property_id == VGC_API_CACHE_ITEM_BLOB_DATA)
		{
			ATM_TEST_LOG_REPORT_2("idx %d, filter_num %d", idx, cacheRequests[idx].filter_num  );

			CU_ASSERT_FATAL(cacheRequests[idx].filter_num < ATM_TEST_VGC_NUM_BITMAP_SLOTS);
			for(i = 0; (i < ATM_TEST_VGC_MAX_BITMAP_SIZE) && (i < (*data_size)); i++)

			{

				data[i] = ServicesIds[cacheRequests[idx].filter_num].bitmap[i];

			}

			*data_size = i;
		}
		break;

	case VGC_API_CACHE_SUBSCRIPTION_BMP_GROUP:

		if (property_id == VGC_API_CACHE_ITEM_ACTIVITY_BITMAP_DATA)
		{
			CU_ASSERT_FATAL(*data_size >= (MAX_SUBSCRIPTION_BLOCKS/8));

			data[0] = ActivityBitmap[0];
			data[1] = ActivityBitmap[1];
			ATM_TEST_LOG_REPORT_2("data[0] 0x%x, data[1] 0x%x", data[0], data[1]  );
		}
		break;

	case VGC_API_CACHE_REGION_BLOCK:
		

		if (property_id == VGC_API_CACHE_ITEM_BLOB_DATA)
		{
			CU_ASSERT_FATAL(cacheRequests[idx].filter_num < ATM_TEST_VGC_MAX_BLOCK_NUM);

			offset = ATM_TEST_VGC_BLOCK_SIZE * cacheRequests[idx].filter_num;



			for(i = 0; (i < ATM_TEST_VGC_BLOCK_SIZE) && (i < (*data_size)); i++)

			{

				data[i] = RegionBits[offset+i];

			}

			*data_size = i;

		}
		break;

	default:
		break;
	}

	return(VGC_API_STATUS_OK);
}

/*===========================================================================*/
VGC_API_STATUS VGC_API_Cache_GetValueProperty (VGC_API_Handle obj_handle, 
											   uint32_t property_id,
											   uint32_t *property_value)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_Cache_GetValueProperty)
	SYSTEM_STATUS	status = VGC_API_STATUS_OK;
	uint32_t		idx = obj_handle-1;

	ATM_TEST_CU_CHECK(obj_handle > 0U);
	ATM_TEST_CU_CHECK(obj_handle <= MAX_HANDLES);

	switch(property_id)
	{
	case VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT_BASE_SERVICE_ID_VALUE:		
		CU_ASSERT_FATAL(cacheRequests[idx].item_type == VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT);
		*property_value = ServicesIds[cacheRequests[idx].filter_num].base_ca_service_id;
		break;

	case VGC_API_CACHE_SUBCFG_PAIRING_STATUS_VALUE:
		ATM_TEST_CU_CHECK(cacheRequests[idx].item_type == VGC_API_CACHE_SUBCFG);
		ATM_TEST_CU_CHECK(cacheRequests[idx].filter_num == VGC_API_CACHE_SUBCFG_PAIRING_STATUS);
		*property_value = ViewingCardPaired;
		break;

	default:
		break;
	}
	return status;
}


/*****************************************************************************/
/***********************		test functions	 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void VGC_API_STUB_StartBitmapGroupUpdate(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_StartBitmapGroupUpdate)

	ATM_TEST_LOG_REPORT_0("start");

	/* initialize the activity bitmap */
	ActivityBitmap[0] = 0U;
	ActivityBitmap[1] = 0U;
}

/*===========================================================================*/
void VGC_API_STUB_UpdateBaseServiceID(uint32_t slot_number, uint32_t new_base)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_UpdateBaseServiceID)

	/*ATM_TEST_LOG_REPORT_0("start");*/

	ServicesIds[slot_number].base_ca_service_id = new_base;

	/* update also the activity bitmap which signals latest changed blocks */
	if (slot_number >= 0U && slot_number <= 7U)
	{
		ActivityBitmap[0] |= (0x01U << slot_number);
	}
	if (slot_number >= 8U && slot_number <= 15U)
	{
		ActivityBitmap[1] |= (0x01U << (slot_number % 8U));
	}

}

/*===========================================================================*/
void VGC_API_STUB_UpdateBitmap(uint32_t slot_number, const uint8_t * new_bitmap)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_UpdateBitmap)
	int i;
	
	/*ATM_TEST_LOG_REPORT_1("start slot_number %d", slot_number);*/

	for(i=0; i<ATM_TEST_VGC_MAX_BITMAP_SIZE; i++)
	{
		ServicesIds[slot_number].bitmap[i] = new_bitmap[i];
	}

	/* update also the activity bitmap which signals latest changed blocks */
	if (slot_number >= 0U && slot_number <= 7U)
	{
		ActivityBitmap[0] |= (0x01U << slot_number);
	}
	if (slot_number >= 8U && slot_number <= 15U)
	{
		ActivityBitmap[1] |= (0x01U << (slot_number % 8U));
	}
	/*ATM_TEST_LOG_REPORT_2("ActivityBitmap is now 0x%x 0x%x", ActivityBitmap[1], ActivityBitmap[0]);*/
}

/*===========================================================================*/
void VGC_API_STUB_UpdateRegionBitBlocks(const uint8_t *region_bits, uint8_t length)
{
	length = (length < MAX_CA_REGION_BITMAP_MAX) ? length : MAX_CA_REGION_BITMAP_MAX;
	memcpy(RegionBits, region_bits, length);
	VGC_API_STUB_SetEnableBit(IsEnabled);
}


/*===========================================================================*/
void VGC_API_STUB_NotifyRegionChange(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_NotifyRegionChange)
	VGC_API_STATUS status;
	
	ATM_TEST_LOG_REPORT_0("start");

	CU_ASSERT_FATAL(RegionGroupHandle != ILLEGAL_INDEX);
	CU_ASSERT_FATAL(RegionGroupHandle < MAX_HANDLES);

	status = cacheClientNotify[RegionGroupHandle](RegionGroupHandle+1);
	CU_ASSERT_FATAL(status == VGC_API_STATUS_OK);
}

/*===========================================================================*/
void VGC_API_STUB_NotifySubscriptionChange(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_NotifySubscriptionChange)
	VGC_API_STATUS status;

	ATM_TEST_LOG_REPORT_0("start");

	CU_ASSERT_FATAL(ServiceIdsGroupHandle != ILLEGAL_INDEX);
	CU_ASSERT_FATAL(ServiceIdsGroupHandle < MAX_HANDLES);

	status = cacheClientNotify[ServiceIdsGroupHandle](ServiceIdsGroupHandle+1);
	CU_ASSERT_FATAL(status == VGC_API_STATUS_OK);
}

/*===========================================================================*/
void VGC_API_STUB_NotifyCardReady(bool is_ready)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_NotifyCardReady)
	VGC_API_STATUS status;

	ATM_TEST_LOG_REPORT_1("start %d", is_ready);

	if(is_ready){
		ViewingCardReady = VGC_YES;
	}
	else{
		ViewingCardReady = VGC_NO;
	}
}

/*===========================================================================*/
void VGC_API_STUB_NotifyCardPaired(bool is_paired)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_NotifyCardPaired)
	VGC_API_STATUS status;

	ATM_TEST_LOG_REPORT_1("start %d", is_paired);

	if(is_paired){
		ViewingCardPaired = VGC_YES;
	}
	else{
		ViewingCardPaired = VGC_NO;
	}

	CU_ASSERT_FATAL(IsPairedHandle != ILLEGAL_INDEX);
	CU_ASSERT_FATAL(IsPairedHandle < MAX_HANDLES);

	status = cacheClientNotify[IsPairedHandle](IsPairedHandle+1);
	CU_ASSERT_FATAL(status == VGC_API_STATUS_OK);
}

/*===========================================================================*/
void VGC_API_STUB_SetEnableBit(bool enabled)
{
	IsEnabled = enabled;
	if(enabled == true)
	{
		RegionBits[37] = RegionBits[37] | 0x80U;
	}
	else
	{
		RegionBits[37] = RegionBits[37] & 0x7FU;
	}
}

/*===========================================================================*/
void VGC_API_STUB_RegionBitSet(uint16_t edit_bit)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_RegionBitSet)

    uint16_t array_ind;
    uint8_t  bit_pos;

    array_ind = edit_bit / 8U;
    bit_pos   = edit_bit % 8U;

    RegionBits[array_ind] |= (1 << bit_pos);
}


/*===========================================================================*/
void VGC_API_STUB_RegionBitClear(uint16_t edit_bit)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(VGC_API_STUB_RegionBitClear)

    uint16_t array_ind;
    uint8_t  bit_pos;

    array_ind = edit_bit / 8U;
    bit_pos   = edit_bit % 8U;

    RegionBits[array_ind] &= ~(1 << bit_pos);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

