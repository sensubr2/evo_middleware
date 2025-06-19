/******************************************************************************
*           Copyright (c) 2015       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  RF4CE Utilities                                     *
*  File Name           :  Rf4CE.h                                             *
*  Author              :  Pooja S                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with RF4CE Device                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifndef _RF4CE_H_
#define _RF4CE_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef STATUS (*RF4CEDeviceStatusHandler)(_in_ USHORT device_handle, _in_ USHORT device_status) ;

void ENGAPIRF4CERegisterDeviceStatusNotificationHandler( _in_ RF4CEDeviceStatusHandler handler);

STATUS RF4CE_EventHandler(_in_ ULONG event, _in_ void* payload);

STATUS ENGAPIRF4CEDeviceStartScan( _in_ USHORT profile_type, _in_ USHORT scan_timeout);

STATUS ENGAPIRF4CESetDevicePairingStatus(  _in_ USHORT profile_type, _in_ RF_DEVICE_PAIRING_STATUS pairing_status );

STATUS ENGAPIRF4CEGetDevicePairingKeys( _in_ USHORT device_handle, _out_ UBYTE* pairing_keys);

STATUS ENGAPIRF4CEGetDevicePairingStatus( _in_ USHORT device_handle, _out_ RF_DEVICE_PAIRING_STATUS* pairing_status);

STATUS ENGAPIRF4CEGetDeviceBatteryStatus( _in_ USHORT device_handle, _out_ USHORT* battery_status);

STATUS ENGAPIRF4CEActiveDeviceGetBatteryLevel( _in_ USHORT profile_type, _out_ USHORT* battery_level);

STATUS HandleBatteryStatusEvent(PL_RF_DEVICE_BATTERY_INFO* battery_status);

STATUS ENGAPIRF4CEGetDeviceUnPairingStatus( _in_ USHORT device_handle,
                        _out_ RF_DEVICE_UNPAIRING_STATUS* unpairing_status);

USHORT ENGAPIRF4CEGetNumPairedDevice(void);

STATUS ENGAPIRF4CEGetPairedDeviceList(RF4CE_DEVICE *rf_device, USHORT *num_device);

STATUS ENGAPIRF4CEUnPairDevice(RF4CE_DEVICE *rf_device);

STATUS ENGAPIRF4CEGetNetworkInfo(RF4CE_CONTROL_NETWORK_INFO *nw_info);

STATUS ENGAPIRF4CEGetAgilityInfo(RF4CE_CONTROL_AGILITY *agility_info);

STATUS ENGAPIRF4CEGetDeviceDiagnostics(RF4CE_DEVICE *rf_device,RF4CE_DEVICE_DIAG_INFO *diag_info);

STATUS ENGAPIRF4CEResetControlDevice(BOOLEAN factory_reset);


#endif /* _RF4CE_H_ */


