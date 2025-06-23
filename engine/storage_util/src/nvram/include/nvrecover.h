/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems              *
*                                                                              *
*            P R O P R I E T A R Y       C O N F I D E N T I A L               *
****************************************************************************** *
* The copyright of this document is vested in News Digital Systems Ltd.        *
* without whose prior written permission its contents must not be published,   *
* adapted or reproduced in any form or disclosed or issued to any third party. *
*******************************************************************************/
/*! \file nvrecover.h
*   \brief  This module verifies integrity of Nvram data,if the item checksum
*    does not much to desired value.This module wil  reset to default value
*
*   \module name STORAGE_UTIL
*   \author Kunal Kishor
*
*******************************************************************************/
#ifndef _NV_RECOVER_H_
#define _NV_RECOVER_H_

/* Masks for resetting the Persistent Store related structures */
enum
{
    GENERAL_SETTINGS            = 0x00001,    /* Includes the XTV settings */
    TUNING_PARAMS               = 0x00002,
    LNB_CONFIG_PARAMS           = 0x00004,
    FAVOURITE_SERVICES          = 0x00008,
    BLOCKED_SERVICES            = 0x00010,
    OTHER_NETWORK_SERVICE       = 0x00020,
    SCART_SETTINGS              = 0x00040,
    HD_SETTINGS                 = 0x00080,
    SATCR_SETTINGS              = 0x00100,
    MODEM_SETTINGS              = 0x00200,
    AUDIO_CONTROL               = 0x00400,
    RESET_IPCONFIG              = 0x00800,
    AUTO_STANDBY_SETTINGS       = 0x01000,
    RESET_PPCCONFIG             = 0x02000,
    LNB_CONFIGEX_PARAMS         = 0X04000,
    RESET_BISS_CONFIG           = 0x08000,
    DU_SETTINGS                 = 0x10000,
    REMOTE_BOOKING_MASK         = 0x20000,
    CALLER_ID_SETTINGS          = 0x40000,
    ALL_SETTINGS                = 0x7FFFFFFF
};

enum
{
    CHECK_ALL_ITEMS_OK = 0,
    CHECK_FEW_ITEMS_RECOVERED = 1,
    CHECK_ALL_ITEMS_RECOVERED = 2
};

/******************************************************************************
Function    : NvRecover_InitGlobal

Description : fuction to inialize the static varaible defined inside nvrecover file
******************************************************************************/
void NvRecover_InitGlobal(void);

/******************************************************************************
Function    : NvRecover_Run

Description : function to verifies checksum of each of Nvram item if the item  *
*            checksum does not much to desired value.it wil  reset to default
             value
******************************************************************************/
void NvRecover_Run(void);

/******************************************************************************
Function    : NvRecover_EPGBufferSettings

Description : function to verifies checksum of individual item of EPGBuffer
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_EPGBufferSettings(void);

/******************************************************************************
Function    : NvRecover_LNBConfigNetworkInfoNetworkConfig

Description : function to verifies checksum of individual item of LNB structure
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_LNBConfigNetworkInfoNetworkConfig(void);

/******************************************************************************
Function    : NvRecover_EntryPoints

Description : function to verifies checksum of individual item of Entry point
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_EntryPoints(void);

/******************************************************************************
Function    : NvRecover_BlockedChannels

Description : function to verifies checksum of individual item of Blocked channel
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_BlockedChannels(void);

/******************************************************************************
Function    : NvRecover_HomeTSRef

Description : function to verifies checksum of individual item of Home TS Ref
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_HomeTSRef(void);

/******************************************************************************
Function    : NvRecover_PinControl

Description : function to verifies checksum of individual item of Pin control
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_PinControl(void);

/******************************************************************************
Function    : NvRecover_SecondaryPinControl

Description : function to verifies checksum of individual item of Secondary pin
              control structure if the item  checksum does not much to desired
              value.it will reset to default value
******************************************************************************/
void NvRecover_SecondaryPinControl(void);

/******************************************************************************
Function    : NvRecover_NITPassphrase

Description : function to verifies checksum of individual item of NIT passpharase
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_NITPassphrase(void);

/******************************************************************************
Function    : NvRecover_BATPassphrase

Description : function to verifies checksum of individual item of BAT passpharase
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_BATPassphrase(void);

/******************************************************************************
Function    : NvRecover_UserProfileSettings

Description : function to verifies checksum of individual item of user profile
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_UserProfileSettings(void);

/******************************************************************************
Function    : NvRecover_CurrencyFormat

Description : function to verifies checksum of individual item of Currency format
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_CurrencyFormat(void);

/******************************************************************************
Function    : NvRecover_ProfileServiceList

Description : function to verifies checksum of individual item of Profile
             Service list if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_ProfileServiceList(void);

/******************************************************************************
Function    : NvRecover_DolbyDigitalSettings

Description : function to verifies checksum of individual item of dolby structure
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_DolbyDigitalSettings(void);

/******************************************************************************
Function    : NvRecover_AudioControl

Description : function to verifies checksum of individual item of Audio control
             if the item  checksum does not much to desired value.it will
             reset to default value
******************************************************************************/
void NvRecover_AudioControl(void);

/******************************************************************************
Function    : NvRecover_GetItemList

Description : function to get the reset item during recovery run
******************************************************************************/
STATUS NvRecover_GetItemList(ULONG *recovery_list, ULONG list_size);

/******************************************************************************
Function    : NvRecover_AddItem

Description : fuction to add item which is got corrupted in NVRAM

******************************************************************************/
STATUS NvRecover_AddItem(E_NVRAM_ITEM_ID nv_item_id);

/******************************************************************************
Function    : NvRecover_GetRecoveredListSize

Description : fuction to get the no of reset items.
******************************************************************************/
USHORT NvRecover_GetRecoveredListSize(void);

/******************************************************************************
Function    : NvRecover_IsAutoScanRequiredOnCorruption

Description : fuction to find out the Auto scan need to be triggered or not .
******************************************************************************/
BOOLEAN NvRecover_IsAutoScanRequiredOnCorruption(void);

/******************************************************************************
Function    : NvRecover_IsItemMarkedForRecovery

Description : Fuction to find out if the specified tag is marked for recovery.
******************************************************************************/
BOOLEAN NvRecover_IsItemMarkedForRecovery(_in_ UBYTE tag);

/******************************************************************************
Function    : NvRecover_IsItemRecoved

Description : fuction to need varify the find out any item has been corrupted
              during ruuning disaster recovery.
******************************************************************************/
BOOLEAN NvRecover_IsItemRecoved(void);

/******************************************************************************
Function    : NvRecover_BookedProgram

Description : fuction to recover booked program which is got corrupted in NVRAM

******************************************************************************/
STATUS NvRecover_BookedProgram(void);

/******************************************************************************
Function    : NvRecover_BookedProgramHistory

Description : fuction to recover booked program History which is got corrupted in NVRAM

******************************************************************************/
STATUS NvRecover_BookedProgramHistory(void);

/******************************************************************************
Function    : NvRecover_NvramCardSlotPPVData

Description : fuction to recover CardSlotPPVData which is got corrupted in NVRAM

******************************************************************************/
STATUS NvRecover_NvramCardSlotPPVData(void);

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
/******************************************************************************
Function    : NvRecover_UnifiedContentIdentifier

Description : fuction to recover Content Identifier which got corrupted in NVRAM

******************************************************************************/
STATUS NvRecover_UnifiedContentIdentifier(void);
#endif

/******************************************************************************
*  Function Name : NvRecover_GetDisasterRecoveryItemList
*****************************************************************************/
/*!
*  @brief		   This function is used to get  nvram disaster recovery list
*
*  @param[_out_]  recovery_item -recovery item list.
*  @param[_in_] length -
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK - resets the nvram items successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS NvRecover_GetDisasterRecoveryItemList(_out_ LONG* recovery_item ,_in_ USHORT length);
/******************************************************************************
Function    : NvRecover_BlockedServiceCategoryList

Description : fuction to Reset the corrupted Blocked service category list

******************************************************************************/
void NvRecover_BlockedServiceCategoryList(void);

/******************************************************************************
Function    : NvRecover_IpcSwImageInfo

Description : fuction to reset the corrupted ipc software image info

******************************************************************************/
void NvRecover_IpcSwImageInfo(void);


#endif/*_NV_RECOVER_H_*/

