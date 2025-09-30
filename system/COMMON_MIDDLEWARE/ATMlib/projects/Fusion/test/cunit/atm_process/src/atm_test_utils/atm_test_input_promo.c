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
#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_test_input_promo.h"
#include "mhc_stub.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_PROMO_PAYLOAD         75000U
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

#define END_TIME_SIZE 5U

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static uint8_t  PromoPayload[MAX_PROMO_PAYLOAD];
static uint32_t PromoSize = 0;
static uint32_t ModuleVersion = 1;

/* Campaign: Version == 0, Application Id == 1, Collection ID  == 1234567890, Extension Class Id  == 1
 * Instance: UPID == 5678, Content Descriptor Length == 19, Encoding profile = 0x00, 0xB4, 0x40, 0x00
 * Rules: 1 (bool)*/
static uint8_t BasePromo_1[] = {
		0x10,                   /* syntaxVersion */
        0x00, 0x00, 0x00, 0x1F, /* promo_cache_offset */
        /* PROMO INDEX */
		0x00, 0x03,             /* numPromos = 3 */
		0x01, 0x01,             /* Promo ID 1 */
		0x00, 0x05,             /* promoLength 1 promo byte */
		0x00, 0x00, 0x00, 0x00, /* byteOffset */
        0x01, 0x02,             /* Promo ID 2 */
        0x00, 0x06,             /* promoLength 2 promo bytes */
        0x00, 0x00, 0x00, 0x05, /* byteOffset */
        0x01, 0x03,             /* Promo ID 3 */
        0x00, 0x07,             /* promoLength 3 promo bytes */
        0x00, 0x00, 0x00, 0x0B, /* byteOffset */
        /* PROMO CACHE */
        /* First module */
		0x01, 0x01,             /* Promo ID 1 */
		0x00, 0x01,             /* promoLength 1 promo byte */
		0x11,                   /* promo byte */
        /* 2nd module */
        0x01, 0x02,             /* Promo ID 2 */
        0x00, 0x02,             /* promoLength 2 promo bytes */
        0x11, 0x22,             /* promo bytes */
        /* 3rd module */
        0x01, 0x03,             /* Promo ID 3 */
        0x00, 0x03,             /* promoLength 3 promo bytes */
        0x11, 0x22,0x33         /* promo bytes */
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void AddLiveCampaign (uint32_t campaign_id);

static void AddCampaignsByAppearances(int appearances, uint8_t *campaign);
static void ChangeLimitationManifest(uint8_t limitation_type, ATM_TEST_UTILS_LIMIT_CHANGE *limitation_data);

static void	LongToBytes(uint8_t *target, uint32_t source);
static void	ShortToBytes(uint8_t *target, uint16_t source);
static void SetCampaignId(uint32_t campaign_id);




/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		Public functions 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_INPUT_PROMO_SendPromo(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PROMO_SendPromo)
	MHC_API_MODULE_DATA data;
	int					client_id = MHC_STUB_CLIENT_ID_PROMO;	/* define ID as defined in the MHC stub */

	ATM_TEST_LOG_REPORT_0("Start");

    MHC_STUB_SendSessionACVersionChanged(client_id);    
	ATM_TEST_Time_Delay(3, 0);

	/* send version change notification */
	data.version = ModuleVersion++;
	MHC_STUB_SendModlueVersionChanged(client_id, &data);
	ATM_TEST_Time_Delay(3, 0);

	MHC_STUB_SandAppFound();
	ATM_TEST_Time_Delay(3, 0);
    
	/* create a data structure to send via MHC stub */
    PromoSize = sizeof(BasePromo_1);    
    memcpy(PromoPayload,BasePromo_1,PromoSize);

    
	data.data = PromoPayload;
	data.data_length.msb = 0;
	data.data_length.lsb = PromoSize;
	MHC_STUB_SendModuleOpened(client_id, &data);
	ATM_TEST_Time_Delay(5, 0);

	ATM_TEST_LOG_REPORT_0("End");
}



/*===========================================================================*/

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/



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



