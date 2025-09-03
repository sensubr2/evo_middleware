/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_rf4ce.h
*  Author               :  
*  Originated          :  25/08/2016
*
*  Description         :  RF4CE declarations
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*******************************************************************************/

#ifndef __HDISHIM_RF4CE_H__
#define __HDISHIM_RF4CE_H__

typedef struct _hdi_rf4ce_paired_devices_diagnostic_info
{
	HDISHIM_RF_REMOTE rf_remote;
}HDI_RF4CE_PAIRED_DEVICES_DIAGNOSTIC_INFO;


typedef UBYTE HDISHIM_RF4CEIEEEAddress[RF4CE_DEVICE_ADDRESS_LENGTH];

/* HDISHIM_RF4CECtrlNetworkInfo structure */
typedef struct HDISHIM_RF4CECtrlNetworkInfo_t
{
    HDISHIM_RF4CEIEEEAddress  address;
    USHORT          shortAddress;
    USHORT          panID;
} HDISHIM_RF4CECtrlNetworkInfo;

typedef struct HDISHIM_RF4CECtrlLinkQuality_t
{
    HDISHIM_RF4CEIEEEAddress  address;
    UBYTE           linkQuality;
} HDISHIM_RF4CECtrlLinkQuality;
/* HDISHIM_RF4CECtrlAgility structure */
typedef struct HDISHIM_RF4CECtrlAgility_t
{
    UBYTE  agilityThreshold;
    UBYTE  transmitFailures;
    UBYTE  currentChan;
    UBYTE  bkChan1;
    UBYTE  transmitFailureBkChan1;
    UBYTE  bkChan2;
    UBYTE  transmitFailureBkChan2;
} HDISHIM_RF4CECtrlAgility;

typedef struct HDISHIM_RF4CECtrlPairedDeviceInfoEx2_t
{
    SHORT              index;
    HDISHIM_RF4CEIEEEAddress  address;
    USHORT             numSupportedProfiles;
    USHORT             profileIds[MAX_RF4CE_CTRL_PROFILES_SUPPORTED];
    USHORT             sourceNetworkAddress;
    USHORT             destinationNetworkAddress;
    USHORT             panID;
    LONG              logicalChannel;
    UBYTE              nodeCapabilities;
    ULONG             flags;
    ULONG             frameCounter;
    UBYTE              linkKey[16];
} HDISHIM_RF4CECtrlPairedDeviceInfoEx2;
/* HDISHIM_RF4CECtrlTxPower structure */
typedef struct HDISHIM_RF4CECtrlTxPower_t
{
    UBYTE  power;
    UBYTE  powerMax;
    UBYTE  powerMin;
} HDISHIM_RF4CECtrlTxPower;

typedef struct HDISHIM_RF4CE_Device_DiagnosticInfo_t
{
    HDISHIM_RF4CEIEEEAddress  address;
	HDISHIM_RF4CECtrlLinkQuality Link_Quality;
	HDISHIM_RF4CECtrlPairedDeviceInfoEx2 pairingdeviceInfo;
} HDISHIM_RF4CE_DEVICE_DIAGNOSTIC_INFO;
/* HDISHIM_RF4CECtrlDiagnostic structure */
typedef struct HDISHIM_RF4CECtrlDiagnostic_t
{
    ULONG  constant;
    ULONG  managed;
} HDISHIM_RF4CECtrlDiagnostic;

/* HDISHIM_RF4CECtrlGetDiagnostic structure */
typedef struct HDISHIM_RF4CECtrlGetDiagnostic_t
{
    HDISHIM_RF4CECtrlDiagnostic  diagnostic;
    union
    {
        HDISHIM_RF4CECtrlAgility      agility;
        HDISHIM_RF4CECtrlLinkQuality  linkQuality;
        HDISHIM_RF4CECtrlTxPower      txPower;
        UBYTE               reserved[64];
    } u;
} HDISHIM_RF4CECtrlGetDiagnostic;

/*****************************  FUNCTION PROTOTYPES ******************************************/
HDI_STATUS HDISHIM_GetRF4CENetworkInfo(HDISHIM_RF4CECtrlNetworkInfo * networkInfo );

HDI_STATUS HDISHIM_GetRF4CEAgilityInfo(HDISHIM_RF4CECtrlAgility * agility_info );

HDI_STATUS HDISHIM_GetRF4CE_DeviceDiagnosticInfo(HDISHIM_RF4CE_DEVICE_DIAGNOSTIC_INFO * dev_diagnostic );

HDI_STATUS HDISHIM_ResetRF4CEDevice(BOOLEAN factoryReset);

#endif /*__HDISHIM_RF4CE_H__*/

