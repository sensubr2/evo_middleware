/******************************************************************************
*           Copyright (c) 1999,2003  : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  TransportStream settings module                     *
*  File Name           :  TransportStream.h                                   *
*  Author              :  Raghu G                                             *
*                                                                             *
*  Description         :  Interface to deal with Application transport stream *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.15  $$Author:   pramodk  $$Date:   Jul 05 2007 20:21:06  $  *
*                                                                             *
******************************************************************************/


#ifndef _TRANSPORTSTREAM_H_
#define _TRANSPORTSTREAM_H_

/* This inclusion has to be removed when onsim_old & onstore_old gets removed */
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Required to do the CA callback trigger, when signal is not locked. It indicates what type of callback to perform.
This macro needs to remove, once CORE exposes the proper define for CA callback*/
#define CA_CALLBACK_TYPE 	(8)

/* If scan happens on client defined entry points which are not stored in NVRAM and if home TS is found
    found among this list then the corresponding entry point index is stored to NVARM by adding this offset.
    On subsequent bootups this will help in deciding from where to get the tuning delivery descriptor i.e. if the
    entry point index is greater than this offset it means get the desc from client.h else read from NVRAM */
#define ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET     (10000)

#define INVALID_TS_ID	(0)
#define INVALID_NW_ID	(0)

#ifdef NUM_SATCRS_CONNECTED
#define EPGE_NUM_SATCRS_CONNECTED (NUM_SATCRS_CONNECTED)
#else
#define EPGE_NUM_SATCRS_CONNECTED (1)
#endif

typedef enum _SIGNAL_MONITOR_TYPE
{
    SIGNAL_MONITOR_TYPE_NONE = 0x00,
    SIGNAL_MONITOR_TYPE_LOCATOR = 0x01
}SIGNAL_MONITOR_TYPE;

typedef enum
    _TUNER_ID
    {
        TUNER_0 = 0,
        TUNER_1	= 1,
        TUNER_2 = 2,
        TUNER_3 = 3,
        TUNER_LAST = 4
    }TUNER_ID;

/*  The structure for tuning status, to be used for diagnostics information */
typedef enum
    _TUNING_STATUS
    {
        TUNING_STATUS_LOCKED = 0,
        TUNING_STATUS_NOT_LOCKED = 1,
        TUNING_STATUS_SERVICE_UNAVAILABLE = 2,
        TUNING_STATUS_SERVICE_RUNNING = 3,
        TUNING_STATUS_NOT_AVAILABLE = 4,
        TUNING_STATUS_TS_ID_MISMATCH = 5,
        TUNING_STATUS_TUNING_ALT_FREQ = 6,
        TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT = 7,
        TUNING_STATUS_PMT_PID_UNAVAILABLE = 8,
        TUNING_STATUS_TUNER_NON_EXISTENT = 9
    }TUNING_STATUS;

typedef enum _SWM_DETECTION_STATUS
{
    SWM_DETECTED = 0,
    SWM_NOT_DETECTED = 1
}SWM_DETECTION_STATUS;

/* Network work configuration */
typedef struct
    _NETWORK_CONFIG
    {
        TRANSPORT_STREAM  transport_stream  ;
        UBYTE           network_name[EPGE_NV_MAX_SATELLITE_NAME]    ;
        USHORT          network_id          ;
        USHORT          num_network_ts      ;
        BOOLEAN         is_home_nw;
    } NETWORK_CONFIG;

typedef struct _SIGNAL_MONITOR_PARAM
{
    ULONG signal_monitor_type;

    union
    {
        LOCATOR locator;
    }signal_monitor_param;
}SIGNAL_MONITOR_PARAM;

/* Structure to hold the signal lock timeout information based on fe type */
typedef struct _SIGNAL_LOCK_TIMEOUT_INFO
{
    FRONTEND_TYPE tuner_type;
    FRONTEND_SUB_TYPE tuner_sub_type;
    USHORT timeout;
}SIGNAL_LOCK_TIMEOUT_INFO;

/* Structure to hold the signal lock information */
typedef struct _SIGNAL_LOCK_INFO
{
    TUNING_STATUS tuning_status;
    USHORT context_id;
}SIGNAL_LOCK_INFO;

typedef void
    (*SignalQualityCallback)(_in_ USHORT tuner_id,
        _in_ uint32_t bit_error_rate,
        _in_ UBYTE signal_strength,
        _in_ UBYTE signal_quality);

typedef void
    (*SignalQualityExCallback)(_in_ USHORT tuner_id,
        _in_ ULONG bit_error_rate,
        _in_ UBYTE signal_strength,
        _in_ UBYTE signal_quality,
        _in_ USHORT carrier_noise_ratio,
        _in_ USHORT transport_stream_id);

typedef void
    (*SignalInformationMonitoringCallback)(_in_ ULONG signalsource_mask,
        _in_ uint32_t bit_error_rate,
        _in_ UBYTE signal_strength,
        _in_ UBYTE signal_quality,
        _in_ USHORT carrier_noise_ratio);

typedef void
    (*SignalLockCallback) (_in_ USHORT tuner_id,
        _in_ USHORT isLocked);

typedef void
    (*SignalLockExCallback) (_in_ SIGNAL_LOCK_INFO       *signal_lock_info);

typedef void (*SwmStatusCallback) (_in_ USHORT device_type,
    _in_ DEVICE_NO tuner_id, _in_ ULONG status, _in_ ULONG channel_frequency);

typedef struct
    _ENG_SVC_INDICATOR_TYPE
    {
        USHORT srv_type;
        USHORT indicator_type;
    }ENG_SVC_INDICATOR_TYPE;

typedef struct _SATELLITE_FRONTEND_PARAMS
{
    ULONG retrieval_source;
    ULONG network_id;
}SATELLITE_FRONTEND_PARAMS;

typedef struct _IP_FRONTEND_PARAMS
{
    ULONG retrieval_source;
}IP_FRONTEND_PARAMS;

typedef struct _TRANSPORT_STREAM_FILTER
{
    ULONG frontend_type;
    union {
        SATELLITE_FRONTEND_PARAMS sat_data;
        IP_FRONTEND_PARAMS ip_data;
        } frontend_data;
} TRANSPORT_STREAM_FILTER;

typedef enum _RETRIEVAL_SOURCE
{
    RETRIEVAL_SOURCE_NVRAM = 0x01,
    RETRIEVAL_SOURCE_CLIENT = 0x02,
    RETRIEVAL_SOURCE_NIT = 0x04
} RETRIEVAL_SOURCE;

typedef enum _lnb_power_mode
{
    LNB_POWER_OFF,
    LNB_POWER_ON
}LNB_POWER_MODE;


#define QPSK                        1
#define BPSK                        2
#define MOD_8PSK                    2  /* BPSK is used in DVB-S and MOD_8PSK used in DVB-S2 */
#define QPSK_SPECTRUM_INVERT        17
#define BPSK_SPECTRUM_INVERT        18

#define SAT_EAST_POSITION           1
#define SAT_WEST_POSITION           0

#define DVB_ROLL_OFF_0_35    (0)
#define DVB_ROLL_OFF_0_25    (1)
#define DVB_ROLL_OFF_0_20    (2)

#define TS_BUFFER_HIGH_THRESHOLD 1
#define TS_BUFFER_LOW_THRESHOLD 0

typedef STATUS (*TSBufferThresholdNotificationHandler)(UBYTE) ;
/* Functions used */

/*********************External Functions exposed*****************************/

void
    TRANSPORTSTREAM_Init(void);

/******************************************************************************
Function    :   ENGAPITransportStreamGetFilteredTransportStreamListSize

Description :   Get the Transport Stream List Size based on the Filters

Parameters  :   _in_ Transport Stream Filter class Object
                _out_ size of Transport Stream

Returns     :   status OK on success else ERROR.

******************************************************************************/
STATUS ENGAPITransportStreamGetFilteredTransportStreamListSize(
    _in_ TRANSPORT_STREAM_FILTER *ts_filter_params, _out_ USHORT *size);

/******************************************************************************
Function : ENGAPITransportStreamGetFilteredTransportStream

Description : Method to get the Transport Stream List based on the Filters.

Parameters : _in_ USHORT ep_index
                  _in_ TRANSPORT_STREAM_FILTER *ts_filter_params
                  _out_ TRANSPORT_STREAM* transport_stream

Returns : status OK on success else ERROR.
******************************************************************************/
STATUS ENGAPITransportStreamGetFilteredTransportStream(_in_ USHORT ep_index,
    _in_ TRANSPORT_STREAM_FILTER *ts_filter_params, _out_ TRANSPORT_STREAM* transport_stream);


/******************************************************************************
Function    :   ENGAPITransportStreamGetEntryPointType

Description :   Returns entry-point type , e.g. satellite,cable

Returns     :   USHORT
******************************************************************************/
USHORT
    ENGAPITransportStreamGetEntryPointType(void);

/******************************************************************************
Function    :   ENGAPITransportStreamTuneToTransportStream

Description :   Tunes to the given transport stream

Parameters  :   tunerIndex - tuner id,
                transportStream - the reference to TRANSPORT_STREAM structure

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS
    ENGAPITransportStreamTuneToTransportStream (_in_ USHORT tuner_id,
        _in_ TRANSPORT_STREAM* transport_stream);

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
/******************************************************************************
Function    :   ENGAPITransportStreamRegisterSecondaryTransportStream

Description :   Stores the given transport stream's delivery descriptor

Parameters  :   transportStream - the reference to TRANSPORT_STREAM structure

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS
    ENGAPITransportStreamRegisterSecondaryTransportStream(
        _in_ TRANSPORT_STREAM* transport_stream);
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

/* Tunes to the Given LNB configuration */
STATUS
    ENGAPITransportStreamTuneToLNBConfig(_in_ USHORT tuner_id,
        _in_ LNB_CONFIG_EX *lnb_config);

/* Tunes to the Given diseqc configuration */
STATUS
    ENGAPITransportStreamTuneToDiSeqcConfig(_in_ USHORT tuner_id,
        _in_ DISEQC_MODE *diseqc_config);

/* Tunes to the Given network info */
STATUS
    ENGAPITransportStreamTuneToNetworkInfo(_in_ USHORT tuner_id,
        _in_ void *network_info);

/******************************************************************************
Function    :   ENGAPITransportStreamRegisterSignalQualityHandler

Description :   Register the Signal quality Event callback.

Returns     :   void

******************************************************************************/
STATUS
    ENGAPITransportStreamRegisterSignalQualityHandler(
        _in_ SignalQualityCallback handler);

/******************************************************************************
Function    :   ENGAPITransportStreamRegisterSignalQualityExHandler

Description :   Register the Signal Quality Extended Event callback.

Returns     :   void

******************************************************************************/
STATUS
    ENGAPITransportStreamRegisterSignalQualityExHandler(
        _in_ SignalQualityExCallback handler);

/******************************************************************************
Function    :   ENGAPITransportStreamRegisterTMSSignalQualityExHandler

Description :   Register the Signal Quality Extended Event callback for IVP.

Returns     :   void

******************************************************************************/
STATUS
    ENGAPITransportStreamRegisterTMSSignalQualityExHandler(
    _in_ SignalQualityExCallback handler);

/******************************************************************************
Function    :  ENGAPITransportStreamRegisterSignalInformationMonitoringHandler

Description :  Register the handler of Signal Information monitoring callback .

Arguments   :  _out_ handler - used to notify the signal information to native.

Returns     :  STATUS - returns OK if success,Otherwise ERROR.

******************************************************************************/
STATUS
    ENGAPITransportStreamRegisterSignalInformationMonitoringHandler(
        _in_ SignalInformationMonitoringCallback handler);


/******************************************************************************

  Function  :   ENGAPITransportStreamEnableSignalQualityMonitoring

Description :    Start or Stop signal quality monitoring

Returns     :   void

******************************************************************************/
STATUS
    ENGAPITransportStreamEnableSignalQualityMonitoring(_in_ USHORT tuner_id,
        _in_ BOOLEAN enable);

/******************************************************************************

Function    :   ENGAPITransportStreamEnableSignalQualityExMonitoring

Description :   Start or Stop signal quality extended event monitoring

Returns     :   void

******************************************************************************/
STATUS
    ENGAPITransportStreamEnableSignalQualityExMonitoring(_in_ USHORT tuner_id,
        _in_ BOOLEAN enable);


/******************************************************************************
Function    :  ENGAPITransportStreamEnableSignalInformationMonitoring.

Description :  Starts the Signal Information monitoring event from core.

Arguments   :  _in_ signal_source_mask - Signal source mask value.

               _in_ signal_monitor_param - Monitoring parameters (Only service
                    reference is supported now.

Returns     :  STATUS - returns OK if success,Otherwise ERROR.

******************************************************************************/
STATUS
    ENGAPITransportStreamEnableSignalInformationMonitoring(_in_ ULONG signal_source_mask,
        _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param);


/******************************************************************************
Function    :  ENGAPITransportStreamEnableSignalInformationMonitoring.

Description :  Stops the Signal Information monitoring event from core.

Arguments   :  _in_ signal_source_mask - Signal source mask value.

Returns     :  STATUS - returns OK if success,Otherwise ERROR.

******************************************************************************/
STATUS ENGAPITransportStreamDisableSignalInformationMonitoring(_in_ ULONG signal_source_mask);


/******************************************************************************
Function    :  ENGAPITransportStreamCheckSignalSourceMask.

Description :  Validates the signal source of signal Information monitoring

Arguments   :  _in_ signal_source_mask - Signal source mask value.

Returns     :  STATUS - returns OK if success,Otherwise ERROR.

******************************************************************************/
STATUS
    ENGAPITransportStreamCheckSignalSourceMask(_in_ ULONG signalSourceMask);


/******************************************************************************

  Function  :   ENGAPITransportStreamRegisterSignalLockHandler

Description :   Register the Signal lock Event callback.

Returns     :   void

******************************************************************************/
STATUS
    ENGAPITransportStreamRegisterSignalLockHandler(_in_ USHORT tunerID,
        _in_ SignalLockCallback handler);

/******************************************************************************

  Function  :   ENGAPITransportStreamRegisterTMSSignalLockHandler

Description :   Register the Signal lock Event callback.

Returns     :   void

******************************************************************************/
void
    ENGAPITransportStreamRegisterTMSSignalLockHandler(_in_ SignalLockCallback handler);

/******************************************************************************

  Function  :   ENGAPITransportStreamRegisterTMSSignalLockExHandler

Description :   Register the Signal lock Ex callback.

Returns     :   void

******************************************************************************/
void
    ENGAPITransportStreamRegisterTMSSignalLockExHandler(_in_ SignalLockExCallback               handler);

#ifdef FEATURE_ANALYTICS_LOGGER
/******************************************************************************

  Function  :   ENGAPITransportStreamRegSgnlLckHndl_IVPLogger

Description :   Register the Signal lock Event callback for IVP logger.

Returns     :   STATUS - returns OK with success else returns ERROR

******************************************************************************/
STATUS
    ENGAPITransportStreamRegSgnlLckHndl_IVPLogger(_in_ SignalLockExCallback handler);

/******************************************************************************

  Function  :   ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger

Description :   Deregister the Signal lock Event callback for IVP logger.

Returns     :   STATUS - returns OK with success else returns ERROR

******************************************************************************/
STATUS
    ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger(void);
#endif

/******************************************************************************

  Function  :   ENGAPITransportStreamShutdownSignalLockHandler

Description :   Shut down the Signal lock Event callback.

Returns     :   void

******************************************************************************/
void
    ENGAPITransportStreamShutdownSignalLockHandler(void);

/******************************************************************************
Function    :   ENGAPITransportStreamGetTuningStatus

Description :   gets the tuning status of the given tuner

Returns     :   STATUS_CONTINUE

******************************************************************************/
STATUS
    ENGAPITransportStreamGetTuningStatus(_in_ DEVICE_NO tunerID,
        _out_ TUNING_STATUS* status);

/******************************************************************************
Function    :   ENGAPITransportStreamGetCurrentTuningStatus

Description :   This API returns the current tuning status of the give n tuner.
                As compared to ENGAPITransportStreamGetTuningStatus which returns
                the notified tuning status (after the signal loss timer expiry),
                however interactive application requires to know the current status
                of a tuner irrespective of the timer logic.
                Hence this API is exposed.

Returns     :   OK : in case API is successful otherwise ERROR

******************************************************************************/
STATUS
    ENGAPITransportStreamGetCurrentTuningStatus(_in_ DEVICE_NO tuner_id, _out_ TUNING_STATUS* status);

/******************************************************************************
Function    :   ENGAPITransportStreamGetContextTuningStatus

Description :   This API returns the notified tuning status of the given context.

Returns     :   OK : in case API is successful otherwise ERROR

******************************************************************************/
STATUS
    ENGAPITransportStreamGetContextTuningStatus(_in_ CONTEXT_ID context_id,_out_ TUNING_STATUS * status);

/******************************************************************************
Function    :   ENGAPITransportStreamGetContextCurrentTuningStatus

Description :   This API returns the current tuning status of the given context.
                As compared to ENGAPITransportStreamGetContextTuningStatus which returns
                the notified tuning status (after the signal loss timer expiry),
                however interactive application requires to know the current status
                of a tuner irrespective of the timer logic.
                Hence this API is exposed.

Returns     :   OK : in case API is successful otherwise ERROR

******************************************************************************/
STATUS
    ENGAPITransportStreamGetContextCurrentTuningStatus(_in_ CONTEXT_ID context_id, _out_ TUNING_STATUS* status);

/******************************************************************************
Function    :   ENGAPITransportStreamIsSignalQualityMonitored

Description :   Checks if the given tuner is monitored for signal quality

Parameters  :   IN  - tunerID
                OUT -
                    TRUE        if tuner is already being monitored
                    FALSE       Otherwise
Returns     :
                OK if success, ERROR otherwise
******************************************************************************/
STATUS
    ENGAPITransportStreamIsSignalQualityMonitored(_in_ USHORT tuner_id,
        _out_ BOOLEAN* is_monitored);

/****************************************************************************************
Function    :   ENGAPITransportStreamIsSignalQualityExMonitored

Description :   Checks if the given tuner is monitored for signal quality extended events

Parameters  :   IN  - tunerID
                OUT -
                    TRUE        if tuner is already being monitored
                    FALSE       Otherwise
Returns     :
                OK if success, ERROR otherwise
****************************************************************************************/
STATUS
    ENGAPITransportStreamIsSignalQualityExMonitored(_in_ USHORT tuner_id,
        _out_ BOOLEAN* is_monitored);

/******************************************************************************
Function    :   ENGAPITransportStreamSetNetworkId

Description :   Adds the Network Id to the list of broadcasters network Id

Parameters  :   IN : SHORT network_id
Returns     :
                OK if success, ERROR otherwise
******************************************************************************/
STATUS
    ENGAPITransportStreamSetNetworkId(_in_ USHORT network_id);

/******************************************************************************
Function    :   ENGAPITransportStreamGetNetworkName

Description :   Gets the name of the current network

Parameters  :   OUT  UBYTE* network_name
Returns     :
                OK if success, ERROR otherwise
******************************************************************************/
STATUS
    ENGAPITransportStreamGetNetworkName(_out_ UBYTE* network_name);

/******************************************************************************
Function    :   ENGAPITransportStreamGetSatelliteName

Description :   Gets the name of the Satellite with given delivery descriptor from Client data (Client.h).

Parameters  :   OUT  UBYTE* satellite_name : Name of the required Satellite.
                       IN     DELIVERY_DESC sat_tuning_data  : Tuning data for the given satellite.
Returns     :
                OK if success, ERROR otherwise
******************************************************************************/
STATUS
    ENGAPITransportStreamGetSatelliteName(_in_ DELIVERY_DESC sat_tuning_data, _out_ UBYTE* satellite_name);


/******************************************************************************
Function    :   ENGAPITransportStreamGetClientNetworkConfigListSize

Description :   Get the Client NetWork Config list size

Parameters  :

Returns     :    List size defined in Client.h

******************************************************************************/
USHORT
	ENGAPITransportStreamGetClientNetworkConfigListSize(void);

/******************************************************************************
Function : ENGAPITransportStreamGetClientNetworkConfigListSizeByCountry

Description : Get the client network config list size.
			  It returns value of EPGE_NV_MAX_LNB_CONFIG, if input param country
			  matches in client configuration [CLIENT_SATELLITE_IDS_BY_COUNTRY],
			  else it returns size 0 (Zero).

Parameters : _in_ COUNTRY_CODE country

Returns : List size defined in Client.h
******************************************************************************/
USHORT ENGAPITransportStreamGetClientNetworkConfigListSizeByCountry(
    _in_ COUNTRY_CODE country);

/******************************************************************************
Function    :   ENGAPITransportStreamGetTotalSATCRConfig

Description :   Gets the number of User bands of the given SATCR device.

Parameters  :  OUT USHORT* value - Number of userbands
               OUT UBYTE satcr_device - SATCR device for which the number of
                                        userbands are requested.

Returns     :    List size defined in Client.h

******************************************************************************/
STATUS
    ENGAPITransportStreamGetTotalSATCRConfig(_out_ USHORT *value, _in_ UBYTE satcr_device, _in_ USHORT satcr_index);


/******************************************************************************
Function    :   ENGAPITransportStreamGetActiveDeliveryDescriptor

Description :   Gets the satellite/cable delivery descriptor from NIT

Parameters  :   Delivery decriptor

Returns     :   status OK or non zero if error

******************************************************************************/
STATUS
	ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(_in_ SERVICE_REF  *srv_ref, _out_ DELIVERY_DESC *del_desc);

STATUS
	ENGAPITransportStreamGetCurrentServiceStatus(SERVICE_REF *service, SERVICE_STATUS *status);

/******************************************************************************
Function    :   ENGAPITransportStreamGetCurrentServiceLocator

Description :   Gets the NULL consumer service locator if stream type is PLAYBACK,
                else the current decoding service locator

Parameters  :   Service Locator

Returns     :   status OK or non zero if error

******************************************************************************/
STATUS
    ENGAPITransportStreamGetCurrentServiceLocator(LOCATOR *service_loc);

/******************************************************************************
Function    :   ENGAPITransportStreamIsAnyTunerMonitorSignalLock

Description :   To check whether the any tuner currently monitoring the signal lock status.

Parameters  : VOID

Returns     : TRUE 		- some of the tuners are currenly monitoring the signal lock status.
		     FALSE	- No one currently monitoring the signal lock status.
******************************************************************************/
BOOLEAN
	ENGAPITransportStreamIsAnyTunerMonitorSignalLock(void);

/******************************************************************************
Function    :   ENGAPITransportStreamGetDescriptorInfo

Description : Get the descriptor information

Parameters  : _in_ USHORT table_id
                _in_ int descriptor_tag
                _in_out_ UBYTE *descriptor_info
                _in_out_ USHORT *length
Returns     : status OK or non zero if error
******************************************************************************/

STATUS
    ENGAPITransportStreamGetDescriptorInfo(_in_ int table_id,_in_ int descriptor_tag,_in_out_ UBYTE *descriptor_info,_in_out_ USHORT *length);

/******************************************************************************
Function    :   ENGAPIRegisterHomeTSForSIMonitering

Description : Method to registers HomeTS with core for SI Monitoring

Returns     :
    OK          On Success
    ERROR       If the method fails to register Home TS with core

******************************************************************************/
STATUS ENGAPIRegisterHomeTSForSIMonitoring(void);

/******************************************************************************
Function    :   ENGAPITransportStreamGetActiveDeliveryDescriptor

Description :   Gets the active delivery descriptor based on the stream type.
                In case of playback, this API will return the NULL XCONN
                delivery if present. In case of RB, this API will return the
                corresponding recording xconn's delivery. In case of LIVE,
                this API will return the live viewing xconn's delivery

Parameters  :   Delivery decriptor

Returns     :   status OK or non zero if error

******************************************************************************/
STATUS ENGAPITransportStreamGetActiveDeliveryDescriptor(_out_ DELIVERY_DESC *del_desc);

/******************************************************************************
Function : ENGAPITransportStreamGetPrimaryFrontEndType

Description : Method gets the primary front end type. It gets the available
			  front end types from the core and then checks the current
			  front end type and if the current front end type is not an
			  IP_FRONTEND then it returns the same, in case the front end
			  type is an IP_FRONTEND then it checks for the next front end
			  type (if there is any) and returns the same. If there is only
			  one front end type then it returns the same.

Parameters : _out_ ULONG *front_end_type

Returns : status OK on success else ERROR.
******************************************************************************/
STATUS ENGAPITransportStreamGetPrimaryFrontEndType(
    _out_ ULONG *front_end_type);

/******************************************************************************
Function : ENGAPITransportStreamGetFrontEndTypes

Description : Method gets the currently supported front end types from CORE.

Parameters : _out_ ULONG *front_end_types
             _out_ USHORT *num_of_front_end

Returns : status OK on success else ERROR.
******************************************************************************/
STATUS ENGAPITransportStreamGetFrontEndTypes(
    _out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end);

/******************************************************************************
Function : ENGAPITransportStreamSetFrontEndTypes

Description : Method sets the requested front end types with CORE and also
			  change the bouquet (see VIDEOGUARD_ChangeBouquet for more info)
			  if FEATURE_HYBRID_SERVICE_LIST is defined.

Parameters : _in_ ULONG *front_end_types
             _in_ USHORT num_of_front_end

Returns : status OK on success else ERROR.
******************************************************************************/
STATUS ENGAPITransportStreamSetFrontEndTypes(
    _in_ ULONG *front_end_types, _in_ USHORT num_of_front_end);

/******************************************************************************
Function : ENGAPITransportStreamGetStartupEntryPointInfo

Description : Method gets the entry point index and source for a given frontend type

Parameters : _in_ ULONG frontendtype
                  _out_ USHORT *source
                  _out_ USHORT *ep_index

Returns : STATUS
******************************************************************************/

STATUS ENGAPITransportStreamGetStartupEntryPointInfo (_in_ ULONG frontendtype, _out_ USHORT *source, _out_ USHORT *ep_index);

/******************************************************************************
Function : ENGAPITransportStreamGetTSFromIndexSrc

Description : Method gets the transport stream from the given source.

Parameters : _in_ USHORT ep_index
                  _in_ USHORT source
                  _in_ ULONG *front_end_type
                  _out_ TRANSPORT_STREAM* transport_stream

Returns : status OK on success else ERROR.
******************************************************************************/

STATUS ENGAPITransportStreamGetTSFromIndexSrc (_in_ USHORT ep_index,
    _in_ USHORT source, _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream);

/******************************************************************************
Function : ENGAPITransportStreamGetDeliveryDescFromFreq

Description : Method gets the Delivery descriptor for given frequency.

Parameters : _in_out_ DELIVERY_DESC* delivery_desc : _in_ frequency and tag

Returns : status OK on success else ERROR.
******************************************************************************/

STATUS ENGAPITransportStreamGetDeliveryDescFromFreq(_in_out_ DELIVERY_DESC* delivery_desc);

/******************************************************************************
Function : ENGAPITransportStreamGetPreviousLockedSatelliteName

Description : Method gets previously locked satellite name

Parameters : _out_ UBYTE* satellite_name : previously locked satellite name

Returns : status OK on success else ERROR.
******************************************************************************/
STATUS ENGAPITransportStreamGetPreviousLockedSatelliteName(_out_ UBYTE *satellite_name);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
Function : ENGAPITransportStreamGetServiceTuneDiagnosticsInfo

Description : Method gets the diagnostics info related to service tune.

Parameters : _in_ ULONG buffer_size :  _out_ UBYTE *diaginfo_buffer

Returns : status OK on success else ERROR.
******************************************************************************/
STATUS ENGAPITransportStreamGetServiceTuneDiagnosticsInfo(
    _in_ ULONG buffer_size, _out_ UBYTE *diaginfo_buffer);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef FEATURE_SWM_SUPPORT
/******************************************************************************
Function : ENGAPITransportStreamStartSwmDetection

Description : Method to start SWM detection and channel registration.
              The start status will be returned asynchrnously.

Parameters : None

Returns : void
******************************************************************************/
void ENGAPITransportStreamStartSwmDetection(void);

/******************************************************************************
Function : ENGAPITransportStreamStopSwmDetection

Description : Method to stop SWM detection and channel registration. It is
              synchronous call.
Parameters : None

Returns : void
******************************************************************************/
void ENGAPITransportStreamStopSwmDetection(void);

/******************************************************************************
Function    : ENGAPITransportStreamRegisterSwmDetectionHandler

Description : Register function for SWM(Single Wire Mulitiswitch) detection status
              notification handler

Parameters  : _in_ handler of type SwmStatusCallback

Returns     :  none

******************************************************************************/
void ENGAPITransportStreamRegisterSwmDetectionHandler(_in_ SwmStatusCallback handler);

#endif /* FEATURE_SWM_SUPPORT */

/****************Functions Internal To AppEngine ******************************/

void
    TRANSPORTSTREAM_Init(void);

/******************************************************************************
Function    :   TRANSPORTSTREAM_GetTransponderName

Description :   Read Transponder-name of given index from the NVRAM,
                Here 2nd argument 'transponderName' must be UBYTE array of size EPGE_NV_MAX_SATELLITE_NAME
Returns     :
    OK          On Success
    ERROR       If the data could not be fetched
******************************************************************************/
STATUS
    TRANSPORTSTREAM_GetTransponderName(_in_ USHORT transponder_index, _out_ UBYTE *transponderName);

/******************************************************************************
Function    :   TRANSPORTSTREAM_HandleServiceStatus

Description :   Handler for EV_SERVICE_STATUS. The signal loss is notified to the
                application after a delay of CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION (Cfg.h).
                The signal lock should be notified to the aplication immediately.

Returns     :   STATUS_CONTINUE

******************************************************************************/
STATUS
    TRANSPORTSTREAM_HandleServiceStatus(_in_ ULONG event, _in_ void* payload,_in_ BOOLEAN notify_epg);

STATUS
	TRANSPORTSTREAM_SignalLockSwitch(_in_ USHORT tuner_id, _in_ BOOLEAN signal_notification);

/***********************************************************************************************
Function    :   TRANSPORTSTREAM_HandleSignalQuality

Description :   Handler for EV_SIGNAL_QUALITY, Needed to notify the signal  level and the
                bit error rate to application.

Returns     :   STATUS_CONTINUE

**************************************************************************************************/
STATUS
    TRANSPORTSTREAM_HandleSignalQuality(_in_ ULONG event, _in_ void* payload);

/**************************************************************************************************
Function    :   TRANSPORTSTREAM_HandleSignalQualityEx

Description :   Handler for EV_SIGNAL_QUALITY_XT, needed to notify the bit error rate, signal level
				and the carrier noise ratio to application.

Returns     :   STATUS_CONTINUE

***************************************************************************************************/
STATUS
    TRANSPORTSTREAM_HandleSignalQualityEx(_in_ ULONG event, _in_ void* payload);

/**************************************************************************************************
Function    :   TRANSPORTSTREAM_HandleSubtitleLanguage

Description :   Handler for EV_CURRENT_SUBTITLE_LANGUAGE, enable/disable subtitles for default language
			based on client configuration

Returns     :   STATUS_CONTINUE

***************************************************************************************************/
STATUS
    TRANSPORTSTREAM_HandleSubtitleLanguage(_in_ ULONG event, _in_ void* payload);

/*********************************************************************/
/* Function: TRANSPORTSTREAM_Handler

 Description:  Main Handler for the Frontend related events
                 which calls functions for respective events

   Returns:
     OK                   If the event is consumed
     STATUS_DEFER_DEFAULT pass the event to the default handler list
     STATUS_CONTINUE    pass the event on for further handlers
     ERROR              otherwise.

   Parameters:
    ULONG           IN  the event id.
    void*           IN  the events payload.
*********************************************************************/
STATUS
    TRANSPORTSTREAM_Handler (_in_ ULONG event, _in_ void* payload);

/******************************************************************************
Function    :   TRANSPORTSTREAM_SelectSignalOnStartup

Description :   Tunes to the given transport stream

Parameters  :   transportStream - the reference to TRANSPORT_STREAM structure

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS
    TRANSPORTSTREAM_SelectSignalOnStartup(_in_ TRANSPORT_STREAM* transportStream);

/******************************************************************************
Function    :   TRANSPORTSTREAM_CompareDeliveryDescriptor

Description :   Compares delivery descriptor

Parameters  :   delivery_desc_1, delivery_desc_2,*is_true

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS
    TRANSPORTSTREAM_CompareDeliveryDescriptor(_in_ DELIVERY_DESC *delivery_desc_1,
    _in_ DELIVERY_DESC *delivery_desc_2, _out_ BOOLEAN *is_true);


/******************************************************************************
Function    :   TRANSPORTSTREAM_CompareDeliveryDescriptor

Description :   Delivery descriptor comparison for determining/generating
				TS id should not not include FEC_inner & Modulation

Parameters  :   delivery_desc_1, delivery_desc_2,*is_true

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS TRANSPORTSTREAM_CompareSATDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true);


/******************************************************************************
Function    :   TRANSPORTSTREAM_SetLNBConfigEx

Description :   Sets the LNB extended values

Parameters  :

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS
	TRANSPORTSTREAM_SetLNBConfigEx(_in_ USHORT lnb_index, _in_ LNB_CONFIG_EX *lnb);

STATUS
	TRANSPORTSTREAM_AutoScanAtBootUp(void);

STATUS
	TRANSPORTSTREAM_BufferThresholdHandler (_in_ ULONG event, _in_ void* payload);

/******************************************************************************
Function : TRANSPORTSTREAM_DoManualTuneForIPFrontend

Description : Method does manual tune for Ip frontend once scan is over.

Parameters :

Returns :
******************************************************************************/
void TRANSPORTSTREAM_DoManualTuneForIPFrontend (void);

ULONG
	ENGAPITransportStreamGetTSBufferLevel(void);

void
    ENGAPISystemRegisterTSBufferThresholdNotificationHandler( _in_ TSBufferThresholdNotificationHandler handler);

/******************************************************************************
Function    :   TRANSPORTSTREAM_SetNullXConnRequestState

Description :   Sets the NULL consumer request state

Parameters  :

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
void
	TRANSPORTSTREAM_SetNullXConnRequestState(_in_ BOOLEAN  req_state);

/******************************************************************************
Function    :   TRANSPORTSTREAM_ProcessDynamicPassphrase

Description :   Register the dynamic pass phrase with core to collect NIT/BAT

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS TRANSPORTSTREAM_ProcessDynamicPassphrase(void);
/******************************************************************************
Function    :   TRANSPORTSTREAM_PropagateEvent

Description :   API to propagate the system event which is handled by the ITVEngine

Parameters: _in_ ULONG event
            _in_ void *payload
Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS
    TRANSPORTSTREAM_PropagateEvent (_in_ ULONG event, _in_ void* payload);

/******************************************************************************
Function    :   TRANSPORTSTREAM_TriggerLastServiceStatus

Description :   API to trigger the last CA Status to Application.

Parameters: void

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS TRANSPORTSTREAM_TriggerLastServiceStatus(void);

/******************************************************************************
Function	: TRANSPORTSTREAM_IsManualTunePerformed

Description : API to check whether first time Manual tune performed or not.
              This check is required to process NIT - A notification while
              enabling PVR mode with XTV.

Parameters: void

Returns :  BOOLEAN: TRUE, if Manual tune is performed. Else FALSE
******************************************************************************/
BOOLEAN TRANSPORTSTREAM_IsManualTunePerformed(void);

/******************************************************************************
Function    :   TRANSPORTSTREAM_HandleLiveTune

Description : Function to reset the timer with every tune call
Parameters  : fe_type      Frontend Type
              fe_sub_type  Frontend Sub Type
              context_id   context id

Returns     : void
******************************************************************************/
void TRANSPORTSTREAM_HandleLiveTune(_in_ FRONTEND_TYPE fe_type, _in_ FRONTEND_SUB_TYPE fe_sub_type, _in_ CONTEXT_ID context_id);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
/******************************************************************************
Function    :   TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor

Description :   Delivery descriptor comparison. This comparision ignores the FEC rates
                and compares the rest of the parameters.

Parameters  :   desc_1, desc_2,*is_true

Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1,
    _in_ DELIVERY_DESC *desc_2, _out_ BOOLEAN *is_true);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

/******************************************************************************
Function : TRANSPORTSTREAM_GetEntryPointType

Description : Function to get the entry point type.

Parameters : void

Returns : USHORT.entry_point_type
******************************************************************************/
USHORT TRANSPORTSTREAM_GetEntryPointType(void);

/******************************************************************************
Function : TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType

Description : Method to get entry point type from fron end type (input param).

Parameters : _in_ ULONG front_end_type

Returns : USHORT.entry_point_type
******************************************************************************/
USHORT TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType(
    _in_ ULONG front_end_type);

/******************************************************************************
Function : TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType

Description : Method to get front end type from entry point type(input param).

Parameters : _in_ USHORT.entry_point_type

Returns : ULONG.front_end_type
******************************************************************************/
ULONG TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(
    _in_ USHORT entry_point_type);

/******************************************************************************
Function : TRANSPORTSTREAM_IsManualTuneCalledByEPG

Description : Method tells whether the APIManualTune is called by Application
			  (EPG) or not.
              NOTE:-This function is being exposed to DVBSIM module to know
			  that when the service list update notification has to be sent to
			  Application in case of Hybrid box. If the APIManualTune is called
			  by the Application i.e. its a First time Installation case then
			  ServiceList update notification will be send on BAT acuired from
			  any one of the source.But if its APIManualTune is not called by
			  Application i.e. its a normal bootup case then Engine will send
			  the service list update notification on acuiring services(BAT
			  updates) from both ths sources.

Parameters : void

Returns : BOOLEAN: TRUE, if Manual tune is performed by Application. Else FALSE
******************************************************************************/
BOOLEAN TRANSPORTSTREAM_IsManualTuneCalledByEPG(void);

/******************************************************************************
Function : TRANSPORTSTREAM_UpdateManualTuneCalledByEPG

Description : Method sets the f_is_manual_tune_called_by_epg with the given tune_flag.

Parameters : _in_ BOOLEAN tune_flag

Returns : void
******************************************************************************/
void TRANSPORTSTREAM_UpdateManualTuneCalledByEPG(_in_ BOOLEAN tune_flag);

/******************************************************************************
Function : TRANSPORTSTREAM_GetTransportStream

Description : Method gets the transport stream from client.h for the given index.

Parameters : _in_ USHORT ep_index
                  _in_ ULONG *front_end_type
                  _out_ TRANSPORT_STREAM* transport_stream

Returns : status OK on success else ERROR.
******************************************************************************/

STATUS TRANSPORTSTREAM_GetTransportStream (_in_ USHORT ep_index,
    _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream);

/******************************************************************************
Function     : TRANSPORTSTREAM_TuneToTransportStream

Description : Tunes to the given transport stream

Parameters : _in_ USHORT tuner_id,
                  _in_ TRANSPORT_STREAM* transport_stream
                  _in_ BOOLEAN is_initiated_by_epg

Returns      : OK if success else ERROR
******************************************************************************/
STATUS TRANSPORTSTREAM_TuneToTransportStream(_in_ USHORT tuner_id,
        _in_ TRANSPORT_STREAM* transport_stream, _in_ BOOLEAN is_initiated_by_epg);

/******************************************************************************
Function     : TRANSPORTSTREAM_GetPreviousLockedTSInfo

Description  : Gets previous locked TS information from NVRAM or client

Parameters : _in_ ULONG front_end_type
                  _out_ TRANSPORT_STREAM* transport_stream

Returns      : OK if success else ERROR
******************************************************************************/
STATUS TRANSPORTSTREAM_GetPreviousLockedTSInfo(_in_ ULONG front_end_type, _out_ TRANSPORT_STREAM *transport_stream);

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
/******************************************************************************
Function     : TRANSPORTSTREAM_RegisterSecondaryTransportStream

Description : Stores the delivery descriptor of the given transporstream

Parameters : _in_ TRANSPORT_STREAM* transport_stream

Returns      : OK if success else ERROR
******************************************************************************/
STATUS TRANSPORTSTREAM_RegisterSecondaryTransportStream(
        _in_ TRANSPORT_STREAM* transport_stream);
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

/******************************************************************************
Function     : TRANSPORTSTREAM_ClearSignalLockTimer

Description  : Clears signal Lock notification timer.

Parameters   : context_id context id
Returns      : void
******************************************************************************/
void TRANSPORTSTREAM_ClearSignalLockTimer(_in_ CONTEXT_ID context_id);

#ifdef FEATURE_NGBH_SUPPORT
/******************************************************************************
Function     : ENGAPITransportStreamGetDeliveryDescriptorFromXconn

Description : Gets the satellite/cable delivery descriptor from XCONN

Parameters :  _in_   xconnection  specified xconn
                    _out_ del_desc    delivery descriptor parameters

Returns     :   status OK or non zero if error
******************************************************************************/
STATUS ENGAPITransportStreamGetDeliveryDescriptorFromXconn(_in_ XCONNECTION xconnection, _out_ DELIVERY_DESC *del_desc);
#endif

#ifdef FEATURE_SWM_SUPPORT
/******************************************************************************
Function    : TRANSPORTSTREAM_SwmStatusHandler

Description : SWM(Single Wire Mulitiswitch) detection and channel registration status
              handler function.

Parameters  : _in_ ULONG event
              _in_ void *payload
Returns     :
    OK          On Success
    ERROR       On failure
******************************************************************************/
STATUS TRANSPORTSTREAM_SwmStatusHandler(_in_ ULONG event, _in_ void *payload);

#endif

/******************************************************************************
Function    : TRANSPORTSTREAM_GetBitErrorRate

Description : Function to calculate the bit error rate

Parameters  : _in_ error_count
              _in_ error_window

Returns     :  uint32_t

******************************************************************************/
uint32_t TRANSPORTSTREAM_GetBitErrorRate(_in_ uint32_t error_count, _in_ uint32_t error_window);

/******************************************************************************
Function    : TRANSPORTSTREAM_SetLNBPower

Description : Function to turn ON/OFF LNB power

Parameters  : _in_ lnb_no 
              _in_ power_mode --> indicating turn on/off LNB

Returns     :  SUCCESS or relavent error code on failure.

******************************************************************************/
STATUS TRANSPORTSTREAM_SetLNBPower(_in_ UBYTE lnb_no, _in_ LNB_POWER_MODE power_mode);

/******************************************************************************
Function    : TRANSPORTSTREAM_HandleNewNIT

Description : Function to handle NIT update notification

Parameters  : void

Returns     : void

******************************************************************************/
void TRANSPORTSTREAM_HandleNewNIT(void);

/******************************************************************************
Function    : TRANSPORTSTREAM_GetTSInfoForIndex

Description : Function to get TS info for a given index from storage

Parameters  : _in_ USHORT ts_index
              _in_ ULONG front_end_type
              _out_ TRANSPORT_STREAM* transport_stream

Returns     : OK if success.

******************************************************************************/
STATUS TRANSPORTSTREAM_GetTSInfoForIndex(_in_ USHORT ts_index,_in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream);

/******************************************************************************
Function    : TRANSPORTSTREAM_GetDiagInfoForTSScan

Description : Function to get diagnostics info for TS Scan

Parameters  : _out_ UBYTE *diaginfo_buffer
              _in_ USHORT buffer_size

Returns     : OK if success.

******************************************************************************/
STATUS TRANSPORTSTREAM_GetDiagInfoForTSScan(_out_ UBYTE *diaginfo_buffer,_in_ USHORT buffer_size);

/******************************************************************************

  Function  :   ENGAPITransportStreamRegisterTransientSignalLockHandler

Description :   Register the Transient Signal lock Event callback.

Returns     :   void

******************************************************************************/
void
    ENGAPITransportStreamRegisterTransientSignalLockHandler(_in_ SignalLockCallback handler);

#endif /* _TRANSPORTSTREAM_H_ */

