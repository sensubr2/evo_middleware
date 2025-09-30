/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     :
* Task/Module Name :
* File Name        : ppm_event_logger.c
* Author           : Ruchi
* Description      : Log recording-related events.
*
***********************************************************************/
#include <stdint.h>
#include <string.h>
#include <stdbool.h>        /* For bool data type in apippm.h */
#include <stdlib.h>         /* for atoi() */
#include <stdio.h>

#include "middleware_headers.h"
#include "vwss_api_types.h"
#include "vwss_util.h"

#include "xtvser_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "x37_ctlg.h"

/* PPM includes */
#include "apippm.h"

/* LPS includes */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "dp_query.h"
#include "lps_dp.h"

#include "logger_dbus_init.h"
#include "event_logger.h"

#include "logger_debug.h"

// Length of "PEL:PVR://"
#define PVR_CONTENT_PREFIX_LENGTH 11

// Rec events relevant here are BOOKED, STARTED, STOPPED, COMPLETED, FAILED.
#define RECORDING_EVENT_LENGTH 10

// to hold the record stop reason
#define REC_STOP_REASON_LENGTH 64

// to hold "#stopReason=" and the stop reason
#define REC_STOP_REASON_INFO_LENGTH 64

// sessionStatus can be either "SUCCESS" or "FAILURE".
#define SESSION_STATUS_LENGTH 8

static PPM_API_CLIENT_HANDLE f_ppm_client_handle = PPM_API_INVALID_HANDLE;

static PPM_API_STATUS PPMEventNotificationCallBack(
                                         PPM_API_NOTIFICATION_PAYLOAD *payload);

static char* TYPE2STR_XrecordStopReason(_in_ const XRECORD_REASON reason);

// CheckIfRecording returns TRUE for a genuine recording and FALSE for RB.
static BOOLEAN CheckIfRecording(_in_ XPROGRAM_ID programId,
                                _in_ const char* event)
{
    XCATHANDLE catHandle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    XSTATUS status = XSTATUS_ERROR;
    XBOOL isRb = FALSE;
    XBOOL saveFromRb = FALSE;
    XULONG lastSavedPoint = 0;
    XBOOL isRecording = FALSE;
    static XULONG currentEventProgId = 0;
    int diff = 0;

    status = CATALOG_GetHandle(&catHandle);
    if (status == XSTATUS_OK)
    {
        status = XCATALOG_FindById(catHandle, &progHandle, programId);
        if (status == XSTATUS_OK)
        {
            status = XCATALOG_GetPropBool(catHandle, progHandle,
                                          E_XCATALOG_PROP_REVIEW_BUFFER, &isRb);
            if (status == XSTATUS_OK)
            {
                status = XCATALOG_GetPropBool(catHandle, progHandle,
                                    E_XCATALOG_PROP_SAVE_FROM_RB, &saveFromRb);
                if (status == XSTATUS_OK)
                {
                   status = XCATALOG_GetPropNumber(catHandle, progHandle,
                                 E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                 &lastSavedPoint);
                }
            }
        }
    }

    if (status != XSTATUS_OK)
    {
        LOGGER_ERROR_DBG(("Some catalog property failed!"));
        return FALSE;
    }


    /* Recording events can be received in the following cases:
     * 1) Book/stop recording on a non-RB event (includes future events):
     *      isRb = FALSE.
     * 2) Review Buffer recording:
     *      isRb = TRUE, saveFromRb = FALSE, lastSavedPoint = 0.
     * 3) Book a recording on an ongoing RB:
     *      isRb = TRUE, saveFromRb = TRUE, lastSavedPoint = 0.
     *      set currentEventProgId to programId.
     * 4) Stopping a recording triggered on ongoing RB:
     *      isRb = TRUE, saveFromRb = FALSE, lastSavedPoint > 0.
     * 5) Restart of RB on an event where user has manually stopped recording:
     *      isRB = TRUE, saveFromRb = FALSE, lastSavedPoint > 0.
     *
     * To differentiate between 4) and 5), currentEventProgId is used which
     * contains the programId of the event from 3):
     *   - if currentEventProgId != programId of current event,
     *     scenario 4) is met, so it is a STOP event on a genuine recording,
     *     log it accordingly and then reset currentEventProgId.
     *   - if currentEventProgId = programId of current event,
     *     scenario 5) is met, so it is an RB event.
     */
    if (!isRb)
    {
       isRecording = TRUE;
    }
    else
    {
        if (saveFromRb)
        {
            isRecording = TRUE;
            if (ERR_IS_OK(strncmp_s((char*)event, RECORDING_EVENT_LENGTH,
                                    "BOOKED", strlen("BOOKED"), &diff))
                && (diff == 0))
            {
                currentEventProgId = programId;
            }
        }
        else
        {
            if ((lastSavedPoint > 0) && (currentEventProgId == programId))
            {
               currentEventProgId = 0;
               isRecording = TRUE;
            }
        }
    }

    LOGGER_DBG(("programId = [%d] saveFromRb = [%d] isRb = [%d] " \
                            "lastSavedPoint [%d] currentEventProgId [%d]",
        programId, saveFromRb, isRb, lastSavedPoint, currentEventProgId));

    return isRecording;
}

static void GetSessionStatusAndRecStopReason(_in_ XPROGRAM_ID programId,
       _out_ UBYTE* sessionStatusInfoMsg, _out_ UBYTE* recordStopReasonInfoMsg)
{
    LOGGER_ENTRY_DBG();

    UBYTE sessionStatus[SESSION_STATUS_LENGTH] = {0};
    XCATHANDLE catHandle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    XSTATUS status = XSTATUS_ERROR;
    XRECORD_REASON recReason = E_XREC_ERR_LAST;
    BOOLEAN flag = FALSE;

    status = CATALOG_GetHandle(&catHandle);
    if (status == XSTATUS_OK)
    {
        status = XCATALOG_FindById(catHandle, &progHandle, programId);
        if (status == XSTATUS_OK)
        {
             status = XCATALOG_GetPropNumber(catHandle, progHandle,
                       E_XCATALOG_PROP_RECORD_REASON, (XULONG*) &(recReason));
        }
    }

    /* sessionStatus is SUCCESS only when recording completes properly or
     * the recording has been manually stopped by the user.
     * It is FAILURE otherwise.
     */
    if (status == XSTATUS_OK)
    {
        if ((E_XREC_ERR_REASON_OK == recReason) ||
            (E_XREC_ERR_REASON_REQUESTED == recReason) ||
            (E_XREC_WARN_REASON_WRONG_TIMING == recReason))
            flag = TRUE;
        else
            flag = FALSE;

        memcpy_s(sessionStatus, SESSION_STATUS_LENGTH,
                      (flag ? "SUCCESS" : "FAILURE"), SESSION_STATUS_LENGTH);
        snprintf((char*)sessionStatusInfoMsg, SESSION_STATUS_INFO_LENGTH,
                        "%s%s", "#sessionStatus=", sessionStatus);
        snprintf((char*)recordStopReasonInfoMsg, REC_STOP_REASON_INFO_LENGTH,
                "%s%s", "#stopReason=", TYPE2STR_XrecordStopReason(recReason));
    }
    else
    {
        LOGGER_ERROR_DBG(("Retrieving record reason failed!"));
        snprintf((char*)sessionStatusInfoMsg, SESSION_STATUS_INFO_LENGTH,
                        "%s", "#sessionStatus=FAILURE");
        snprintf((char*)recordStopReasonInfoMsg, REC_STOP_REASON_INFO_LENGTH,
                        "%s", "#stopReason=REASON_UNKNOWN");
    }

    LOGGER_DBG(("[%s] [%s]", sessionStatusInfoMsg, recordStopReasonInfoMsg));
    LOGGER_EXIT_DBG();
}

static void GenerateSessionIDForRecordEvents(
            _in_ UBYTE *contentIdentifier, _out_ UBYTE *sessionID)
{
    LOCATOR xtvLoc = {0};
    LOCATOR servLocator = {0};
    UBYTE deviceId[CA_STB_MAX_DATA_LENGTH] = {0};

    if (OK != APPBASE_GetLocatorFromCU(contentIdentifier, &xtvLoc))
    {
        LOGGER_ERROR_DBG(("Failed to get LOCATOR from contentIdentifier [%s]",
                           contentIdentifier));
        return;
    }

    /* For RECORDING events,
     * sessionId should be <deviceId>-<service triplet>-<programId>.
     */
    if(TRUE ==
            LPS_API_XCtlgGetServiceLocatorFromXtvLocator(&xtvLoc, &servLocator))
    {
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetDeviceId(deviceId))
        {
            LOGGER_DBG(("VWSS_UTIL_GetDeviceId Failed to get deviceID"));
        }
        snprintf((char *)sessionID, LOGGER_SESSION_ID_LENGTH,
               "%s%s%s%x%s%x%s%x%s%ld", deviceId, "-", "dvb://",
               servLocator.loc.srv_ref.original_network_id,".",
               servLocator.loc.srv_ref.transport_stream_id,".",
               servLocator.loc.srv_ref.service_id, "-", xtvLoc.loc.xtv_prog_id);
        LOGGER_DBG((" sessionID[%s] ", sessionID));
    }
    else
    {
        LOGGER_ERROR_DBG(("Could not get the service locator"));
    }
}

void GetDVBTripletAndContentId(_in_ UBYTE *contentIdentifier,
                            _out_ UBYTE *triplet, _out_ UBYTE *contentIdInfoMsg)
{
    LOCATOR xtvLoc = {0};
    LOCATOR servLocator = {0};
    DVB_EVENT_REF evtRef = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL == contentIdentifier) || (NULL == triplet)
                                    || (NULL == contentIdInfoMsg))
    {
        return;
    }

    if (OK != APPBASE_GetLocatorFromCU(contentIdentifier, &xtvLoc))
    {
        LOGGER_ERROR_DBG(("Failed to get LOCATOR from contentIdentifier [%s]",
                           contentIdentifier));
        return;
    }

    LOGGER_DBG(("%d %d \n", xtvLoc.loc_type, xtvLoc.loc.xtv_prog_id));

    // get the service triplet and content id.
    // serviceTriplet = <original_network_id>.<transport_stream_id>.<service_id>
    // contentId = <serviceTriplet>.<event_id>
    if(TRUE ==
            LPS_API_XCtlgGetServiceLocatorFromXtvLocator(&xtvLoc, &servLocator))
    {
        snprintf((char *)triplet, MAX_TRIPLET_SIZE, "%s%x%s%x%s%x","dvb://",
                                servLocator.loc.srv_ref.original_network_id,".",
                                servLocator.loc.srv_ref.transport_stream_id,".",
                                servLocator.loc.srv_ref.service_id);
        LOGGER_DBG((" triplet[%s] ",triplet));

        if (XSTATUS_OK ==
                  LPSDP_GetEventRefFromProgID(xtvLoc.loc.xtv_prog_id, &evtRef))
        {
            snprintf((char*)contentIdInfoMsg, MAX_TRIPLET_SIZE, "%s%s%s%x",
                                  "#contentId=", triplet, ".", evtRef.event_id);
            LOGGER_DBG(("contentIdInfoMsg = [%s]", contentIdInfoMsg));
        }
        else
        {
            LOGGER_ERROR_DBG(("LPSDP_GetEventRefFromProgID failed!" \
                                            "ContentId could not be found."));
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("LPS_API_XCtlgGetServiceLocatorFromXtvLocator" \
                                "failed! Could not get the service locator"));
    }
    (void) xstatus; // cast to void to remove unused-but-set-variable warning.
}

STATUS PPMEventLoggerInit(void)
{
    LOGGER_ENTRY_DBG();

    PPM_API_STATUS ppmApiStatus = PPM_API_STATUS_NOT_OK;
    STATUS status =  OK;

    ppmApiStatus =
               PPM_API_RegisterClient((char *) "logger", &f_ppm_client_handle);

    if (PPM_API_STATUS_OK == ppmApiStatus)
    {
        ppmApiStatus |=
            PPM_API_RegisterNotificationListener(f_ppm_client_handle,
                                                 PPMEventNotificationCallBack);
    }

    if (PPM_API_STATUS_OK != ppmApiStatus)
    {
        LOGGER_ERROR_DBG(("Init FAILED"));
        status = NOT_OK;
    }

    LOGGER_EXIT_DBG();
    return status;
}

static void PPMRecordLogger(UBYTE* contentIdentifier,
                                  PPM_API_RECORD_PAYLOAD recordPayload)
{
    UBYTE triplet[MAX_TRIPLET_SIZE] = {0};
    UBYTE contentIdInfoMsg[CONTENT_ID_INFO_MSG_LENGTH] = {0};
    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    UBYTE sessionIdForRecordEvent[LOGGER_SESSION_ID_LENGTH] = {0};
    UBYTE sessionIdForRB[LOGGER_SESSION_ID_LENGTH] = {0};
    char type[RECORDING_EVENT_LENGTH] = {0};
    UBYTE sessionStatusInfoMsg[SESSION_STATUS_INFO_LENGTH] = {0};
    UBYTE recordStopReasonInfoMsg[REC_STOP_REASON_INFO_LENGTH] = {0};
    UBYTE recordStopReason[REC_STOP_REASON_LENGTH] = {0};
    int diff = 0;
    XULONG programId = 0;
    size_t sizeN = 0;

    // For a recording, contentId is of the form "PEL:PVR://<xtv_prog_id>".
    // So, we parse the xtv_prog_id to retrieve the relevant timing info.
    programId = atoi((char*)contentIdentifier +
                            strnlen_s(MEDIAPLAYER_PVR_CONTENT_PREFIX_2,
                                      PVR_CONTENT_PREFIX_LENGTH));

    GetDVBTripletAndContentId(contentIdentifier, triplet, contentIdInfoMsg);
    GenerateSessionIDForRecordEvents(contentIdentifier, sessionIdForRecordEvent);

    LOGGER_DBG(("PPMRecordLogger : triplet = [%s] [%s] " \
                 "rec_notification_type = [%d] rec_reason = [%d] ",
                 triplet, contentIdInfoMsg, recordPayload.rec_notification_type,
                 recordPayload.rec_reason));

    switch(recordPayload.rec_notification_type)
    {
        case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED:
            LOGGER_DBG(("PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED "));
            if (FALSE == CheckIfRecording(programId, "STARTED"))
            {
                LOGGER_DBG(("Review buffer recording started"));
                // Retrieve sessionId for RB playback.
                GetStreamingSessionIdforRB((UBYTE*)sessionIdForRB, triplet);
                LOGGER_DBG(("Session ID for RB playback: [%s]", sessionIdForRB));
                snprintf(msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                                "#serviceId=%s#sessionId=%s",
                                triplet, sessionIdForRB);
                NotifyLoggingEvent("REVIEW_BUFFER", "STARTED", INFO, msg);
            } else {
                LOGGER_DBG(("Recording started"));
                snprintf(msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                         "#serviceId=%s%s#serviceDeliveryType=DTH#sessionId=%s",
                         triplet, contentIdInfoMsg, sessionIdForRecordEvent);
                NotifyLoggingEvent("RECORDING", "STARTED", INFO, msg);
            }
            break;

        case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED:
             LOGGER_DBG(("PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED "));
             if (TRUE == CheckIfRecording(programId, "FAILED"))
             {
                sizeN = strnlen_s(TYPE2STR_XrecordStopReason(recordPayload.rec_reason),
                                                    REC_STOP_REASON_LENGTH);
                strncpy_s((char*)recordStopReason, REC_STOP_REASON_LENGTH,
                   TYPE2STR_XrecordStopReason(recordPayload.rec_reason), sizeN);
                snprintf(msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                         "#serviceId=%s%s%s%s%s%s#sessionId=%s",
                         triplet, contentIdInfoMsg,
                         "#serviceDeliveryType=DTH", "#sessionStatus=FAILURE",
                         "#stopReason=", recordStopReason,
                         sessionIdForRecordEvent);
                NotifyLoggingEvent("RECORDING", "FAILED", INFO, msg);
             } else {
                LOGGER_DBG(("Review buffer failed"));
             }
             break;

        case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED:
            LOGGER_DBG(("PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED "));
            // Check if RB or recording.
            if (FALSE == CheckIfRecording(programId, "STOPPED"))
            {
                LOGGER_DBG(("Review buffer recording stopped"));
                // Retrieve sessionId for RB playback.
                GetStreamingSessionIdforRB((UBYTE*)sessionIdForRB, triplet);
                LOGGER_DBG(("Session ID for RB playback: [%s]", sessionIdForRB));
                snprintf(msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                           "#serviceId=%s%s#sessionId=%s",
                           triplet, "#stopReason=USER_STOPPED", sessionIdForRB);
                NotifyLoggingEvent("REVIEW_BUFFER", "STOPPED", INFO, msg);
            }
            else
            {
                LOGGER_DBG(("Recording stopped"));
                GetSessionStatusAndRecStopReason(programId,
                                sessionStatusInfoMsg, recordStopReasonInfoMsg);
                sizeN = strnlen_s((const char *)recordStopReasonInfoMsg,
                                                  REC_STOP_REASON_INFO_LENGTH);
                if (ERR_IS_OK(strncmp_s((char*)recordStopReasonInfoMsg,
                                        REC_STOP_REASON_INFO_LENGTH,
                                        "#stopReason=COMPLETED", sizeN, &diff))
                    && (diff == 0))
                {
                    sizeN = strnlen_s("COMPLETED", RECORDING_EVENT_LENGTH);
                    strncpy_s((char*)type, RECORDING_EVENT_LENGTH, "COMPLETED", sizeN);
                }
                else
                {
                    sizeN = strnlen_s("STOPPED", RECORDING_EVENT_LENGTH);
                    strncpy_s((char*)type, RECORDING_EVENT_LENGTH, "STOPPED", sizeN);
                }

                snprintf(msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                              "%s%s%s%s%s%s%s%s",
                              "#serviceId=", triplet,
                              contentIdInfoMsg,
                              "#serviceDeliveryType=DTH",
                              sessionStatusInfoMsg,
                              recordStopReasonInfoMsg,
                              "#sessionId=", sessionIdForRecordEvent);

                NotifyLoggingEvent("RECORDING", type, INFO, msg);
            }

            break;

        default:
            break;
    }
}

static void PPMUpdateLogger(UBYTE* contentIdentifier,
                           PPM_API_UPDATE_PAYLOAD updatePayload)
{

    LOCATOR xtvLoc = {0};
    UBYTE triplet[MAX_TRIPLET_SIZE] = {0};
    UBYTE contentIdInfoMsg[CONTENT_ID_INFO_MSG_LENGTH] = {0};
    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    UBYTE sessionId[LOGGER_SESSION_ID_LENGTH] = {0};
    UBYTE sessionStatusInfoMsg[SESSION_STATUS_INFO_LENGTH] = {0};
    UBYTE recordStopReasonInfoMsg[REC_STOP_REASON_INFO_LENGTH] = {0};
    int offset = 0;
    XULONG programId = 0;
    ULONG eventStartTime = 0;

    // For a recording, contentId is of the form "PEL:PVR://<xtv_prog_id>".
    // So, we parse the xtv_prog_id to retrieve the relevant timing info.
    programId = atoi((char*)contentIdentifier +
                            strnlen_s(MEDIAPLAYER_PVR_CONTENT_PREFIX_2,
                                      PVR_CONTENT_PREFIX_LENGTH));

    GetDVBTripletAndContentId(contentIdentifier, triplet, contentIdInfoMsg);
    GenerateSessionIDForRecordEvents(contentIdentifier, sessionId);

    offset = snprintf(msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                           "#serviceId=%s%s#serviceDeliveryType=DTH",
                           triplet, contentIdInfoMsg);

    LOGGER_DBG(("PPMUpdateNotifier : triplet = [%s] [%s] " \
               "event_notification_type = [%d]", triplet, contentIdInfoMsg,
               updatePayload.event_notification_info->event_notification_type));

    switch (updatePayload.event_notification_info->event_notification_type)
    {
        case PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED:
            LOGGER_DBG(("PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED "));
            break;

        case PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED:
            LOGGER_DBG(("PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED "));
            snprintf(msg + offset, MEDIAPLAYER_MAX_BLOB_LENGTH,
                                        "#sessionId=%s", sessionId);
            if (OK != APPBASE_GetLocatorFromCU(contentIdentifier, &xtvLoc))
            {
                LOGGER_DBG(("Failed to get LOCATOR from contentIdentifier [%s]",
                                                            contentIdentifier));
            }

            // Get the event start time
            LPS_API_GetXTVEventStartTimeInfo(&xtvLoc, &eventStartTime);
            LOGGER_DBG(("eventStartTime %d ", eventStartTime));
            // Get current epoch time
            time_t seconds;
            seconds = time(NULL);
            LOGGER_DBG(("Seconds since January 1, 1970 = %ld", seconds));

            if(eventStartTime > seconds) // Future booking event
            {
                NotifyLoggingEvent("RECORDING", "BOOKED", INFO, msg);
            }
            else
            {
                if (TRUE == CheckIfRecording(programId, "BOOKED"))
                {
                    NotifyLoggingEvent("RECORDING", "BOOKED", INFO, msg);
                }
                else
                {
                    LOGGER_DBG(("Review buffer recording"));
                }
            }
            break;

        case PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED:
            LOGGER_DBG(("PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED"));
            GetSessionStatusAndRecStopReason(programId, sessionStatusInfoMsg,
                                              recordStopReasonInfoMsg);
            // TODO: (rajatpai)  find a  way to update the session related info
            snprintf(msg + offset, MEDIAPLAYER_MAX_BLOB_LENGTH,
                              "%s%s#sessionId=%s", "",
                              "", sessionId);

            NotifyLoggingEvent("RECORDING", "CANCELLED", INFO, msg);
            break;

        default:
            break;
     }
}

/* Callback function to get ppm notification */
static PPM_API_STATUS PPMEventNotificationCallBack(
                                    _in_ PPM_API_NOTIFICATION_PAYLOAD *payload)
{
    UBYTE *contentIdentifier = NULL;
    PPM_API_RECORD_PAYLOAD recPayload = {0};
    PPM_API_UPDATE_PAYLOAD updatePayload = {0};

    LOGGER_DBG(("PPMEventNotificationCallBk : type = [%d]", payload->type));

    switch (payload->type)
    {
        case PPM_API_NOTIFICATION_TYPE_REMINDER:
            break;

        // BOOKED event
        case PPM_API_NOTIFICATION_TYPE_RECORD:
            recPayload = payload->payload.rec_payload;
            contentIdentifier = recPayload.content_identifier;
            PPMRecordLogger(contentIdentifier, recPayload);
            break;

        case PPM_API_NOTIFICATION_TYPE_UPDATE:
            updatePayload = payload->payload.update_payload;
            contentIdentifier = updatePayload.content_identifier;
            PPMUpdateLogger(contentIdentifier, updatePayload);
            break;

        case PPM_API_NOTIFICATION_TYPE_SESSION_STATUS:
            break;

        default:
            break;
    }

    return (PPM_API_STATUS_OK);
}

void PPMEventLoggerDeInit(void)
{
    LOGGER_ENTRY_DBG();

    PPM_API_STATUS ppmApiStatus = PPM_API_STATUS_NOT_OK;

    ppmApiStatus = PPM_API_UnRegisterClient(f_ppm_client_handle);
    if (PPM_API_STATUS_OK != ppmApiStatus)
    {
        LOGGER_ERROR_DBG(("PPM_API_UnRegisterClient failed " \
                                        "ppmApiStatus[0x%x] \n", ppmApiStatus));
    }
    else
    {
        LOGGER_DBG(("PPM_API_UnRegisterClient SUCCESS \n"));
    }

    LOGGER_EXIT_DBG();
}

// Convert record reason enum to user-friendly message.
static char* TYPE2STR_XrecordStopReason(_in_ const XRECORD_REASON reason)
{

    switch( reason )
    {
        case E_XREC_ERR_REASON_OK:
            return "COMPLETED";
        case E_XREC_ERR_REASON_REQUESTED:
            return "USER_STOPPED";
        case E_XREC_ERR_REASON_RESTARTED:
            return "REC_PROGRAM_RESTARTED";
        case E_XREC_ERR_REASON_TIME_PASSED:
            return "REC_TIME_PASSED";
        case E_XREC_ERR_REASON_NO_DISK:
            return "REC_NO_DISK";
        case E_XREC_ERR_REASON_RESERVED_1:
            return "REC_REASON_RESERVED_1";
        case E_XREC_ERR_REASON_RECORD_NEVER_ENDED:
            return "RECORD_NEVER_ENDED";
        case E_XREC_ERR_REASON_RESERVED_2:
            return "REC_REASON_RESERVED_2";
        case E_XREC_ERR_REASON_TIMEOUT:
            return "REC_TIMEOUT";

        case E_XREC_ERR_REASON_TUNER_NOT_RELEASED:
            return "TUNER_NOT_RELEASED";
        case E_XREC_ERR_UNREALIZE_FAIL:
            return "UNREALIZE_FAILED";
        case E_XREC_ERR_REALIZE_FAIL:
            return "REALIZE_FAILED";
        case E_XREC_ERR_SVL_FAIL:
            return "SVL_FAILED";
        case E_XREC_ERR_SVL_INDEX_FAIL:
            return "SVL_INDEX_FAILED";
        case E_XREC_ERR_CURRENT_EVENT_IS_LATER:
            return "CURRENT_EVENT_AFTER";
        case E_XREC_WARN_REASON_CA_NORUN:
            return "REC_CA_NORUN";
        case E_XREC_WARN_REASON_CA_STOPPED:
            return "REC_CA_STOPPED";
        case E_XREC_ERR_REASON_FILE_ERROR:
            return "E_XREC_ERR_REASON_FILE_ERROR";

        case E_XREC_WARN_REASON_WRONG_TIMING:
            return "COMPLETED";
        case E_XREC_WARN_REASON_TUNE_FAILED:
            return "REC_TUNE_FAILED";
        case E_XREC_WARN_REASON_SERVICE_FAILED:
            return "REC_SERVICE_FAILED";
        case E_XREC_ERR_REASON_MW_SHUTDOWN:
            return "MW_SHUTDOWN";
        case E_XREC_WARN_REASON_RECORD_FAILED:
            return "REC_RECORD_FAILED";
        case E_XREC_WARN_REASON_PROGRAM_FAILED:
            return "REC_PROGRAM_FAILED";
        case E_XREC_WARN_REASON_STREAM_FAILED:
            return "REC_STREAM_FAILED";
        case E_XREC_WARN_REASON_CONFLICT_USER_REQUEST:
            return "REC_USER_REQUEST";
        case E_XREC_WARN_REASON_RECORD_STOPPED:
            return "REC_STOPPED";
        case E_XREC_WARN_REASON_CA_NEED_CARD:
            return "REC_CA_NEED_CARD";

        case E_XREC_WARN_REASON_CA_NO_ALLOW:
            return "REC_CA_NO_ALLOW";
        case E_XREC_WARN_REASON_CA_UNKNOWN:
            return "REC_CA_UNKNOWN";
        case E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS:
            return "REC_SYSTEM_SIGNAL_LOSS";
        case E_XREC_WARN_REASON_CONFLICT:
            return "REC_CONFLICT";
        case E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE:
            return "REC_SCHEDULE_CHANGE";
        case E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE:
            return "REC_NON_AVAILABLE";
        case E_XREC_ERR_FILE_LOST:
            return "REC_FILE_LOST";
        case E_XREC_ERR_FILE_CHOP:
            return "REC_FILE_CHOP";
        case E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE:
            return "UNSUPPORTED_STREAM";
        case E_XREC_ERR_REASON_DISK_CHECK:
            return "REC_DISK_CHECK";

        case E_XREC_ERR_REASON_UNKNOWN:
            return "REC_ERR_REASON_UNKNOWN";
        case E_XREC_WARN_REASON_UNKNOWN:
            return "REC_WARN_REASON_UNKNOWN";
        case E_XREC_WARN_REASON_WRONG_TIER_TABLE:
            return "WRONG_TIER_TABLE";
        case E_XREC_WARN_REASON_CA_NO_PERMISSIONS:
            return "CA_NO_PERMISSIONS";
        case E_XREC_ERR_REASON_WRONG_CONTENT_GROUP:
            return "WRONG_CONTENT_GROUP";
        case E_XREC_ERR_REASON_DISAPPEARED:
            return "DISAPPEARED";
        case E_XREC_ERR_VOD_401_UNAUTHORIZED:
            return "VOD_401_UNAUTHORIZED";
        case E_XREC_ERR_VOD_402_PAYMENT_REQUIRED:
            return "VOD_402_PAYMENT_REQUIRED";
        case E_XREC_ERR_VOD_404_NOT_FOUND:
            return "VOD_404_NOT_FOUND";
        case E_XREC_ERR_VOD_414_URI_TOO_LONG:
            return "VOD_414_URI_TOO_LONG";

        case E_XREC_ERR_VOD_451_INVALID_PARAMETER:
            return "VOD_451_INVALID_PARAMETER";
        case E_XREC_ERR_VOD_453_NO_BANDWIDTH:
            return "VOD_453_NO_BANDWIDTH";
        case E_XREC_ERR_VOD_457_INVALID_RANGE:
            return "VOD_457_INVALID_RANGE";
        case E_XREC_ERR_VOD_462_DESTINATION_UNREACH:
            return "VOD_462_DESTINATION_UNREACH";
        case E_XREC_ERR_VOD_UNEXPECTED_CLIENT_ERROR:
            return "VOD_UNEXPECTED_CLIENT_ERROR";
        case E_XREC_ERR_VOD_500_INTERNAL_SERVER_ERROR:
            return "VOD_500_INTERNAL_SERVER_ERROR";
        case E_XREC_ERR_VOD_501_NOT_IMPLEMENTED:
            return "VOD_501_NOT_IMPLEMENTED";
        case E_XREC_ERR_VOD_502_BAD_GATEWAY:
            return "VOD_502_BAD_GATEWAY";
        case E_XREC_ERR_VOD_503_SERVICE_UNAVAILABLE:
            return "VOD_503_SERVICE_UNAVAILABLE";
        case E_XREC_ERR_VOD_504_GATEWAY_TIMEOUT:
            return "VOD_504_GATEWAY_TIMEOUT";

        case E_XREC_ERR_VOD_505_RTSP_VERSION_NOT_SUPPORT:
            return "VOD_505_RTSP_VERSION_NOT_SUPPORT";
        case E_XREC_ERR_VOD_551_OPTION_NOT_SUPPORT:
            return "VOD_551_OPTION_NOT_SUPPORT";
        case E_XREC_ERR_VOD_UNEXPECTED_SERVER_ERROR:
            return "VOD_UNEXPECTED_SERVER_ERROR";
        case E_XREC_ERR_VOD_2401_TICKET_EXPIRED:
            return "VOD_2401_TICKET_EXPIRED";
        case E_XREC_ERR_VOD_4400_ERROR_READING_CONTENT:
            return "VOD_4400_ERROR_READING_CONTENT";
        case E_XREC_ERR_VOD_5200_RESOURCE_UNAVAILABLE:
            return "VOD_5200_RESOURCE_UNAVAILABLE";
        case E_XREC_ERR_VOD_5402_CLIENT_TERMINATED:
            return "VOD_5402_CLIENT_TERMINATED";
        case E_XREC_ERR_VOD_5403_SERVER_SHUTDOWN:
            return "VOD_5403_SERVER_SHUTDOWN";
        case E_XREC_ERR_VOD_5502_INTERNAL_SERVER_ERROR:
            return "VOD_5502_INTERNAL_SERVER_ERROR";
        case E_XREC_ERR_VOD_UNEXPECTED_ANNOUNCE_CODE:
            return "VOD_UNEXPECTED_ANNOUNCE_CODE";

        case E_XREC_ERR_VOD_HEART_BEAT_TIMEOUT:
            return "VOD_HEART_BEAT_TIMEOUT";
        case E_XREC_ERR_VOD_HEART_BEAT_ERROR:
            return "VOD_HEART_BEAT_ERROR";
        case E_XREC_ERR_VOD_CA_INVALID_REQUEST_SIGNATURE:
            return "VOD_CA_INVALID_REQUEST_SIGNATURE";
        case E_XREC_ERR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED:
            return "VOD_CA_CARD_PURCHASE_NOT_VALIDATED";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_1:
            return "VOD_CA_INTERNAL_ERROR_1";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_2:
            return "VOD_CA_INTERNAL_ERROR_2";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_3:
            return "VOD_CA_INTERNAL_ERROR_3";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_4:
            return "VOD_CA_INTERNAL_ERROR_4";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_5:
            return "VOD_CA_INTERNAL_ERROR_5";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_6:
            return "VOD_CA_INTERNAL_ERROR_6";

        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_7:
            return "VOD_CA_INTERNAL_ERROR_7";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_8:
            return "VOD_CA_INTERNAL_ERROR_8";
        case E_XREC_ERR_VOD_CA_INTERNAL_ERROR_9:
            return "VOD_CA_INTERNAL_ERROR_9";
        case E_XREC_WARN_REASON_THERMAL_SHUTDOWN:
            return "REC_THERMAL_SHUTDOWN";
        case E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT:
            return "IP_HTTP_REQUEST_TIMED_OUT";
        case E_XREC_ERR_IP_HTTP_BAD_REQUEST:
            return "IP_HTTP_BAD_REQUEST";
        case E_XREC_ERR_IP_HTTP_PROTOCOL_ERR:
            return "IP_HTTP_PROTOCOL_ERR";
        case E_XREC_ERR_IP_CONNECT_REQ_FAILED:
            return "IP_CONNECT_REQ_FAILED";
        case E_XREC_ERR_IP_CONTENT_NOT_FOUND:
            return "IP_CONTENT_NOT_FOUND";
        case E_XREC_ERR_IP_INVALID_URL:
            return "IP_INVALID_URL";

        case E_XREC_ERR_IP_OBJECT_REDIRECTED:
            return "IP_OBJECT_REDIRECTED";
        case E_XREC_ERR_IP_HTTP_INTERNAL_ERROR:
            return "IP_HTTP_INTERNAL_ERROR";
        case E_XREC_ERR_IP_SERVER_ERROR:
            return "IP_SERVER_ERROR";
        case E_XREC_ERR_IP_NETWORK_DOWN:
            return "IP_NETWORK_DOWN";
        case E_XREC_ERR_IP_CONNECTION_REFUSED:
            return "IP_CONNECTION_REFUSED";
        case E_XREC_ERR_IP_ACCESS_DENIED:
            return "IP_ACCESS_DENIED";
        case E_XREC_ERR_IP_DNS_FAILED:
            return "IP_DNS_FAILED";
        case E_XREC_ERR_IP_CONTENT_GONE:
            return "IP_CONTENT_GONE";
        case E_XREC_ERR_IP_ERROR_UNSPECIFIED:
            return "IP_ERROR_UNSPECIFIED";
        case E_XREC_ERR_IP_PROTOCOL_NOT_SUPPORTED:
            return "IP_PROTOCOL_NOT_SUPPORTED";

        case E_XREC_ERR_ABR_POINTER_FILE_ACQUISITION_FAILED:
            return "ABR_POINTER_FILE_ACQUISITION_FAILED";
        case E_XREC_ERR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
            return "ABR_AVAILABLE_BITRATE_NOT_SUPPORTED";
        case E_XREC_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            return "ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE";
        case E_XREC_ERR_ABR_META_DATA_IS_NOT_AVAILABLE:
            return "ABR_META_DATA_IS_NOT_AVAILABLE";
        case E_XREC_ERR_PMT_IS_NOT_AVAILABLE:
            return "PMT_IS_NOT_AVAILABLE";
        case E_XREC_ERR_EVENT_UNDERFLOW:
            return "EVENT_UNDERFLOW";
        case E_XREC_ERR_IP_MAX_SESSION_REACHED:
            return "IP_MAX_SESSION_REACHED";
        case E_XREC_WARN_REASON_TUNER_DEVICE:
            return "WARN_REASON_TUNER_DEVICE";
        case E_XREC_ERR_REASON_MOVED_TO_PAST:
            return "REASON_MOVED_TO_PAST";
        case E_XREC_ERR_IP_CA_BAD_CARD:
            return "IP_CA_BAD_CARD";

        case E_XREC_ERR_IP_CA_CONTENT_ERROR:
            return "IP_CA_CONTENT_ERROR";
        case E_XREC_ERR_IP_CA_CONTENT_NOT_FOUND:
            return "IP_CA_CONTENT_NOT_FOUND";
        case E_XREC_ERR_IP_IMPORT_BAD_FILE:
            return "IP_IMPORT_BAD_FILE";
        case E_XREC_ERR_IP_ERR_CA_INTERNAL:
            return "IP_ERR_CA_INTERNAL";
        case E_XREC_ERR_REASON_CONNECTION_ERROR:
            return "REASON_CONNECTION_ERROR";
        case E_XREC_ERR_FILE_METADATA_WRONG_EVENT:
            return "FILE_METADATA_WRONG_EVENT";
        case E_XREC_ERR_FILE_METADATA_WRONG_PACKET:
            return "FILE_METADATA_WRONG_PACKET";
        case E_XREC_ERR_FILE_METADATA_WRONG_TIME:
            return "FILE_METADATA_WRONG_TIME";
        case E_XREC_ERR_FILE_METADATA_OUT_OF_ORDER:
            return "FILE_METADATA_OUT_OF_ORDER";
        case E_XREC_ERR_FILE_METADATA_MISSING_EVENT:
            return "FILE_METADATA_MISSING_EVENT";

        case E_XREC_ERR_FILE_METADATA_UNEXPECTED_EVENT:
            return "FILE_METADATA_UNEXPECTED_EVENT";
        case E_XREC_ERR_FILE_METADATA_INVALID_PARAM:
            return "FILE_METADATA_INVALID_PARAM";
        case E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED:
            return "REASON_DEVICE_ACTIVITY_STOPPED";
        case E_XREC_ERR_IP_CA_SCRAMBLING_INFO:
            return "IP_CA_SCRAMBLING_INFO";
        case E_XREC_ERR_REASON_PFR_FAILURE:
            return "REASON_PFR_FAILURE";
        case E_XREC_ERR_REASON_PFR_SUCCESS:
            return "REASON_PFR_SUCCESS";

        case E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            return "DRM_LICENSE_LOCALISATION_NOT_ALLOWED";
        case E_XREC_WARN_DRM_NOT_ENTITLED:
            return "DRM_NOT_ENTITLED";
        case E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED:
            return "DRM_ENTITLEMENT_EXPIRED";
        case E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED:
            return "DRM_IDENTITY_RENEWAL_FAILED";
        case E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED:
            return "DRM_SERVER_COMMUNICATION_FAILED";
        case E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            return "DRM_SERVER_COMMUNICATION_TIMEDOUT";
        case E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:
            return "DRM_CA_DESCRAMBLING_NOT_ALLOWED";
        case E_XREC_WARN_DRM_DOMAIN_RESTRICTED:
            return "DRM_DOMAIN_RESTRICTED";
        case E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            return "DRM_LICENSE_INVALID_ENCRYPTION_SCHEME";
        case E_XREC_WARN_DRM_SUBLICENSE_MISSING:
            return "DRM_SUBLICENSE_MISSING";
        case E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR:
            return "DRM_LICENSE_TEMPLATE_ERROR";
        case E_XREC_WARN_DRM_ACCESS_DENIED:
            return "DRM_ACCESS_DENIED";
        case E_XREC_WARN_DRM_CONCURRENCY_ERROR:
            return "DRM_CONCURRENCY_ERROR";
        case E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING:
            return "DRM_LICENSE_TEMPLATE_MISSING";
        default:
            break;
    }
    return "REASON_UNKNOWN";
}
