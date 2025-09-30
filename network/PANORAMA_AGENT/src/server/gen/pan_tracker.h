/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef PANMW_TRACKER_H
#define PANMW_TRACKER_H

#include "panmw.h"
#include "tv_core.h"
#include "xdiag_prv.h"

#define INVALID_TEMPERATURE (-274)

typedef enum PANMW_TRACKER_RecordStatus_Tag{
	PANMW_TRACKER_RecordStatus_Undef = 0,
	PANMW_TRACKER_RecordStatus_Success,
	PANMW_TRACKER_RecordStatus_Failure,
	PANMW_TRACKER_RecordStatus_Partial,
	PANMW_TRACKER_RecordStatus_Last
} PANMW_TRACKER_RecordStatus;

typedef enum PANMW_TRACKER_RecordBookingType_Tag{
	PANMW_TRACKER_RecordBookingType_Undef = 0x00000000,
	PANMW_TRACKER_RecordBookingType_Manual = 0x00000001,
	PANMW_TRACKER_RecordBookingType_Push = 0x00000002,
	PANMW_TRACKER_RecordBookingType_Series = 0x00000004,
	PANMW_TRACKER_RecordBookingType_Remotebooking = 0x00000008,
	PANMW_TRACKER_RecordBookingType_Promo = 0x00000010,
	PANMW_TRACKER_RecordBookingType_ARR = 0x00000020,
	PANMW_TRACKER_RecordBookingType_Last = 0xFFFFFFFF,
} PANMW_TRACKER_RecordBookingType;

/* Note: Total size of this structure should not exceed 500 bytes. This
    structure is posted to PAN task during notifications. */
typedef struct PANMW_TRACKER_RecordData_Tag{
	uint8_t channelName[MW_MAX_EVENT_NAME];
    uint32_t eventID;
	uint8_t eventName[MW_MAX_EVENT_NAME];
	uint32_t logicalChannelNum;
	uint32_t durationSec;
	time_t actualStartTime;
	time_t scheduledStartTime;
	uint32_t fileSizeMB;
	PANMW_TRACKER_RecordBookingType bookingType;
	uint8_t exceptionStr[MW_MAX_EVENT_NAME];
	PANMW_TRACKER_RecordStatus status;
} PANMW_TRACKER_RecordData;

void PANMW_TRACKER_ReportRecord(const PANMW_TRACKER_RecordData* data);

/* Note: Total size of this structure should not exceed 500 bytes. This
    structure is posted to PAN task during notifications. */
typedef struct PANMW_TRACKER_PDLDownloadData_Tag{
	uint8_t assetID[XDIAG_MAX_ASSET_ID_LENGTH];
	uint8_t assetName[MW_MAX_EVENT_NAME];
	const char* providerID;
	uint32_t downloadDurationSec;
	time_t downloadStartTime;
	uint32_t actualFileSizeMB;
	uint32_t expectedFileSizeMB;
	uint32_t maxThroughputKBps;
	uint32_t minThroughputKBps;
	uint32_t avgThroughputKBps;
	uint32_t underflowCount;
    uint32_t status;
} PANMW_TRACKER_PDLDownloadData;

void PANMW_TRACKER_ReportPDLDownloadData(const PANMW_TRACKER_PDLDownloadData* data);

typedef struct PANMW_TRACKER_StandbyActivityData_Tag{
	const char* status;
	const char* type;
} PANMW_TRACKER_StandbyActivityData;

void PANMW_TRACKER_ReportStandbyActivity(const PANMW_TRACKER_StandbyActivityData* data);

typedef struct PANMW_TRACKER_RFTuningEventData_Tag{
	uint32_t tunerId;
	bool isLocked;
	bool isScanJob;
} PANMW_TRACKER_RFTuningEventData;

void PANMW_TRACKER_ReportRFTuningEvent(const PANMW_TRACKER_RFTuningEventData* data);

typedef enum PANMW_TRACKER_VodSessionStatus_Tag{
	PANMW_TRACKER_VodSessionStatus_Undef = 0,
	PANMW_TRACKER_VodSessionStatus_Success,
	PANMW_TRACKER_VodSessionStatus_Failure,
	PANMW_TRACKER_VodSessionStatus_Last
} PANMW_TRACKER_VodSessionStatus;

typedef struct PANMW_TRACKER_VodSessionData_Tag{
	const char* assetID;
	const char* assetTitle;
	time_t endTime;
	bool playStarted;
	const char* security;
	const char* serviceGroupID;
	const char* SRMHostAddress;
	const char* SRMSessionID;
	time_t startTime;
	const char* VODPumpHostAddress;
	const char* VODServiceURI;
	const char* XTVServerIPAddress;
	uint32_t CAFailureCount;
	uint32_t descramblingFailureCount;
	uint32_t descramblingSuccessCount;
	uint32_t ECMFileFailureCount;
	uint32_t pumpFailureCount;
	uint32_t sessionSetupFailureCount;
	uint32_t sessionSetupSuccessCount;
	uint32_t tuningFailureCount;
	PANMW_TRACKER_VodSessionStatus status;
} PANMW_TRACKER_VodSessionData;

void PANMW_TRACKER_ReportVodSession(const PANMW_TRACKER_VodSessionData* data);

typedef struct PANMW_TRACKER_OSDData_Tag {
	const char* OSDID;
} PANMW_TRACKER_OSDData;

void PANMW_TRACKER_ReportOSD(const PANMW_TRACKER_OSDData* data);

PANMW_STAT PAN_TRACKER_Init(void);
void PANMW_TRACKER_Term(void);

#endif /* PANMW_TRACKER_H */

