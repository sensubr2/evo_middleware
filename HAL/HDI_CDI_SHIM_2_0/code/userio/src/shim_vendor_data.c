/*****************************************************************************
 *  Copyright (c) 2017  : Cisco Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DBS
 *  Task/Module Name    :  GenericRW device related functionality
 *  File Name           :  shim_genericrw.c
 *  Author              :  Uvaraja Pandian
 *  Originated          :
 *
 *  Description         :  Implementation of GenericRW (RF) Device support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:  16-02-2017   $
 *******************************************************************************/
/* CDI Headers */
#include <common.h>
#include <userinput.h>
#include <rf4cecommon.h>
#include <rf4cecontrol.h>
#include <rf4cegenericrw.h>


/* HDI Headers */
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"

/* SHIM Headers */
#include "shim_proc_hndlr.h"
#include "shim_usrio_priv.h"
#include "hdishim_common.h"
#include "shim_debug.h"
#include "hdishim_rf4ce.h"
#include "shim_genericrw.h"
#include "hdishim_genericrw.h"
#include "shim_vendor_data.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

/****************************************************************************/
/* Private FUNCTIONS */
/****************************************************************************/
static void parseVendorDataRx(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data);
static void parseVendorDataTx(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data);
static void parseVendorDataTxConfirm(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data);
static void parseVendorDataFrequencyAgility(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data);
static void createRWDataExFromVendorData(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data);
static void createGenericRWDataFromRx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data);
static void printVendorDataRx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data);
static void printVendorDataTx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data);
static void printRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *src_data);
static void parseVendorDataFromRWDataEx(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data);
static void printVendorSpecificGenericRWData(uint8_t *address, uint32_t length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data);
static void createGenericRWDataFromFrequencyAgility(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data);
static void createGenericRWDataFromTxConfirm(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data);
static void createGenericRWDataFromTx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data);
static void writeBuffer32(uint8_t *generic_payload, uint32_t value, uint32_t *offset);
static void writeBuffer16(uint8_t *generic_payload, uint16_t value, uint32_t *offset);
static void writeBuffer8(uint8_t *generic_payload, uint8_t value, uint32_t *offset);
static uint32_t readUInt_LE(uint8_t* ptr);
static uint16_t readUShort_LE(uint8_t *ptr);
static uint8_t readUByte_LE(uint8_t *ptr);
/****************************************************************************/
/* PUBLIC FUNCTIONS */
/****************************************************************************/
HDI_STATUS HDISHIM_ParseGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *src_data, uint8_t **address, uint32_t *length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data )
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    if((src_data == NULL) || (address == NULL) || (parsed_data == NULL) || (length == NULL))
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"HDISHIM_ParseGenericRWData Input parama, retval=0x%X", retval);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW," featureSupported:%d", src_data->feature);

        if(src_data->feature  == HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER)
        {
            *address = src_data->data.rf4ce_data_ex.address;
            *length = src_data->data.rf4ce_data_ex.length;
             parseVendorDataFromRWDataEx(&src_data->data.rf4ce_data_ex, parsed_data);
            retval = OK;
        }
        else
        {
            retval = NOT_OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"return value - %d",retval);

    return retval;
}

HDI_STATUS HDISHIM_CreateGenericRWData(uint8_t *address, uint32_t length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *src_data, HDISHIM_RF4CE_GENERICRW_DATA *created_data )
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    if((address == NULL) || (src_data == NULL) || (created_data == NULL))
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"HDISHIM_ParseGenericRWData Input parama, retval=0x%X", retval);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW, " featureSupported:%d", src_data->vendor_data_type);

        HDISHIM_RF_GenericRW_GetCapability(&created_data->feature);

        if(created_data->feature == HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER)
        {
            memcpy(created_data->data.rf4ce_data_ex.address, address, 8);
            created_data->data.rf4ce_data_ex.length = length;
            createRWDataExFromVendorData(src_data, &created_data->data.rf4ce_data_ex);
            retval = OK;
        }
        else
        {
            retval = NOT_OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"return value - %d",retval);

    return retval;
}

HDI_STATUS HDISHIM_PrintRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *src_data)
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    if(src_data == NULL)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"HDISHIM_PrintRF4CEGenericRWData Input parama, retval=0x%X", retval);
    }
    else
    {
        printRF4CEGenericRWData(src_data);
        retval = OK;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"return value - %d",retval);

    return retval;
}

HDI_STATUS HDISHIM_PrintVendorSpecificGenericRWData(uint8_t *address, uint32_t length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    if(address == NULL)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"HDISHIM_PrintVendorSpecificGenericRWData Input parama, retval=0x%X", retval);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW, " featureSupported:%d", parsed_data->vendor_data_type);
        
        printVendorSpecificGenericRWData(address, length, parsed_data);
        retval = OK;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"return value - %d",retval);

    return retval;
}

/****************************************************************************/
/* PRIVATE FUNCTIONS*/
/****************************************************************************/
static void printRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *src_data)
{
    uint32_t loopCount = 0;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    if(src_data != NULL)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Feature=%d", src_data->feature);

        if(src_data->feature == HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"IEEE Addr: 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X", 
                                src_data->data.rf4ce_data_ex.address[0], src_data->data.rf4ce_data_ex.address[1], src_data->data.rf4ce_data_ex.address[2],
                                src_data->data.rf4ce_data_ex.address[3], src_data->data.rf4ce_data_ex.address[4], src_data->data.rf4ce_data_ex.address[5],
                                src_data->data.rf4ce_data_ex.address[6], src_data->data.rf4ce_data_ex.address[7]);

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Length : %d", src_data->data.rf4ce_data_ex.length);

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Payload : ");

            for (loopCount = 0; loopCount < src_data->data.rf4ce_data_ex.length; loopCount++)
            {
                printf(" 0x%X|", src_data->data.rf4ce_data_ex.payload[loopCount]);
            }
            printf("\n");

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," ");
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"IEEE Addr: 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X", 
                                src_data->data.rf4ce_data.address[0], src_data->data.rf4ce_data.address[1], src_data->data.rf4ce_data.address[2],
                                src_data->data.rf4ce_data.address[3], src_data->data.rf4ce_data.address[4], src_data->data.rf4ce_data.address[5],
                                src_data->data.rf4ce_data.address[6], src_data->data.rf4ce_data.address[7]);

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Length : %d", src_data->data.rf4ce_data.length);

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Payload : ");

            for (loopCount = 0; loopCount < src_data->data.rf4ce_data_ex.length; loopCount++)
            {
                printf(" 0x%X|", src_data->data.rf4ce_data.payload[loopCount]);
            }
            printf("\n");

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," ");
        }
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void printVendorDataRx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    uint32_t loopCount = 0;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Tag[0x%X] \n Length[%d] \n ProfileID[0x%X]", 
        parsed_data->vendor_data.rx_data.tag, parsed_data->vendor_data.rx_data.length, parsed_data->vendor_data.rx_data.profileID);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," VendorID[0x%X] \n IsBroadcast[%d] \n IsSecured[%d] \n IsVendorData[%d] ", 
        parsed_data->vendor_data.rx_data.vendorID, parsed_data->vendor_data.rx_data.isRxFlagBroadcast,
        parsed_data->vendor_data.rx_data.isRxFlagSecured, parsed_data->vendor_data.rx_data.isRxFlagVendorSpecific);


    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Payload: ");

    for (loopCount = 0; loopCount < parsed_data->vendor_data.rx_data.length - 4; loopCount++)
    {
        printf(" 0x%X|", ((uint8_t*)parsed_data->vendor_data.rx_data.payload)[loopCount]);
    }
    printf("\n");
}

static void printVendorDataTx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    uint32_t loopCount = 0;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Tag[0x%X] Length[%d] ProfileID[0x%X]", 
        parsed_data->vendor_data.tx_data.tag, parsed_data->vendor_data.tx_data.length, parsed_data->vendor_data.tx_data.profileID);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," VendorID[0x%X] \n IsBroadcast[%d] \n Is64bitDest[%d] \n IsAcked[%d] ", 
        parsed_data->vendor_data.tx_data.vendorID, parsed_data->vendor_data.tx_data.isTxOptionsBroadcast,
        parsed_data->vendor_data.tx_data.isTxOptions64BitDestAddr, parsed_data->vendor_data.tx_data.isTxOptionsAckedTransmission);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Secured[0x%X] \n SingleChnl[%d] \n ChannelDesignator[%d] \n VendorSpecific[%d] \n RetriesPeriod(ms)[%d]", 
        parsed_data->vendor_data.tx_data.isTxOptionsSecured, parsed_data->vendor_data.tx_data.isTxOptionsSingleChannel,
        parsed_data->vendor_data.tx_data.isTxOptionsAddChannelDesignator, parsed_data->vendor_data.tx_data.isTxOptionsVendorSpecific,
        parsed_data->vendor_data.tx_data.rfRetriesPeriod);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Payload: ");

    for (loopCount = 0; loopCount < parsed_data->vendor_data.tx_data.length - 8; loopCount++)
    {
        printf(" 0x%X|", ((uint8_t*)parsed_data->vendor_data.tx_data.payload)[loopCount]);
    }
    printf("\n");
}

static void printVendorDataTxConfirm(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Tag[0x%X] \n Length[%d] \n Result[0x%X]", 
        parsed_data->vendor_data.tx_confirm_data.tag, parsed_data->vendor_data.tx_confirm_data.length, parsed_data->vendor_data.tx_confirm_data.result);
}

static void printVendorDataFrequencyAgility(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Tag[0x%X] \n Length[%d] \n Action[0x%X]", 
        parsed_data->vendor_data.agility_data.tag, parsed_data->vendor_data.agility_data.length, parsed_data->vendor_data.agility_data.action);
}

static void printVendorSpecificGenericRWData(uint8_t *address, uint32_t length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"IEEE Addr: 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X| 0x%X", 
                            address[0], address[1], address[2], address[3], address[4], address[5], address[6], address[7]);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Length=%d Vendor_Type=0x%X", length, parsed_data->vendor_data_type);

    switch(parsed_data->vendor_data_type)
    {
        case HDISHIM_VENDOR_SPECIFIC_DATA_RX:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_DATA_RX");
            
            printVendorDataRx(parsed_data);
        }
        break;

        case HDISHIM_VENDOR_SPECIFIC_DATA_TX:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_DATA_TX");
            printVendorDataTx(parsed_data);
        }
        break;

        case HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM");
            printVendorDataTxConfirm(parsed_data);
        }
        break;

        case HDISHIM_FREQUENCY_AGILITY:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_FREQUENCY_AGILITY");
            printVendorDataFrequencyAgility(parsed_data);
        }
        break;

        default:
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Unspecified Vendor Data");
        break;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void parseVendorDataFromRWDataEx(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    parsed_data->vendor_data_type = readUInt_LE(src_data->payload);

    switch(parsed_data->vendor_data_type)
    {
        case HDISHIM_VENDOR_SPECIFIC_DATA_RX:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_DATA_RX");
            parseVendorDataRx(src_data, parsed_data);
        }
        break;

        case HDISHIM_VENDOR_SPECIFIC_DATA_TX:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_DATA_TX");
            parseVendorDataTx(src_data, parsed_data);
        }
        break;

        case HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM");
            parseVendorDataTxConfirm(src_data, parsed_data);
        }
        break;

        case HDISHIM_FREQUENCY_AGILITY:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_FREQUENCY_AGILITY");
            parseVendorDataFrequencyAgility(src_data, parsed_data);
        }
        break;

        default:
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Unspecified Vendor Data");
        break;
    }
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void parseVendorDataRx(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data)
{
    uint8_t rxFlags = 0;
    uint8_t *payload = src_data->payload;
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    parsed_data->vendor_data.rx_data.tag = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.rx_data.length = readUInt_LE(payload);
    payload += 4; 
    parsed_data->vendor_data.rx_data.profileID = readUByte_LE(payload);
    payload += 1; 
    parsed_data->vendor_data.rx_data.vendorID = readUShort_LE(payload);
    payload += 2; 
    rxFlags = readUByte_LE(payload);
    payload += 1;
    parsed_data->vendor_data.rx_data.isRxFlagBroadcast = ((rxFlags & RX_FLAG_BROADCAST) == RX_FLAG_BROADCAST) ? TRUE : FALSE;
    parsed_data->vendor_data.rx_data.isRxFlagSecured = ((rxFlags & RX_FLAG_SECURED) == RX_FLAG_SECURED) ? TRUE : FALSE;
    parsed_data->vendor_data.rx_data.isRxFlagVendorSpecific = ((rxFlags & RX_FLAG_VENDOR_SPECIFIC) == RX_FLAG_VENDOR_SPECIFIC) ? TRUE : FALSE;
    parsed_data->vendor_data.rx_data.payload = &payload[0];
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void parseVendorDataTx(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data)
{
    uint8_t txOptions = 0;
    uint8_t *payload = src_data->payload;
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    parsed_data->vendor_data.tx_data.tag = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.tx_data.length = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.tx_data.profileID = readUByte_LE(payload);
    payload += 1;
    parsed_data->vendor_data.tx_data.vendorID = readUShort_LE(payload);
    payload += 2;
    txOptions = readUByte_LE(payload);
    payload += 1;
    parsed_data->vendor_data.tx_data.isTxOptionsBroadcast = ((txOptions & TX_FLAG_BROADCAST) == TX_FLAG_BROADCAST) ? TRUE : FALSE;
    parsed_data->vendor_data.tx_data.isTxOptions64BitDestAddr = ((txOptions & TX_FLAG_64BIT_DEST_ADDR) == TX_FLAG_64BIT_DEST_ADDR) ? TRUE : FALSE;
    parsed_data->vendor_data.tx_data.isTxOptionsAckedTransmission = ((txOptions & TX_FLAG_ACKED_TRANSMISSION) == TX_FLAG_ACKED_TRANSMISSION) ? TRUE : FALSE;
    parsed_data->vendor_data.tx_data.isTxOptionsSecured = ((txOptions & TX_FLAG_WITH_SECURED) == TX_FLAG_WITH_SECURED) ? TRUE : FALSE;
    parsed_data->vendor_data.tx_data.isTxOptionsSingleChannel = ((txOptions & TX_FLAG_SINGLE_CHANNEL) == TX_FLAG_SINGLE_CHANNEL) ? TRUE : FALSE;
    parsed_data->vendor_data.tx_data.isTxOptionsAddChannelDesignator = ((txOptions & TX_FLAG_ADD_CHANNEL_DESIGNATOR) == TX_FLAG_ADD_CHANNEL_DESIGNATOR) ? TRUE : FALSE;
    parsed_data->vendor_data.tx_data.isTxOptionsVendorSpecific = ((txOptions & TX_FLAG_VENDOR_SPECIFIC) == TX_FLAG_VENDOR_SPECIFIC) ? TRUE : FALSE;
    
    parsed_data->vendor_data.tx_data.rfRetriesPeriod = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.tx_data.payload = &payload[0];

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");    
}

static void parseVendorDataTxConfirm(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data)
{
    uint8_t *payload = src_data->payload;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    parsed_data->vendor_data.tx_confirm_data.tag = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.tx_confirm_data.length = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.tx_confirm_data.result = readUInt_LE(payload);
    payload += 4;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void parseVendorDataFrequencyAgility(SHIM_RF4CE_GENERICRW_DATA_EX *src_data, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA * parsed_data)
{
    uint8_t *payload = src_data->payload;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    parsed_data->vendor_data.agility_data.tag = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.agility_data.length = readUInt_LE(payload);
    payload += 4;
    parsed_data->vendor_data.agility_data.action = readUInt_LE(payload);
    payload += 4;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}


static void createRWDataExFromVendorData(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    switch(parsed_data->vendor_data_type)
    {
        case HDISHIM_VENDOR_SPECIFIC_DATA_RX:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_DATA_RX");
            createGenericRWDataFromRx(parsed_data, generic_data);
        }
        break;

        case HDISHIM_VENDOR_SPECIFIC_DATA_TX:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_DATA_TX");
            createGenericRWDataFromTx(parsed_data, generic_data);
        }
        break;

        case HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM");
            createGenericRWDataFromTxConfirm(parsed_data, generic_data);
        }
        break;

        case HDISHIM_FREQUENCY_AGILITY:
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"HDISHIM_FREQUENCY_AGILITY");
            createGenericRWDataFromFrequencyAgility(parsed_data, generic_data);
        }
        break;

        default:
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Unspecified Vendor Data");
        break;
    }
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}


static void createGenericRWDataFromRx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data)
{
    uint32_t offset = 0;
    uint8_t rxFlags = 0;
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    writeBuffer32(generic_data->payload, parsed_data->vendor_data.rx_data.tag, &offset);
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.rx_data.length, &offset);
    writeBuffer8(generic_data->payload, parsed_data->vendor_data.rx_data.profileID, &offset);
    writeBuffer16(generic_data->payload, parsed_data->vendor_data.rx_data.vendorID, &offset);

    rxFlags = (parsed_data->vendor_data.rx_data.isRxFlagBroadcast) |
        ((parsed_data->vendor_data.rx_data.isRxFlagSecured) << 1) |
        ((parsed_data->vendor_data.rx_data.isRxFlagVendorSpecific ) << 2);
    
    writeBuffer8(generic_data->payload, rxFlags, &offset);
    memcpy((uint8_t *)&generic_data->payload[offset], parsed_data->vendor_data.rx_data.payload, parsed_data->vendor_data.rx_data.length - 4);
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void createGenericRWDataFromTx(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data)
{
    uint32_t offset = 0;
    uint8_t txOptions = 0;
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.tx_data.tag, &offset);
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.tx_data.length, &offset);
    writeBuffer8(generic_data->payload, parsed_data->vendor_data.tx_data.profileID, &offset);
    writeBuffer16(generic_data->payload, parsed_data->vendor_data.tx_data.vendorID, &offset);

    txOptions = (parsed_data->vendor_data.tx_data.isTxOptionsBroadcast) |
         ((parsed_data->vendor_data.tx_data.isTxOptions64BitDestAddr ) << 1) |
         ((parsed_data->vendor_data.tx_data.isTxOptionsAckedTransmission ) << 2) |
         ((parsed_data->vendor_data.tx_data.isTxOptionsSecured ) << 3) |
         ((parsed_data->vendor_data.tx_data.isTxOptionsSingleChannel ) << 4) |
         ((parsed_data->vendor_data.tx_data.isTxOptionsAddChannelDesignator ) << 5) |
         ((parsed_data->vendor_data.tx_data.isTxOptionsVendorSpecific ) << 6);
    
    writeBuffer8(generic_data->payload, txOptions, &offset);
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.tx_data.rfRetriesPeriod, &offset);

    memcpy((uint8_t *)&generic_data->payload[offset], parsed_data->vendor_data.tx_data.payload, parsed_data->vendor_data.tx_data.length - 8);
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void createGenericRWDataFromTxConfirm(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data)
{
    uint32_t offset = 0;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.tx_confirm_data.tag, &offset);
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.tx_confirm_data.length, &offset);
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.tx_confirm_data.result, &offset);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void createGenericRWDataFromFrequencyAgility(HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data, SHIM_RF4CE_GENERICRW_DATA_EX *generic_data)
{
    uint32_t offset = 0;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.agility_data.tag, &offset);
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.agility_data.length, &offset);
    writeBuffer32(generic_data->payload, parsed_data->vendor_data.agility_data.action, &offset);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}


static void writeBuffer32(uint8_t *generic_payload, uint32_t value, uint32_t *offset)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    generic_payload[*offset] = (uint8_t)(value);
    generic_payload[*offset + 1] = (uint8_t)(value >> 8);
    generic_payload[*offset + 2] = (uint8_t)(value >> 16);
    generic_payload[*offset + 3] = (uint8_t)(value >> 24);

    *offset += 4;
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void writeBuffer16(uint8_t *generic_payload, uint16_t value, uint32_t *offset)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    generic_payload[*offset] = (uint8_t)(value );
    generic_payload[*offset + 1] = (uint8_t)(value >> 8);

    *offset += 2;
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void writeBuffer8(uint8_t *generic_payload, uint8_t value, uint32_t *offset)
{
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");
    generic_payload[*offset] = (uint8_t) (value);

    *offset += 1;
    
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static uint32_t readUInt_LE(uint8_t* ptr)
{
    uint32_t lword = 0;
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    lword |= ptr[0];
    lword |= ptr[1] << 8;
    lword |= ptr[2] << 16;
    lword |= ptr[3] << 24;
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");

    return lword;
}

static uint16_t readUShort_LE(uint8_t *ptr)
{
    uint16_t lshort = 0;
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    lshort |= ptr[0];
    lshort |= ptr[1] << 8;
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");

    return lshort;
}

static uint8_t readUByte_LE(uint8_t *ptr)
{
    uint8_t lchar = 0;
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");

    lchar |= ptr[0];
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");

    return lchar;
}


