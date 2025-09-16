
#if 0
#ifdef __cplusplus
extern "C" {
#endif

#include "ca_core.h"
#include "apirtc.h"

#include "ndstypes.h"
#include "n3t009.h"


typedef int (*CA_NOTIFY_APP_EVENT_FUNC) (ULONG event_id, UBYTE *payload);
void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT_FUNC caN3NotifyEvent);

#ifdef __cplusplus
}
#endif
#endif

#include "stdafx.h"
#include "msp.h"
#include "type.h"


#define MSP_VERSION_STRING "msp_version"
#define MSP_VERSION_DATE __DATE__
#define MSP_VERSION_TIME __TIME__
/*
typedef struct nds_time
{
    unsigned long   mutc;
    unsigned short  mjd;
}NDS_TIME;
*/
typedef unsigned short STATUS;
typedef void* XCATHANDLE;
typedef unsigned short XPROGHANDLE;
typedef unsigned long XULONG;

/*! \brief   IP interface type */
typedef enum ip_if_type_enum
{
    IP_IF_RS232    = 0,         /* NB. Values give order of preference */
    IP_IF_CABLE    = 1,         /*     So (for example) we use CABLE   */
    IP_IF_EXT_PSTN = 2,         /*     in preference to PSTN modem     */
    IP_IF_INT_PSTN = 3,         /*     Supported range 0..31           */
    IP_IF_ETHERNET = 4,
    IP_IF_ETHERNET_OVER_USB_GSM = 5, /* CQ 862939 - Porting USBWare MNT changes to main */
    IP_IF_ETHERNET_OVER_USB_CDC = IP_IF_ETHERNET_OVER_USB_GSM,  /* CQ 1115232 - Added USB ACM device support */
    /* Caution!! - When adding new types, The ip_if_priority_map_table &
    ip_priority_if_map_table in IpIfaceInit() needs to be updated accordingly. */
    
    IP_IF_INVALID = 0xFF      /* Interface invalid/don't care. Addition of new values should be before This value*/
}IP_IF_TYPE;

/*! \brief  OFSFNCLBK */
typedef void (*OFSFNCLBK)(ULONG event,
                          void *payload,
                          unsigned char payload_size);

/*! \brief  Enum to define all the communication interfaces */
typedef enum comm_link_if_type_enum
{
  COMM_LINK_IF_RS232    = 0,
  COMM_LINK_IF_CABLE,
  COMM_LINK_IF_EXT_PSTN,
  COMM_LINK_IF_INT_PSTN,
  COMM_LINK_IF_ETHERNET

/* Other communication interfaces like USB can be added when supported */
}COMM_LINK_IF_TYPE;

/*! \brief  State of the communication link */
typedef enum comm_link_state
{
  COMM_LINK_NOT_CONNECTED = 0,
  COMM_LINK_CONNECTED     = 1,
  COMM_LINK_ERROR
}COMM_LINK_STATE;




#ifdef __cplusplus
extern "C" {
#endif

int MSP_Init (void);
void MSP_Task (void *pvArg);

const char* MSP_WhatComId(void);
const char* CommonUtils_WhatComId(void);
char * Msp_GetVersion(void);


STATUS APINdsTimeToAnsiTimeType (const NDS_TIME *nds_time, ULONG *ansi_time_t);

void * CORE_SetAlarm(unsigned long delay, void (*AlarmCallback)(void*));
void CORE_CancelAlarm(void *handle);
STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time);
typedef int (*CA_NOTIFY_APP_EVENT_FUNC) (ULONG event_id, unsigned char *payload);
void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT_FUNC caN3NotifyEvent);
typedef void (*MW_NOTIFY_TIME_AVAILABLE_FUNC)(const NDS_TIME *nds_time);
STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time);
STATUS APIOfsRegisterNetworkStatus (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent);

STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
                             unsigned char if_device_no,
                             COMM_LINK_STATE * comm_link_state);



USHORT CORE_RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn);

STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds);

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time);


STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time);

STATUS CaApi_GetCaEventPayloadLength(unsigned long event_id, unsigned long payload_handle, int *data_length);


STATUS CaApi_GetCaEventPayload(unsigned long event_id, unsigned long payload_handle, int buf_size, int *data_length, unsigned char *data_buffer);

void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT_FUNC caN3NotifyEvent);

STATUS XCATALOG_GetProgramSize (XCATHANDLE  handle,
	                             XPROGHANDLE phandle,
								 XULONG *size);
typedef STATUS (*FP_SYSTEM_UPDATE_NOTIFICATION_CB) (ULONG event, void *payload, USHORT payload_len);
STATUS APIRegisterForSystemUpdates (ULONG event_mask, FP_SYSTEM_UPDATE_NOTIFICATION_CB notify_cb);

#ifdef __cplusplus
}
#endif

STATUS APIRegisterForSystemUpdates (ULONG event_mask, FP_SYSTEM_UPDATE_NOTIFICATION_CB notify_cb)
{
	return 0;
}
const char* MSP_WhatComId (void)
{
	return NULL;
}
const char* CommonUtils_WhatComId (void)
{
	return NULL;
}

char * Msp_GetVersion ()
{
    return(MSP_VERSION_STRING " "MSP_VERSION_DATE " " MSP_VERSION_TIME);
}


void * CORE_SetAlarm(unsigned long delay, void (*AlarmCallback)(void*))
{

	return 0;
}

void CORE_CancelAlarm(void *handle)
{
	return;
}

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
   
   //hardcoded so that when we  check for TIME in session mgr to enable sessions  we get non-zero value..
	nds_time->mjd = 100;
    nds_time->mutc = 100;  

	return 0;
}

STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{

	//hardcoded so that when we  check for TIME in session mgr to enable sessions, we get non-zero value...
	*ansi_time_t = 100;
	return 0;
}


STATUS APIOfsRegisterNetworkStatus (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent)
{
	return 0;
}


STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
                             unsigned char if_device_no,
                             COMM_LINK_STATE * comm_link_state)
{
	return 0;
}


USHORT CORE_RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn)
{
	return 0;
}

STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
	return 0;
}

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
	return 0;
}

STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
	return 0;
}

STATUS CaApi_GetCaEventPayloadLength(unsigned long event_id, unsigned long payload_handle, int *data_length)
{
	return 0;
}

STATUS CaApi_GetCaEventPayload(unsigned long event_id, unsigned long payload_handle, int buf_size, int *data_length, unsigned char *data_buffer)
{
	return 0;
}

void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT_FUNC caN3NotifyEvent)
{
}

STATUS XCATALOG_GetProgramSize (XCATHANDLE  handle,
	                             XPROGHANDLE phandle,
								 XULONG *size)

{
	    *size = 0;
		return 0;
}