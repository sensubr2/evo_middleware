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
 *  File Name           :  shim_genericrw.h
 *  Author               :
 *
 *  Description         :  Implementation of GenericRW (RF) Device support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:  16-02-2017   $
 *******************************************************************************/

#ifndef _HDI_SHIM_GENERICRW_H_
#define _HDI_SHIM_GENERICRW_H_

/****************************************************************************/
/* Exported Definitions */
/****************************************************************************/

/* Maximum data length definitions. */
#define SHIM_RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX    (64U)

/* Extended Maximum Data Length definitions. */
#define SHIM_RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX_EX    (256U)

/* If the extended transfer feature is not supported, read/write operation has to use this structure SHIM_RF4CE_GENERICRW_DATA*/
typedef struct _shim_rf4ce_genericrw_data_
{
    uint8_t address[RF4CE_DEVICE_ADDRESS_LENGTH];
    uint32_t length;
    uint8_t payload[SHIM_RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX];
} SHIM_RF4CE_GENERICRW_DATA;

/* If the extended transfer feature is supported, read/write operation has to use this structure SHIM_RF4CE_GENERICRW_DATA_EX*/
typedef struct _shim_rf4ce_genericrw_data_ex_
{
    uint8_t address[RF4CE_DEVICE_ADDRESS_LENGTH];
    uint32_t length;
    uint8_t payload[SHIM_RF4CE_GENERIC_RW_PAYLOAD_LENGTH_MAX_EX];
} SHIM_RF4CE_GENERICRW_DATA_EX;

/* Enum to define the features supported by the genericrw device */
typedef enum _shim_rf_genericrw_supported_feature_
{
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER = 0,
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER = 1,
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_LAST
} HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE;

/* Features supported by the genericrw device */
typedef struct _shim_RF4CE_genericrw_caps_
{
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE  extendedTransfer; /* Feature supported by the device*/
} SHIM_RF_GENERICRW_SUPPORTED_FEATURE;


/* If the extended transfer feature is supported, read/write operation has to use the structure SHIM_RF4CE_GENERICRW_DATA_EX*/
typedef struct _rf4ce_genericrw_data_
{
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE feature;
    union
    {
        SHIM_RF4CE_GENERICRW_DATA rf4ce_data;
        SHIM_RF4CE_GENERICRW_DATA_EX rf4ce_data_ex;
        void *rf4ce_generic_access;
    }data;
} HDISHIM_RF4CE_GENERICRW_DATA;

/****************************************************************************/
/* Exported Variables */
/****************************************************************************/

/*****************************************************************************
* Function Name :   HDISHIM_RF_GenericRWWriteData
* Description   :   This method is used for write the data to the GenericRW device with the payload size.
* Parameters    :   write_data - HDISHIM_RF4CE_GENERICRW_DATA
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or invalid paramter
*****************************************************************************/
HDI_STATUS HDISHIM_RF_GenericRWWriteData(HDISHIM_RF4CE_GENERICRW_DATA * write_data);

/*****************************************************************************
* Function Name :   HDISHIM_RF_GenericRW_GetCapability
* Description   :   This method is used to get the capability of the features supported by the device.
* Parameters    :   write_data - HDISHIM_RF4CE_GENERICRW_DATA
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or invalid paramter
*****************************************************************************/
HDI_STATUS HDISHIM_RF_GenericRW_GetCapability(HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE *feature_support);

/****************************************************************************/
/* Exported Functions*/
/****************************************************************************/

/****************************************************************************/
/* Imported Definitions */
/****************************************************************************/

/****************************************************************************/
/* Imported Variables */
/****************************************************************************/

/****************************************************************************/
/* Imported Functions*/
/****************************************************************************/

#endif /* !_HDI_SHIM_GENERICRW_H_ */

