/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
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
#include <string.h>

/* project include files */
#include "asm_debug.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_vgv.h"
#include "asmlib_mpl_api.h"
#include "asm_common_internal.h"

/* system include files */
#include "nds/xstd.h"
#include "string.h"

#include "apitype.h"
#include "apicagen.h"
#include "apicaprv.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASM_CONFIG_SECTION_VGV_SUBSCRIPTION             "ASM_CONFIG_SECTION_VGV_SUBSCRIPTION"
#define ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_KEY           "ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER"
#define ASM_VGV_SUBSCRIPTION_BIT_NUMBER_KEY             "LDAI_SUBSCRIPTION_BIT_START_LOCATION"
#define ASM_VGV_SUBSCRIPTION_BIT_VALUE_KEY              "LDAI_SUBSCRIPTION_BIT_VALUE"
#define ASM_VGV_CHECK_SUBSCRIPTION_BIT_IN_CARD          "ENABLE_SMARTCARD_ACCESS_TO_READ_BITS"
#define ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_DEFAULT       (1U)
#define ASM_VGV_SUBSCRIPTION_BIT_NUMBER_DEFAULT         (303U)
#define ASM_VGV_SUBSCRIPTION_BIT_VALUE                  (1U)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define MAX_BLOCK_SIZE                  32U

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

static bool AsmMplVgvInitialized = false;

static ASMLIB_SUBSCRIPTION_STATUS AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

typedef struct  LDAI_SUBSCRIPTION_BIT_CONFIG_DATA_
{
    uint32_t blockNumber;
    uint32_t bitNumber;
    uint32_t value;
}LDAI_SUBSCRIPTION_BIT_CONFIG_DATA;

static LDAI_SUBSCRIPTION_BIT_CONFIG_DATA    LDAIAsmSubscriptionBitData;

/*#Config used to confirm whether Smartcard access is required to read/get update on CA Data.
  #If value is TRUE  : Smartcard access Enabled. CA Callback will be registered with VGV
                       and bit values will be read from SC.
  #If value is FALSE : Smartcard access Disabled.*/
static bool     isSmartCardAccessEnabled;

/*@brief : Used to identify whether ASM_SESSION_Init is intialised or not.
           by default the value is set to false and the value will be changed in
           ASM_MPL_VGV_NotifySessionReady() function.
  If Value is TRUE  : Subscription status update notification will be sent to ASM Main thread.
  If Value is FALSE : Subscription status update notification will be kept in pending state
                      and handle it once the value is set to TRUE.*/
static bool     isAsmSessionReady = false;

/*@brief : Used to keep subscription status update in pending state.
           by default the value is set to false and the value will be set to true if subscription update is triggered
           before ASM Session Initialisation.
  If Value is TRUE  : Subscription status update is in pending state and handled in ASM_MPL_VGV_NotifySessionReady()
  If Value is FALSE : Subscription status update is not in pending state*/
static bool     AsmMplVgvSubscriptionUpdatePending = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASM_MPL_VGV_SubscriptionStatusUpdate(void);

static void ASM_MPL_VGV_CaEventCallback(CA_EVENT_INFO *event_info);

static uint8_t ASM_MPL_VGV_ReadBit(const uint8_t *data, uint8_t *pos, uint8_t *bit_pos);

static SYSTEM_STATUS ASMLIB_MPL_GetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);

extern SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

SYSTEM_STATUS ASM_MPL_VGV_Init(void)
{
    SYSTEM_STATUS   status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS   fileStat = ASM_COMMON_STATUS_FAILURE;
    SYSTEMCONFIG_HANDLE	fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    GCA_STATUS      ca_status = GCA_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_Init");
    ASM_LOG_FN_ENTRY();

    if(AsmMplVgvInitialized == false)
    {
        AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

        LDAIAsmSubscriptionBitData.blockNumber = 0U;

        LDAIAsmSubscriptionBitData.bitNumber = 0U;

        ca_status = APICaRegisterCallback(ASM_MPL_VGV_CaEventCallback);
        ASM_ERR_GO(ca_status == GCA_OK);

        fileStat = SYSTEMCONFIG_OpenFile(ASM_CONFIG_FILENAME, &fileHandle);
        if (!SYSTEM_STATUS_IS_OK(fileStat))
        {
            ASM_LOG_WARNING_2("Unable to open file %s, 0x%x",ASM_CONFIG_FILENAME, fileStat);
        }

        if (SYSTEM_STATUS_IS_OK(fileStat))
        {
            status = SYSTEMCONFIG_GetBooleanValue(fileHandle,
                                                  ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                                  ASM_VGV_CHECK_SUBSCRIPTION_BIT_IN_CARD,
                                                  &isSmartCardAccessEnabled);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
                                    ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                    ASM_VGV_CHECK_SUBSCRIPTION_BIT_IN_CARD,
                                    status);
                isSmartCardAccessEnabled = false;
                status = ASM_COMMON_STATUS_OK;
            }
        }

        if (SYSTEM_STATUS_IS_OK(fileStat))
        {
            status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                                  ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_KEY,
                                                 &LDAIAsmSubscriptionBitData.blockNumber);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
                                                ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                                ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_KEY,status);

                LDAIAsmSubscriptionBitData.blockNumber = ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_DEFAULT;
                status = ASM_COMMON_STATUS_OK;
            }

        }

        if (SYSTEM_STATUS_IS_OK(fileStat))
        {
            status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                                  ASM_VGV_SUBSCRIPTION_BIT_NUMBER_KEY,
                                                  &LDAIAsmSubscriptionBitData.bitNumber);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
                                                    ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                                    ASM_VGV_SUBSCRIPTION_BIT_NUMBER_KEY,
                                                    status);

                LDAIAsmSubscriptionBitData.bitNumber = ASM_VGV_SUBSCRIPTION_BIT_NUMBER_DEFAULT;
                status = ASM_COMMON_STATUS_OK;
            }

            if(isSmartCardAccessEnabled==false)
            {
                status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                                      ASM_VGV_SUBSCRIPTION_BIT_VALUE_KEY,
                                                      &LDAIAsmSubscriptionBitData.value);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
                                                        ASM_CONFIG_SECTION_VGV_SUBSCRIPTION,
                                                        ASM_VGV_SUBSCRIPTION_BIT_VALUE_KEY,
                                                        status);

                    LDAIAsmSubscriptionBitData.value= ASM_VGV_SUBSCRIPTION_BIT_VALUE;
                    status = ASM_COMMON_STATUS_OK;
                }
            }
        }
        AsmMplVgvInitialized = true;

        ASM_LOG_MIL_2("smartcard access %s in config, Read CA data from %s",
                                                       (isSmartCardAccessEnabled?"Enabled":"Disabled"),
                                                       (isSmartCardAccessEnabled?"Smartcard":"Config"));
    }

    ASM_EXIT_POINT

    if ((SYSTEM_STATUS_IS_OK(fileStat)) && (fileHandle != SYSTEMCONFIG_HANDLE_INVALID))
    {
        (void)SYSTEMCONFIG_CloseFile(fileHandle);
    }
    ASM_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS ASM_MPL_VGV_Term(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    GCA_STATUS      ca_status = GCA_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_Term");
    ASM_LOG_FN_ENTRY();

    if(AsmMplVgvInitialized == true)
    {
        ca_status = APICaUnRegisterCallback(ASM_MPL_VGV_CaEventCallback);
        ASM_LOG_LOW_REPORT_1("ca_status = 0x%x", ca_status);

        AsmMplVgvInitialized = false;
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS ASM_MPL_VGV_ReceiveMessage(ASM_EVENT_TYPE eEventType,
                                         const uint32_t* payload,
                                         uint32_t payload_size)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_ReceiveMessage");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_1("eEventType=%d",eEventType);
    switch (eEventType)
    {
    case E_ASM_EVENT_TYPE_SUBSCRIBER_INFO_UPDATE:
    case E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE:
        /*If TRUE  : Update Subscription status and send E_ASM_EVENT_TYPE_SUBSCRIPTION_STATUS_CHANGED
                     event to ASM Main Thread.
          If FALSE : Keep Subscription status update in pending state and handle it in ASM_MPL_VGV_NotifySessionReady().
                     This function will be called once ASM_SESSION_Init is done.*/
        if(isAsmSessionReady)
        {
            status = ASM_MPL_VGV_SubscriptionStatusUpdate();
        }
        else
        {
            /*Keep Subscription status update in pending state and handle it in ASM_MPL_VGV_NotifySessionReady().
              This function will be called once ASM_SESSION_Init() is done.*/
            AsmMplVgvSubscriptionUpdatePending = true;
            ASM_LOG_LOW_REPORT_0("ASM Session is not Ready, Keep Subscription status update in pending state..!");
        }
        break;
    default:
        break;
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

static uint8_t ASM_MPL_VGV_ReadBit(const uint8_t *data, uint8_t *pos, uint8_t *bit_pos)
{
    uint8_t bit;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_ReadBit");
    ASM_LOG_FN_ENTRY();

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

    ASM_LOG_FN_EXIT(bit);
    return(bit);
}

static SYSTEM_STATUS ASM_MPL_VGV_SubscriptionStatusUpdate(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

    ASMLIB_SUBSCRIPTION_STATUS eNewStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_SubscriptionStatusUpdate");

    status = ASMLIB_MPL_GetSubscriptionStatus(&eNewStatus);
    ASM_ERR_OK_GO(status);

    if((eNewStatus != E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN) && (AsmMplVgvSubscriptionStatus != eNewStatus))
    {
        ASM_LOG_MIL_2("Dynamic subscription status changed, old = %d, new = %d", AsmMplVgvSubscriptionStatus, eNewStatus);
        AsmMplVgvSubscriptionStatus = eNewStatus;
        status = ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIPTION_STATUS_CHANGED,
                                 (void*)(&AsmMplVgvSubscriptionStatus),
                                 sizeof(AsmMplVgvSubscriptionStatus));
        ASM_ERR_OK_GO(status);
    }

ASM_EXIT_POINT
    return status;
}

static void ASM_MPL_VGV_CaEventCallback(CA_EVENT_INFO *event_info)
{
    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_CaEventCallback");
    if(event_info != NULL)
    {
        ASM_LOG_LOW_REPORT_1("event_info->event=%d",event_info->event);
        switch(event_info->event)
        {
            case CA_EVENT_CARD_VIEWING_CONFIG:
                ASM_LOG_LOW_REPORT_0("CA_EVENT_CARD_VIEWING_CONFIG");
                break;
            case CA_EVENT_CARD_CONFIG:
                ASM_LOG_LOW_REPORT_0("CA_EVENT_CARD_CONFIG");
                break;
            case CA_EVENT_CARD_INFO:
                ASM_LOG_LOW_REPORT_0("CA_EVENT_CARD_INFO");
                ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIBER_INFO_UPDATE, NULL, 0U);
                break;
            case CA_EVENT_PERSONAL_BIT_MODIFIED:
                ASM_LOG_LOW_REPORT_0("CA_EVENT_PERSONAL_BIT_MODIFIED");
                ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE, NULL, 0U);
                break;
            case CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE:
                ASM_LOG_LOW_REPORT_0("CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE");
                break;
            case CA_EVENT_EVENT_CARD_STATUS:
                ASM_LOG_LOW_REPORT_0("CA_EVENT_EVENT_CARD_STATUS");
                break;
        }
    }
}

static SYSTEM_STATUS ASMLIB_MPL_GetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

    uint8_t     num_blocks = 0U;
    uint8_t     nDynamicSubscriptionBit = 0U;
    uint8_t     bIsPaired = 0U;
    UBYTE       individual_block_lengths = 0U;
    uint32_t    blockIdx = 0U; /* [0..3] */
    uint32_t    startOffset = 0U;
    uint8_t     pos = 0U;
    uint8_t     bit_pos = 0U;
    uint8_t     singleBlock[MAX_BLOCK_SIZE] = {0};
    CA_EVENT_INFO_CARD_INFO card_info;
    GCA_STATUS  gca_status;

    DIAG_DECLARE_FUNCTION("ASMLIB_MPL_GetSubscriptionStatus");

    if(peSubscriptionStatus == NULL)
    {
        status = ASM_COMMON_STATUS_INVALID_PARAMS;
    }
    ASM_ERR_OK_GO(status);

    *peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

    /*If TRUE  : Allow reading bits from smartcard.
      If FALSE : No need to read subscription bit from smartcard.
                 Set Dynamic Status as E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED by default*/
    if(isSmartCardAccessEnabled == true)
    {
        gca_status = APIGetCardInfo(&card_info);
        ASM_ERR_GO(gca_status == GCA_OK);

        ASM_LOG_LOW_REPORT_2("card_info.card_paired=%d card_info.valid=%d",card_info.card_paired, card_info.valid);
        if((gca_status == GCA_OK) && (card_info.card_paired == TRUE))
        {
            bIsPaired = card_info.card_paired;
        }

        if(bIsPaired == 0U)
        {
            /* We want to avoid handling every subscriber info update, so set the call back ONLY if the smart card is not paired */
        }

        if(bIsPaired == 1U)
        {
            gca_status = APICaRegionGetProperties(&num_blocks, &individual_block_lengths);
            ASM_LOG_LOW_REPORT_2("gca_status=0x%x num_blocks=%d",gca_status,num_blocks);
            if(gca_status == GCA_OK)
            {
                ASM_LOG_LOW_REPORT_3("num_blocks=%d blockNumber=%d bitNumber=%d",
                    num_blocks,LDAIAsmSubscriptionBitData.blockNumber,LDAIAsmSubscriptionBitData.bitNumber);
                if(num_blocks > LDAIAsmSubscriptionBitData.blockNumber)
                {
                    /* get block index of the first bit */
                    blockIdx = ((uint32_t)LDAIAsmSubscriptionBitData.bitNumber) / (8U*individual_block_lengths);

                    gca_status = APICaRegionBlockRead(blockIdx,singleBlock);
                    ASM_ERR_GO(gca_status == GCA_OK);

                    /* get the relevant bits from the retrieved block */
                    startOffset = blockIdx * (8U * individual_block_lengths);
                    pos = (uint8_t)((LDAIAsmSubscriptionBitData.bitNumber - startOffset) / 8U);
                    bit_pos = (uint8_t)((LDAIAsmSubscriptionBitData.bitNumber - startOffset) % 8U);

                    ASM_LOG_LOW_REPORT_2("get from byte %d, start bit %d", pos, bit_pos);

                    nDynamicSubscriptionBit = ASM_MPL_VGV_ReadBit(singleBlock, &pos, &bit_pos);
                    ASM_LOG_MIL_1("nDynamicSubscriptionBit=%d",nDynamicSubscriptionBit);

                    if( nDynamicSubscriptionBit == 1U)
                    {
                        *peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED;
                        ASM_LOG_MIL_0("LDAI Subscription Enabled from smart card");
                    }
                    else
                    {
                        *peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED;
                        ASM_LOG_MIL_0("LDAI Subscription Disabled from smart card");
                    }
                }
                else
                {
                    status = ASM_COMMON_STATUS_NOT_SUPPORTED;
                    ASM_LOG_ERROR_2("Number of smart card blocks = %d, expected block = %d",num_blocks, LDAIAsmSubscriptionBitData.blockNumber);
                    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
                }
            }
            else
            {
                *peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED;
                ASM_LOG_MIL_1("LDAI Subscription Disabled, reading from card failed due to error, gca_status=0x%x",gca_status);
            }
        }
    }
    else
    {
        /*Set Dynamic Status to E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED if
        Smartcard access is disabled in config and LDAI_SUBSCRIPTION_BIT_VALUE is set to 1(Enable LDAI)*/
        if(LDAIAsmSubscriptionBitData.value == 1U)
        {
            *peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED;
            ASM_LOG_MIL_0("LDAI Subscription Enabled from asm Config");
        }
        else
        {
            *peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED;
            ASM_LOG_MIL_0("LDAI Subscription disabled from asm Config");
        }
    }

ASM_EXIT_POINT
    /* also if there is an error in the work with VGV we do not want the ASM will fail
    due to SC removal or any other problem with SC. So In the case of error just return
    unknown subscription status and change the return status to OK */
    if((!SYSTEM_STATUS_IS_OK(status)) && (peSubscriptionStatus != NULL))
    {
        *peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;
        status = ASM_COMMON_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_MPL_GetCurrentSubscriptionStatus");
    ASM_LOG_FN_ENTRY();

    if(peSubscriptionStatus == NULL)
    {
        status = ASM_COMMON_STATUS_INVALID_PARAMS;
    }
    ASM_ERR_OK_GO(status);

    *peSubscriptionStatus = AsmMplVgvSubscriptionStatus;

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS ASM_MPL_VGV_NotifySessionIsReady(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_NotifySessionIsReady");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_0("ASM Session is Ready..!");
    isAsmSessionReady = true;

    /*If Asm session is ready and Subscription update is in pending state - Trigger the subscription status call*/
    if(AsmMplVgvSubscriptionUpdatePending)
    {
        ASM_LOG_LOW_REPORT_0("Handle pending Subscription Status update..");
        status = ASM_MPL_VGV_SubscriptionStatusUpdate();
        AsmMplVgvSubscriptionUpdatePending = false;
    }

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

