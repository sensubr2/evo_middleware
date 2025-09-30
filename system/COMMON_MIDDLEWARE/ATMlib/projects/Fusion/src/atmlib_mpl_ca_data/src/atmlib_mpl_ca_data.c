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
#include "string.h"

/* project include files */
#include "atm_debug.h"
#include "atmlib_mpl_ca_data.h"
#include "vgc_api.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_CA_DATA_CALLBACKS			2U
#define MAX_BLOCK_SIZE					32U
#define MAX_NUM_BITMAP_SLOTS			16U


/* CA service boundaries are cashed instead of calculating them over each time  */
typedef struct CACHED_CA_SERVICE_BOUNDARIES_
{
	uint32_t	min_service_id;
	uint32_t	max_service_id;
	uint32_t	min_block_idx;
	uint32_t	max_block_idx;
	bool		need_to_update;
}CACHED_CA_SERVICE_BOUNDARIES;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

#define ILLEGAL_VGC_HANDLE	(0xFFFFFFFFU)
/*****************************************************************************\
  \Variables
\*****************************************************************************/


static CACHED_CA_SERVICE_BOUNDARIES		CaServiceBoundaries;

static VGC_API_Handle					SubscriberCfgHandle = ILLEGAL_VGC_HANDLE;
static VGC_API_Handle					RegionGroupHandle = ILLEGAL_VGC_HANDLE;
static VGC_API_Handle					ServiceGroupHandle = ILLEGAL_VGC_HANDLE;

static bool								isSubscriberCfgNotify = false; /* Keep notify indicators */
static bool								isRegionGroupNotify = false;
static bool								isServiceGroupNotify = false;

static ATMLIB_MPL_CA_DATA_CALLBACK		CaDataChangeNotifier[MAX_CA_DATA_CALLBACKS];
static uint8_t							NumNotifiers;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS IsValidCaCache(uint32_t *pIsValid);
static SYSTEM_STATUS RefreshCaServiceBoundaries(uint8_t minBlock, uint8_t maxBlock);

static uint8_t FirstBitPos(uint8_t byte);
static uint8_t LastBitPos(uint8_t byte);
static uint8_t ReadBit(const uint8_t *data, uint8_t *pos, uint8_t *bit_pos);

static void SendClientsNotifications(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE data_type);

static VGC_API_STATUS RegionBlocksCallback(VGC_API_Handle	obj_handle);
static VGC_API_STATUS CaServiceBlocksCallback(VGC_API_Handle	obj_handle);
static VGC_API_STATUS SubscriberCfgCallback( VGC_API_Handle obj_handle);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Init)
	VGC_API_STATUS status;
	uint8_t		 i;

	ATM_LOG_LOW_REPORT_0("start");

	status = VGC_API_Init();
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

	CaServiceBoundaries.min_service_id = 0xffffffffU;
	CaServiceBoundaries.max_service_id = 0U;
	CaServiceBoundaries.min_block_idx = 0xffffffffU;
	CaServiceBoundaries.max_block_idx = 0U;
	CaServiceBoundaries.need_to_update = true;

	NumNotifiers = 0U;
	for (i = 0U; i < MAX_CA_DATA_CALLBACKS; i++)
	{
		CaDataChangeNotifier[i] = NULL;
	}

	ATM_EXIT_POINT
	return((status == VGC_API_STATUS_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Term)
	VGC_API_STATUS status;

	ATM_LOG_LOW_REPORT_0("start");

	status = VGC_API_Term();
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

	ATM_EXIT_POINT
	return(SYSTEM_STATUS_IS_OK(status) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}


/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Register(void)

{

	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Register)

	VGC_API_STATUS	status;

	uint32_t		filterArray[2] = {VGC_API_CACHE_INDEX_FILTER, VGC_API_CACHE_SUBCFG_PAIRING_STATUS};



	ATM_LOG_LOW_REPORT_0("start");



	status = VGC_API_Cache_CreateObject(&SubscriberCfgHandle);
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

	status = VGC_API_Cache_CreateObject(&RegionGroupHandle);
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

	status = VGC_API_Cache_CreateObject(&ServiceGroupHandle);
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

	status = VGC_API_Cache_SetClientNotify(SubscriberCfgHandle, SubscriberCfgCallback);
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
	isSubscriberCfgNotify = true;

	status = VGC_API_Cache_SetItem(SubscriberCfgHandle,
									VGC_API_CACHE_SUBCFG,
									filterArray,
									sizeof(filterArray)/sizeof(filterArray[0]));
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);


	ATM_EXIT_POINT

	return((status == VGC_API_STATUS_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);

}



/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Unregister(void)

{

	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Unregister)

	VGC_API_STATUS status;



	ATM_LOG_LOW_REPORT_0("start");

	if (isSubscriberCfgNotify)
	{
		status = VGC_API_Cache_SetClientNotify(SubscriberCfgHandle, NULL);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
		isSubscriberCfgNotify = false;
	}

	if (isRegionGroupNotify)
	{
		status = VGC_API_Cache_SetClientNotify(RegionGroupHandle, NULL);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
		isRegionGroupNotify = false;
	}

	if (isServiceGroupNotify)
	{
		status = VGC_API_Cache_SetClientNotify(ServiceGroupHandle, NULL);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
		isServiceGroupNotify = false;
	}

	status = VGC_API_Cache_DestroyObject(RegionGroupHandle);
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
	RegionGroupHandle = ILLEGAL_VGC_HANDLE;

	status = VGC_API_Cache_DestroyObject(ServiceGroupHandle);
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
	ServiceGroupHandle = ILLEGAL_VGC_HANDLE;

	status = VGC_API_Cache_DestroyObject(SubscriberCfgHandle);
	ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
	SubscriberCfgHandle = ILLEGAL_VGC_HANDLE;


	ATM_EXIT_POINT

	return((status == VGC_API_STATUS_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);

}




/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_RegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_RegisterCallback)
	SYSTEM_STATUS	status = ATM_STATUS_OK;
	VGC_API_STATUS	vgc_status;
	uint32_t		isCaValid = VGC_NO;
	uint8_t			i;

	ATM_LOG_LOW_REPORT_0("start");

	ATM_XERR_CHECK_RAISE(callback != NULL, status, ATM_STATUS_INVALID_PARAMS);

	ATM_XERR_CHECK_RAISE(NumNotifiers < MAX_CA_DATA_CALLBACKS, status, ATM_STATUS_ERROR);

	if (NumNotifiers == 0U)
	{
		/* register for notifications over CA service and region groups */
		vgc_status = VGC_API_Cache_SetClientNotify(RegionGroupHandle, RegionBlocksCallback);
		ATM_XERR_CHECK_RAISE_P(vgc_status, VGC_API_STATUS_OK, status, ATM_STATUS_ERROR);
		isRegionGroupNotify = true;

		vgc_status = VGC_API_Cache_SetClientNotify(ServiceGroupHandle, CaServiceBlocksCallback);
		ATM_XERR_CHECK_RAISE_P(vgc_status, VGC_API_STATUS_OK, status, ATM_STATUS_ERROR);
		isServiceGroupNotify = true;

		vgc_status = VGC_API_Cache_SetItem(RegionGroupHandle,
											VGC_API_CACHE_REGION_BLOCK_GROUP,
											NULL, 0U);
		ATM_XERR_CHECK_RAISE_P(vgc_status, VGC_API_STATUS_OK, status, ATM_STATUS_ERROR);

		vgc_status = VGC_API_Cache_SetItem(ServiceGroupHandle,
											VGC_API_CACHE_SUBSCRIPTION_BMP_GROUP,
											NULL, 0U);
		ATM_XERR_CHECK_RAISE_P(vgc_status, VGC_API_STATUS_OK, status, ATM_STATUS_ERROR);
	}


	status = IsValidCaCache(&isCaValid);
	/* do not abort here on status */

	for (i = 0U; i < MAX_CA_DATA_CALLBACKS; i++)
	{
		if ( CaDataChangeNotifier[i] == NULL )
		{
			NumNotifiers++;
			CaDataChangeNotifier[i] = callback;

			if ( SYSTEM_STATUS_IS_OK(status) && (isCaValid == VGC_YES))
			{	/* notify the Client that the ca data is ready */
				ATM_LOG_LOW_REPORT_0("notifying paired card is ready");
				callback(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED);
			}
			break;
		}
	}

	ATM_XERR_CHECK_RAISE(i < MAX_CA_DATA_CALLBACKS, status, ATM_STATUS_OUT_OF_RESOURCES);
	status = ATM_STATUS_OK;

	ATM_EXIT_POINT
	return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_UnRegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_UnRegisterCallback)
	SYSTEM_STATUS  status = ATM_STATUS_OK;
	VGC_API_STATUS vgc_status;
	uint8_t			i;

	ATM_LOG_LOW_REPORT_0("start");

	ATM_XERR_CHECK_RAISE(NumNotifiers > 0U, status, ATM_STATUS_ERROR);

	for (i = 0U; i < MAX_CA_DATA_CALLBACKS; i++)
	{
		if (CaDataChangeNotifier[i] == callback)
		{
			CaDataChangeNotifier[i] = NULL;
			NumNotifiers--;
			break;
		}
	}

	ATM_XERR_CHECK_RAISE((i < MAX_CA_DATA_CALLBACKS), status, ATM_STATUS_INVALID_PARAMS);

	/* if no registered client, unregister CA cache notifications */
	if (NumNotifiers == 0U)
	{
		if (isRegionGroupNotify)
		{
			vgc_status = VGC_API_Cache_SetClientNotify(RegionGroupHandle, NULL);
			ATM_XDEBUG_CHECK_P(vgc_status, VGC_API_STATUS_OK);
			isRegionGroupNotify = false;
		}

		if (isServiceGroupNotify)
		{
			vgc_status = VGC_API_Cache_SetClientNotify(ServiceGroupHandle, NULL);
			ATM_XDEBUG_CHECK_P(vgc_status, VGC_API_STATUS_OK);
			isServiceGroupNotify = false;
		}
	}

	ATM_EXIT_POINT
	return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCARegionBits(uint16_t start_location, uint8_t length, uint32_t *region_bits)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_GetCARegionBits)
	SYSTEM_STATUS	status = ATM_STATUS_OK;
	SYSTEM_STATUS	temp_status;
	VGC_API_Handle	RegionSlotHandle = ILLEGAL_VGC_HANDLE;
	uint32_t		filterArray[2] = {VGC_API_CACHE_INDEX_FILTER, 0U}; /* {filter type, block index}*/
	uint32_t		blockIdx; /* [0..3] */
	uint32_t		blockSize = MAX_BLOCK_SIZE;
	uint32_t		startOffset;
	uint32_t		isValidCaData;
	uint8_t			bit;
	uint8_t			pos;
	uint8_t			bit_pos;
	uint8_t			i;
	uint8_t			singleBlock[MAX_BLOCK_SIZE];

	ATM_LOG_MIL_2("start, start_location: %d, length: %d", start_location, length);

	*region_bits = 0U;

	/* check for valid CA cache - In case of non-paired card, do not read new CA data */
	status = IsValidCaCache(&isValidCaData);
	ATM_XERR_CHECK_RAISE_S( SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_S( isValidCaData == VGC_YES, status, ATM_STATUS_NON_PAIRED_CARD);

	/* requested bits are limited for ulong */
	ATM_XERR_CHECK_RAISE(length <= 32U, status, ATM_STATUS_INVALID_PARAMS);

	/* get block index of the first bit */
	blockIdx = ((uint32_t)start_location) / (8U*MAX_BLOCK_SIZE);

	/* get block index of the last bit */
	filterArray[1] = (((uint32_t)start_location) + ((uint32_t)length-1U)) / (8U*MAX_BLOCK_SIZE);

	/* requested bits must not exceed a single block */
	ATM_XERR_CHECK_RAISE_P(blockIdx, filterArray[1], status, ATM_STATUS_INVALID_PARAMS);

	/* retrieve the relevant block from CA cache */
	status = VGC_API_Cache_CreateObject(&RegionSlotHandle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

	status = VGC_API_Cache_SetItem(RegionSlotHandle,
									VGC_API_CACHE_REGION_BLOCK,
									filterArray,
									sizeof(filterArray)/sizeof(filterArray[0]));
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

	status = VGC_API_Cache_GetDataProperty(RegionSlotHandle,
											VGC_API_CACHE_ITEM_BLOB_DATA,
											singleBlock,
											&blockSize);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

	/* get the relevant bits from the retrieved block */
	startOffset = blockIdx * (8U * MAX_BLOCK_SIZE);
	pos = (uint8_t)((start_location - startOffset) / 8U);
	bit_pos = (uint8_t)((start_location - startOffset) % 8U);

	ATM_LOG_MIL_2("get from byte %d, start bit %d", pos, bit_pos);

	for (i=0U; i<length; i++)
	{
		bit = ReadBit(singleBlock, &pos, &bit_pos);
		*region_bits = ((*region_bits) << 1) + bit;
	}

	ATM_LOG_MIL_1("region_bits: %d", *region_bits);

	ATM_EXIT_POINT
	if (RegionSlotHandle != ILLEGAL_VGC_HANDLE)
	{
		temp_status = VGC_API_Cache_DestroyObject(RegionSlotHandle);
		status = (SYSTEM_STATUS_IS_OK(status)) ? temp_status : status;
	}

	return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(uint32_t *min_service_id, uint32_t *max_service_id)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries)
	SYSTEM_STATUS		status = ATM_STATUS_OK;
	uint8_t				activityBitmap[MAX_NUM_BITMAP_SLOTS/8U];
	uint32_t			bitmapSize = sizeof(activityBitmap);
	uint32_t			isValidCaData;
	uint8_t				newMinBlock = 0xFFU;
	uint8_t				newMaxBlock = 0xFFU;

	ATM_LOG_LOW_REPORT_0("start");

	/* init with latest boundary values */
	*min_service_id = CaServiceBoundaries.min_service_id;
	*max_service_id = CaServiceBoundaries.max_service_id;


	if ( CaServiceBoundaries.need_to_update )
	{
		/* In case of non-paired card, do not read new CA data */
		status = IsValidCaCache(&isValidCaData);
		ATM_XERR_CHECK_RAISE_S( SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_NOT_FOUND);
		ATM_XERR_CHECK_RAISE_S( isValidCaData == VGC_YES, status, ATM_STATUS_NON_PAIRED_CARD);

		status = VGC_API_Cache_GetDataProperty(ServiceGroupHandle,
										   VGC_API_CACHE_ITEM_ACTIVITY_BITMAP_DATA,
										   activityBitmap,
										   &bitmapSize);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

		ATM_XERR_CHECK_RAISE_P(bitmapSize, (MAX_NUM_BITMAP_SLOTS/8U), status, ATM_STATUS_ERROR);

		newMinBlock = FirstBitPos(activityBitmap[0]); /* first byte block indexes: [7..0] */

		if (newMinBlock == 0xFFU)
		{
			newMinBlock = FirstBitPos(activityBitmap[1]) + 8U; /* second byte block indexes [15..8] */
		}

		newMaxBlock = LastBitPos(activityBitmap[1]) + 8U; /* indexes [15..8] */
		if (newMaxBlock == 0xFFU)
		{
			newMaxBlock = LastBitPos(activityBitmap[0]); /* indexes [7..0] */
		}

		ATM_XERR_CHECK_RAISE(newMinBlock <= newMaxBlock, status, ATM_STATUS_ERROR);

		ATM_LOG_LOW_REPORT_2("newMinBlock %d, newMaxBlock %d", newMinBlock, newMaxBlock);

		ATM_LOG_LOW_REPORT_2("old min block %d, old max block %d",
					CaServiceBoundaries.min_block_idx, CaServiceBoundaries.max_block_idx);


		if ( (newMinBlock <= CaServiceBoundaries.min_block_idx) ||
			 (newMaxBlock >= CaServiceBoundaries.max_block_idx))
		{
			/* change is not within current boundaries, need to update */
			status = RefreshCaServiceBoundaries(newMinBlock, newMaxBlock);
			ATM_XERR_AB_P(status, ATM_STATUS_OK);

			*min_service_id = CaServiceBoundaries.min_service_id;
			*max_service_id = CaServiceBoundaries.max_service_id;
		}

		CaServiceBoundaries.need_to_update = false;
	}

	ATM_EXIT_POINT

	ATM_LOG_LOW_REPORT_2("min_service_id: %d, max_service_id: %d", *min_service_id, *max_service_id);

	return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_CheckExistsServiceId(uint32_t ca_service_id, bool *is_exists)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_CheckExistsServiceId)
	SYSTEM_STATUS		status = ATM_STATUS_OK;
	SYSTEM_STATUS		temp_status = ATM_STATUS_OK;
	VGC_API_Handle		subscribeBmpHandle = ILLEGAL_VGC_HANDLE;
	bool				isFound = false;
	bool				searchNeeded = true;
	uint32_t			filterArray[2] = {VGC_API_CACHE_INDEX_FILTER, 0U}; /* {filter type, block index}*/
	uint32_t			baseId = 0U;
	uint32_t			blockSize = MAX_BLOCK_SIZE;
	uint32_t			minBlock = 0U;
	uint32_t			maxBlock = MAX_NUM_BITMAP_SLOTS;
	uint32_t			isValidCaData;
	uint32_t			bytePos;
	uint32_t			bitPos;
	uint8_t				mask;
	uint8_t				singleBlock[MAX_BLOCK_SIZE];

	*is_exists = false;

	ATM_LOG_LOW_REPORT_1("Start, ca_service_id: %d", ca_service_id);

	/* In case of non-paired card, do not read new CA data */
	status = IsValidCaCache(&isValidCaData);
	ATM_XERR_CHECK_RAISE_S( SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_S( isValidCaData == VGC_YES, status, ATM_STATUS_NON_PAIRED_CARD);

	if (CaServiceBoundaries.need_to_update == false)
	{
		if ( (ca_service_id < CaServiceBoundaries.min_service_id) ||
			 (ca_service_id > CaServiceBoundaries.max_service_id))
		{
			searchNeeded = false;
			ATM_LOG_LOW_REPORT_2("requested ca_service_id is out of boundary [%d, %d]",
								CaServiceBoundaries.min_service_id,
								CaServiceBoundaries.max_service_id);
		}
		else
		{
			minBlock = CaServiceBoundaries.min_block_idx;
			maxBlock = CaServiceBoundaries.max_block_idx;
		}
	}

	/* look for the bitmap slot of the requested service id in relevant range of slots */
	filterArray[1] = minBlock;

	while (searchNeeded && (isFound == false) && (filterArray[1] <= maxBlock))
	{
		status = VGC_API_Cache_CreateObject(&subscribeBmpHandle);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

		status = VGC_API_Cache_SetItem(subscribeBmpHandle,
										VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT,
										filterArray,
										sizeof(filterArray)/sizeof(filterArray[0]));
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

		/* get base of current slot */
		status = VGC_API_Cache_GetValueProperty(subscribeBmpHandle,
									VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT_BASE_SERVICE_ID_VALUE,
									&baseId);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

		ATM_LOG_LOW_REPORT_2("baseId %d, slot index %d", baseId, filterArray[1]);

		if ( (ca_service_id >= baseId) &&
			 (ca_service_id < (baseId + (MAX_BLOCK_SIZE * 8U))))
		{
			isFound = true;
		}
		else
		{
			status = VGC_API_Cache_DestroyObject(subscribeBmpHandle);
			ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);
			subscribeBmpHandle = ILLEGAL_VGC_HANDLE;
			filterArray[1]++; /* move to next slot index */
		}
	}

	if ( isFound )
	{
		/* requested service id found, check if it is enabled or not */
		status = VGC_API_Cache_GetDataProperty(subscribeBmpHandle,
											VGC_API_CACHE_ITEM_BLOB_DATA,
											singleBlock,
											&blockSize);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

		bytePos = (ca_service_id - baseId)/ 8U;
		bitPos = (ca_service_id - baseId) % 8U;
		mask = (uint8_t)(1U << bitPos);

		*is_exists = ((singleBlock[bytePos] & mask) != 0U) ? true : false;

		ATM_LOG_LOW_REPORT_3("bytePos %d, bitPos %d, is_exists %d", bytePos, bitPos, *is_exists);
	}

	ATM_EXIT_POINT
	if (subscribeBmpHandle != ILLEGAL_VGC_HANDLE)
	{
		temp_status = VGC_API_Cache_DestroyObject(subscribeBmpHandle);
		status = (SYSTEM_STATUS_IS_OK(status)) ? temp_status : status;
	}

	return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : status);
}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_IsPairedCacheAvailable(bool *pIsValidCache)
{
	SYSTEM_STATUS	status;
	uint32_t		isValidCaData;

	status = IsValidCaCache(&isValidCaData);

	*pIsValidCache = SYSTEM_STATUS_IS_OK(status) ? true: false;
	if (*pIsValidCache == true)
	{
		*pIsValidCache = (isValidCaData == VGC_YES) ? true: false;
	}

	return ATM_STATUS_OK;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static SYSTEM_STATUS RefreshCaServiceBoundaries(uint8_t minBlock, uint8_t maxBlock)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RefreshCaServiceBoundaries)
	SYSTEM_STATUS		status = ATM_STATUS_OK;
	SYSTEM_STATUS		temp_status;
	VGC_API_Handle		slotHandle = ILLEGAL_VGC_HANDLE;
	bool				boundaryFound = false;
	uint32_t			filterArray[2] = {VGC_API_CACHE_INDEX_FILTER, 0U}; /* {filter type, block index}*/
	uint32_t			blockSize = MAX_BLOCK_SIZE;
	uint32_t			baseId;
	uint32_t			i;
	uint32_t			j;
	uint8_t				bitPos = 0xFFU;
	uint8_t				singleBlock[MAX_BLOCK_SIZE];

	ATM_LOG_LOW_REPORT_0("start");

	/* get minimum boundary */
	for (i = minBlock; (i < MAX_NUM_BITMAP_SLOTS) && (!boundaryFound); i++)
	{
		status = VGC_API_Cache_CreateObject(&slotHandle);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

		filterArray[1] = i;
		status = VGC_API_Cache_SetItem(slotHandle,
									VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT,
									filterArray,
									sizeof(filterArray)/sizeof(filterArray[0]));
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

		/* get first bit from current block */
		status = VGC_API_Cache_GetDataProperty(slotHandle,
											VGC_API_CACHE_ITEM_BLOB_DATA,
											singleBlock,
											&blockSize);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

		bitPos = 0xFFU;
		for (j = 0U; (j < MAX_BLOCK_SIZE) && (bitPos == 0xFFU); j++)
		{
			bitPos = FirstBitPos(singleBlock[j]);
		}

		if ( bitPos != 0xFFU)
		{
			/* found first bit */
			boundaryFound = true;

			/* add bit offset for the relevant byte pos */
			j--;
			bitPos += ( (uint8_t)j * 8U);
			ATM_LOG_LOW_REPORT_3("Min boundary: block index %d, byte index %d, bitPos %d ", i, j, bitPos);

			/* get base service id of first slot */
			status = VGC_API_Cache_GetValueProperty(slotHandle,
									VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT_BASE_SERVICE_ID_VALUE,
									&baseId);
			ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

			CaServiceBoundaries.min_service_id = baseId + bitPos;
			CaServiceBoundaries.min_block_idx = i;
		}

		status = VGC_API_Cache_DestroyObject(slotHandle);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
		slotHandle = ILLEGAL_VGC_HANDLE;
	}

	/* get maximum boundary */
	boundaryFound = false;
	for (i = maxBlock; (!boundaryFound); i--)
	{
		status = VGC_API_Cache_CreateObject(&slotHandle);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

		filterArray[1] = i;
		status = VGC_API_Cache_SetItem(slotHandle,
										VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT,
										filterArray,
										sizeof(filterArray)/sizeof(filterArray[0]));
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

		/* get last bit from last block */
		status = VGC_API_Cache_GetDataProperty(slotHandle,
											VGC_API_CACHE_ITEM_BLOB_DATA,
											singleBlock,
											&blockSize);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

		bitPos = 0xFFU;
		for (j = MAX_BLOCK_SIZE; ((j > 0U) && (bitPos == 0xFFU)); j--)
		{
			bitPos = LastBitPos(singleBlock[j-1U]);
		}

		if ( bitPos != 0xFFU)
		{
			/* found last bit */
			boundaryFound = true;

			/* add bit offset for the relevant byte pos */
			bitPos += ((uint8_t)j * 8U);
			ATM_LOG_LOW_REPORT_3("Max boundary: block index %d, byte index %d, bitPos %d ", i, j, bitPos);

			/* get base service id of last slot */
			status = VGC_API_Cache_GetValueProperty(slotHandle,
										VGC_API_CACHE_SUBSCRIPTION_BMP_SLOT_BASE_SERVICE_ID_VALUE,
										&baseId);
			ATM_XERR_AB_P(status, VGC_API_STATUS_OK);

			CaServiceBoundaries.max_service_id = baseId + bitPos;
			CaServiceBoundaries.max_block_idx = i;
		}
		status = VGC_API_Cache_DestroyObject(slotHandle);
		ATM_XERR_AB_P(status, VGC_API_STATUS_OK);
		slotHandle = ILLEGAL_VGC_HANDLE;
	}

	ATM_EXIT_POINT

	if (slotHandle != ILLEGAL_VGC_HANDLE)
	{
		temp_status = VGC_API_Cache_DestroyObject(slotHandle);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR;
	}

	return (SYSTEM_STATUS_IS_OK(status) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}


/*---------------------------------------------------------------------------*/
/** @brief Find the first '1' bit in a byte
    @param[in] byte		The byte
    @return The first '1' bit pos in the byte, or 0xFF if the byte is 0.
*/
static uint8_t FirstBitPos(uint8_t byte)
/*---------------------------------------------------------------------------*/
{
	uint8_t pos=0U;

	while ( ((byte & 0x01U) == 0U) && (pos < 8U) )
	{
		pos++;
		byte = byte >> 1U;
	}
	pos = (pos < 8U) ? pos : 0xffU;
	return(pos);
}

/*---------------------------------------------------------------------------*/
/** @brief Fined the last '1' bit in a byte
    @param[in] byte		The byte
    @return The last '1' bit pos in the byte, or 0xFF if the byte is 0.
*/
static uint8_t LastBitPos(uint8_t byte)
/*---------------------------------------------------------------------------*/
{
	uint8_t	 pos=8U;
	uint32_t temp;

	while ( ((byte & 0x80U) != 0x80U) && (pos > 0U) )
	{
		pos--;
		temp = (uint32_t)byte;
		byte = (uint8_t)(temp << 1U);
	}
	pos = (pos >= 8U) ? (pos-1U) : (0xffU);
	return(pos);
}


/*---------------------------------------------------------------------------*/
/** @brief Return a bit from a data buffer, and increment the position in the buffer.
    @param[in] data				The Data buffer
    @param[in, out] pos			Byte position in the data array
    @param[in, out] bit_pos		Bit position inside a certain byte
    @return The bit
*/
static uint8_t ReadBit(const uint8_t *data, uint8_t *pos, uint8_t *bit_pos)
/*---------------------------------------------------------------------------*/
{
	uint8_t bit;

	bit = (uint8_t)((data[(*pos)] >> (*bit_pos)) & 0x01U);
	if (*bit_pos >= 7U)
	{
		*bit_pos = 0U;
		(*pos)++;
	}
	else
	{
		(*bit_pos)++;
	}

	return(bit);
}


/*---------------------------------------------------------------------------*/
/** @brief Check if the currect CA cache is of a valid card
    @param[out] pIsValid
	@return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS IsValidCaCache(uint32_t *pIsValid)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(IsValidCaCache)
	SYSTEM_STATUS	status;

	*pIsValid = VGC_NO;

	status = VGC_API_Cache_GetValueProperty(SubscriberCfgHandle,
									VGC_API_CACHE_SUBCFG_PAIRING_STATUS_VALUE,
									pIsValid);
	ATM_LOG_LOW_REPORT_2("is paired %d, return status 0x%x", *pIsValid, status);

	return(SYSTEM_STATUS_IS_OK(status) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}


/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] data_type
    @return None
*/
static void SendClientsNotifications(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE data_type)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(SendClientsNotifications)
	uint8_t		   i;

	ATM_LOG_LOW_REPORT_1("start, data_type = %d", data_type);
	for (i=0U; i<MAX_CA_DATA_CALLBACKS; i++)
	{
		if (CaDataChangeNotifier[i] != NULL)
		{
			CaDataChangeNotifier[i](data_type);
		}
	}
}

/*****************************************************************************/
/***********************		Callback functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static VGC_API_STATUS RegionBlocksCallback(VGC_API_Handle	obj_handle)
{
	ATM_DEBUG_DEFINE_FUNC(RegionBlocksCallback)

	ATM_LOG_LOW_REPORT_1("start, obj_handle = %d", obj_handle);

	SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_REGION_BITS_CHANGED);
	return(VGC_API_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static VGC_API_STATUS CaServiceBlocksCallback(VGC_API_Handle	obj_handle)
{
	ATM_DEBUG_DEFINE_FUNC(CaServiceBlocksCallback)

	ATM_LOG_LOW_REPORT_1("start, obj_handle = %d", obj_handle);

	CaServiceBoundaries.need_to_update = true;
	SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CA_SERVICE_ID_CHANGED);
	return(VGC_API_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
static VGC_API_STATUS SubscriberCfgCallback( VGC_API_Handle obj_handle)
{
	ATM_DEBUG_DEFINE_FUNC(SubscriberCfgCallback)

	ATM_LOG_LOW_REPORT_1("start, obj_handle = %d", obj_handle);

	SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED);
	return(VGC_API_STATUS_OK);
}


