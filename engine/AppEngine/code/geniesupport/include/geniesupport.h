/*************************************************************************
*
*  Project Name        : APPEngine
*  Task/Module Name    : Engine interface for Genie test
*  File Name           : geniesupport.h
*  Author              : Basawaraj P
*  Originated          : 06/05/2014
*
*  Description         : Header file to support Genie test.
*
**************************************************************************/
#ifndef _GENIESUPPORT_H_
#define _GENIESUPPORT_H_

/* General includes */
#include "type.h"
#include "core_genie.h"


#ifdef FEATURE_GENIE_SUPPORT

typedef enum _MEDIA_CONNECTION_TYPE
{
    MEDIA_CONNECTION_TYPE_INVALID   = 0x0,
    MEDIA_CONNECTION_TYPE_LIVE      = 0x1,
    MEDIA_CONNECTION_TYPE_SI        = 0x2,
    MEDIA_CONNECTION_TYPE_RECORD    = 0x3
}MEDIA_CONNECTION_TYPE;

typedef union _MEDIA_CONN_TYPE_PARAM
{
    SERVICE_REF service_ref;
} MEDIA_CONN_TYPE_PARAM;

typedef struct _MEDIA_CONN_PARAM
{
    MEDIA_CONNECTION_TYPE media_conn_type;
    MEDIA_CONN_TYPE_PARAM media_conn_type_param;
} MEDIA_CONN_PARAM;


BOOLEAN ENGAPIGENIESUPPORTIsCardActivated(void);
STATUS ENGAPIGENIESUPPORTSetEthernetConnectionState(TAG config_data);
LONG ENGAPIGENIESUPPORTSetUserIOKey(CORE_SHIM_DEVICE_INFO *device_info);
STATUS ENGAPIGENIESUPPORTBlockUnblockExternalKeys(BOOLEAN external_key_flag);
LONG ENGAPIGENIESUPPORTSetRfFrontEnd(CORE_SHIM_DEVICE_INFO *device_info);
STATUS ENGAPIGENIESUPPORTSetUserQuotaSize(SHORT percentage);
BOOLEAN ENGAPIGENIESUPPORTSetHdmiStatus(BOOLEAN hdmi_state);
BOOLEAN ENGAPIGENIESUPPORTSetUsbStatus(USHORT device_id, BOOLEAN usb_state);
BOOLEAN ENGAPIGENIESUPPORTSetSmartCardStatus(UBYTE card_state); 
BOOLEAN ENGAPIGENIESUPPORTSetRFRemoteBatteryLevel(UBYTE battery_level);

STATUS ENGAPIGENIESUPPORTGetMediaConnectionDetails(MEDIA_CONN_PARAM *media_conn_param, XCONN_DETAILS *xconn_details);
STATUS ENGAPIGENIESUPPORTSaveCurrentTime(void);
const char * ENGAPIGetEnvValue(const char* test_name);

#endif /* FEATURE_GENIE_SUPPORT */

#endif /* _GENIESUPPORT_H_ */
