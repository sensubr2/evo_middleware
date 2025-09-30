/*
   Copyright (c) NDS Limited 2009

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#include <stdlib.h>
#include "pan_conf.h"
#include "pan_db.h"
#include "pan_params.h"
#include "pan_params_mapping.h"
#include "pan_tracker.h"
#include "pan_utils.h"
#include "string.h"
#include "pan_mt.h"
#include "dcf.h"
#include "dbds.h"
#include "xdiag_prv.h"
#include "systemlang.h"
#include "systemstring.h"
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"

#include "locator.h"
#include "lpsapi_common.h"
#include "lpsapi_event.h"

#include "mspif.h"
#include "session.h"

/* Client name for LPS */
#define PAN_TRACKER_LPS_CLIENT_NAME "PAN_TRACKER"
#define MAX_EVENT_NAME_LENGTH   (256)
#define MAX_CHANNEL_NAME_LENGTH   (256)

#define DEFAULT_PANDB_ATTRIB_TIME_DEPTH (24U * 60U* 60U)


typedef struct PAN_TRACKER_URIFieldHandler_Tag{
    PAN_PARAM param;
    PAN_ABSTRACT_DATA (*func)(uint32_t val);
}PAN_TRACKER_URIFieldHandler_t;

typedef struct PAN_TRACKER_URIADataMapItem_Tag{
    uint32_t key;
    PAN_ABSTRACT_DATA value;
} PAN_TRACKER_URIFieldMapItem_t;

static void PAN_TRACKER_Tuner_Interval(PANDB_Sampler sampler);
static void PAN_TRACKER_HD_Interval(PANDB_Sampler sampler);
static void PAN_TRACKER_PopulateTunerSampler(void *data);
static SYSTEM_STATUS PAN_TRACKER_Init_Tuner_Handlers(void);
static void PAN_TRACKER_SetURIParams(const char* uri, PANDB_SampledParam *paramList, uint32_t nParams);
static PANDB_SampledParam* PAN_TRACKER_FindSampledParam(PAN_PARAM param, PANDB_SampledParam *paramList, uint32_t nParams);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIFieldMap_GetValue(const PAN_TRACKER_URIFieldMapItem_t *items, uint32_t nItems, uint32_t key);
static void getVodSuccessParams(PANDB_SampledParam* vodParams, uint32_t numVodParams);
static void PANMW_TRACKER_ReportRFTuningEvent_int(void* args);

static const char * PAN_TRACKER_SamplerNameGetter (PANDB_Sampler sampler);

typedef struct PAN_TRACKER_METADATA_TAG{
    PAN_GROUP_t sampler;
    PANMW_ATTR_CODE_t maxIndexesAttrib;
    bool isCounter;
    uint32_t            pollingInterval;
} PAN_TRACKER_METADATA;


static PAN_TRACKER_METADATA rowsTrackerMD[] = {
    {PAN_GROUP_SAMPLER_HDD,                 PANMW_ATTR_CODE_U_HD_SAMPLER__MAXITEMS,                 true,   1800},
    {PAN_GROUP_SAMPLER_TUNER,               PANMW_ATTR_CODE_U_TUNER_SAMPLER__MAXITEMS,              true,   1800},
    {PAN_GROUP_SAMPLER_OSD,                 PANMW_ATTR_CODE_U_OSD_SAMPLER__MAXITEMS,                true,   0},
    {PAN_GROUP_SAMPLER_VOD_FAILURES,        PANMW_ATTR_CODE_U_VOD_FAILURES_SAMPLER__MAXITEMS,       true,   0},
    {PAN_GROUP_SAMPLER_VOD_SUCCESSES,       PANMW_ATTR_CODE_U_VOD_SUCCESSES_SAMPLER__MAXITEMS,      true,   0},
    {PAN_GROUP_SAMPLER_FAILED_RECORDINGS,   PANMW_ATTR_CODE_U_FAILED_RECORDINGS_SAMPLER__MAXITEMS,  true,   0},
    {PAN_GROUP_SAMPLER_PARTIAL_RECORDINGS,  PANMW_ATTR_CODE_U_PARTIAL_RECORDINGS_SAMPLER__MAXITEMS, true,   0},
    {PAN_GROUP_SAMPLER_RECORDED_EVENTS,     PANMW_ATTR_CODE_U_RECORDED_EVENTS_SAMPLER__MAXITEMS,    true,   0},
    {PAN_GROUP_SAMPLER_DESCR_FAILURE,       PANMW_ATTR_CODE_U_COUNTERS__MAXITEMS,                   true,   0},
    {PAN_GROUP_SAMPLER_SESS_SETUP_FAILURE,  PANMW_ATTR_CODE_U_COUNTERS__MAXITEMS,                   true,   0},
    {PAN_GROUP_SAMPLER_TUNING_FAILURE,      PANMW_ATTR_CODE_U_COUNTERS__MAXITEMS,                   true,   0},
    {PAN_GROUP_SAMPLER_PUMP_FAILURE,        PANMW_ATTR_CODE_U_COUNTERS__MAXITEMS,                   true,   0},
    {PAN_GROUP_SAMPLER_VOD_SESS,            PANMW_ATTR_CODE_U_COUNTERS__MAXITEMS,                   true,   0},
    {PAN_GROUP_SAMPLER_PDL,                 PANMW_ATTR_CODE_U_PDL_SAMPLER__MAXITEMS,                true,   0},

};


typedef struct PAN_TRACKER_METADATA_TABLE_TAG {
    PAN_TRACKER_METADATA *rows;
    uint32_t numRows;
} PAN_TRACKER_METADATA_TABLE;

static PAN_TRACKER_METADATA_TABLE panTrackerMetaDataTable = {
    .rows = rowsTrackerMD,
    .numRows = ARRAY_SIZE(rowsTrackerMD)
};


static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_Frequency(uint32_t val);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_SymbolRate(uint32_t val);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_RTSPModulation(uint32_t val);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_SSPModulation(uint32_t val);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_InnerFEC(uint32_t val);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_OuterFEC(uint32_t val);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_FECTransmissionSystemFlag(uint32_t val);
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_PlainUint(uint32_t val);

extern XCATHANDLE pdlCatHandle;

static LPS_CLIENT_ID panLPSClientID = LPS_INVALID_CLIENT_ID;

static STATUS handleLPSNotification(
                    _in_ LPS_CLIENT_ID              lpdClientID,
                    _in_ LPS_EVENT_NOTIFY_PAYLOAD * payload,
                    _in_ BOOLEAN                    isPropagate);
void PAN_TRACKER_HandleMSPNotification(
                    _in_ MSP_NOTIFY_PAYLOAD *payload);


PANMW_STAT PAN_TRACKER_Init(void)
{
    SYSTEM_STATUS   status = PAN_STATUS_OK;
	uint32_t        samplerIndex;
    uint32_t        samplerID;
    STATUS          lpsStatus = ERROR;

    PANOS_DECLARE_FUNCTION("PAN_TRACKER_Init");

	PANDB_SetSamplerNameGetter(PAN_TRACKER_SamplerNameGetter);

	PANDB_BeginTransaction();

	for (samplerIndex=0; samplerIndex < panTrackerMetaDataTable.numRows; ++samplerIndex)
	{
		samplerID = panTrackerMetaDataTable.rows[samplerIndex].sampler;
		PANDB_SetSamplerAttrib(samplerID, PANDB_ATTRIB_MaxItems,
            PAN_CONF_ATTR_Get(panTrackerMetaDataTable.rows[samplerIndex].maxIndexesAttrib)->ds.uint32, false);
		if (panTrackerMetaDataTable.rows[samplerIndex].isCounter)
		{
#ifdef PANORAMA_PANDB_ATTRIB_TIME_DEPTH
            PANDB_SetSamplerAttrib(samplerID, PANDB_ATTRIB_TimeDepth, PANORAMA_PANDB_ATTRIB_TIME_DEPTH, false);
#else
            PANDB_SetSamplerAttrib(samplerID, PANDB_ATTRIB_TimeDepth, DEFAULT_PANDB_ATTRIB_TIME_DEPTH, false);
#endif
            PANDB_SetSamplerAttrib(samplerID, PANDB_ATTRIB_LastRead, 0U, false);
            PANDB_SetSamplerAttrib(samplerID, PANDB_ATTRIB_LastIndex, 0U, false);
            PANDB_SetSamplerAttrib(samplerID, PANDB_ATTRIB_NextIndex, 1U, false);
		}

        if (0 < panTrackerMetaDataTable.rows[samplerIndex].pollingInterval)
        {
            PANDB_SetSamplerAttrib(samplerID, PANDB_ATTRIB_Interval,
                panTrackerMetaDataTable.rows[samplerIndex].pollingInterval, false);
		}

		PAN_RegisterDataSource(samplerID, &dbDs);
	}

    PANDB_RegisterPeriodic(PAN_GROUP_SAMPLER_HDD, PAN_TRACKER_HD_Interval);

    status = PAN_TRACKER_Init_Tuner_Handlers();
    E(status);
    PANDB_RegisterPeriodic(PAN_GROUP_SAMPLER_TUNER, PAN_TRACKER_Tuner_Interval);

E_EXIT:
	PANDB_EndTransaction(PAN_STATUS_OK);

    /* Register LPS client for record trackers */
    lpsStatus = LPS_API_AddClient(PAN_TRACKER_LPS_CLIENT_NAME, &panLPSClientID);
    if (OK != lpsStatus)
    {
        status = PAN_STATUS_FAILURE;

        PANOS_LOG_ERROR("LPS_API_AddClient(%s) returns: 0x%08X",
            PAN_TRACKER_LPS_CLIENT_NAME, lpsStatus);
    }
    else
    {
        PANOS_LOG_INFO("LPS client ID: 0x%08X, now registering callback with LPS",
            panLPSClientID);

        LPS_API_RegisterLPSEventNotificationClBk(
            panLPSClientID,
            LPS_EV_XCATALOG_NOTIFY_RECORD,
            handleLPSNotification);
        LPS_API_RegisterLPSEventNotificationClBk(
            panLPSClientID,
            LPS_EV_XCATALOG_NOTIFY_PROGRAM,
            handleLPSNotification);
    }

    return (PANMW_STAT)status;
}

static void reportNormalRecording(void * args)
{
	char                        recordedEventData[256];
	PANDB_Sampler               sampler = (PANDB_Sampler)0U;
	char                        bookingType[64];
    PANMW_TRACKER_RecordData *  data = (PANMW_TRACKER_RecordData *)args;
	PANDB_SampledParam          recData[] = { { PAN_PARAM_S_RECORDED_EVENT_DATA,{}, {.dt=PAN_DATATYPE_string, .ds.string.buf=recordedEventData}}};
	PAN_TaggedData values[] = {
		{ .tag = "cna", .val = { .dt = PAN_DATATYPE_string,   .ds.string.buf =   (char*)data->channelName } },
		{ .tag = "cnu", .val = { .dt = PAN_DATATYPE_uint32,   .ds.uint32 =   data->logicalChannelNum} },
		{ .tag = "d",   .val = { .dt = PAN_DATATYPE_uint32,   .ds.uint32 =   data->durationSec} },
		{ .tag = "t",   .val = { .dt = PAN_DATATYPE_string,   .ds.string.buf =   bookingType } },
		{ .tag = "ena", .val = { .dt = PAN_DATATYPE_string,   .ds.string.buf =   (char*)data->eventName} },
		{ .tag = "eid", .val = { .dt = PAN_DATATYPE_uint32,   .ds.uint32 =   data->eventID} },
		{ .tag = "sz",  .val = { .dt = PAN_DATATYPE_uint32,   .ds.uint32 =   data->fileSizeMB} },
		{ .tag = "sst", .val = { .dt = PAN_DATATYPE_dateTime, .ds.dateTime = data->scheduledStartTime} },
		{ .tag = "ast", .val = { .dt = PAN_DATATYPE_dateTime, .ds.dateTime = data->actualStartTime} },
		{ .tag = "r",   .val = { .dt = PAN_DATATYPE_string,   .ds.string.buf =   (char*)data->exceptionStr} },
	};

	PANOS_DECLARE_FUNCTION("reportNormalRecording");

	if (data->bookingType == PANMW_TRACKER_RecordBookingType_Undef)
	{
		strncpy(bookingType, "UNDEF", sizeof(bookingType));
	}
	else
	{
		memset(bookingType, 0u, sizeof(bookingType));

		if (data->bookingType & PANMW_TRACKER_RecordBookingType_Manual)
		{
			strcat(bookingType,"Man ");
		}
		if (data->bookingType & PANMW_TRACKER_RecordBookingType_Push)
		{
			strcat(bookingType,"Psh ");
		}
		if (data->bookingType & PANMW_TRACKER_RecordBookingType_Series)
		{
			strcat(bookingType,"Ser ");
		}
		if (data->bookingType & PANMW_TRACKER_RecordBookingType_Remotebooking)
		{
			strcat(bookingType,"Rem ");
		}
		if (data->bookingType & PANMW_TRACKER_RecordBookingType_Promo)
		{
			strcat(bookingType,"Pro ");
		}
		if (data->bookingType & PANMW_TRACKER_RecordBookingType_ARR)
		{
			strcat(bookingType,"ARR ");
		}
		bookingType[strlen(bookingType)-1]=0;
	}

	memset(recordedEventData, 0, sizeof(recordedEventData));
	if (data->status == PANMW_TRACKER_RecordStatus_Success)
	{
		sampler = PAN_GROUP_SAMPLER_RECORDED_EVENTS;
		recData[0].param = PAN_PARAM_S_RECORDED_EVENT_DATA;
	}
	else if (data->status == PANMW_TRACKER_RecordStatus_Failure)
	{
		sampler = PAN_GROUP_SAMPLER_FAILED_RECORDINGS;
		recData[0].param = PAN_PARAM_S_FAILED_RECORDING_DATA;
	}
	else if (data->status == PANMW_TRACKER_RecordStatus_Partial)
	{
		sampler = PAN_GROUP_SAMPLER_PARTIAL_RECORDINGS;
		recData[0].param = PAN_PARAM_S_PARTIAL_RECORDING_DATA;
	}
	else
	{
		PANOS_LOG_ASSERT(0);
	}

	PANOS_LOG_INFO("sampler: 0x%08X param: 0x%08X", sampler, recData[0].param);
	PANOS_LOG_INFO("cna=%s", (char*)data->channelName );
	PANOS_LOG_INFO("cnu=%u", data->logicalChannelNum);
	PANOS_LOG_INFO("d=%u", data->durationSec);
	PANOS_LOG_INFO("t=%s", bookingType );
	PANOS_LOG_INFO("ena=%s", (char*)data->eventName);
	PANOS_LOG_INFO("eid=%d", data->eventID);
	PANOS_LOG_INFO("sz=%u", data->fileSizeMB);
	PANOS_LOG_INFO("sst=%lu", data->scheduledStartTime);
	PANOS_LOG_INFO("ast=%lu", data->actualStartTime);
	PANOS_LOG_INFO("r=%s", (char*)data->exceptionStr);

	PAN_UTILS_MakeCSV(recordedEventData, sizeof(recordedEventData), values, sizeof(values)/sizeof(values[0]));
	PANMW_M2P_PutHistoryData(sampler, recData, sizeof(recData)/sizeof(recData[0]));
}

static XSTATUS getRecordedEventInfo(
                    XCATHANDLE                  xCatHandle,
                    XPROGHANDLE                 xProgHandle,
                    PANMW_TRACKER_RecordData *  data )
{
    XSTATUS         status;
    XULONG          reason = E_XREC_ERR_LAST;
    XULONG          eventStatus;
    F_XBOOKING_TYPE bookingType;
    XULONG  lang_code = 0;
    XULONG  lang_code_len = 0;
    static XUCHAR  temp_str[MAX_EVENT_NAME_LENGTH];
    XUCHAR*  stringPtr = temp_str;
    XULONG  ret_length = 0;
    XUCHAR eventName[MAX_EVENT_NAME_LENGTH];
    XUCHAR channelName[MAX_CHANNEL_NAME_LENGTH];

    PANOS_DECLARE_FUNCTION("getRecordedEventInfo");
    PANOS_LOG_FN_ENTRY();
	memset(eventName, '\0', MAX_EVENT_NAME_LENGTH);
	memset(channelName, '\0', MAX_EVENT_NAME_LENGTH);
	memset(temp_str, '\0', MAX_EVENT_NAME_LENGTH);
	status = XCATALOG_GetPropString(xCatHandle, xProgHandle, E_XCATALOG_PROP_EVENT_NAME, (XUCHAR*) stringPtr);

    XERR_OK_AB(status);
    if(status == X_OK)
    {
        /* Convert to UTF8 */
        if((0x01 <= *stringPtr) && (0x1F >= *stringPtr))
        {
                /*See if it is a language code, cut and save it sm where*/
                if(0x10 == *stringPtr)  {
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code_len+= 2;
                }
                lang_code |= *stringPtr;
                stringPtr++;
                lang_code_len++;
            }
            strcpy(eventName, stringPtr);
        if(data->eventName != NULL)
        {
            //memset(stringPtr, '\0', MAX_EVENT_NAME_LENGTH); 
            XDIAG_ConvertStringEncoding(eventName,lang_code, SYSTEMSTRING_ENCODING_UTF8, MW_MAX_EVENT_NAME ,&ret_length,&(stringPtr));
            PANOS_LOG_INFO("Got E_XCATALOG_PROP_EVENT_NAME %s", stringPtr);
            memcpy(data->eventName, stringPtr, ret_length+1);
            PANOS_LOG_INFO("Got E_XCATALOG_PROP_EVENT_NAME %s, ret_length: %d", data->eventName,ret_length);
        }

            stringPtr = temp_str;
            lang_code_len = 0;
            lang_code = 0;

            memset(stringPtr, '\0', MAX_EVENT_NAME_LENGTH);

    }


    status = XCATALOG_GetPropString(xCatHandle, xProgHandle, E_XCATALOG_PROP_CHANNEL_NAME, (XUCHAR*) stringPtr);
    XERR_OK_AB(status);
    if(status == X_OK)
    {
        /* Convert to UTF8 */
        if((0x01 <= *stringPtr) && (0x1F >= *stringPtr))
        {
                /*See if it is a language code, cut and save it sm where*/
                if(0x10 == *stringPtr)  {
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code_len+= 2;
                }
                lang_code |= *stringPtr;
                stringPtr++;
                lang_code_len++;
            }
            strcpy(channelName, stringPtr);
        if(data->channelName != NULL)
        {
            //memset(stringPtr, '\0', MAX_CHANNEL_NAME_LENGTH);
            XDIAG_ConvertStringEncoding(channelName,lang_code, SYSTEMSTRING_ENCODING_UTF8, MW_MAX_EVENT_NAME ,&ret_length,&(stringPtr));
            PANOS_LOG_INFO("Got E_XCATALOG_PROP_CHANNEL_NAME %s", stringPtr);
            memcpy(data->channelName, stringPtr, ret_length+1);
            PANOS_LOG_INFO("Got E_XCATALOG_PROP_CHANNEL_NAME %s, ret_length: %d", data->channelName,ret_length);
        }

            stringPtr = temp_str;
            lang_code_len = 0;
            lang_code = 0;

            memset(stringPtr, '\0', MAX_CHANNEL_NAME_LENGTH);

    }
	


    reason = E_XREC_ERR_LAST;
    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_RECORD_REASON, &reason);
    XERR_OK_AB(status);
    status = XDIAG_GetReasonString(reason, data->exceptionStr);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_REASON_TEXT %s", data->exceptionStr);

    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_PROGRAM_ID, &data->eventID);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_PROGRAM_ID %ld", data->eventID);

    status = XCATALOG_GetPropShort (xCatHandle, xProgHandle, E_XCATALOG_PROP_LOGICAL_CHANNEL, &data->logicalChannelNum);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_LOGICAL_CHANNEL %ld", data->logicalChannelNum);

    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_DURATION_REAL, &data->durationSec);
    XERR_OK_AB(status);
	data->durationSec /= XDIAG_NUM_OF_MILLISEC_IN_A_SEC;
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_DURATION %ld", data->durationSec);

    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_RECORD_TIME, &data->actualStartTime);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_RECORD_TIME %ld", data->actualStartTime);

    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_START_TIME, &data->scheduledStartTime);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_START_TIME %ld", data->scheduledStartTime);

    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, &data->fileSizeMB);
    XERR_OK_AB(status);
    data->fileSizeMB /= XDIAG_NUM_OF_BYTES_IN_A_KB;
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_PROGRAM_SIZE_KB %ld", data->fileSizeMB);

    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_BOOKING_TYPE, &bookingType);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_BOOKING_TYPE %ld", bookingType);

    switch (bookingType)
    {
        case F_XBOOKING_TYPE_EXPLICIT: /*!< @brief Booking was performed explicitly by the viewer. */
             data->bookingType = PANMW_TRACKER_RecordBookingType_Manual;
             break;

        case F_XBOOKING_TYPE_PUSH:      /*!< @brief Content is pushed. */
            data->bookingType = PANMW_TRACKER_RecordBookingType_Push;
            break;

        case F_XBOOKING_TYPE_REMBOOK:   /*!< @brief Content is rembook. */
            data->bookingType = PANMW_TRACKER_RecordBookingType_Remotebooking;
            break;

        case F_XBOOKING_TYPE_SERIES:   /*!< @brief Content is part of a series. */
            data->bookingType = PANMW_TRACKER_RecordBookingType_Series;
            break;

        case F_XBOOKING_TYPE_PROMO:   /*!< @brief  Content is pushed promo */
            data->bookingType = PANMW_TRACKER_RecordBookingType_Promo;
            break;

        case F_XBOOKING_TYPE_RECURRING: /*!< @brief Whether the booking is recurring or single. */
        case F_XBOOKING_TYPE_PULL:      /*!< @brief Content is pulled. */
        case F_XBOOKING_TYPE_FIND:     /*!< @brief Content is "find" (i.e. part of a search). */
        case F_XBOOKING_TYPE_OPTIONAL: /*!< @brief Content is an "optional" software download event (applies to DIRECTV only).*/
        case F_XBOOKING_TYPE_XADS:      /*!< @brief Content is an Ad. */
        case F_XBOOKING_TYPE_TRANSCODE:
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        case F_XBOOKING_TYPE_CSER:
            /* Intentional fall through */
#endif
        default:
            data->bookingType = PANMW_TRACKER_RecordBookingType_Undef;
            break;
    }

    status = XCATALOG_GetPropNumber(xCatHandle, xProgHandle, E_XCATALOG_PROP_EVENT_STATUS, &eventStatus);
    XERR_OK_AB(status);
    switch (eventStatus)
    {
        case E_XEVENT_STAT_RECORDED:
            data->status = PANMW_TRACKER_RecordStatus_Success;
            break;

        case E_XEVENT_STAT_PARTIAL_RECORDED:
            data->status = PANMW_TRACKER_RecordStatus_Partial;
            break;

        case E_XEVENT_STAT_FAILED_RECORDING:
            data->status = PANMW_TRACKER_RecordStatus_Failure;
            break;

        default:
            data->status = PANMW_TRACKER_RecordStatus_Undef;
            break;
    }

    PANOS_LOG_INFO("Got event status %ld", data->status);
    PANOS_LOG_FN_EXIT(status);

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"getRecordedEventInfo status: 0x%x", status);

    return (status);
}

static void reportPDLRecording(void * args)
{
	char                pdlDataBuffer[256];
    char                pdlStatus[32];
    char *old_substring=0, *new_substring=0;
    int8_t stop_count = 2;
    
    PANMW_TRACKER_PDLDownloadData * data = (PANMW_TRACKER_PDLDownloadData *)args;
	PANDB_SampledParam  pdlData[] = { { PAN_PARAM_S_PDL_DOWNLOAD_DATA, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=pdlDataBuffer}}};
	PAN_TaggedData values[] = {
		{ .tag = "aid", .val = { .dt = PAN_DATATYPE_string,   .ds.string.buf =   (char*)data->assetID} },
		{ .tag = "an", .val = { .dt = PAN_DATATYPE_string,   .ds.string.buf =   (char*)data->assetName} },
        { .tag = "dd", .val = { .dt = PAN_DATATYPE_uint32,   .ds.uint32 =   data->downloadDurationSec} },
		{ .tag = "dst", .val = { .dt = PAN_DATATYPE_dateTime, .ds.dateTime = data->downloadStartTime} },
		{ .tag = "fs", .val = { .dt = PAN_DATATYPE_uint32, .ds.uint32 = data->actualFileSizeMB} },
        { .tag = "efs", .val = { .dt = PAN_DATATYPE_uint32, .ds.uint32 = data->expectedFileSizeMB} },
		{ .tag = "st",   .val = { .dt = PAN_DATATYPE_string,   .ds.string.buf = pdlStatus} },
		{ .tag = "t",   .val = { .dt = PAN_DATATYPE_uint32,   .ds.uint32 = data->avgThroughputKBps} },
	};
	PANOS_DECLARE_FUNCTION("reportPDLRecording");

	memset(pdlDataBuffer, 0, sizeof(pdlDataBuffer));
    memset(pdlStatus, 0, sizeof(pdlStatus));

    XDIAG_GetDownloadStatus(data->status, pdlStatus);

	PANOS_LOG_INFO("param: 0x%08X", pdlData[0].param);
    PANOS_LOG_INFO("id=%s", (char*)data->assetID);
	PANOS_LOG_INFO("ttl=%s", (char*)data->assetName);
	PANOS_LOG_INFO("d=%u", data->downloadDurationSec);
	PANOS_LOG_INFO("dst=%lu", data->downloadStartTime);
	PANOS_LOG_INFO("asz=%u", data->actualFileSizeMB);
    PANOS_LOG_INFO("eaz=%u", data->expectedFileSizeMB);
    PANOS_LOG_INFO("s=%s", pdlStatus);

	PAN_UTILS_MakeCSV(pdlDataBuffer, sizeof(pdlDataBuffer), values, sizeof(values)/sizeof(values[0]));
    
    old_substring = strstr(pdlDataBuffer, ",st=");
    if((old_substring != NULL) && *(old_substring+=4) == '\"')
    {
        new_substring = old_substring;
        stop_count--;
        for(old_substring++;*old_substring != '\0';new_substring++)
        {
            if((stop_count>0) && (*old_substring != '\"'))
            {
                *new_substring = *old_substring;
                old_substring++;
            }
            else
            {
                old_substring++;
                *new_substring = *old_substring;
                stop_count--;
            }
        }
        *new_substring = '\0';
     }
    
	PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_PDL, pdlData, sizeof(pdlData)/sizeof(pdlData[0]));
}

static XSTATUS getPDLRecordingInfo(
                    XCATHANDLE                      xPDLCatHandle,
                    XPROGHANDLE                     xProgHandle,
                    PANMW_TRACKER_PDLDownloadData * data )
{
    XSTATUS         status;
    XDATA           assetID;
    XULONG  lang_code = 0;
    XULONG  lang_code_len = 0;
    static XUCHAR  temp_str[MAX_EVENT_NAME_LENGTH];
    XUCHAR*  stringPtr = temp_str;
    XULONG  ret_length = 0;
    XUCHAR eventName[MAX_EVENT_NAME_LENGTH];
    XUCHAR *tmp_assetName=NULL;
    XULONG eventType = F_XBOOKING_TYPE_UNDEF;
    XBOOL isFailed = XFALSE;	
    XULONG fileSize= 0;
    XULONG fileSizeKB= 0;
    XI64 pdlFSize;
    XLONG dummy;
	
    PANOS_DECLARE_FUNCTION("getPDLRecordingInfo");
    PANOS_LOG_FN_ENTRY();

	memset(eventName, '\0', MAX_EVENT_NAME_LENGTH);
	memset(temp_str, '\0', MAX_EVENT_NAME_LENGTH);

    status = XCATALOG_GetPropString(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_EVENT_NAME, (XUCHAR*) stringPtr);
    XERR_OK_AB(status);
    if(status == X_OK){
        /* Convert to UTF8 */
        if((0x01 <= *stringPtr) && (0x1F >= *stringPtr)){
                /*See if it is a language code, cut and save it sm where*/
                if(0x10 == *stringPtr)  {
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code |= *stringPtr;
                    lang_code <<= 8;
                    stringPtr++;
                    lang_code_len+= 2;
                }
                lang_code |= *stringPtr;
                stringPtr++;
                lang_code_len++;
            }
        memcpy(eventName, stringPtr,(strlen(stringPtr)+1));
        if((data != NULL) &&(data->assetName != NULL)){
			tmp_assetName = data->assetName;
            XDIAG_ConvertStringEncoding(eventName,lang_code, SYSTEMSTRING_ENCODING_UTF8, MW_MAX_EVENT_NAME ,&ret_length,&tmp_assetName);
            PANOS_LOG_INFO("Got E_XCATALOG_PROP_EVENT_NAME %s length %d", data->assetName,ret_length);
        }
		else{
			 PANOS_LOG_INFO("In valid Argument data pointer or assetname");
		}
            stringPtr = temp_str;
            lang_code_len = 0;
            lang_code = 0;

            memset(stringPtr, '\0', MAX_EVENT_NAME_LENGTH);

    }	

    assetID.data = data->assetID;
    assetID.length = XDIAG_MAX_ASSET_ID_LENGTH;
    status = XCATALOG_GetPropData (xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_XTV_S_ASSET_ID, &assetID);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_XTV_S_ASSET_ID %s", data->assetID);

    status = XCATALOG_GetPropNumber(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_CIMP_DURATION, &data->downloadDurationSec);
    XERR_OK_AB(status);
    data->downloadDurationSec /= XDIAG_NUM_OF_MILLISEC_IN_A_SEC;
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_CIMP_DURATION %ld", data->downloadDurationSec);

    status = XCATALOG_GetPropNumber(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_START_TIME, &data->downloadStartTime);
    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_START_TIME %ld", data->downloadStartTime);

#if 0
    status = XCATALOG_GetPropNumber(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &data->actualFileSizeMB);
    XERR_OK_AB(status);
    data->actualFileSizeMB /= (XDIAG_NUM_OF_BYTES_IN_A_KB * XDIAG_NUM_OF_BYTES_IN_A_KB);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES %ld", data->actualFileSizeMB);
#else
    status = XCATALOG_GetPropXI64(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &pdlFSize);
    if(status==X_OK)
    {
        XI64GetLong(&pdlFSize, &dummy, &fileSize);
        fileSizeKB = fileSize/XDIAG_NUM_OF_BYTES_IN_A_KB ; 
        data->actualFileSizeMB = fileSize / (XDIAG_NUM_OF_BYTES_IN_A_KB * XDIAG_NUM_OF_BYTES_IN_A_KB);
        PANOS_LOG_INFO("Got E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES %lu", fileSize);
    }
#endif

    status = XCATALOG_GetPropNumber(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &data->expectedFileSizeMB);
    XERR_OK_AB(status);
    data->expectedFileSizeMB /= XDIAG_NUM_OF_BYTES_IN_A_KB;
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB %lu", data->expectedFileSizeMB)

    if(data->downloadDurationSec > 0)
    {
        data->avgThroughputKBps = (fileSizeKB)/data->downloadDurationSec;
    }

    status = XCATALOG_GetPropNumber(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &eventType);
    status = XCATALOG_GetPropBool(xPDLCatHandle, xProgHandle, E_XCATALOG_PROP_IS_FAILED, &isFailed);
	
    /* find out whether asset is downloaded or failed PDL */
    if (isFailed == XTRUE)
    {
	eventType = E_XDOWNLOAD_BOOKING_STATUS_LAST;	  /* We do not have an enum for failed.. Map last to handle it as failed in XDIAG_GetDownloadStatus() */	
    }

    data->status=eventType;

    XERR_OK_AB(status);
    PANOS_LOG_INFO("Got E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS %ld", data->status);

    PANOS_LOG_FN_EXIT(status);

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"getPDLRecordingInfo status: 0x%x", status);

    return (status);
}

static STATUS handleLPSNotification(
                    _in_ LPS_CLIENT_ID              lpdClientID,
                    _in_ LPS_EVENT_NOTIFY_PAYLOAD * payload,
                    _in_ BOOLEAN                    isPropagate)
{
    STATUS          status = ERROR;
    XSTATUS         xStatus;
    XCATHANDLE      catalogHandle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     programHandle = XPROGHANDLE_ILLEGAL;
    XBOOL           isRBProgram = XFALSE;
    XBOOL           isSavedFromRB = XFALSE;
    static XULONG   lastProgramID = 0;
    PANMW_TRACKER_RecordData data;
    XBOOL isIpvod = XFALSE;
	PANOS_DECLARE_FUNCTION("handleLPSNotification");
	PANOS_LOG_FN_ENTRY();

    PANOS_LOG_PARAMS("lpdClientID: 0x%08X payload: %p isPropagate: %d",
        lpdClientID, payload, isPropagate);

    if (payload != NULL)
    {
        PANOS_LOG_INFO("got lps_event_id: 0x%08X locator: 0x%08X.0x%08X notification_reason: %d xproperty_type: %d",
            payload->lps_event_id,
            payload->payload.prog_payload.xtv_locator.loc_type,
            payload->payload.prog_payload.xtv_locator.loc.xtv_prog_id,
            payload->payload.prog_payload.notification_reason,
            payload->payload.prog_payload.extra_data.xproperty_type);
        if (LOCATOR_TYPE_XTV_EVENT == payload->payload.prog_payload.xtv_locator.loc_type)
        {
            if (E_XCATALOG_NOTIFY_PROGRAM_UPDATED == payload->payload.prog_payload.notification_reason)
            {
                /* This was added to avoid multiple callbacks due to RB stop and save */
                if (lastProgramID != payload->payload.prog_payload.xtv_locator.loc.xtv_prog_id)
                {
                    catalogHandle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
                    xStatus = XCATALOG_FindById(catalogHandle, &programHandle , payload->payload.prog_payload.xtv_locator.loc.xtv_prog_id);
                    XERR_OK_AB(xStatus);

                    xStatus = XCATALOG_GetPropBool(catalogHandle, programHandle, E_XCATALOG_PROP_REVIEW_BUFFER, &isRBProgram);
                    XERR_OK_AB(xStatus);
                    /* checks if event is IP event */   
                    xStatus = XCATALOG_GetPropBool(catalogHandle,programHandle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
                    XERR_OK_AB(xStatus);
					xStatus = CATALOG_IsSavedOrSaveingItemFromRB(catalogHandle,programHandle,&isSavedFromRB);
                    XERR_OK_AB(xStatus);

                    if ((E_XCATALOG_PROP_DURATION_REAL == payload->payload.prog_payload.extra_data.xproperty_type) && (!isRBProgram )&&(!isIpvod))
                    {
                        memset(&data, 0x00, sizeof(data));

                        xStatus = getRecordedEventInfo(catalogHandle, programHandle, &data);
                        XERR_OK_AB(xStatus);

                        PANOS_LOG_INFO("Reporting recording ==> Event: [%s] status: %d isRBProgram: %d isSavedFromRB: %d",
                            data.eventName, data.status, isRBProgram, isSavedFromRB);
                        PAN_MT_CallByVal(reportNormalRecording, &data, sizeof(data));
                        lastProgramID = payload->payload.prog_payload.xtv_locator.loc.xtv_prog_id;
                        PANOS_LOG_INFO("lastProgramID = %d",lastProgramID);
                    }
                    else
                    {
                        PANOS_LOG_WARN("Ignoring RB recording isRBProgram: %d isSavedFromRB: %d", isRBProgram, isSavedFromRB);
                    }


                }
                else
                {
                    PANOS_LOG_WARN("Ignoring recording, as same program ID [0x%08X] reported twice",
                        payload->payload.prog_payload.xtv_locator.loc.xtv_prog_id);
                }

                status = OK;
            }
            else
            {
                PANOS_LOG_WARN("Ignoring reason: %d", payload->payload.prog_payload.notification_reason);
                status = OK;
            }
        }
        else
        {
            PANOS_LOG_WARN("Ignoring locator type: 0x%08X", payload->payload.prog_payload.xtv_locator.loc_type);
            status = OK;
        }
    }

    PANOS_LOG_FN_EXIT(status);
    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"handleLPSNotification status: 0x%x", status);
}

void PAN_TRACKER_HandleMSPNotification(_in_ MSP_NOTIFY_PAYLOAD *payload)
{
    SESSION_INFO        sessionInfo = {0};
    MSP_STATUS          mspStatus  = MSP_STATUS_ERR;
    XSTATUS             xStatus;
    XPROGHANDLE         programHandle = XPROGHANDLE_ILLEGAL;
    PANMW_TRACKER_PDLDownloadData data;

	PANOS_DECLARE_FUNCTION("PAN_TRACKER_HandleMSPNotification");
	PANOS_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        PANOS_LOG_INFO("Input: Payload - Identifier = %ld, Reason = %ld, Data = %ld", \
            payload->identifier, payload->reason, payload->data);

        if (0 != payload->identifier)
        {
            sessionInfo.session_id = payload->identifier;
            mspStatus = ENGAPISessionGetSessionInfo(&sessionInfo);
            if (mspStatus == MSP_STATUS_OK)
            {
                /* Handle only PDL sessions */
                if (E_CDL_MEDIA_SESSION == sessionInfo.session_type)
                {
                    /* Handle only stop / completed */
                    if (E_MSP_NOTIFY_SESSION_COMPLETED == payload->reason)
                    {
                        PANOS_LOG_INFO("Serving program ID: 0x%08X", sessionInfo.xprogram_id);

                        xStatus = XCATALOG_FindById(pdlCatHandle, &programHandle, sessionInfo.xprogram_id);
                        XERR_OK_AB(xStatus);

                        memset(&data, 0x00, sizeof(data));

                        xStatus = getPDLRecordingInfo(pdlCatHandle, programHandle, &data);
                        XERR_OK_AB(xStatus);

                        PANOS_LOG_INFO("Reporting PDL ==> AssetName: [%s] Asset ID: [%s]",
                            data.assetName, data.assetID);
                        PAN_MT_CallByVal(reportPDLRecording, &data, sizeof(data));

                        mspStatus = MSP_STATUS_OK;
                    }
                    else
                    {
                        PANOS_LOG_WARN("Ignoring session reason: %d", payload->reason);
                        mspStatus = MSP_STATUS_OK;
                    }
                }
                else
                {
                    PANOS_LOG_WARN("Ignoring session type: %d", sessionInfo.session_type);
                    mspStatus = MSP_STATUS_OK;
                }
            }
            else
            {
                PANOS_LOG_ERROR("ENGAPISessionGetSessionInfo() failed with 0x%08X",
                    mspStatus);
            }
        }
        else
        {
            PANOS_LOG_WARN("Ignoring empty identifier: %d", payload->identifier);
            mspStatus = MSP_STATUS_OK;
        }
    }

    PANOS_LOG_FN_EXIT(mspStatus);
    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u,"PAN_TRACKER_HandleMSPNotification mspStatus: 0x%x", mspStatus);
}

static void PAN_TRACKER_HD_Interval(PANDB_Sampler sampler)
{
	PANOS_DECLARE_FUNCTION("PAN_TRACKER_HD_Interval");
	PANOS_LOG_FN_ENTRY();

	if ((uint32_t)PAN_GROUP_SAMPLER_HDD==sampler)
	{
		char ret[256];
		char status[16];
		int32_t indexes[] = {1};
		PAN_PARAM_VAL lastMaxTemp;
		PAN_PARAM_VAL pVal;
		SYSTEM_STATUS stat;

		PANDB_SampledParam hdSample[] = {{ PAN_PARAM_S_HDD_i_DATA, {}, {.dt = PAN_DATATYPE_string, .ds.string.buf=ret} }};

		pVal.string.buf = status;
                pVal.string.len = sizeof(status);
		stat = DCF_GetParamVal(PAN_PARAM_S_HDD_i_STATUS, indexes, &pVal);

		if (SYSTEM_STATUS_IS_OK(stat))
		{
                    if (((DCF_GetParamType(PAN_PARAM_S_HDD_i_STATUS, true) == PAN_DATATYPE_string) && (pVal.string.buf != status)) ||
                        (DCF_GetParamType(PAN_PARAM_S_HDD_i_STATUS, true) == PAN_DATATYPE_panEnum))
                    {
                        strncpy_safe(status, DCF_Val2Str(PAN_PARAM_S_HDD_i_STATUS, &pVal), sizeof(status));
                    }
/*
                    if (strcmp(status, "Spinning"))
		    {
			pVal.int32 = INVALID_TEMPERATURE;
		    }
		    else
*/				
		    {
		    	stat = DCF_GetParamVal(PAN_PARAM_I_HDD_i_TEMPERATURE, indexes, &pVal);
		    }
		}

		if (SYSTEM_STATUS_IS_OK(stat))
		{
			PAN_TaggedData data[] = {
				{ "s", { .dt = PAN_DATATYPE_string, .ds.string.buf = status }},
				{ "t", { .dt = PAN_DATATYPE_int32, .ds.int32 = pVal.int32 }},
			};
			PAN_UTILS_MakeCSV(ret, sizeof(ret), data, sizeof(data)/sizeof(data[0]));
			PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_HDD, hdSample, 1U);

            PANOS_LOG_INFO("HDD history data entered in to DB [%s]", ret);

			DCF_GetParamVal(PAN_PARAM_I_HDD_i_MAX_TEMP, indexes, &lastMaxTemp);
			if (pVal.int32>lastMaxTemp.int32)
			{
				int i;
				PANDB_SampledParam val[2] = {{ PAN_PARAM_I_HDD_i_MAX_TEMP, {1,0,0,0}, {.dt=PAN_DATATYPE_int32, .ds.int32 = pVal.int32}},
											{ PAN_PARAM_D_HDD_i_MAX_TEMP_TIME, {1,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}}};
				for (i=0 ; i<ARRAY_SIZE(val) ; ++i)
				{
					PANMW_M2P_CacheParam(&val[i], true);
				}
			}
		}
	}
}

typedef struct TunerHandlesTag {
	PAN_MT_DELAYED_CALL_H delayedCallHandle;
	uint32_t index;
} TunerHandle;

static TunerHandle *tunerHandles = NULL;
static uint32_t numTuners = 0U;

static SYSTEM_STATUS PAN_TRACKER_Init_Tuner_Handlers(void)
{
    uint32_t firstIdx = 0U;
    int i;
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    numTuners = 0U;
    PANOS_DECLARE_FUNCTION("PAN_TRACKER_Init_Tuner_Handlers");
    PANMW_P2M_GetIndexRange(PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY, 0, &firstIdx, &numTuners);
    PANOS_LOG_INFO("Got Number Of tuners: %d, first index: %d, size: %d", numTuners, firstIdx, numTuners*sizeof(TunerHandle));
    if (numTuners > 0)
    {
        tunerHandles = PANOS_CAlloc(numTuners, sizeof(TunerHandle));
        E_SET(tunerHandles != NULL, stat, PAN_STATUS_FAILURE);
        for(i=0; i<numTuners; i++)
        {
            tunerHandles[i].delayedCallHandle = PAN_MT_DELAYED_CALL_NULL;
            tunerHandles[i].index = firstIdx+i;
        }
    }
E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(stat))
    {
        PANOS_LOG_ERROR("Unable to allocate memory for tuners");
    }
    return stat;
}

static void PAN_TRACKER_Tuner_Interval(PANDB_Sampler sampler)
{
	uint32_t i;

    PANOS_DECLARE_FUNCTION("PAN_TRACKER_Tuner_Interval");
    PANOS_LOG_FN_ENTRY();

	for (i = 0U; i< numTuners; i++)
	{
		PAN_TRACKER_PopulateTunerSampler(&(tunerHandles[i]));
	}
}

static void PAN_TRACKER_PopulateTunerSampler(void *userData)
{
	TunerHandle *tunerHandle=userData;
	char tunerData[256];
	char tmpString[8][64];
	PAN_TaggedData data[8];
	size_t numItems = 0U;
	SYSTEM_STATUS stat;
	unsigned int i;
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
	PANDB_SampledParam histData[] = { { PAN_PARAM_U_TUNER_ID,{}, {.dt=PAN_DATATYPE_uint32, .ds.uint32 = tunerHandle->index}},
		{ PAN_PARAM_S_TUNER_DATA,{}, {.dt=PAN_DATATYPE_string, .ds.string.buf = tunerData}}};
        /*NOTE TYPES MATCH REAL PARAM NAMES DETAILS IN pan_params_mapping.h*/
	struct { PAN_PARAM param; PAN_TaggedData data; } params[8] = {
		{ PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY, {"f", { .dt=PAN_DATATYPE_string } }},
		{ PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID, {"n", { .dt=PAN_DATATYPE_string } }},
		{ PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH, {"s", { .dt=PAN_DATATYPE_int32 } }},
		{ PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY, {"q", { .dt=PAN_DATATYPE_uint32 } }},
		{ PAN_PARAM_S_TUNER_i_SIGNAL_STATUS, {"st", { .dt=DCF_GetParamType(PAN_PARAM_S_TUNER_i_SIGNAL_STATUS, true) } }},
		{ PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID, {"t", { .dt=PAN_DATATYPE_string } }},
		{ PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT, {"qp", { .dt=PAN_DATATYPE_uint32 } }},
		{ PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT, {"sp", { .dt=PAN_DATATYPE_uint32 } }},

	};

	PANOS_DECLARE_FUNCTION("PAN_TRACKER_PopulateTunerSampler");
    PANOS_LOG_FN_ENTRY();

	iVec[0] = tunerHandle->index;
	for (i = 0U; i < sizeof(params)/sizeof(params[0]); i++)
	{
		data[numItems].tag = params[i].data.tag;
		data[numItems].val.dt = params[i].data.val.dt;
		data[numItems].val.ds.string.buf = tmpString[i];
                data[numItems].val.ds.string.len = sizeof(tmpString[i]);
		stat = DCF_GetParamVal(params[i].param, iVec, &(data[numItems].val.ds));
		if (SYSTEM_STATUS_IS_OK(stat))
		{
			numItems++;
		}
	}
        if (numItems > 0)
        {
            PAN_UTILS_MakeCSV(tunerData, sizeof(tunerData), data, numItems);
        PANOS_LOG_INFO("Tuner CSV data: [%s]", tunerData);
            PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_TUNER, histData, 2U);
        }
        else
        {
            PANOS_LOG_INFO("NO ITEMS TO INSERT");
        }
}

/* Parses the given uri and inserts the parsed values into the given 'SampledParam' list
 */
static void PAN_TRACKER_SetURIParams(const char* uri, PANDB_SampledParam *paramList, uint32_t nParams)
{
    /* Two URI Structures are supported: SSP and RTSP.
       The schemas are defined at:
       SSP - vobs/CMS_MEDIA_SERVICES/VRM/src/server/engine/vod/vod_sess_mgr_ssp.c
       (http://ukcfbuildsuprt.uk.nds.com:8080/source/xref/DMS_Master/vobs/CMS_MEDIA_SERVICES/VRM/src/server/engine/vod/vod_sess_mgr_ssp.c)
       RTSP - vobs/CMS_MEDIA_SERVICES/VRM/src/server/engine/vod/vod_sess_mgr_rtsp.c
       (http://ukcfbuildsuprt.uk.nds.com:8080/source/xref/DMS_Master/vobs/CMS_MEDIA_SERVICES/VRM/src/server/engine/vod/vod_sess_mgr_rtsp.c)
    */

    PAN_TRACKER_URIFieldHandler_t sspHandlers[] = {
	{ PAN_PARAM_U_VOD_FAILURE_FREQ, PAN_TRACKER_URIField_Frequency},
	{ PAN_PARAM_U_VOD_FAILURE_SYMBOL_RATE, PAN_TRACKER_URIField_SymbolRate},
	{ PAN_PARAM_U_VOD_FAILURE_QAM_MODULATION, PAN_TRACKER_URIField_SSPModulation },
	{ PAN_PARAM_S_VOD_FAILURE_FEC_TRANSMISSION_FLAG, PAN_TRACKER_URIField_FECTransmissionSystemFlag },
	{ PAN_PARAM_U_VOD_FAILURE_CARRIER_NETWORK_ID, PAN_TRACKER_URIField_PlainUint },
	{ PAN_PARAM_U_VOD_FAILURE_ORIGINAL_NETWORK_ID, PAN_TRACKER_URIField_PlainUint },
	{ PAN_PARAM_U_VOD_FAILURE_SERVICE_ID, PAN_TRACKER_URIField_PlainUint }
    };
    PAN_TRACKER_URIFieldHandler_t rtspHandlers[] = {
	{ PAN_PARAM_U_VOD_FAILURE_FREQ, PAN_TRACKER_URIField_Frequency},
	{ PAN_PARAM_U_VOD_FAILURE_SYMBOL_RATE, PAN_TRACKER_URIField_SymbolRate},
	{ PAN_PARAM_U_VOD_FAILURE_QAM_MODULATION, PAN_TRACKER_URIField_RTSPModulation },
	{ PAN_PARAM_S_VOD_FAILURE_INNER_FEC, PAN_TRACKER_URIField_InnerFEC },
	{ PAN_PARAM_S_VOD_FAILURE_OUTER_FEC, PAN_TRACKER_URIField_OuterFEC },
	{ PAN_PARAM_U_VOD_FAILURE_CARRIER_NETWORK_ID, PAN_TRACKER_URIField_PlainUint },
	{ PAN_PARAM_U_VOD_FAILURE_ORIGINAL_NETWORK_ID, PAN_TRACKER_URIField_PlainUint },
	{ PAN_PARAM_U_VOD_FAILURE_TSID, PAN_TRACKER_URIField_PlainUint },
	{ PAN_PARAM_U_VOD_FAILURE_SERVICE_ID, PAN_TRACKER_URIField_PlainUint }
    };

    const char *ptr = uri;
    char *endptr = NULL;
    uint32_t val;

    /* ad-hoc struct to model supported protocols */
    struct VODServiceURI_ProtocolHandler{
	const char* protocol;
	/* VOD System Type is not parsed from the URI itself - it is implied by the
	 the protocol. */
	char* vodSystemType;
	const PAN_TRACKER_URIFieldHandler_t* fieldHandlers;
	int nFields;
    } availableHandlers[] = {
	{"vodservice://", "RTSP", rtspHandlers, ARRAY_SIZE(rtspHandlers)},
	{"uscablevodservice://", "SSP", sspHandlers, ARRAY_SIZE(sspHandlers)}
    };
    const struct VODServiceURI_ProtocolHandler* protocolHandler = NULL;
    int i;

    PANOS_DECLARE_FUNCTION("PAN_TRACKER_SetURIParams");

    for(i = 0 ; i < ARRAY_SIZE(availableHandlers) ; i++)
    {
	if(0 == strncmp(uri, availableHandlers[i].protocol, strlen(availableHandlers[i].protocol)))
	{
	    protocolHandler = &availableHandlers[i];
	    PANOS_LOG_INFO("URI SystemType is %s", protocolHandler->vodSystemType);
	    break;
	}
    }

    if(NULL != protocolHandler)
    {
	PAN_TRACKER_FindSampledParam(PAN_PARAM_S_VOD_FAILURE_SYSTEM_TYPE, paramList, nParams)->val.ds.string.buf=protocolHandler->vodSystemType;
	ptr += strlen(protocolHandler->protocol);
	for(i = 0 ; i < protocolHandler->nFields ; i++)
	{
	    /* URI is assumed to be <protocol>X.Y.Z...
	       Where X, Y, Z, etc. are integers formatted as hexadecimal value.
	       The list of integers is parsed as long:
	       1. There is a handler
	       2. The format above is preserved
	     */

	    /* strtol converts the given string (1st arg) into integer using given base (3rd arg).
	       The second arg is a pointer which is set to the first encountered character which
	       is not a part of the parsed integer.
	     */
	    val = strtol(ptr, &endptr, 16);

	    /* break condition #1 - no integer has been found */
	    if(ptr == endptr)
	    {
		break;
	    }

	    PAN_TRACKER_FindSampledParam(protocolHandler->fieldHandlers[i].param, paramList, nParams)->val =
		protocolHandler->fieldHandlers[i].func(val);

	    /* break condition #2 - next character is not '.' */
	    if('.' != endptr[0])
	    {
		break;
	    }

	    ptr = endptr + 1;
	}
	/* parsing should be teerminated in end of URI (second break condition)
	   and not a lack of handlers */
	PANOS_LOG_ASSERT(i < protocolHandler->nFields);
    }
}

static PANDB_SampledParam* PAN_TRACKER_FindSampledParam(PAN_PARAM param, PANDB_SampledParam *paramList, uint32_t nParams)
{
    PANDB_SampledParam *rv = NULL;
    uint32_t i;

    for(i = 0U ; i < nParams ; i++)
    {
	if(param == paramList[i].param)
	{
	    rv = &(paramList[i]);
	    break;
	}
    }
    return rv;
}

/* Returns the A-Data mapped to given key
   params:
   items - array of <key(uint),value(a-data)>
   nItems - array size
   key - key to look for
   returned value is the matching item or a default value
 */
static PAN_ABSTRACT_DATA PAN_TRACKER_URIFieldMap_GetValue(const PAN_TRACKER_URIFieldMapItem_t *items, uint32_t nItems, uint32_t key)
{
    PAN_ABSTRACT_DATA rv = {0};
    uint32_t i = 0U;

    rv.dt = items[0].value.dt;

    if(PAN_DATATYPE_string == rv.dt)
    {
	rv.ds.string.buf = "";
    }

    for(i = 0U ; i < nItems ; i++)
    {
	if(key == items[i].key)
	{
	    rv =  items[i].value;
	    break;
	}
    }

    return rv;
}

/* URI Field Handlers */
static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_Frequency(uint32_t val)
{
    PAN_ABSTRACT_DATA rv = {.dt=PAN_DATATYPE_uint32, .ds.uint32=val/1000};
    return rv;
}

static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_SymbolRate(uint32_t val)
{
    PAN_ABSTRACT_DATA rv = {.dt=PAN_DATATYPE_uint32, .ds.uint32=val/1000};
    return rv;
}

static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_RTSPModulation(uint32_t val)
{
    /* this is an non-standard mapping appears in:
       http://ukcfbuildsuprt.uk.nds.com:8080/source/xref/DMS_Master/vobs/CMS_MEDIA_SERVICES/VRM/src/server/engine/vod/vod_sess_mgr_rtsp.c#123
    */

    PAN_TRACKER_URIFieldMapItem_t items[] = {
	{2U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=16}},
	{4U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=32}},
	{8U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=64}},
	{16U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=128}},
	{32U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=256}}
    };
    return PAN_TRACKER_URIFieldMap_GetValue(items, ARRAY_SIZE(items), val);
}

static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_SSPModulation(uint32_t val)
{
    /* this is an non-standard mapping appears in:
       http://ukcfbuildsuprt.uk.nds.com:8080/source/xref/DMS_Master/vobs/CMS_MEDIA_SERVICES/VRM/src/server/engine/vod/vod_sess_mgr_ssp.c#124
    */

    PAN_TRACKER_URIFieldMapItem_t items[] = {
	{1U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=16}},
	{2U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=32}},
	{3U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=64}},
	{4U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=128}},
	{5U, {.dt=PAN_DATATYPE_uint32, .ds.uint32=256}}
    };
    return PAN_TRACKER_URIFieldMap_GetValue(items, ARRAY_SIZE(items), val);
}

static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_InnerFEC(uint32_t val)
{
    /* conversion table according to http://www.etsi.org/deliver/etsi_en/300400_300499/300468/01.07.01_60/en_300468v010701p.pdf */
    PAN_TRACKER_URIFieldMapItem_t items[] = {
	{1U, {.dt=PAN_DATATYPE_string, .ds.string.buf="1/2"}},
	{2U, {.dt=PAN_DATATYPE_string, .ds.string.buf="2/3"}},
	{3U, {.dt=PAN_DATATYPE_string, .ds.string.buf="3/4"}},
	{4U, {.dt=PAN_DATATYPE_string, .ds.string.buf="5/6"}},
	{5U, {.dt=PAN_DATATYPE_string, .ds.string.buf="7/8"}},
	{6U, {.dt=PAN_DATATYPE_string, .ds.string.buf="8/9"}},
	{7U, {.dt=PAN_DATATYPE_string, .ds.string.buf="3/5"}},
	{8U, {.dt=PAN_DATATYPE_string, .ds.string.buf="4/5"}},
	{9U, {.dt=PAN_DATATYPE_string, .ds.string.buf="9/10"}}
    };
    return PAN_TRACKER_URIFieldMap_GetValue(items, ARRAY_SIZE(items), val);
}

static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_OuterFEC(uint32_t val)
{
    /* conversion table according to http://www.etsi.org/deliver/etsi_en/300400_300499/300468/01.07.01_60/en_300468v010701p.pdf */
    PAN_TRACKER_URIFieldMapItem_t items[] = {
	{1U, {.dt=PAN_DATATYPE_string, .ds.string.buf="No FEC"}},
	{2U, {.dt=PAN_DATATYPE_string, .ds.string.buf="RS(204/188)"}}
    };
    return PAN_TRACKER_URIFieldMap_GetValue(items, ARRAY_SIZE(items), val);
}

static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_FECTransmissionSystemFlag(uint32_t val)
{
    /* FEC encoding is described in:
       SSP23 Table 13, Page 19
       http://doogle:90/Download.aspx?ObjectID=!V3!ILDMPRODUCTION1!C!D$275458!D (view only)
       http://doogle/worksitemp/link/V3/ILDMPRODUCTION1/C/D$275458/ (launch in Doogle)
    */
    PAN_TRACKER_URIFieldMapItem_t items[] = {
	{0U, {.dt=PAN_DATATYPE_string, .ds.string.buf="FEC transmission system"}},
	{1U, {.dt=PAN_DATATYPE_string, .ds.string.buf="FEC DAVIC"}}
    };
    return PAN_TRACKER_URIFieldMap_GetValue(items, ARRAY_SIZE(items), val);
}

static PAN_ABSTRACT_DATA PAN_TRACKER_URIField_PlainUint(uint32_t val)
{
    PAN_ABSTRACT_DATA rv = {.dt=PAN_DATATYPE_uint32, .ds.uint32=val};
    return rv;
}

void PANMW_TRACKER_ReportRFTuningEvent(const PANMW_TRACKER_RFTuningEventData* data)
{
    PANOS_DECLARE_FUNCTION("PANMW_TRACKER_ReportRFTuningEvent");
    if (data != NULL)
    {
        PANOS_LOG_INFO("Received RFTuning Event, tunerId: %d, isLocked: %d, isScanJob: %d", data->tunerId, data->isLocked, data->isScanJob);
        PAN_MT_CallByVal(PANMW_TRACKER_ReportRFTuningEvent_int, data, sizeof(*data));
    }
    else
    {
        PANOS_LOG_ERROR("Invalid parameters of Tuning Event");
    }
}

static void PANMW_TRACKER_ReportRFTuningEvent_int(void* args)
{
	uint32_t i = 0;
    const PANMW_TRACKER_RFTuningEventData* data = (PANMW_TRACKER_RFTuningEventData*)args;
	PANOS_DECLARE_FUNCTION("PANMW_TRACKER_ReportRFTuningEvent_int");
	PANOS_LOG_FN_ENTRY();
	UNCONST_ARG_OF_CB(args);
	for (i=0;i < numTuners; i++)
	{
		if (tunerHandles[i].index == data->tunerId)
		{
			break;
		}
	}
	if (i == numTuners)
	{
		PANOS_LOG_WARN("frontend type not found: %d",data->tunerId);
		return;
	}

	if (PAN_MT_DELAYED_CALL_NULL!=tunerHandles[i].delayedCallHandle)
	{
            PAN_MT_DelayedCallCancel(tunerHandles[i].delayedCallHandle);
		tunerHandles[i].delayedCallHandle=PAN_MT_DELAYED_CALL_NULL;
	}
	if ((!data->isLocked) ||
		(data->isScanJob))
	{
		PAN_MT_DelayedCallByRef(PAN_TRACKER_PopulateTunerSampler, &tunerHandles[i], 500U, &tunerHandles[i].delayedCallHandle);
	}
	else
	{
		PAN_MT_DelayedCallByRef(PAN_TRACKER_PopulateTunerSampler, &tunerHandles[i], 30000U, &tunerHandles[i].delayedCallHandle);
	}
}

void PANMW_TRACKER_ReportVodSession(const PANMW_TRACKER_VodSessionData* data)
{
    PANDB_Sampler sampler = (data->status == PANMW_TRACKER_VodSessionStatus_Failure) ?
	PAN_GROUP_SAMPLER_VOD_FAILURES: PAN_GROUP_SAMPLER_VOD_SUCCESSES;


    PANDB_SampledParam vodParams[] = {
	{ PAN_PARAM_S_VOD_FAILURE_ASSET_ID, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->assetID } },
	{ PAN_PARAM_S_VOD_FAILURE_ASSET_TITLE, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->assetTitle} },
        { PAN_PARAM_S_VOD_FAILURE_SRM_ADDRESS, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->SRMHostAddress} },
	{ PAN_PARAM_S_VOD_FAILURE_NODE_ID, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->serviceGroupID} },
	{ PAN_PARAM_B_VOD_FAILURE_PLAY_STARTED, {}, {.dt=PAN_DATATYPE_boolean, .ds.boolean=data->playStarted} },
	{ PAN_PARAM_S_VOD_FAILURE_SECURITY, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->security} },
	{ PAN_PARAM_S_VOD_FAILURE_PUMP_ADDRESS, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->VODPumpHostAddress} },
	{ PAN_PARAM_S_VOD_FAILURE_URI, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->VODServiceURI} },
	{ PAN_PARAM_U_VOD_FAILURE_CARRIER_NETWORK_ID, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=0} },
	{ PAN_PARAM_S_VOD_FAILURE_FEC_TRANSMISSION_FLAG, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=""} },
	{ PAN_PARAM_U_VOD_FAILURE_FREQ, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=0} },
	{ PAN_PARAM_U_VOD_FAILURE_ORIGINAL_NETWORK_ID, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=0} },
	{ PAN_PARAM_U_VOD_FAILURE_QAM_MODULATION, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=0} },
	{ PAN_PARAM_U_VOD_FAILURE_SERVICE_ID, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=0} },
	{ PAN_PARAM_U_VOD_FAILURE_SYMBOL_RATE, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=0} },
	{ PAN_PARAM_S_VOD_FAILURE_SYSTEM_TYPE, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=""} },
	{ PAN_PARAM_S_VOD_FAILURE_INNER_FEC, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=""} },
	{ PAN_PARAM_S_VOD_FAILURE_OUTER_FEC, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=""} },
	{ PAN_PARAM_U_VOD_FAILURE_TSID, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=0} },
	{ PAN_PARAM_U_VOD_FAILURE_DESCR_FAIL_COUNT, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=data->descramblingFailureCount} },
	{ PAN_PARAM_U_VOD_FAILURE_PUMP_FAIL_COUNT, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=data->pumpFailureCount} },
	{ PAN_PARAM_U_VOD_FAILURE_SETUP_FAIL_COUNT, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=data->sessionSetupFailureCount} },
	{ PAN_PARAM_U_VOD_FAILURE_TUNING_FAIL_COUNT, {}, {.dt=PAN_DATATYPE_uint32, .ds.uint32=data->tuningFailureCount} },
        { PAN_PARAM_D_VOD_FAILURE_START_TIME, {}, {.dt=PAN_DATATYPE_dateTime, .ds.dateTime=data->startTime} },
        { PAN_PARAM_D_VOD_FAILURE_END_TIME, {}, {.dt=PAN_DATATYPE_dateTime, .ds.dateTime=data->endTime} },
        { PAN_PARAM_S_VOD_FAILURE_SRM_SESSION_ID, {}, {.dt=PAN_DATATYPE_string, .ds.string.buf=(char*)data->SRMSessionID} },
    };

    PANOS_DECLARE_FUNCTION("PANMW_TRACKER_ReportVodSession");

    PANOS_LOG_INFO("assetID=%s", data->assetID);
    PANOS_LOG_INFO("assetTitle=%s", data->assetTitle);
    PANOS_LOG_INFO("endTime=%u", data->endTime);
    PANOS_LOG_INFO("playStarted=%u", data->playStarted);
    PANOS_LOG_INFO("security=%s", data->security);
    PANOS_LOG_INFO("serviceGroupID=%s", data->serviceGroupID);
    PANOS_LOG_INFO("SRMHostAddress=%s", data->SRMHostAddress);
    PANOS_LOG_INFO("SRMSessionID=%s", data->SRMSessionID);
    PANOS_LOG_INFO("startTime=%u", data->startTime);
    PANOS_LOG_INFO("VODPumpHostAddress=%s", data->VODPumpHostAddress);
    PANOS_LOG_INFO("VODServiceURI=%s", data->VODServiceURI);
    PANOS_LOG_INFO("XTVServerIPAddress=%s", data->XTVServerIPAddress);
    PANOS_LOG_INFO("CAFailureCount=%u", data->CAFailureCount);
    PANOS_LOG_INFO("descramblingFailureCount=%u", data->descramblingFailureCount);
    PANOS_LOG_INFO("descramblingSuccessCount=%u", data->descramblingSuccessCount);
    PANOS_LOG_INFO("ECMFileFailureCount=%u", data->ECMFileFailureCount);
    PANOS_LOG_INFO("pumpFailureCount=%u", data->pumpFailureCount);
    PANOS_LOG_INFO("sessionSetupFailureCount=%u", data->sessionSetupFailureCount);
    PANOS_LOG_INFO("sessionSetupSuccessCount=%u", data->sessionSetupSuccessCount);
    PANOS_LOG_INFO("tuningFailureCount=%u", data->tuningFailureCount);
    PANOS_LOG_INFO("status=%u", data->status);

    PAN_TRACKER_SetURIParams(data->VODServiceURI, vodParams, ARRAY_SIZE(vodParams));

    if (sampler == PAN_GROUP_SAMPLER_VOD_SUCCESSES)
    {
        getVodSuccessParams(vodParams, ARRAY_SIZE(vodParams));
    }

    PANMW_M2P_PutHistoryData(sampler, vodParams, ARRAY_SIZE(vodParams));

    if (data->descramblingFailureCount>0)
    {
	PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_DESCR_FAILURE, NULL, 0U);
    }
    if (data->sessionSetupFailureCount>0)
    {
	PANDB_SampledParam val = {PAN_PARAM_D_MW_HeadendServices_LastVODSRMFailure, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds={.dateTime = PANOS_TIME_GetTime()}}};
	PANMW_M2P_CacheParam(&val, true);
	PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_SESS_SETUP_FAILURE, NULL, 0U);
    }
    if (data->tuningFailureCount>0)
    {
	PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_TUNING_FAILURE, NULL, 0U);
    }
    if (data->pumpFailureCount>0)
    {
	PANDB_SampledParam val = { PAN_PARAM_D_MW_HeadendServices_LastVODPumpFailure, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds={.dateTime = PANOS_TIME_GetTime()}}};
	PANMW_M2P_CacheParam(&val, true);
	PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_PUMP_FAILURE, NULL, 0U);
    }
    PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_VOD_SESS, NULL, 0U);
}

void PANMW_TRACKER_ReportOSD(const PANMW_TRACKER_OSDData* data)
{
	PANDB_SampledParam histData[] = { { PAN_PARAM_S_EPG_OSD_ID,{}, {.dt=PAN_DATATYPE_string, .ds = {.string.buf = (char*)data->OSDID}}}};
	PANOS_DECLARE_FUNCTION("PANMW_TRACKER_ReportOSD");
	PANOS_LOG_FN_ENTRY();
	PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_OSD, histData, 1U);
}

void PANMW_TRACKER_Term(void)
{
    int i;
    PANDB_UnregisterPeriodic(PAN_GROUP_SAMPLER_HDD);
    PANDB_UnregisterPeriodic(PAN_GROUP_SAMPLER_TUNER);
    if (tunerHandles != NULL)
    {
        for (i=0; i < numTuners; i++)
        {
            PAN_MT_DelayedCallCancel(tunerHandles[i].delayedCallHandle);
            tunerHandles[i].delayedCallHandle=PAN_MT_DELAYED_CALL_NULL;
        }
        PANOS_VZFree(tunerHandles);
        tunerHandles=NULL;
    }

    /* Unregister LPS client for record trackers */
    LPS_API_RemoveClient(panLPSClientID);
}

static const char * PAN_TRACKER_SamplerNameGetter (PANDB_Sampler sampler)
{
	return DCF_groupId2Name((PAN_GROUP_t)sampler);
}

static void getVodSuccessParams(PANDB_SampledParam* vodParams, uint32_t numVodParams)
{
    uint32_t i, j;
    struct vodParamsSuccessFailureTable {
    PAN_PARAM failedParam;
    PAN_PARAM successParam;
    } vodLookupTable[] = {
        { PAN_PARAM_S_VOD_FAILURE_ASSET_ID, PAN_PARAM_S_VOD_SUCCESS_ASSET_ID },
	{ PAN_PARAM_S_VOD_FAILURE_ASSET_TITLE,PAN_PARAM_S_VOD_SUCCESS_ASSET_TITLE},
        { PAN_PARAM_S_VOD_FAILURE_SRM_ADDRESS,PAN_PARAM_S_VOD_SUCCESS_SRM_ADDRESS},
	{ PAN_PARAM_S_VOD_FAILURE_NODE_ID, PAN_PARAM_S_VOD_SUCCESS_NODE_ID},
	{ PAN_PARAM_B_VOD_FAILURE_PLAY_STARTED, PAN_PARAM_B_VOD_SUCCESS_PLAY_STARTED},
	{ PAN_PARAM_S_VOD_FAILURE_SECURITY,PAN_PARAM_S_VOD_SUCCESS_SECURITY},
	{ PAN_PARAM_S_VOD_FAILURE_PUMP_ADDRESS, PAN_PARAM_S_VOD_SUCCESS_PUMP_ADDRESS},
	{ PAN_PARAM_S_VOD_FAILURE_URI,PAN_PARAM_S_VOD_SUCCESS_URI},
	{ PAN_PARAM_D_VOD_FAILURE_START_TIME,PAN_PARAM_D_VOD_SUCCESS_START_TIME},
	{ PAN_PARAM_D_VOD_FAILURE_END_TIME,PAN_PARAM_D_VOD_SUCCESS_END_TIME},
	{ PAN_PARAM_S_VOD_FAILURE_SRM_SESSION_ID, PAN_PARAM_S_VOD_SUCCESS_SRM_SESSION_ID},
	{ PAN_PARAM_U_VOD_FAILURE_CARRIER_NETWORK_ID, PAN_PARAM_U_VOD_SUCCESS_CARRIER_NETWORK_ID},
	{ PAN_PARAM_S_VOD_FAILURE_FEC_TRANSMISSION_FLAG, PAN_PARAM_S_VOD_SUCCESS_FEC_TRANSMISSION_FLAG},
	{ PAN_PARAM_U_VOD_FAILURE_FREQ, PAN_PARAM_U_VOD_SUCCESS_FREQ},
	{ PAN_PARAM_U_VOD_FAILURE_ORIGINAL_NETWORK_ID, PAN_PARAM_U_VOD_SUCCESS_ORIGINAL_NETWORK_ID},
	{ PAN_PARAM_U_VOD_FAILURE_QAM_MODULATION, PAN_PARAM_U_VOD_SUCCESS_QAM_MODULATION},
	{ PAN_PARAM_U_VOD_FAILURE_SERVICE_ID, PAN_PARAM_U_VOD_SUCCESS_SERVICE_ID},
	{ PAN_PARAM_U_VOD_FAILURE_SYMBOL_RATE, PAN_PARAM_U_VOD_SUCCESS_SYMBOL_RATE},
	{ PAN_PARAM_S_VOD_FAILURE_SYSTEM_TYPE, PAN_PARAM_S_VOD_SUCCESS_SYSTEM_TYPE},
	{ PAN_PARAM_S_VOD_FAILURE_INNER_FEC, PAN_PARAM_S_VOD_SUCCESS_INNER_FEC},
	{ PAN_PARAM_S_VOD_FAILURE_OUTER_FEC, PAN_PARAM_S_VOD_SUCCESS_OUTER_FEC},
	{ PAN_PARAM_U_VOD_FAILURE_TSID, PAN_PARAM_U_VOD_SUCCESS_TSID},
    };

    uint32_t vodLookupTableSize = sizeof(vodLookupTable)/sizeof(vodLookupTable[0]);

    /*outer loop: go over all the failed params*/
    for (i=0; i<numVodParams; i++)
    {
        /*find the param in success params table*/
        for (j=0; j<vodLookupTableSize; j++)
        {
            if (vodParams[i].param == vodLookupTable[j].failedParam)
            {
                /*if found, replace. those that were not found, will remained "failed", they're not needed anyway*/
                vodParams[i].param = vodLookupTable[j].successParam;
                break;
            }
        }

    }
}


