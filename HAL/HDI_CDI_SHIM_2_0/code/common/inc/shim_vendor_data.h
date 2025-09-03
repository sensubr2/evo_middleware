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
 *  File Name           :  shim_vendor_data.h
 *  Author               :
 *
 *  Description         :  Implementation of GenericRW (RF) Vendor specific data support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:  16-02-2017   $
 *******************************************************************************/

#ifndef _SHIM_VENDOR_DATA_H_
#define _SHIM_VENDOR_DATA_H_

#include "hdishim_genericrw.h"

#define RX_FLAG_BROADCAST 0x1
#define RX_FLAG_SECURED 0x2
#define RX_FLAG_VENDOR_SPECIFIC 0x4

#define TX_FLAG_BROADCAST 0x1
#define TX_FLAG_64BIT_DEST_ADDR 0x2
#define TX_FLAG_ACKED_TRANSMISSION 0x4
#define TX_FLAG_WITH_SECURED 0x8
#define TX_FLAG_SINGLE_CHANNEL 0x10
#define TX_FLAG_ADD_CHANNEL_DESIGNATOR 0x20
#define TX_FLAG_VENDOR_SPECIFIC 0x40

#define HDISHIM_VENDOR_SPECIFIC_DATA_RX 0x0D /* TYPE READ: Indication of reception of vendor specific data over the RF4CE link*/
#define HDISHIM_VENDOR_SPECIFIC_DATA_TX 0x0E /* TYPE WRITE: Request to transmit vendor specific data over the RF4CE link */
#define HDISHIM_VENDOR_SPECIFIC_TX_CONFIRM 0x10 /* TYPE READ: Confirmation message indicating the result of the previous message transmission */
#define HDISHIM_FREQUENCY_AGILITY 0x0F /* TYPE WRITE: Enable or Disable the frequency agility */

typedef struct _hdishim_vendor_specific_genericrw_data_rx_
{
    uint32_t tag; /* Unique identifier for the vendor specific message*/
    uint32_t length; /* Size of the data following this field (in bytes) */
    uint8_t profileID; /* Profile ID used in the received message */
    uint16_t vendorID; /* Vendor ID used in the received message */
    BOOLEAN isRxFlagBroadcast; /*1 = Received as Broadcast, 0 = Received as unicast*/
    BOOLEAN isRxFlagSecured; /*1 = Received with security, 0 = Without security*/
    BOOLEAN isRxFlagVendorSpecific; /*1 = data is vendor specific, 0 = Non vendor specific*/
    void *payload; /* Received Data */
} HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA_RX;

typedef struct _hdishim_vendor_specific_genericrw_data_tx_
{
    uint32_t tag; /* Unique identifier for the vendor specific message*/
    uint32_t length; /* Size of the data following this field (in bytes) */
    uint8_t profileID; /* Profile ID used in the received message */
    uint16_t vendorID; /* Vendor ID used in the received message */
    BOOLEAN isTxOptionsBroadcast; /*1 = Broadcast Transmission, 0 = unicast Transmission */
    BOOLEAN isTxOptions64BitDestAddr; /*1 = use 64-bit dest. address, 0 = use 16-bit dest. address */
    BOOLEAN isTxOptionsAckedTransmission; /*1 = Acked transmission, 0 = unacknowledged */
    BOOLEAN isTxOptionsSecured; /*1 = Transmit with security, 0 = Transmit without security*/
    BOOLEAN isTxOptionsSingleChannel; /*1 = Use single channel, 0 = use multiple channel*/
    BOOLEAN isTxOptionsAddChannelDesignator; /*1 = Add channel designator , 0 = no channel designator*/
    BOOLEAN isTxOptionsVendorSpecific; /*1 = data is vendor specific, 0 = non vendor specific*/
    uint32_t rfRetriesPeriod; /* length (in ms) that the RF4CE layer will keep on performing multi-channel retransmissions if no acknowledgement is received */
    void *payload; /* data to transmit over the RF4CE link */
} HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA_TX;

typedef struct _hdishim_vendor_specific_genericrw_data_tx_confirm
{
    uint32_t tag; /* Unique identifier for the vendor specific message*/
    uint32_t length; /* Size of the data following this field (in bytes) */
    uint32_t result; /* 0 - Success, Other - Send Failed */
} HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA_TX_CONFIRM;

typedef struct _hdishim_genericrw_data_frequency_agility_
{
    uint32_t tag; /* Unique identifier for the vendor specific message*/
    uint32_t length; /* Size of the data following this field (in bytes) */
    uint32_t action; /* Set Frequency agility 0: Disable FA 1: Enable FA*/
} HDISHIM_GENERICRW_DATA_FREQUENCY_AGILITY;

typedef struct _hdishim_vendor_specific_genericrw_data_
{
    uint32_t vendor_data_type;
    union 
    {
        HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA_RX rx_data;
        HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA_TX tx_data;
        HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA_TX_CONFIRM tx_confirm_data;
        HDISHIM_GENERICRW_DATA_FREQUENCY_AGILITY agility_data;
    } vendor_data;
    
} HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA;

/*****************************************************************************
* Function Name :   HDISHIM_ParseGenericRWData
* Description   :   This method is used to parse the data stream sent by the Rf4CE device and form the HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA.
* Parameters    :   src_data - HDISHIM_RF4CE_GENERICRW_DATA
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or extended transfer feature is supoorted
* Note          :   THis method will not allocate any memory, it assigns the input src_data  to the parsed_data
*****************************************************************************/
HDI_STATUS HDISHIM_ParseGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *src_data, uint8_t **address, uint32_t *length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data );

/*****************************************************************************
* Function Name :   HDISHIM_CreateGenericRWData
* Description   :   This method is used to create the data stream for the Rf4CE device and from the HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA.
* Parameters    :   src_data - HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or extended transfer feature is supoorted
* Note          :   THis method will not allocate any memory, it assigns the input src_data  to the created_data
*****************************************************************************/
HDI_STATUS HDISHIM_CreateGenericRWData(uint8_t *address, uint32_t length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *src_data, HDISHIM_RF4CE_GENERICRW_DATA *created_data );

HDI_STATUS HDISHIM_PrintRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *src_data);

HDI_STATUS HDISHIM_PrintVendorSpecificGenericRWData(uint8_t *address, uint32_t length, HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data);


#endif /* !_SHIM_VENDOR_DATA_H_ */

