/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Review buffer module API

  ===========================================================================
  VSS file:    $Workfile: RB_cas.c $    $Revision: 135 $
  VSS last change:    $Author: Rnimrod $    $Date: 9/09/04 8:33p $    $Modtime: 9/09/04 8:33p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pvr_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xsetup.h"
#include "event.h"
#include "xsched.h"
#include "pvr.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
#include "play.h"
#else
#include "pplay.h"
#endif
#include "live.h"
#include "rb.h"
#include "rb_common.h"
#include "psc_rcm.h"
#include "xutils.h"
#include "xclient.h"

#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* definitions for debug printouts */
XDEBUG_DEFINE_FILE("RB_CAS", PVR)

#define RB_MAX_STATES_IN_EVENT      10 /*SREX,SGT,BODY,EREX,EGT,END,UNDEF*/
#define RB_MAX_EVENTS_IN_INTERVAL   10
#define RB_MAX_INTERVALS            RB_MAX_STATES_IN_EVENT *RB_MAX_EVENTS

/* Structure RBEventElement :*/
typedef struct _RBEventElement {
    XPROGRAM_ID     progId; /* The prog Id of the event XULONG */
    RECORD_STATE    state;  /* The record state of this event XCHAR */
    XBOOL           valid;  /* Id this event is valid for the 4TH PROCESS */
} RBEventElement;

/* Structure RBIntervalElement : */
typedef struct _RBIntervalElement {
    XDURATION       startIntervalOffset;                /* The start offset of this interval XLONG */
    RBEventElement  event[RB_MAX_EVENTS_IN_INTERVAL];   /* Array of RB_MAX_EVENTS_IN_INTERVAL RBEventElement */
} RBIntervalElement;

/* Size of the Cut and Save Array */
static int RbNumIntervalsInArray = 0;

/* Number of events in the array */
static int RbNumEventsInArray = 0;

/* to fix bug 97510 */
static XBOOL allow_cut_on_algo_24_25 = XFALSE;

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInitArray (   _in_out_    RBIntervalElement   *pArray);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInsertNewEntryInArray (   _in_        XCATHANDLE          cat_handle,
                                            _in_        XPROGHANDLE         prog_handle,
                                            _in_        XDURATION           fileDuration,
                                            _in_out_    RBIntervalElement   *pArray);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateStartOffsets (   _in_        XCATHANDLE  cat_handle,
                                            _in_        XDURATION   startSkevtOffset,
                                            _in_        XDURATION   startEITOffset,
                                            _in_out_    XDURATION   *pStartBodyOffset,
                                            _in_out_    XDURATION   *pStartGTOffset,
                                            _in_out_    XDURATION   *pStartREXOffset);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateEndOffsets ( _in_        XCATHANDLE  cat_handle,
                                        _in_        XPROGHANDLE prog_handle,
                                        _in_        XDURATION   endSkevtOffset,
                                        _in_        XDURATION   endEITOffset,
                                        _in_        XDURATION   fileDuration,
                                        _in_out_    XDURATION   *pEndBodyOffset,
                                        _in_out_    XDURATION   *pEndGTOffset,
                                        _in_out_    XDURATION   *pEndREXOffset);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateStartOffsetsUsingPrevItem (  _in_        XCATHANDLE  cat_handle,
                                                        _in_        XPROGHANDLE prog_handle,
                                                        _in_out_    XDURATION   *pCurrStartSkevtOffset,
                                                        _in_out_    XDURATION   *pCurrStartEITOffset);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateEndOffsetsUsingNextItem (    _in_        XCATHANDLE  cat_handle,
                                                        _in_        XPROGHANDLE prog_handle,
                                                        _in_out_    XDURATION   *pCurrEndSkevtOffset,
                                                        _in_out_    XDURATION   *pCurrEndEITOffset);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindOffsetState ( _in_    XDURATION       LastSavePoint,
                                    _in_    XDURATION       startGTOffset,
                                    _in_    XDURATION       startREXOffset,
                                    _in_    XDURATION       startBodyOffset,
                                    _in_    XDURATION       endBodyOffset,
                                    _in_    XDURATION       endREXOffset,
                                    _in_    XDURATION       endGTOffset,
                                    _out_   RECORD_STATE    *pStateLSP);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbBuildArray (  _in_        XCATHANDLE          cat_handle,
                                _in_        XSTRING             rbFileName,
                                _in_        XDURATION           fileDuration,
                                _in_out_    RBIntervalElement   *pArray);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInsertIntervalInArray (   _in_out_    RBIntervalElement   *pArray,
                                            _in_out_    int                 *pStartIndexOnArray,
                                            _in_        XDURATION           offset,
                                            _in_        RBEventElement      event);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInsertEventInInterval (   _in_out_    RBIntervalElement   *pIntervalToUpdate,
                                            _in_        RBEventElement      newEvent);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRemoveEventFromArray (    _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         progId,
                                            _in_        XDURATION           lastSavePoint);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbAddRelevantEventsInEachIntervals (    _in_out_    RBIntervalElement   *pArray);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFilterIntervalsInArray(   _in_        XCATHANDLE          cat_handle,
                                            _in_out_    RBIntervalElement   *pArray);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRemoveGapsInArray(    _in_        XCATHANDLE          cat_handle,
                                        _in_out_    RBIntervalElement   *pArray,
                                        _out_       XBOOL               *doneChanges);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillGapsInArray(  _in_out_    RBIntervalElement   *pArray);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillGapForwardInLimits (  _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventFirstLimitOfGap,
                                            _in_        XPROGRAM_ID         eventSecondLimitOfGap,
                                            _in_        int                 intervalStartGap,
                                            _in_        int                 intervalEndGap,
                                            _out_       int                 *pIntervalEndTreatmentForFirstLimit,
                                            _in_        XBOOL               isFullFillMethod);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillGapBackwardInLimits ( _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventFirstLimitOfGap,
                                            _in_        XPROGRAM_ID         eventSecondLimitOfGap,
                                            _in_        int                 intervalStartGap,
                                            _in_        int                 intervalEndGap,
                                            _out_       int                 *pIntervalEndTreatmentForSecondLimit,
                                            _in_        XBOOL               isFullFillMethod);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillFirstEventForward (   _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventFirstLimitOfGap,
                                            _in_        int                 intervalEndGap,
                                            _out_       int                 *pIntervalEndTreatmentForFirstLimit);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillSecondEventBackward ( _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventSecondLimitOfGap,
                                            _in_        int                 intervalStartGap,
                                            _out_       int                 *pIntervalEndTreatmentForSecondLimit);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbDisplayArray( _in_    RBIntervalElement   *pArray);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetHigherEventInInterval( _in_    RBIntervalElement   interval,
                                            _out_   XPROGRAM_ID         *pProgId,
                                            _out_   int                 *pIndexOnEvent);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindByIndexEventNotValidInInterval(   _in_     RBIntervalElement  interval,
                                                        _out_    XPROGRAM_ID        *pProgId,
                                                        _in_out_ int                *pIndexOnEvent);

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCutAndSaveEvent ( _in_     XCATHANDLE     cat_handle,
                                    _in_     XPROGRAM_ID    progId,
                                    _in_     RB_HANDLE      rbHandle,
                                    _in_     XCONNECTION    xconn,
                                    _in_     XSTRING        rbFileName,
                                    _in_     XDURATION      lastCutOffset,
                                    _in_     XDURATION      cutOffset,
                                    _out_    XDURATION      *pRealCutOffset,
                                    _in_     XBOOL          rb_rename);

/*----------------------------------------------------------------------------*/
/* TEMP : instead of RCM Function - Compare Priority */
PRVFUNC int RbComparePriority(  _in_    RBEventElement  event1,
                                 _in_   RBEventElement  event2);


/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RbFindCutAndSplitPoints (       _in_ RB_HANDLE          rbHandle,
                                                _out_ XDURATION         *pCutPosition,
                                                _out_ XDURATION         *pSplitPosition){
/*!<
  \Description: calculate the RB cut point and split point.
    The cut point is on the tail end of the review buffer. This value is the offset from the start.
    The split point is on the head (forward) end of the review buffer.
    Value of zero means no cut or no split.
    Returns the values in *pCutPosition, *pSplitPosition

    For each event E in Review Buffer, a cut point and a split point are calculated to the following table:

+-------------------------------------------------------------+---------------------------
|Case                                                         |
|   |isPlaying                                                |
|   |   |isRecording                                          |
|   |   |   |isSaveRequested                                  |
|   |   |   |   | cut point                                   | split point
+===+=P=+=R=+=S=+=============================================+========================================
|(1)| 0 | 0 | 0 | cut_point = record_point - RB_size          | split_point = 0; // no split
+---+---+---+---+---------------------------------------------+----------------------------------------
|(2)| 0 | 0 | 1 | if (record_point - RB_size > event_end + GT)| // Move existing split point
|   |   |   |   |     cut_point = E.end + GT;                 | if (split_point > 0)
|   |   |   |   | else                                        |    split_point = E.end + GT + RB_size;
|   |   |   |   |     cut_point = E.start - GT;               |
+---+---+---+---+---------------------------------------------+----------------------------------------
|(3)| 0 | 1 | 0 | // Like (1)                                 | // Split point does not change
+---+---+---+---+---------------------------------------------+----------------------------------------
|(4)| 0 | 1 | 1 | // recording event E.end is not available.  | // E.end unknown - cancel existing split point
|   |   |   |   | cut_point = E.start - GT;                   | if (split_point > 0)
|   |   |   |   |                                             |     split_point = 0; // no split
+---+---+---+---+---------------------------------------------+----------------------------------------
|(5)| 1 | 0 | 0 | if (play_speed >= 0) // forward or pause    | split_point = E.end;
|   |   |   |   |    cut_point = play_point - RB_size;        |
|   |   |   |   | else // rewind                              |
|   |   |   |   |    cut_point = 0; // no cut                 |
+---+---+---+---+---------------------------------------------+---------+------------------------------
|(6)| 1 | 0 | 1 | // Event if recording is past the event end,          | // Like (5)
|   |   |   |   | // we can't cut&save a playing event as a whole, so:  |
|   |   |   |   | cut_point = min (E.start - GT, play_point - RB_size); |
+---+---+---+---+---------------------------------------------+---------+------------------------------
|(7)| 1 | 1 | 0 | // Like (5)                                 | // Like (4)
+---+---+---+---+---------------------------------------------+----------------------------------------
|(8)| 1 | 1 | 1 | // Recording event end is not available, so | // Like (4)
|   |   |   |   | cut_point = E.start - GT;                   |
+===+=P=+=R=+=S=+=============================================+========================================

  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbFindCutAndSplitPoints")

    XSTATUS         stat = X_OK;
    XSTATUS         handle_stat = X_ERROR;
    XSTATUS         cat_lock_stat=X_ERROR;
    XCATHANDLE      hCatalog;
    XPROGHANDLE     hProgram;
    XULONG          catalog_size;
    int             i, j;
    XDURATION       RBminSize = XDURATION_NULL;
    XDURATION       current_rec_point = XDURATION_NULL, last_cut_point = XDURATION_NULL;
    XBOOL           isInDepth;
    XPROGRAM_ID     prog_id;                                // event program id
    XBOOL           isSaveRequested, isRecording, isPlaying;// event save is requested, recording, playing
    XBOOL           isTempPlayedRb;                         // event is marked as "temp played RB"
    XDURATION       duration = XDURATION_NULL;                              // event nominal start time and duration
    XDURATION       end_time = XDURATION_NULL, end_eit_time = XDURATION_MAX;    // event end time
    XDURATION       current_play_point = XDURATION_NULL;                        // play point for playing event
    XLONG           current_play_speed;                     // play speed for playing event
    XDURATION       cut_point = XDURATION_NULL, new_cut_point = XDURATION_NULL;             // current and new cut point
    XDURATION       split_point = XDURATION_NULL, new_split_point = XDURATION_NULL;         // current and new split point
#ifdef PSC_DEBUG_ON
    XUCHAR          name [MW_MAX_EVENT_NAME];                   // event name
#endif
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    PLAY_HANDLE     playHandle=PLAY_HANDLE_ILLEGAL;
#else
    PPLAY_HANDLE    playHandle=PPLAY_HANDLE_ILLEGAL;
#endif
    RECORD_HANDLE   recHandle=RECORD_HANDLE_ILLEGAL;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN]="";
  XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR      drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";

    XDURATION       start_ext_time = XDURATION_NULL;
    XDURATION       end_ext_time = XDURATION_NULL;

    XDURATION       end_tolerance = XDURATION_NULL;
    XDURATION       start_skevt_time = XDURATION_MAX, end_skevt_time = XDURATION_MAX, start_eit_time = XDURATION_MAX;
    XDURATION       start_min_time = XDURATION_NULL, end_max_time = XDURATION_NULL;
    XDURATION       record_start_pos = XDURATION_NULL;

    XCONNECTION     recXconn=XCONNECTION_INVALID;
    XCONNECTION     playXconn=XCONNECTION_INVALID;

    XDURATION       no_cut_range[RB_MAX_EVENTS][2]; // ranges of whole cut & saved events - not to cut inside
    int             num_ranges;                             // num of no cut ranges
    XBOOL           is_auto_guard_time = XFALSE;
    XBOOL           IsSplitPositionIsEndOfLPEvent = XFALSE;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    RECORD_STATE    record_state = E_RECORD_STATE_UNDEF;
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

    *pCutPosition = 0;
    *pSplitPosition = 0;
    cut_point = 0;
    split_point = 0;

    // get the RB settings
    if (stat == X_OK)
        stat=RB_GetRecordXcon(rbHandle,&recXconn);
    if (stat == X_OK)
        stat=RB_GetPlayXcon(rbHandle,&playXconn);
    if (stat == X_OK)
        stat = RB_GetRbSize(rbHandle, &RBminSize );
    if (stat == X_OK)
        stat = RB_IsInDepth (recXconn, & isInDepth);
    if (stat==X_OK)
        stat=RbRecordFindByXcon(rbHandle,recXconn,RECORD_HANDLE_ILLEGAL,&recHandle);
    if (stat == X_OK)
        stat=Record_GetFileName(recHandle,file_name);
    if (stat == X_OK)
      stat = RB_GetRbDriveLetter(rbHandle, drive_letter);
    if (stat == X_OK)
    stat = RB_ADDRbDriveLetterToFileName(drive_letter, file_name, full_file_name);
  if (stat == X_OK)
        stat=PANEL_GetFileDuration(full_file_name,&current_rec_point);
    if (stat == X_OK)
        stat = RB_GetLastCutPositionByXcon(recXconn,&last_cut_point);

    // set the initial cut point value - this will be extended "backwards" in time if necessary
    cut_point = current_rec_point - RBminSize;
    if ( cut_point < 0 ) // truncate to 0
       cut_point = 0 ;

    // scan through currently recording RB to find the cut point and the split point
    if (stat == X_OK) {
        stat = RB_GetRBCatalog (rbHandle, &hCatalog );
    }
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (hCatalog);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(hCatalog, & catalog_size);

    XDEBUG_HIGH_REPORT_5(0u,"RB - catalog_size= %d, rec_pt= %d, initial cut_pt= %d, last_cut_point= %d, RB_size=%d\n",
              catalog_size, current_rec_point, cut_point, last_cut_point, RBminSize);
 /* SARA_: Perhaps we need some lock here */
    // calculate cut and split points for each event in the recording RB file
    num_ranges = 0;

    for ( i = 0; i < (int)catalog_size; i++) {

        if (stat != X_OK)
            break;

        handle_stat = XCATALOG_GetItem(hCatalog, & hProgram, i);
        stat = handle_stat;

        // check if event is in the review buffer
        if (stat == X_OK)
            if ( ! CATALOG_IsReviewBuffer(hCatalog, hProgram ) ) {
                handle_stat = XCATALOG_FreeProgramHandle (hCatalog, hProgram);
                stat = handle_stat;
                continue;
            }

        // check if event is not in a "split" RB file
        if (stat == X_OK)
            stat = CATALOG_IsTempPlayedRbItem (hCatalog, hProgram, & isTempPlayedRb);
        if (stat == X_OK)
            if ( isTempPlayedRb ) {
                    handle_stat = XCATALOG_FreeProgramHandle (hCatalog, hProgram);
                    stat = handle_stat;
                    continue;
            }

        // get the event program id - for debugging
        if (stat == X_OK)
            stat = XCATALOG_GetProgramId(hCatalog, hProgram, & prog_id);

        if (stat == X_OK)
            stat = RbGetProgramExtStartTime (hCatalog, hProgram, &start_ext_time);
        if (stat == X_OK)
            stat = RbGetProgramExtEndTime (hCatalog, hProgram, &end_ext_time);
        if (stat == X_OK)
            stat = XSETUP_GetStartAutoRecordGuardTime (&is_auto_guard_time);

        // Get the event properties
        isSaveRequested = isRecording = isPlaying = XFALSE; // Initialize XBOOL's

        if (stat == X_OK)
            stat = CATALOG_IsSavedOrSaveingItemFromRB (hCatalog, hProgram, & isSaveRequested) ;
        if (stat == X_OK)
            isRecording = EVENT_IsRecording(hCatalog, hProgram) ;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        if(isRecording==XTRUE)
        {
                stat = XCATALOG_GetPropNumber (
                                hCatalog,
                                hProgram,
                                E_XCATALOG_PROP_RECORD_STATE,
                                (XULONG *) & record_state );

                XDEBUG_LOW_REPORT_2 (0u,"stat:%d record_state:%d", stat, record_state);


                isRecording = ((stat==X_OK)&&(record_state==E_RECORD_STATE_BODY));/* only event body state recording is considered as recording */
        }
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

        if (stat == X_OK)
            isPlaying = EVENT_InPlayingState ( hCatalog, hProgram );

        ASSERT_STAT

        // get the event end time relative to RB start
        if (isRecording){       // make sure end_time is zero if event is still recording
            end_time = 0;
            end_eit_time = 0;
        }
        else if (stat == X_OK){
            // currently because of DB limitations the end time is stored in E_XCATALOG_PROP_RECORD_TIME
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_RB_END_TIME_EVENT, (XULONG *)& end_time);
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *)& end_eit_time);
        }

        if (stat == X_OK)
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *)& start_eit_time);
        if (stat == X_OK)
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_DURATION, (XULONG *)& duration);
        if (stat == X_OK)
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)& start_skevt_time);
        if (stat == X_OK)
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG *)& end_skevt_time);
        if (stat==X_OK)
            stat = XCATALOG_GetPropNumber (hCatalog, hProgram, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG *) & record_start_pos);

        /* Need to find min and max possible cut & splite positions */
        if ( !RB_IS_DURATION_VALID(start_skevt_time) || !RB_IS_DURATION_VALID(start_eit_time) ){
            if (RB_IS_DURATION_VALID(start_skevt_time))
                start_eit_time = start_skevt_time;
            else if (RB_IS_DURATION_VALID(start_eit_time))
                start_skevt_time = start_eit_time;
            else
                start_skevt_time = start_eit_time = record_start_pos;
        }

        if (stat == X_OK && (start_skevt_time - start_ext_time) > 0){
            if ((stat == X_OK)  && (is_auto_guard_time == XTRUE)){
            start_min_time = min((start_skevt_time - start_ext_time),(start_eit_time));
            }
            else if ((stat == X_OK)  && (is_auto_guard_time == XFALSE)){
                start_min_time = start_skevt_time - start_ext_time;
            }
        }
        else{
            start_min_time = 0;
        }

        if (stat==X_OK && !RB_IS_DURATION_VALID(end_skevt_time) )
            end_skevt_time = start_skevt_time + duration;

        if (stat == X_OK && RB_IS_DURATION_VALID(end_eit_time)){
            if ((stat == X_OK)  && (is_auto_guard_time == XTRUE)){
            end_max_time = max((end_skevt_time + end_ext_time),end_eit_time);
            }
            else if ((stat == X_OK)  && (is_auto_guard_time == XFALSE)){
                end_max_time = end_skevt_time + end_ext_time;
            }
        }
        else if (stat == X_OK){
            end_max_time = end_skevt_time + end_ext_time;
        }

        /* find current play connection position and speed */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        if ( isPlaying ) {
            if (stat == X_OK)
                stat=Play_FindByProgram(prog_id,PLAY_HANDLE_ILLEGAL,&playHandle);
            if (stat == X_OK)
                stat=Play_GetPosition(playHandle,& current_play_point);
            if (stat == X_OK)
                stat=Play_GetSpeed(playHandle,& current_play_speed);
        }
#else
        if ( isPlaying ) {
            if (stat == X_OK)
                stat=PPlay_FindByProgram(prog_id,PPLAY_HANDLE_ILLEGAL,&playHandle);
            if (stat == X_OK)
                stat=PPlay_GetPosition(playHandle,& current_play_point);
            if (stat == X_OK)
                stat=PPlay_GetSpeed(playHandle,& current_play_speed);
        }
#endif

/*CQ464180*/
#ifdef PSC_DEBUG_ON
        // get event name for debug
        if (stat == X_OK)
            stat=XCATALOG_GetPropString (hCatalog, hProgram, E_XCATALOG_PROP_EVENT_NAME, name);
#endif
        if (stat != X_OK) {
            handle_stat = XCATALOG_FreeProgramHandle (hCatalog, hProgram);
            continue;
        }

#ifdef PSC_DEBUG_ON
        XDEBUG_HIGH_REPORT_9(0u,"RB - event= %d, prog_id= %d, name= %s, is_auto_guard_time = %d,end_time=%d, \n end_eit_time=%d, isSaveReq= %d, isPlaying= %d, isRecording= %d\n",
                  i, prog_id, name, is_auto_guard_time,end_time, end_eit_time, isSaveRequested, isPlaying, isRecording);
#endif

        ASSERT_STAT

        // calculate the cut position for this event

        if ( isPlaying )
        {       //  event is playing

            if (current_play_speed >= 0) {      // playing forward or paused

                // if we are playing we are required to keep at least RB size
                new_cut_point = current_play_point - RBminSize;  // cut to RB size before play point


                // if event save is requested we should never cut  after event start - guard time
                if ( isSaveRequested ) {        // event save is requested
                    if ( new_cut_point > start_min_time )
                        new_cut_point = start_min_time; // cut before event start - GT
                }
            }
            else {      // we are rewinding

                new_cut_point = 0;      // no new cut point for this event
                // should we cancel the previously found cut point to prevent all cutting ?
            }
        }
        else if ( isSaveRequested )
        {       // event save is requested and not playing

            if ( isRecording ) {        // event is recording - end time not available
                new_cut_point   = start_min_time;  // cut before event start
            }
            else {      // event is not recording - end_time available

                // check if the recording point is past the cut&save point for this event - i.e. in can be cut & saved
                if ( current_rec_point < (end_max_time + RBminSize) ) {
                    new_cut_point   = start_min_time;  // cut before event start
                    XDEBUG_HIGH_REPORT_3(0u,"RB - event= %d, prog_id= %d, new_cut_point=start_min_time=%d\n",i, prog_id, new_cut_point);
                }
                else {      // the recording point is past the chop&save point
                    new_cut_point = end_max_time; // cut after the event end

                    XDEBUG_HIGH_REPORT_3(0u,"RB - event= %d, prog_id= %d, new_cut_point=end_max_time=%d\n",i, prog_id, new_cut_point);

                    // remember the cut&saved event start and end points, in case we later try to set the cut point inside this event
                    if (num_ranges < RB_MAX_EVENTS) {
                        no_cut_range[num_ranges][0] = start_min_time;
                        no_cut_range[num_ranges][1] = end_max_time;
                        if ( no_cut_range[num_ranges][0] < 0 ) // truncate to 0
                            no_cut_range[num_ranges][0] = 0;
                        if ( no_cut_range[num_ranges][1] < 0 ) // truncate to 0
                            no_cut_range[num_ranges][1] = 0;
#ifdef PSC_DEBUG_ON
                        XDEBUG_HIGH_REPORT_6(0u,"RB - event= %d, prog_id= %d, name= %s, cutting after event - no cut range[%d]= %d %d\n",
                            i, prog_id, name, num_ranges, no_cut_range[num_ranges][0], no_cut_range[num_ranges][1]);
#endif
                        num_ranges ++;
                    }
                    else { // allocated array is not enough
                        XDEBUG_ERROR_1(0u,"- !!!!! ERROR - RB_MAX_EVENTS= %d exeeded\n",
                            RB_MAX_EVENTS);
                    }
                }
            }
        }
        else
        {       // event not playing and save not requested
            new_cut_point = current_rec_point - RBminSize;      // cut to normal RB size
        }

        ASSERT_STAT

        // if the new cut point is inside a "no cut range" - set it to the start of this range
        for (j = 0; j < num_ranges; j++)
        {
            if (new_cut_point > no_cut_range[j][0] && new_cut_point < no_cut_range[j][1])
            {
                if (no_cut_range[j][1] < RB_ALLOWED_TOLERANCE)
                    end_tolerance = 0;
                else
                    end_tolerance = RB_ALLOWED_TOLERANCE;

                if (new_cut_point > (no_cut_range[j][0] + RB_ALLOWED_TOLERANCE)
                    && new_cut_point < (no_cut_range[j][1] - end_tolerance))
                {
#ifdef PSC_DEBUG_ON
                    XDEBUG_HIGH_REPORT_6(0u,"RB -  event= %d, prog_id= %d, name= %s, new_cut_point= %d inside no cut range[%d]= %d %d\n",
                                            i, prog_id, name, new_cut_point, no_cut_range[j][0], no_cut_range[j][1]);
#endif
                    new_cut_point = no_cut_range[j][0];
                }
            }

            if (new_cut_point > (no_cut_range[j][0] + RB_ALLOWED_TOLERANCE)
                && new_cut_point < (no_cut_range[j][1] - max(0, no_cut_range[j][1]-RB_ALLOWED_TOLERANCE)))
            {
#ifdef PSC_DEBUG_ON
                XDEBUG_HIGH_REPORT_6(0u,"RB -  event= %d, prog_id= %d, name= %s, new_cut_point= %d inside no cut range[%d]= %d %d\n",
                                        i, prog_id, name, new_cut_point, no_cut_range[j][0], no_cut_range[j][1]);
#endif
                new_cut_point = no_cut_range[j][0];
            }
        }

        if (new_cut_point < 0) // truncate to 0
            new_cut_point = 0;


        // calculate split position for this event
        // removed XTV_FEATURE_RB_SPLIT_NO_RESTRICTION - ULive02378993
        // CQ2369873 : RB Split logic is changed w.r.t event scheduled end time neglecting GT or RB depth restriction.
        /* CQ2369873 : START */
        if ( isPlaying )
        {       // event is playing
            if ( isRecording )
            {       // event is recording - end_time not available
                new_split_point = 0;        // can't calculate the new split point after event end_time
                split_point = 0;        // cancel the previous split point if we had one
            }
            else
            {       // event not recording
                new_split_point = end_skevt_time;   // split after event scheduled end time
                IsSplitPositionIsEndOfLPEvent = XTRUE; //Ignoring current event and including next
                                                       // event also in RBS0
            }
        }
        else
        {
            // event not playing and save is requested
            // we can not split in the middle of a saved event - otherwise parts of it may be thrown away in the split
            // so if there is a previous split point we have to advance it only if LP/PB of previous event is over
            // else split point is updated.
            if ( isRecording )
            {
                if(IsSplitPositionIsEndOfLPEvent==XTRUE)
                {
                    split_point = 0; // cancel the previous split point if we had one
                    new_split_point = 0;// can't calculate the new split point after event end_time
                }
            }
            else if (split_point > 0)
            {
                // we have a previous split point
                new_split_point =  end_skevt_time;
                IsSplitPositionIsEndOfLPEvent = XFALSE;

            }
        }
        /* CQ2369873 : END */

        XDEBUG_HIGH_REPORT_6(0u,"RB - event= %d, prog_id= %d, new cutPt= %d, cutPt= %d, new split_pt= %d, split_pt= %d\n",
                 i, prog_id, new_cut_point, cut_point, new_split_point, split_point);


        // check if we update the cut and split points - cut position moves backward in time, split position moves forward in time
        if (new_cut_point < cut_point)
            cut_point = new_cut_point ;
        if (new_split_point > split_point)
            split_point = new_split_point ;

    } // "for" loop end

    XDEBUG_HIGH_REPORT_5(0u,"RB - AFTER testing all RB events: recPt= %d, prev cutPt= %d, new cutPt= %d, diff= %d sec, new split_pt= %d\n",
              current_rec_point, last_cut_point, cut_point, (cut_point - last_cut_point)/MILI_PER_SEC, split_point);

    // make sure the cut position is advancing at least N seconds
    if (stat == X_OK)
        if ( (cut_point <= last_cut_point) ||
             ( (last_cut_point > 0) && (cut_point <= (last_cut_point + 5*MILI_PER_SEC) ) ) )
            cut_point = 0;

    if (cut_point < 0) // truncate to 0
        cut_point = 0;
    if (split_point < 0) // truncate to 0
        split_point = 0;

    *pCutPosition = cut_point;
    *pSplitPosition = split_point;

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(hCatalog);
    if (stat==X_OK)
        stat=cat_lock_stat;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    if (stat != PLAY_ERR_NOT_FOUND &&  stat != PLAY_ERR_NOT_RUNNING){
        ASSERT_STAT
    }
#else
    if (stat != PPLAY_ERR_NOT_FOUND &&  stat != PPLAY_ERR_NOT_RUNNING){
        ASSERT_STAT
    }
#endif

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RB_SaveEvents ( _in_ RB_HANDLE      rbHandle,
                                _in_ XSTRING        rbFileName,
                                _in_ XCONNECTION    xconn,
                                _in_ XDURATION      cut_position,
                                _in_ XBOOL          rbStopping,
                                _in_ XBOOL          busyStopRB,
                                _in_ XBOOL          forceCutAndSave){

    XDEBUG_DEFINE_FUNC("RB_SaveEvents")
#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
    static  RBIntervalElement   array[RB_MAX_INTERVALS];                /* Array of intervals */
#endif


    XSTATUS                     stat = X_OK;                            /* Status */
    XSTATUS                     cat_lock_stat=X_ERROR;
    int                         indexOnInterval = 0;                    /* Index of the current interval */
    int                         indexOnEvent = 0;                       /* Index of the current event */
    XPROGRAM_ID                 currentProgId = XPROGRAM_ID_ILLEGAL;    /* The higher priority progId in the current interval */
    RECORD_STATE                currentProgFirstStat = E_RECORD_STATE_UNDEF;
    XPROGRAM_ID                 previousProgId = XPROGRAM_ID_ILLEGAL;   /* The higher priority progId in the previous interval */
    RECORD_STATE                previousProgFirstStat = E_RECORD_STATE_UNDEF;
    XPROGRAM_ID                 processingProgId = XPROGRAM_ID_ILLEGAL; /* The processing progId */
    RECORD_STATE                processingProgStat = E_RECORD_STATE_UNDEF;
    XULONG                      catalog_size = 0;                       /* Size of the catalog */
    XDURATION                   real_cut_position = 0;                  /* Real cut offset */
    XDURATION                   fileDuration = 0;                       /* The duration of the RB file */
    XBOOL                       isInSplit=XFALSE;                       /* If the split occured */
    PANEL_XCON_TYPE             xconn_type=PANEL_XCON_TYPE_UNDEFINED;   /* Type of the xconn of this RB file */
    XCATHANDLE                  cat_handle;                             /* Catalog Handle */
    XULONG                      rb_file_size = 0;                       /* Size of the RB File */
    XDURATION                   lastCutOffset = 0;                      /* Last Cut Position */
    XBOOL                       startTheLastProcess = XFALSE;           /* If the last process is needed  */
    XUCHAR                      full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR                      drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
#ifdef XTVSER_FEATURE_XADS
    DSM_FileName                dsm_filename;
#endif

  XDURATION                     prev_cut_offset = 0; /*to be passed to RbUpdateItemsRealDuration function called at end of this function ULive00881073*/
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
    static  RBIntervalElement   *array=NULL;
    array = (RBIntervalElement *) xcalloc(sizeof(RBIntervalElement),RB_MAX_INTERVALS);
#endif
    XDEBUG_HIGH_REPORT_6(0u,"Start rb_handle=%d, File=%s, xcon=%d, cutOffset=%d, rbStopping=%d, busyStopRB=%d \n",
                    rbHandle, rbFileName, xconn, cut_position, rbStopping, busyStopRB);
    UNUSED_ARG(busyStopRB)

    if (stat == X_OK)
        stat = RB_GetRBCatalog(rbHandle, &cat_handle);

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat == X_OK)
    stat = RB_GetRbDriveLetter(rbHandle, drive_letter);
  if (stat == X_OK)
      stat = RB_ADDRbDriveLetterToFileName(drive_letter, rbFileName, full_file_name);
    if (stat == X_OK)
        stat = PANEL_GetFileDuration(full_file_name, &fileDuration);

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &catalog_size);

    if (stat == X_OK)
        stat = RbGetIsInSplit(rbHandle,&isInSplit);

    /* Get the last cut position in this file */
    /* If it's the rbfile before the split must use RbGetLastSplitCutPosition */
    /* If it's the rbfile after the split must use RbGetLastCutPosition */
    if ((stat == X_OK) && (xconn != XCONNECTION_INVALID)) {
        stat = RbGetXconType(xconn,&xconn_type);
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
		if ((isInSplit) && (xconn_type==PANEL_XCON_TYPE_PLAY)) 
#else
		if ((isInSplit) && (xconn_type==PANEL_XCON_TYPE_UPLAY)) 
#endif
		{
            stat = RbGetLastSplitCutPosition(rbHandle, &lastCutOffset);
        } 
		else 
		{
            stat = RbGetLastCutPosition(rbHandle, &lastCutOffset);
        }
    }

    /* Check if cut_position allowed */
    if ((stat == X_OK) &&   ((cut_position < 0) ||
                            /*((cut_position <= lastCutOffset) && (cut_position != 0)) ||*/ /* it's possible : see bug 79099 */
                            (cut_position > fileDuration))) {
        XDEBUG_ASSERT_ZERO("cut_position not allowed");
        stat = X_ERROR;
    }

    /* Trick for the case scanWholeRbFile */
    if ((stat == X_OK) && (cut_position == 0))
        cut_position = XDURATION_MAX;

    /* Build the array */
    if (stat == X_OK)
        stat = RbBuildArray (cat_handle, rbFileName, fileDuration, array);

    /* Init */
    if (stat == X_OK)
        stat = RbGetHigherEventInInterval(array[0], &currentProgId, &indexOnEvent);



    if (stat == X_OK)
        if ((array[1].startIntervalOffset > cut_position)
            && (RB_IS_SAME_OFFSET(array[1].startIntervalOffset, cut_position) == XFALSE)) {
            /* Case : cut_position in the first interval, will not enter in the for !! */
            /*         must process this interval in the last process */
            processingProgId = currentProgId;

            processingProgStat = currentProgFirstStat;
            startTheLastProcess = XTRUE;
        }

    for (indexOnInterval = 1; (indexOnInterval < RbNumIntervalsInArray) && (startTheLastProcess == XFALSE) ; indexOnInterval++) {
        /* Init of the current and previous Prog Id */
        previousProgId = currentProgId;
        previousProgFirstStat = currentProgFirstStat;

        if (stat == X_OK)
            stat = RbGetHigherEventInInterval(array[indexOnInterval], &currentProgId, &indexOnEvent);

        if ((indexOnInterval+1) >= RB_MAX_INTERVALS) {
            stat = X_ERROR;
            if (cat_lock_stat==X_OK)
                cat_lock_stat=XCATALOG_Unlock(cat_handle);
            XDEBUG_ASSERT_ZERO("There are more than RB_MAX_INTERVALS in the array !!");
            return RB_STAT(stat);
        }

        if ((array[indexOnInterval+1].startIntervalOffset > cut_position)
            && (RB_IS_SAME_OFFSET(array[indexOnInterval+1].startIntervalOffset, cut_position) == XFALSE)) {
            /* Cut Position in this interval */

            XDEBUG_HIGH_REPORT_1(0u,"Algorithm -1- : interval %u\n", indexOnInterval);

            if (RB_IS_SAME_OFFSET(array[indexOnInterval].startIntervalOffset, cut_position) == XTRUE) {
                /* Cut Position is the start Offset of this interval */

                XDEBUG_HIGH_REPORT_1(0u,"Algorithm -2- : interval %u\n", indexOnInterval);

                /* Finish here and jump to the last process with progId = previous */
                processingProgId = previousProgId;
                processingProgStat = previousProgFirstStat;
                startTheLastProcess = XTRUE;
                break;

            } else {
                /* Cut Position in this interval different from the start Offset */

                if (currentProgId != previousProgId) {

                    if(stat==X_OK)
                        currentProgFirstStat = array[indexOnInterval].event[indexOnEvent].state;
                    /* The prog id of this interval is not the same as the previous interval */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -4- : interval %u\n", indexOnInterval);

                    if (RB_IS_PROG_ID_VALID(previousProgId) == XTRUE) {
                        /* The prog id of the previous interval is valid (different from ILLEGAL)-> Cut and Save til startoffset */

                        XDEBUG_HIGH_REPORT_1(0u,"Algorithm -6- : interval %u\n", indexOnInterval);

                        if (stat == X_OK)
                            RbUpdateStartingPoint (cat_handle, previousProgId, previousProgFirstStat );

                        if (stat == X_OK)
                            stat = RbCutAndSaveEvent (cat_handle, previousProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                    array[indexOnInterval].startIntervalOffset, &real_cut_position, XFALSE);

                        if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                            lastCutOffset = real_cut_position;

                    } else {
                        /* The prog id of the previous interval is ILLEGAL -> CUT til startoffset */

                        XDEBUG_HIGH_REPORT_1(0u,"Algorithm -5- : interval %u\n", indexOnInterval);
                        if (stat == X_OK)
                            stat = PANEL_CutFile (full_file_name, XPOSITION_OFFSET_START,
                                                array[indexOnInterval].startIntervalOffset, &real_cut_position);
#ifdef XTVSER_FEATURE_XADS
                    if (stat == X_OK) {
                        strncpy ((char *)dsm_filename.file_name, (char *)full_file_name, PSC_MAX_FILE_NAME);

                        stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_CUT,
                                                        (DSM_Connection_Id)(xconn),
                                                        &dsm_filename,
                                                        &dsm_filename,
                                                        (unsigned long)(real_cut_position),
                                                        (unsigned long)(XDURATION_NULL));

                        XDEBUG_HIGH_REPORT_3(0u,"DSM_NotifyRBFileModify called for RB CUT DSM_EVENT_TYPE_RB_FILE_CUT xconn:%d, cut:%d, divide:%d ",
                                        xconn, real_cut_position, XDURATION_NULL);
                    }

#endif

                        MIL_LOG_3(
                            stat,
                            RB_CUT__REC_FILENAME_s_OFFSET_TYPE_d_DURATION_d,
                            rbFileName, XPOSITION_OFFSET_START, real_cut_position);

                        PANEL_GetFileSize ((XUCHAR *)full_file_name, &rb_file_size);

                        XDEBUG_HIGH_REPORT_4(0u,"AFTER Cut of RB file %s , was cut at %d, RBFileSize = %u Kb, stat= %u\n",
                                    rbFileName, real_cut_position, rb_file_size, stat);

                        if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                            lastCutOffset = real_cut_position;

                        stat = X_OK; /* Ignore Cut file errors */
                    }
                } else {

                    /* The prog id of this interval is the same as the previous interval */
                    /* -> can Cut or Cut and Save With the last interval */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -3- : interval %u\n", indexOnInterval);
                }

                /* Finish here and jump to the last process with progId = current */
                processingProgId = currentProgId;

                processingProgStat = currentProgFirstStat;
                startTheLastProcess = XTRUE;
                break;

            } /* end of else (array[indexOnInterval+1].startIntervalOffset == cut_position) */

        } else { /* else of (array[indexOnInterval+1].startIntervalOffset > cut_position) */

            XDEBUG_HIGH_REPORT_1(0u,"Algorithm -7- : interval %u\n", indexOnInterval);

            if (currentProgId != previousProgId) {
                /* The prog id of this interval is not the same as the previous interval */

                if(stat==X_OK)
                    currentProgFirstStat = array[indexOnInterval].event[indexOnEvent].state;

                XDEBUG_HIGH_REPORT_1(0u,"Algorithm -8- : interval %u\n", indexOnInterval);

                if (RB_IS_PROG_ID_VALID(previousProgId) == XTRUE) {
                    /* The prog id of the previous interval is valid (different from ILLEGAL)-> Cut and Save til startoffset */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -10- : interval %u\n", indexOnInterval);

                    if (stat == X_OK)
                        RbUpdateStartingPoint (cat_handle, previousProgId, previousProgFirstStat );

                    if (stat == X_OK)
                        stat = RbCutAndSaveEvent (cat_handle, previousProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                array[indexOnInterval].startIntervalOffset, &real_cut_position, XFALSE);

                    if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                        lastCutOffset = real_cut_position;

                } else {
                    /* The prog id of the previous interval is ILLEGAL -> CUT til startoffset */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -9- : interval %u\n", indexOnInterval);

                    if (stat == X_OK)
                        stat = PANEL_CutFile (full_file_name, XPOSITION_OFFSET_START,
                                            array[indexOnInterval].startIntervalOffset, &real_cut_position);
#ifdef XTVSER_FEATURE_XADS
                    if (stat == X_OK) {
                        strncpy ((char *)dsm_filename.file_name, (char *)full_file_name, PSC_MAX_FILE_NAME);

                        stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_CUT,
                                                        (DSM_Connection_Id)(xconn),
                                                        &dsm_filename,
                                                        &dsm_filename,
                                                        (unsigned long)(real_cut_position),
                                                        (unsigned long)(XDURATION_NULL));

                        XDEBUG_HIGH_REPORT_3(0u,"DSM_NotifyRBFileModify called for RB CUT DSM_EVENT_TYPE_RB_FILE_CUT xconn:%d, cut:%d, divide:%d ",
                                        xconn, real_cut_position, XDURATION_NULL);
                    }
#endif

                    MIL_LOG_3(
                        stat,
                        RB_CUT__REC_FILENAME_s_OFFSET_TYPE_d_DURATION_d,
                        rbFileName, XPOSITION_OFFSET_START, real_cut_position);

                    PANEL_GetFileSize ((XUCHAR *)full_file_name, &rb_file_size);

                    XDEBUG_HIGH_REPORT_4(0u,"AFTER Cut of RB file %s , was cut at %d, RBFileSize = %u Kb, stat= %u\n",
                                rbFileName, real_cut_position, rb_file_size, stat);

                    if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                        lastCutOffset = real_cut_position;

                    stat = X_OK; /* Ignore Cut file errors */
                }
            } else {
                XDEBUG_HIGH_REPORT_1(0u,"Algorithm -11- : interval %u\n", indexOnInterval);
            }
        } /* end of else of (array[indexOnInterval+1].startIntervalOffset > cut_position) */
    } /* end of for */


    /* Case : |A|A|A|A| or |0|0|0|0, will not enter in any cut or cut&save */
    /*         will be then enter the last process */
    if ((indexOnInterval == RbNumIntervalsInArray) && (startTheLastProcess == XFALSE)) {
        startTheLastProcess = XTRUE;
        processingProgId = currentProgId;
        processingProgStat = currentProgFirstStat;
    }

    /* Last Process */
    if (startTheLastProcess == XTRUE) {
        /* Enter here to finish the cut&save process with a few cases */
        /* processingProgId can be the current prog Id if the cut_position is inside an interval */
        /* processingProgId can be the previous prog Id if the cut position is the startoffset of the interval */

        XDEBUG_HIGH_REPORT_1(0u,"Algorithm -12- : interval %u\n", indexOnInterval);

        if (rbStopping == XTRUE) {
            /* RB is stopping : can be rename or delete of the RB file */

            XDEBUG_HIGH_REPORT_1(0u,"Algorithm -13- : interval %u\n", indexOnInterval);

            if (cut_position >= fileDuration) {
                /* Process of the whole file : rename or delete */

                XDEBUG_HIGH_REPORT_1(0u,"Algorithm -20- : interval %u\n", indexOnInterval);

                if (RB_IS_PROG_ID_VALID(processingProgId) == XTRUE) {
                    /* The prog id is valid (different from ILLEGAL)-> Rename (RbCutAndSaveEvent with XTRUE last parameter */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -28- : interval %u\n", indexOnInterval);

                    if (stat == X_OK)
                        RbUpdateStartingPoint (cat_handle, processingProgId, processingProgStat );

                    if (stat == X_OK) {
                        stat = RbCutAndSaveEvent (cat_handle, processingProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                cut_position, &real_cut_position, XTRUE);
                    }

                    /* real_cut_position is the duration of the file renamed, don't use it here, but need value != 0 to enter
                    in the last if of the function */

                } else {
                    /* The prog id is ILLEGAL -> Delete the RB file */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -27- : interval %u\n", indexOnInterval);

                    if (stat == X_OK)
                        stat = PANEL_DeleteFile ((XCHAR *)full_file_name);

                    stat = X_OK; /* Ignore Delete file errors */
                }

            } else { /* else of if (cut_position >= fileDuration) */

                XDEBUG_HIGH_REPORT_1(0u,"Algorithm -21- : interval %u\n", indexOnInterval);

                if (RB_IS_PROG_ID_VALID(processingProgId) == XTRUE) {
                    /* The prog id is valid (different from ILLEGAL)-> Cut And Save if it's not of the middle of this event */
                    /* Else, if the cut position is in the middle of an event, ASSERT, the cut_position given in parameter */
                    /* cannot be in the middle of an event if rb_stopping */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -23- : interval %u\n", indexOnInterval);

                    if ((previousProgId == currentProgId) && (currentProgId != XPROGRAM_ID_ILLEGAL)) {
                        /* Case | A | A |  with A not illegal */
                        /*          ^              */
                        /*          | Cut position */
                        XDEBUG_HIGH_REPORT_1(0u,"WARNING Algorithm -24- : interval %u\n try to cut on the middle of an event  !! rbstopping !", indexOnInterval);
                        /*stat = X_ERROR; */
                        /*XDEBUG_ASSERT(stat == X_OK); */

                        if (allow_cut_on_algo_24_25 == XTRUE) {


                            if (stat == X_OK)
                                RbUpdateStartingPoint (cat_handle, processingProgId, processingProgStat );

                            stat = RbCutAndSaveEvent (cat_handle, processingProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                cut_position, &real_cut_position, XFALSE);

                            if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                                lastCutOffset = real_cut_position;

                            allow_cut_on_algo_24_25 = XFALSE;
                        }

                    } else if ((currentProgId != XPROGRAM_ID_ILLEGAL)
                            && (RB_IS_SAME_OFFSET(cut_position, array[indexOnInterval].startIntervalOffset) == XFALSE)) {
                        /* Case | A | B |  with B not illegal (A can be illegal) */
                        /*            ^              */
                        /*            | Cut position */
                        XDEBUG_HIGH_REPORT_1(0u,"WARNING Algorithm -25- : interval %u\n try to cut on the middle of an event  !! rbstopping !", indexOnInterval);

                        if (allow_cut_on_algo_24_25 == XTRUE) {
                            if (stat == X_OK)
                                RbUpdateStartingPoint (cat_handle, processingProgId, processingProgStat );
                            stat = RbCutAndSaveEvent (cat_handle, processingProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                cut_position, &real_cut_position, XFALSE);

                            if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                                lastCutOffset = real_cut_position;

                            allow_cut_on_algo_24_25 = XFALSE;
                        }


                    } else {

                        XDEBUG_HIGH_REPORT_1(0u,"Algorithm -26- : interval %u\n", indexOnInterval);


                        if (stat == X_OK)
                            RbUpdateStartingPoint (cat_handle, processingProgId, processingProgStat );

                        stat = RbCutAndSaveEvent (cat_handle, processingProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                cut_position, &real_cut_position, XFALSE);

                        if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                            lastCutOffset = real_cut_position;
                    }

                } else {

                    /* Cases | A | 0 |     | A | 0 |         with A illegal or not            */
                    /*             ^           ^                                              */
                    /*             |           |                                              */

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -22- : interval %u\n", indexOnInterval);

                    if (stat == X_OK)
                        stat = PANEL_CutFile (full_file_name, XPOSITION_OFFSET_START,
                                  cut_position, &real_cut_position);
#ifdef XTVSER_FEATURE_XADS
                    if (stat == X_OK) {
                        strncpy ((char *)dsm_filename.file_name, (char *)full_file_name, PSC_MAX_FILE_NAME);

                        stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_CUT,
                                                        (DSM_Connection_Id)(xconn),
                                                        &dsm_filename,
                                                        &dsm_filename,
                                                        (unsigned long)(real_cut_position),
                                                        (unsigned long)(XDURATION_NULL));

                        XDEBUG_HIGH_REPORT_3(0u,"DSM_NotifyRBFileModify called for RB CUT DSM_EVENT_TYPE_RB_FILE_CUT xconn:%d, cut:%d, divide:%d ",
                                        xconn, real_cut_position, XDURATION_NULL);


                    }

#endif


                    MIL_LOG_3(
                        stat,
                        RB_CUT__REC_FILENAME_s_OFFSET_TYPE_d_DURATION_d,
                        rbFileName, XPOSITION_OFFSET_START, real_cut_position);

                    PANEL_GetFileSize ((XUCHAR *)full_file_name, &rb_file_size);
                    XDEBUG_HIGH_REPORT_4(0u,"AFTER Cut of RB file %s , was cut at %d, RBFileSize = %u Kb, stat= %u\n",
                            rbFileName, real_cut_position, rb_file_size, stat);

                    if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                        lastCutOffset = real_cut_position;

                    stat = X_OK; /* Ignore Cut file errors */
                }

            }  /* end of else of if (cut_position >= fileDuration) */

        } else { /* else of if (rb_stopping == XTRUE) */

            XDEBUG_HIGH_REPORT_1(0u,"Algorithm -14- : interval %u\n", indexOnInterval);

            if (RB_IS_PROG_ID_VALID(processingProgId) == XTRUE) {
                /* The prog id is valid (different from ILLEGAL)-> Cut And Save if it's not of the middle of this event */
                /* Else, if the cut position is in the middle of an event, don't cut and ignore */

                XDEBUG_HIGH_REPORT_1(0u,"Algorithm -16- : interval %u\n", indexOnInterval);

                if ((previousProgId == currentProgId) && (currentProgId != XPROGRAM_ID_ILLEGAL)) {
                    /* Case | A | A |  with A not illegal */
                    /*          ^              */
                    /*          | Cut position */
                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -17- : interval %u\n TRY TO CUT IN THE MIDDLE OF AN EVENT !! ", indexOnInterval);

                    if (forceCutAndSave == XTRUE) {
                        if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE)){

                            if (stat == X_OK)
                                RbUpdateStartingPoint (cat_handle, processingProgId, processingProgStat );

                            stat = RbCutAndSaveEvent(cat_handle, processingProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                    cut_position, &real_cut_position, XFALSE);
                        }

                        if (stat == X_OK)
                            lastCutOffset = real_cut_position;

                        XDEBUG_HIGH_REPORT_1(0u,"Algorithm -17- : did cut and save to fix CQ 88277 !! ", indexOnInterval);
                    }

                } else if ((currentProgId != XPROGRAM_ID_ILLEGAL)
                        && (RB_IS_SAME_OFFSET(cut_position, array[indexOnInterval].startIntervalOffset) == XFALSE)) {
                    /* Case | A | B |  with B not illegal (A can be illegal) */
                    /*            ^              */
                    /*            | Cut position */
                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -18- : interval %u\n TRY TO CUT IN THE MIDDLE OF AN EVENT !! ", indexOnInterval);

                    if (forceCutAndSave == XTRUE) {
                        if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE)){
                            if (stat == X_OK)
                                RbUpdateStartingPoint (cat_handle, processingProgId, processingProgStat );
                            stat = RbCutAndSaveEvent(cat_handle, processingProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                    cut_position, &real_cut_position, XFALSE);
                        }

                        if (stat == X_OK)
                            lastCutOffset = real_cut_position;

                        XDEBUG_HIGH_REPORT_1(0u,"Algorithm -18- : did cut and save to fix CQ 88277 !! ", indexOnInterval);
                    }


                } else {

                    XDEBUG_HIGH_REPORT_1(0u,"Algorithm -19- : interval %u\n TRY TO CUT IN THE MIDDLE OF AN EVENT !! ", indexOnInterval);

                    if (stat == X_OK){


                        RbUpdateStartingPoint (cat_handle, processingProgId, processingProgStat );
                        stat = RbCutAndSaveEvent(cat_handle, processingProgId, rbHandle, xconn, rbFileName, lastCutOffset,
                                                cut_position, &real_cut_position, XFALSE);
                    }

                    if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                        lastCutOffset = real_cut_position;
                }

            } else {

                XDEBUG_HIGH_REPORT_1(0u,"Algorithm -15- : interval %u\n", indexOnInterval);

                /* Cases | A | 0 |     | A | 0 |         with A illegal or not            */
                /*             ^           ^                                              */
                /*             |           |                                              */
                if (stat == X_OK) {
                    if (RB_IS_DURATION_VALID(cut_position) == XTRUE) {
                        stat = PANEL_CutFile(full_file_name, XPOSITION_OFFSET_START, cut_position, &real_cut_position);
                        stat = X_OK; /* Ignore Delete file errors */
#ifdef XTVSER_FEATURE_XADS
                    if (stat == X_OK) {
                        strncpy ((char *)dsm_filename.file_name, (char *)full_file_name, PSC_MAX_FILE_NAME);

                        stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_CUT,
                                                        (DSM_Connection_Id)(xconn),
                                                        &dsm_filename,
                                                        &dsm_filename,
                                                        (unsigned long)(real_cut_position),
                                                        (unsigned long)(XDURATION_NULL));

                        XDEBUG_HIGH_REPORT_3(0u,"DSM_NotifyRBFileModify called for RB CUT DSM_EVENT_TYPE_RB_FILE_CUT xconn:%d, cut:%d, divide:%d ",
                                        xconn, real_cut_position, XDURATION_NULL);

                    }
#endif

                        MIL_LOG_3(
                            stat,
                            RB_CUT__REC_FILENAME_s_OFFSET_TYPE_d_DURATION_d,
                            rbFileName, XPOSITION_OFFSET_START, real_cut_position);

                    } else {
                        /* If the cut_position is MAX, delete the file */
                        /* May NOT occurs, because Whole file (cut_position set to MAX) occurs only with rb_stopping = XTRUE) */
                        stat = PANEL_DeleteFile ((XCHAR *)full_file_name);
                        stat = X_OK; /* Ignore Delete file errors */
                    }
                }

                PANEL_GetFileSize ((XUCHAR *)full_file_name, &rb_file_size);
                XDEBUG_HIGH_REPORT_4(0u,"AFTER Cut of RB file %s , was cut at %d, RBFileSize = %u Kb, stat= %u\n",
                            rbFileName, real_cut_position, rb_file_size, stat);

                if ((stat == X_OK) && (RB_IS_DURATION_VALID(real_cut_position) == XTRUE))
                    lastCutOffset = real_cut_position;

                stat = X_OK; /* Ignore Cut file errors */
            }

        } /* end of else of if (rb_stopping == XTRUE) */

    } /* end of if startTheLastProcess */

    XDEBUG_ASSERT(stat == X_OK);

    if ((stat == X_OK) && (real_cut_position > 0))
    {
        /* Set the last cut position in this file */
        /* If it's the rbfile before the split must use RbSetLastSplitCutPosition */
        /* If it's the rbfile after the split must use RbSetLastCutPosition */
        if ((stat == X_OK) && (xconn != XCONNECTION_INVALID)) {
            stat = RbGetXconType(xconn,&xconn_type);
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
			if ((isInSplit) && (xconn_type==PANEL_XCON_TYPE_PLAY)) 
#else
			if ((isInSplit) && (xconn_type==PANEL_XCON_TYPE_UPLAY)) 
#endif
			{
                stat = RbSetLastSplitCutPosition(rbHandle, lastCutOffset);
                prev_cut_offset = XDURATION_MAX;/*Set it to MAX ,since we dont want to update record start time rbfile before split ULive00881073*/
            } 
			else 
            {
                RbGetLastCutPosition(rbHandle,&prev_cut_offset);
                XDEBUG_LOW_REPORT_2(0u," prev_cut_offset %d  latest_cut_offset %d \n ",prev_cut_offset,lastCutOffset);
                stat = RbSetLastCutPosition(rbHandle, lastCutOffset);
            }
        }

        /* Clean up Catalog Entries for Cut Events */
        if (stat == X_OK)
            stat = RbDeleteReviewBufferItems(rbHandle);

        /* Update the real duration of the events */
        if (stat == X_OK)
            stat = RbUpdateItemsRealDuration(rbHandle, xconn, lastCutOffset, real_cut_position ,prev_cut_offset,rbFileName );
    }


#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
    if( array  != NULL)
    {
        xfree(array);
        array= NULL;
    }
#endif


    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbBuildArray (_in_     XCATHANDLE           cat_handle,
                                _in_        XSTRING             rbFileName,
                                _in_        XDURATION           fileDuration,
                                _in_out_    RBIntervalElement   *pArray) {
/*!<
  \Description: Build the array of intervals for the cut and save process.
  \Parameters:
     \- XCATHANDLE : cat handle of the catalog used.
     \- XSTRING : RB FileName.
     \- XDURATION : File Duration.
     \- RBIntervalElement* : pointer to the array.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbBuildArray")

    XSTATUS                     stat = X_OK;                            /* Status */
    XSTATUS                     handle_stat = X_ERROR;                  /* Status for prog_handle */
    XSTATUS                     cat_lock_stat=X_ERROR;
    XULONG                      catalog_size = 0;                       /* size of the catalog */
    int                         pvr_index=0;                                /* pvr_index of the event in the catalog */
    XPROGRAM_ID                 progId = XPROGRAM_ID_ILLEGAL;           /* progID of the last event to be treated */
    XBOOL                       isPlaying = XFALSE;                     /* If the event is playing */
    XBOOL                       isRecording = XFALSE;                   /* If the event is recording */
    XBOOL                       isSameFile = XTRUE;                     /* If the event is in the same file as the RB */
    XPROGHANDLE                 prog_handle;                            /* Program Handle of the event */
    XUCHAR                      event_file_name[XFILE_NAME_MAX_LEN];    /* File name of the event */
    XBOOL                       doneChanges = XFALSE;                   /* If there were changes after the remove gaps process */

    /* Lock of the Catalog */
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* Get the number of events in this view */
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &catalog_size);

    /* Init of the Array of Intervals */
    if (stat == X_OK)
        stat = RbInitArray(pArray);

    /* Loop for each event to add in the array */
    for (pvr_index = 0; pvr_index < (int)catalog_size; pvr_index ++) {
        handle_stat = XCATALOG_GetItem(cat_handle, &prog_handle, pvr_index);
        stat = handle_stat;

        /* Check if it's a RB event */
        if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XFALSE) {
            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
            continue;
        }

        /* Init flags */
        isPlaying = XFALSE;
        isRecording = XFALSE;

        isPlaying = EVENT_InPlayingState(cat_handle, prog_handle);
        isRecording = EVENT_IsRecording(cat_handle, prog_handle);

        if (stat == X_OK)
            stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &progId);

        if (stat == X_OK)
            stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, event_file_name);

        /* Check id the event is in the same file as the RB */
        if (stat==X_OK && !(strncmp((char *)event_file_name,(char *)rbFileName,XFILE_NAME_MAX_LEN)) )
            isSameFile=XTRUE;
        else
            isSameFile=XFALSE;

        /* Insert an event in the array of intervals */
        /* NOTE: ENTER ALSO A RECORDING AND SAVED EVENT */
        if ((stat == X_OK) && (isSameFile == XTRUE))
            stat = RbInsertNewEntryInArray(cat_handle, prog_handle, fileDuration, pArray);

        if (stat == X_OK)
            stat = RbDisplayArray(pArray);

        if (handle_stat == X_OK)
               handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        if (handle_stat != X_OK && stat == X_OK)
            stat = handle_stat;

        /* If this event is playing or recording we will not treat the events after it*/
        /* Exit the loop. */
        if (((isPlaying == XTRUE) || (isRecording == XTRUE)) && (isSameFile == XTRUE))
            break;
    } /* end of for */

    /* Build the array */
    /* End of 1st Process */
    if (stat == X_OK)
        stat = RbAddRelevantEventsInEachIntervals(pArray);
    /*if (stat == X_OK)
        stat = RbDisplayArray(pArray);*/

    XDEBUG_ASSERT(stat == X_OK);

    /* 2nd Process */
    if (stat == X_OK)
        stat = RbFilterIntervalsInArray(cat_handle, pArray);
    /*if (stat == X_OK)
        stat = RbDisplayArray(pArray);*/

    XDEBUG_ASSERT(stat == X_OK);

    /* 3rd Process */
    if (stat == X_OK)
        stat = RbRemoveGapsInArray(cat_handle, pArray, &doneChanges);
    if (stat == X_OK)
        stat = RbDisplayArray(pArray);

    XDEBUG_ASSERT(stat == X_OK);

    /* If the 3rd process did nothing, no need to call the 4th */
    /* 4th Process */
    if ((stat == X_OK) && (doneChanges == XTRUE))
        stat = RbFillGapsInArray(pArray);
    if ((stat == X_OK) && (doneChanges == XTRUE))
        stat = RbDisplayArray(pArray);

    XDEBUG_ASSERT(stat == X_OK);

    /* Unlock the Catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCutAndSaveEvent ( _in_     XCATHANDLE     cat_handle,
                                    _in_     XPROGRAM_ID    progId,
                                    _in_     RB_HANDLE      rbHandle,
                                    _in_     XCONNECTION    xconn,
                                    _in_     XSTRING        rbFileName,
                                    _in_     XDURATION      lastCutOffset,
                                    _in_     XDURATION      cutOffset,
                                    _out_    XDURATION      *pRealCutOffset,
                                    _in_     XBOOL          rb_rename) {
/*!<
  \Description: To cut and save OR rename an event.
  \Parameters:
     \- XCATHANDLE : cat handle of the catalog
     \- XPROGRAM_ID : progId to process
     \- RB_HANDLE : current RB Handle
     \- XCONNECTION : Xconnection of the RB
     \- XSTRING : RB filename
     \- XDURATION : Cut and Save Offset
     \- XDURATION* : Real Cut and Save Offset
     \- XDURATION : Last Cut Position
     \- XBOOL : To indicate if cut and save OR rename (XTRUE = Rename)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC("RbCutAndSaveEvent")

    XSTATUS                     stat = X_OK;                            /* Status */
    XSTATUS                     handle_stat = X_ERROR;                  /* Status for prog_handle */
    XSTATUS                     cat_lock_stat=X_ERROR;
    XDURATION                   timeBaseOffset = 0;                     /* Base Offset if Reset of Metadata Time Base occured */
    XUCHAR                      event_file_name[XFILE_NAME_MAX_LEN];    /* File name of event */
    PSC_EVENT_DATA              event_data;                             /* Data to send for notification */
    XPROGHANDLE                 prog_handle;                            /* Prog Handle of the event */
    XPROGHANDLE                 check_prog_handle;                          /* Prog Handle to check in content resolution */
    XBOOL                       isPast = XFALSE;                        /* If the event is past */
#ifdef PSC_DEBUG_ON
    XULONG                      event_file_size = 0;                    /* Size of the file of the event */
    XULONG                      rb_file_size = 0;                       /* Size of the RB File */
#endif
    XPROGRAM_ID                 currentProgId = XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID                 programList[XPVR_MAX_PROGRAM_RECORDINGS];   /* list of events with same content */
    int                         indexSameContent = 0;                       /* pvr_index in the list of prog Id of same content */
    int                         numEvents = 0;                              /* number of events with same content */
    XCATHANDLE                  content_cat_handle = XCATHANDLE_ILLEGAL;    /* catalog handle for content resolution */
    XDURATION                   eventRealDuration = 0;                      /* the real duration of the event */
    XUCHAR              rb_full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR              event_full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR        drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="";
#ifdef XTVSER_FEATURE_XADS
    DSM_FileName                dsm_src_filename;
    DSM_FileName                dsm_dest_filename;
#endif

    /* Lock the catalog */
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_HIGH_REPORT_2(0u,"RB Handle: %d Start on event %d \n", rbHandle, progId);


    *pRealCutOffset = XDURATION_MAX;

    /* Get the prog handle for this event */
    if (stat == X_OK)
        handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, progId);

    stat = handle_stat;

    /* If this event is recording and saved, do NOT cut and save it and NOT rename it */
    /* and generate an assertion */
    if (EVENT_IsRecording(cat_handle, prog_handle) == XTRUE) {
        /*stat = X_ERROR;
        XDEBUG_ASSERT(stat == X_OK);*/
        /* the event is recordind => print warning and do NOTHING */
        if (cat_lock_stat==X_OK)
          cat_lock_stat=XCATALOG_Unlock(cat_handle);
        if (stat==X_OK)
            stat=cat_lock_stat;
        XDEBUG_HIGH_REPORT_0(0u,"WARNING: Trying to cut and save or rename a file while RECORDING !!!!\n");
        return RB_STAT(stat);
    }

  if (stat == X_OK)
    stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

  if (stat == X_OK)
    stat = RB_ADDRbDriveLetterToFileName(drive_letter, rbFileName, rb_full_file_name);

    /* Check if this event is past */
    if (stat == X_OK) {
        isPast = EVENT_IsPast (cat_handle, prog_handle);
    }

    /* Find a logical event_file_name */
    /* Past => "ProgId" : e.g. a special name in case of start of the RB on this event */
    /* Not Past => "R+ProgId" : e.g. as a regular record then is RB restart on it, it will save it with the name ProgId */
    if ((stat == X_OK) && (isPast == XTRUE)) {
        stat = CATALOG_ConvertProgramIdToFileName (progId, event_file_name);
    } else if ((stat == X_OK) && (isPast == XFALSE)) {
        stat = RB_GetGlobalNewFileName(cat_handle, prog_handle, rbFileName, event_file_name);
    }

    /* It May not be used ?? , but it's an additional protection to prevent bugs ?! */
    /* Case of Use of this part of code */
    /* Case : |----A---------------| */
    /*           ^      ^    ^       */
    /*           |      |    |       */
    /*       RBStart   LSP  cut      */
    /*      (name RA)                */
    /* A is the current event, so we must cut&save it as RA. */
    /* But the RB has started on it, so the rbfilename is already RA !!! */
    /* So save it as A !! */
    if ((stat == X_OK) && (strncmp((const char *)rbFileName, (const char *)event_file_name, XFILE_NAME_MAX_LEN) == 0)) {
        /* Trace if it occurs */
        XDEBUG_HIGH_REPORT_0(0u,"WARNING ! Event file name for a cut and save event is the same name as the rb file name !!");
        if (stat == X_OK)
            stat = CATALOG_ConvertProgramIdToFileName (progId, event_file_name);
        /* RBfilename = Event filename => Try to use RA for the event filename */
        if ((stat == X_OK) && (strncmp((const char *)rbFileName, (const char *)event_file_name, XFILE_NAME_MAX_LEN) == 0)) {
            stat = RB_GetGlobalNewFileName(cat_handle, prog_handle, rbFileName, event_file_name);
        }
    }

  if (stat == X_OK)
    stat = RB_ADDRbDriveLetterToFileName(drive_letter, event_file_name, event_full_file_name);

    /* Cut and Save this event */
    if ((stat == X_OK) && (rb_rename == XFALSE)) {

        if (stat == X_OK)
            stat = PANEL_CutAndSaveFile(rb_full_file_name,
                                  event_full_file_name, XPOSITION_OFFSET_START, cutOffset, pRealCutOffset);
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
            if(stat==X_OK)
            {
                stat = XPVR_CopyLicenseData(rb_full_file_name, event_full_file_name);
            }
#endif
#ifdef XTVSER_FEATURE_XADS
        if (stat == X_OK) {
            strncpy ((char *)dsm_src_filename.file_name, (char *)rb_full_file_name, PSC_MAX_FILE_NAME);
            strncpy ((char *)dsm_dest_filename.file_name, (char *)event_file_name, PSC_MAX_FILE_NAME);

            stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_CUT_AND_SAVE,
                                            (DSM_Connection_Id)(xconn),
                                            &dsm_src_filename,
                                            &dsm_dest_filename,
                                            (unsigned long)(lastCutOffset),
                                            (unsigned long)(*pRealCutOffset));

            XDEBUG_HIGH_REPORT_3(0u,"DSM_NotifyRBFileModify called for RB DSM_EVENT_TYPE_RB_FILE_CUT_AND_SAVE xconn:%d, cut:%d, divide:%d ",
                                xconn, lastCutOffset, *pRealCutOffset);

        }
#endif
        /* Notify the PSC after this cut and save */
        /* for CA purpose */
        if (stat == X_OK) {
            event_data.play_record_data.prog_id = progId;
            stat = XTV_Notify(E_PSC_EVENT_RB_SAVED, &event_data);
        } else { /* Delete file in case of CutAndSave failed */
                 /* and ignore stat */
            PANEL_DeleteFile((XCHAR *)event_full_file_name);
        }

#ifdef PSC_DEBUG_ON
        /* Traces */
        PANEL_GetFileSize ((XUCHAR *)event_full_file_name, &event_file_size);
        PANEL_GetFileSize ((XUCHAR *)rb_full_file_name, &rb_file_size);
        XDEBUG_HIGH_REPORT_6(0u,"AFTER Cut And Save of RB file %s to file %s, was cut at %d, RBFileSize = %u Kb, FileSize = %u Kb, stat= %u\n",
                            rbFileName, event_file_name, *pRealCutOffset, rb_file_size, event_file_size, stat);
#endif

        /* Cut & Save OK */
        if (stat == X_OK) {

            /* Set of the real duration property */
            if (stat == X_OK)
                stat = PANEL_GetFileDuration(event_full_file_name, &eventRealDuration);

            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, eventRealDuration, XTRUE);

        /* Cut & Save KO */
        } else {
            stat = X_OK;

            /* Set 0 as duration */
            if (stat == X_OK)
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, 0, XTRUE);
            XDEBUG_HIGH_REPORT_0(0u," Event real durationa dn last save pont are changed ");
            if (stat == X_OK)   /* Last save point is reset before checking for the properties */
                stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG) 0, XTRUE);
        }

        /* Update the file name */
        if (stat == X_OK)
            stat=CATALOG_SetPropStringInternal (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, event_file_name, XTRUE);

        /* Update the offsets of this event with the last cut offset of the RB */
        if (stat == X_OK)
            stat = RbSetEventPositionValues (xconn, cat_handle, prog_handle, lastCutOffset);

        /* Update the status and reason for this event */
        if (stat == X_OK)
            stat = RbSetEventStopRecordStatus (xconn, cat_handle, prog_handle, eventRealDuration);

        MIL_LOG_4(
            stat,
            RB_CUT_AND_SAVE__REC_FILENAME_s_SAVE_FILENAME_s_OFFSET_TYPE_d_DURATION_d,
            rbFileName,
            event_file_name,
            XPOSITION_OFFSET_START,
            eventRealDuration);

        stat = XCLIENT_NotifyEvent(E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED, progId, 0, XCLIENT_ILLEGAL_ID);

        XDEBUG_LOW_REPORT_2(0u,"Notify EVENT CUT AND SAVED: prog_id = %u, stat = %u\n", progId, stat);


    } else if ((stat == X_OK) && (rb_rename == XTRUE)) {
        /* Rename */

        if (stat == X_OK)
            stat = PANEL_RenameFile(rb_full_file_name, event_full_file_name);

#ifdef PSC_DEBUG_ON
        XDEBUG_HIGH_REPORT_2(0u,"End 3 : AFTER Rename of RB file %s to file %s\n", rbFileName, event_file_name);
#endif

        if (stat != X_OK) {/* ignore stat = */
            PANEL_DeleteFile((XCHAR *)event_full_file_name);
            stat = X_OK;
        }


        /* Get the real duration */
        if (stat == X_OK)
            stat = PANEL_GetFileDuration(event_full_file_name, &eventRealDuration);
    if(stat== X_OK)
            {
            stat= CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, eventRealDuration, XTRUE);
            XDEBUG_LOW_REPORT_2(0u,"Event duration set for prog handle %d duration %d",prog_handle,eventRealDuration);
            }
        /* Reset Metadata Time Base */
        if (stat == X_OK) {
            stat = PANEL_ResetMetaDataTimeBase(event_full_file_name,(XULONG *)&timeBaseOffset);
            XDEBUG_HIGH_REPORT_3(0u,"ResetMetaDataTimeBase: file name %s timeBaseOffset=%d stat = %d \n", event_full_file_name,timeBaseOffset,stat);
#ifdef XTVSER_FEATURE_XADS
        if (stat == X_OK) {
            strncpy ((char *)dsm_src_filename.file_name, (char *)event_file_name, PSC_MAX_FILE_NAME);

            stat = DSM_NotifyRBFileModify ( DSM_EVENT_TYPE_RB_FILE_RESET_TIMEBASE,
                                            (DSM_Connection_Id)(xconn),
                                            &dsm_src_filename,
                                            &dsm_src_filename,
                                            (unsigned long)(timeBaseOffset),
                                            (unsigned long)(XDURATION_NULL));

            XDEBUG_TRACE1_2("DSM_NotifyRBFileModify called for RB DSM_EVENT_TYPE_RB_FILE_RESET_TIMEBASE xconn:%d, cut:%d",
                        xconn, timeBaseOffset);
        }
#endif

            if (stat != X_OK) {
                XDEBUG_ERROR_2(0u,"ResetMetaDataTimeBase FAILED!!!!! event_file_name=%s, stat = %d \n",event_file_name,stat);
                timeBaseOffset = 0;
                stat = X_OK;
            }
        }

        /* Update the file name */
        if (stat == X_OK)
            stat=CATALOG_SetPropStringInternal (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, event_file_name, XTRUE);

        /* Update the offsets of this event with the new base offset */
        if (stat == X_OK)
            stat = RbSetEventPositionValues (xconn, cat_handle, prog_handle, timeBaseOffset);

        /* Update the status and reason for this event */
        if (stat == X_OK)
            stat = RbSetEventStopRecordStatus (xconn, cat_handle, prog_handle, eventRealDuration);

    }

    if (stat == X_OK)
        stat = RB_ClearSaveItem (cat_handle, prog_handle);

    if (stat == X_OK)   /* E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT is not reseted by RB_ClearSaveItem */
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG) 0, XTRUE);

    /* This event can now be shown */
    if (stat == X_OK)
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XTRUE, XTRUE);

    /* Now, this event is not a RB event */
    if (stat == X_OK)
        stat = CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE) ;

    /* And if it's not the current RB progId : moving it to BG*/
    /* If it's the current, the EPG will move it to BG */
    if (stat == X_OK)
        stat = RB_GetProgram(rbHandle, &currentProgId);

    if ((stat == X_OK) && (currentProgId != progId)) {
        stat = CATALOG_SetDefaultBGStrategy (cat_handle, prog_handle);
        XDEBUG_HIGH_REPORT_1(0u,"Moving FGTOBG event: %d \n", progId);
    }

    /* Resolution of content */
    if (stat == X_OK)
        stat = XPVR_ResolveSameContent (progId, &numEvents, programList);

    if (stat == X_OK) {
        if (stat == X_OK) {
            stat = PVR_GetCatalogHandle(&content_cat_handle);
        }

        for (indexSameContent = 0; indexSameContent<numEvents; indexSameContent++) {
            /* must delete all the lower priorities */
            /* if progId is in this list, must delete it, there is a higer priority event */
            XDEBUG_HIGH_REPORT_1(0u, "Same Content Resolution : the BG program (prog Id = %d) needs to be deleted\n", programList[indexSameContent] );
            if( stat == X_OK ) {
                stat = XCATALOG_FindById(content_cat_handle, &check_prog_handle, programList[indexSameContent]);
            }

            if( stat == X_OK ) {
     /*           if (check_prog_handle == prog_handle) {
                    stat = XCATALOG_CommitDeleteItem(cat_handle, prog_handle);
                } else {*/
                    stat = XCATALOG_CommitDeleteItem(content_cat_handle, check_prog_handle);

                if( stat == XSTATUS_ASYNCHRONOUS ) {
                    stat = X_OK;
                }
            }

            if( stat == X_OK ) {
                stat = XCATALOG_FreeProgramHandle(content_cat_handle, check_prog_handle);
            }
        }
    }

    if (handle_stat == X_OK)
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    if (handle_stat != X_OK && stat == X_OK)
        stat = handle_stat;

    if (rb_rename == XTRUE)
        *pRealCutOffset = 0;

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInitArray (   _in_out_    RBIntervalElement   *pArray) {
/*!<
    \Description: Init the array of intervals for the cut&save process.
                Must be called for each RB file and each RB_HANDLE before
                filling it with the RB events.
    \Parameters:
        \- RBIntervalElement* : Pointer to the array to init.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbInitArray")
    XSTATUS         stat = X_OK;        /* status */
    int             pvr_index = 0;          /* Index on the intervals of the array */
    /*int               indexEvent = 0;*/       /* Index on the events of an interval */

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    /* Init of the global number of intervals inserted in the array */
    RbNumIntervalsInArray = 0;

    /* Init of the global number of events inserted in the array */
    RbNumEventsInArray = 0;

    /* Optimized Init */
    /* Assuming that the first event in each interval will be filled */
    /* Just the second event state must be initialized */
    for (pvr_index=0; pvr_index < RB_MAX_INTERVALS; pvr_index++) {
        /* reset of the Offsets */
        pArray[pvr_index].startIntervalOffset = XDURATION_MAX;
        /* Reset of the state of the second event in each interval */
        /* That's enough to reset the array - optimization - */
        pArray[pvr_index].event[1].state = E_RECORD_STATE_LAST;
    }


    XDEBUG_HIGH_REPORT_0(0u,"Array for Cut&Save Process Initialized\n");

    return RB_STAT(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInsertNewEntryInArray (   _in_        XCATHANDLE          cat_handle,
                                            _in_        XPROGHANDLE         prog_handle,
                                            _in_        XDURATION           fileDuration,
                                            _in_out_    RBIntervalElement   *pArray) {
/*!<
    \Description: Insert all the relevant intervals of an single event in the array of
                intervals for cut&save process.
    \Parameters:
        \- XCATHANDLE : handle of the catalog to use.
        \- XPROGHANLDE : prog handle of the event to insert.
        \- XDURAION : File Duration (passed here in parameter to avoid to call PANEL_GetFileDuration)
        \- RBIntervalElement* : pointer to the array to update with the event.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbInsertNewEntryInArray")
    XSTATUS         stat = X_OK;                        /* status */
    XSTATUS         cat_lock_stat=X_ERROR;
    XDURATION       startEITOffset = XDURATION_MAX;     /* Offset start EIT */
    XDURATION       endEITOffset = XDURATION_MAX;       /* Offset end EIT */
    XDURATION       startSkevtOffset = XDURATION_MAX;   /* Offset start Skevt */
    XDURATION       endSkevtOffset = XDURATION_MAX;     /* Offset end Skevt */
    XDURATION       startRecordOffset = XDURATION_MAX;  /* Offset start record */
    XDURATION       startGTOffset = XDURATION_MAX;      /* Offset start GT */
    XDURATION       endGTOffset = XDURATION_MAX;        /* Offset end GT */
    XDURATION       startREXOffset = XDURATION_MAX;     /* Offset start REX */
    XDURATION       endREXOffset = XDURATION_MAX;       /* Offset end REX */
    XDURATION       startBodyOffset = XDURATION_MAX;    /* Offset start Body */
    XDURATION       endBodyOffset = XDURATION_MAX;      /* Offset end Body */
    XDURATION       lastSavePoint = 0;                  /* Offset last save point */
    XBOOL           isSaveRequested = XFALSE;           /* SFRB */
    RBEventElement  eventToInsert;                      /* structure of RBEvent to insert in an interval */
    XPROGRAM_ID     progId = XPROGRAM_ID_ILLEGAL;       /* progId of the event to insert */
    int             indexOnArray;                       /* pvr_index in the array of intervals */
    RECORD_STATE    stateLSP = E_RECORD_STATE_LAST;     /* State for an event with last save point */

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    /* Lock of the catalog */
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* If there are already RB_MAX_EVENTS in the array -> ASSERT */
    if ((stat == X_OK) && (RbNumEventsInArray >= RB_MAX_EVENTS)) {
        stat = X_ERROR;
        XDEBUG_HIGH_REPORT_0(0u,"Try to insert a new event in the array but there are already RB_MAX_EVENTS in the array !!");
        XDEBUG_ASSERT(stat == X_OK);
    }

    /* Get of all the needed informations for the prog_handle event */
    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &progId);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG*)&startEITOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG*)&endEITOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG*)&startSkevtOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG*)&endSkevtOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG*) &startRecordOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_START_GT_OFFSET, (XULONG*) &startGTOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_END_GT_OFFSET, (XULONG*) &endGTOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_START_REX_OFFSET, (XULONG*) &startREXOffset);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_END_REX_OFFSET, (XULONG*) &endREXOffset);
    if (stat == X_OK)
        stat = CATALOG_IsSaveRequestFromRB(cat_handle, prog_handle, &isSaveRequested);
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG*) &lastSavePoint);

    XDEBUG_HIGH_REPORT_8(0u,"1- ProgId: %d EitStart: %d EitStop: %d SkevtStart: %d SkevtStop: %d StartGT: %d EndGT: %d LSP: %d \n",
        progId, startEITOffset, endEITOffset, startSkevtOffset, endSkevtOffset, startGTOffset, endGTOffset, lastSavePoint);

    /* Calculate missing Skevt and EIT offsets using the adjacent events */
    if ( (!RB_IS_DURATION_VALID(startEITOffset)) || (!RB_IS_DURATION_VALID(startSkevtOffset)) )
        if (stat == X_OK)
            stat = RbCalculateStartOffsetsUsingPrevItem (cat_handle, prog_handle, &startSkevtOffset, &startEITOffset);

    if ( (!RB_IS_DURATION_VALID(endEITOffset)) || (!RB_IS_DURATION_VALID(endSkevtOffset)) )
        if (stat == X_OK)
            stat = RbCalculateEndOffsetsUsingNextItem (cat_handle, prog_handle, &endSkevtOffset, &endEITOffset);

    XDEBUG_HIGH_REPORT_8(0u,"2- ProgId: %d EitStart: %d EitStop: %d SkevtStart: %d SkevtStop: %d StartGT: %d EndGT: %d LSP: %d\n",
        progId, startEITOffset, endEITOffset, startSkevtOffset, endSkevtOffset, startGTOffset, endGTOffset, lastSavePoint);

    /* Calculate the needed points using the setup mode and the known values */
    if (stat == X_OK)
        stat = RbCalculateStartOffsets (cat_handle, startSkevtOffset, startEITOffset,
                                        &startBodyOffset, &startGTOffset, &startREXOffset);

    if (stat == X_OK)
        stat = RbCalculateEndOffsets (cat_handle, prog_handle, endSkevtOffset, endEITOffset, fileDuration,
                                    &endBodyOffset, &endGTOffset, &endREXOffset);

    XDEBUG_HIGH_REPORT_9(0u,"3- ProgId: %d EitStart: %d EitStop: %d SkevtStart: %d SkevtStop: %d StartGT: %d EndGT: %d LSP: %d fileDuration:%d\n",
        progId, startEITOffset, endEITOffset, startSkevtOffset, endSkevtOffset, startGTOffset, endGTOffset, lastSavePoint, fileDuration);
    XDEBUG_HIGH_REPORT_4(0u," startREXOffset = %d startBodyOffset = %d endBodyOffset = %d endREXOffset = %d",startREXOffset,startBodyOffset,endBodyOffset,endREXOffset);

    /* fill the event structure to insert */
    if(RB_IS_SAME_OFFSET(startSkevtOffset,endSkevtOffset))
        {
            XDEBUG_HIGH_REPORT_0(0u,"Event is not inserted in the array");
            if (cat_lock_stat==X_OK)
                    cat_lock_stat=XCATALOG_Unlock(cat_handle);
                if (stat==X_OK)
                    stat=cat_lock_stat;
            return RB_STAT(stat);
        }
    eventToInsert.progId = progId;
    eventToInsert.valid = XTRUE; /* fot the 4TH PROCESS */

    XDEBUG_HIGH_REPORT_1(0u,"\nInsert event %d in the array\n", progId);

    /* Must support :*/
    /* Client 1: |---SGT---|---SREX---|------Body------|---EREX---|---EGT---|      */
    /* Offsets: SGT       SREX    StartBody        EndBody       EREX      EGT     */

    /* Client 2: |--------SGT---------|------Body------|-------EGT----------|      */
    /* Offsets: SGT           SREX=StartBody      EndBody=EREX             EGT     */

    /* Client 3: |-------SREX---------|------Body------|------EREX-- -------|      */
    /* Offsets: SGT=SREX          StartBody         EndBody              EREX=EGT  */

    /* The first interval is inserted using the first pvr_index (0) of the array */
    /* Then the next ones are inserted using the pvr_index of the last insertion */
    indexOnArray = 0;
    eventToInsert.state = E_RECORD_STATE_SGT;
    if ((stat == X_OK) && (RB_IS_DURATION_VALID(startGTOffset)))
        stat = RbInsertIntervalInArray(pArray, &indexOnArray, startGTOffset, eventToInsert);

    /* SREX cannot be before SGT, so no reset of the pvr_index */
    eventToInsert.state = E_RECORD_STATE_SREX;
    if ((stat == X_OK) && (RB_IS_DURATION_VALID(startREXOffset)))
        stat = RbInsertIntervalInArray(pArray, &indexOnArray, startREXOffset, eventToInsert);

    /* Interval Body */
    eventToInsert.state = E_RECORD_STATE_BODY;
    if ((stat == X_OK) && (RB_IS_DURATION_VALID(startBodyOffset)))
        stat = RbInsertIntervalInArray(pArray, &indexOnArray, startBodyOffset, eventToInsert);

    /* Enter the end intervals only if there are after the start body. */
    /* Or, if the start body is not valid, enter them anyway. */
    /* Sometimes the offsets given by the record module are not good and so the order of the offsets are not valid */
    /* Adding this if will correct this */
    /* TODO: check how the record module computes the offsets in case of EIT late and AUTO mode */
    if (((RB_IS_DURATION_VALID(startBodyOffset) && RB_IS_DURATION_VALID(endBodyOffset) && startBodyOffset<endBodyOffset)) ||
        (!RB_IS_DURATION_VALID(startBodyOffset))) {

        /* endGT is always after endREX */
        if ((RB_IS_DURATION_VALID(endBodyOffset)) && (RB_IS_DURATION_VALID(endGTOffset)) && (RB_IS_DURATION_VALID(endREXOffset))
            && (endBodyOffset<endGTOffset) && (endGTOffset<endREXOffset)) {
            /* Sorted by Time - use of returned StartindexOnArray */
            eventToInsert.state = E_RECORD_STATE_EREX;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endBodyOffset, eventToInsert);
            eventToInsert.state = E_RECORD_STATE_EGT;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endREXOffset, eventToInsert);
            eventToInsert.state = E_RECORD_STATE_PAST_EGT;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endGTOffset, eventToInsert);
        } else if ((RB_IS_DURATION_VALID(endBodyOffset)) && (RB_IS_DURATION_VALID(endGTOffset)) &&
                    (endBodyOffset<endGTOffset)) {
            /* Sorted by Time - use of returned StartindexOnArray */
            eventToInsert.state = E_RECORD_STATE_EGT;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endBodyOffset, eventToInsert);
            eventToInsert.state = E_RECORD_STATE_PAST_EGT;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endGTOffset, eventToInsert);
        } else if ((RB_IS_DURATION_VALID(endBodyOffset)) && (RB_IS_DURATION_VALID(endREXOffset)) &&
                    (endBodyOffset<endREXOffset)) {
            /* Sorted by Time - use of returned StartindexOnArray */
            eventToInsert.state = E_RECORD_STATE_EREX;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endBodyOffset, eventToInsert);
            eventToInsert.state = E_RECORD_STATE_PAST_EGT;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endREXOffset, eventToInsert);
        } else if (RB_IS_DURATION_VALID(endBodyOffset)) {
            /* Sorted by Time - use of returned StartindexOnArray */
            eventToInsert.state = E_RECORD_STATE_PAST_EGT;
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, endBodyOffset, eventToInsert);
        }
    }

    /* For LastSavePoint != 0 and event not saved, the State at the Last Save Point Time must be inserted */
    /* And reset of the pvr_index */
    if ((lastSavePoint != XDURATION_NULL) && (isSaveRequested == XFALSE)) {

        XDEBUG_LOW_REPORT_1(0u,"Try to insert LSP interval for progId %d \n", progId);

        /* Find the state of the event at the last save point offset */
        if (stat == X_OK)
            stat = RbFindOffsetState(lastSavePoint, startGTOffset, startREXOffset, startBodyOffset, endBodyOffset,
                                    endREXOffset, endGTOffset, &stateLSP);

        /* The state returned must be valid, if not, generate an assertion */
        if ((stat == X_OK) && (stateLSP == E_RECORD_STATE_LAST)) {
            stat = X_ERROR;
            /* Unlock the catalog */
            if (cat_lock_stat==X_OK)
                cat_lock_stat=XCATALOG_Unlock(cat_handle);
            XDEBUG_ASSERT(stat == X_OK);
        return stat;
        }

        /* Insert it in the array */
        indexOnArray = 0;
        eventToInsert.state = stateLSP;
        /* Does not enter a new interval in the end of the array */
        /* else it will have A|A-lsp-| then A|0| after the filter in the end of the array */
        /* and this |0| is not relevant */

        if ((stat == X_OK) && (RB_IS_SAME_OFFSET(lastSavePoint, fileDuration) == XFALSE)) {
            XDEBUG_LOW_REPORT_1(0u,"Inserting LSP interval for progId %d \n", progId);
            stat = RbInsertIntervalInArray(pArray, &indexOnArray, lastSavePoint, eventToInsert);
        } else if ((stat == X_OK) && (RB_IS_SAME_OFFSET(lastSavePoint, fileDuration) == XTRUE)) {
            /* patch to fix 97510 : The LSP is the same offset as the fileduration (tolerance 3sec) */
            /* so no new interval will be added for the LSP, and that will induce that the algo */
            /* will reach the state 25 in which no cut and save is allowed ... */
            /* The patch is to force the cut and save in this case only */
            /* TODO: Think about a new way to fix it properly */
            XDEBUG_LOW_REPORT_1(0u,"Force cut and save (algo 24 and 25) for progId %d \n", progId);
            allow_cut_on_algo_24_25 = XTRUE;
        }
    }

    /* Increment the number of events in the array */
    if (stat == X_OK) {
        RbNumEventsInArray++;
    }

    /* Unlock the catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateStartOffsets (   _in_        XCATHANDLE  cat_handle,
                                            _in_        XDURATION   startSkevtOffset,
                                            _in_        XDURATION   startEITOffset,
                                            _in_out_    XDURATION   *pStartBodyOffset,
                                            _in_out_    XDURATION   *pStartGTOffset,
                                            _in_out_    XDURATION   *pStartREXOffset) {
/*!<
    \Description: Calculate the SGT, SREX and the Start Body of an event.
    \Parameters:
        \- XCATHANDLE : handle of the catalog to use.
        \- XDURATION : Start Skevt Offset
        \- XDURATION : Start EIT Offset
        \- XDURATION* : in out : Start Body Offset
        \- XDURATION* : in out : Start GT Offset
        \- XDURATION* : in out : Start REX Offset
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbCalculateStartOffsets")
    XSTATUS         stat = X_OK;                        /* status */
    XSTATUS         cat_lock_stat=X_ERROR;
    XBOOL           isAutoSGT = XFALSE;                 /* Mode for SGT */
    XDURATION       startGT = XDURATION_MAX;            /* start GT in xsetup */

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* Get the Mode of recording - AUTO or MANUAL - */
    if (stat == X_OK)
        stat = XSETUP_GetStartAutoRecordGuardTime(&isAutoSGT);

    /* Get the Setup Guard Time values */
    if (stat == X_OK)
        stat = XSETUP_GetStartRecordGuardTime(&startGT);

    /* BECAUSE OF COMPLEXITY NO OPTIMIZATION OF THE CODE IN THIS PART */
    /* Compute the Offset Start of the Body, SGT and SREX*/

    if (isAutoSGT == XTRUE) { /* AUTO MODE */

        if ((RB_IS_DURATION_VALID(startSkevtOffset)) && (RB_IS_DURATION_VALID(startEITOffset))) {
            *pStartBodyOffset = min(startEITOffset, startSkevtOffset);

            /* SGT = 2mn using the SKEVT value */
            if (startSkevtOffset > startGT)
                *pStartGTOffset = startSkevtOffset - startGT;
            else
                /* Minimum = start of the file = 0  */
                /* *pStartGTOffset = XDURATION_MAX; */
                *pStartGTOffset = 0;

            /* if the EIT offset is used and the SGT is before it, don't use the SGT */
            if ((*pStartBodyOffset == startEITOffset) && (RB_IS_DURATION_VALID(*pStartGTOffset)) && (*pStartBodyOffset < *pStartGTOffset))
                /* Minimum = start of the file = 0  */
                /* *pStartGTOffset = XDURATION_MAX; */
                *pStartGTOffset = XDURATION_MAX;

            /* if the EIT offset is used and the SREX is before it, don't use the SREX */
            if ((*pStartBodyOffset == startEITOffset) && (RB_IS_DURATION_VALID(*pStartREXOffset)) && (*pStartBodyOffset < *pStartREXOffset))
                *pStartREXOffset = XDURATION_MAX;

        } else if (RB_IS_DURATION_VALID(startSkevtOffset)) {

            *pStartBodyOffset = startSkevtOffset;

            /* SGT = 2mn using the SKEVT value */
            if (startSkevtOffset > startGT)
                *pStartGTOffset = startSkevtOffset - startGT;
            else
                /* Minimum = start of the file = 0  */
                /* *pStartGTOffset = XDURATION_MAX; */
                *pStartGTOffset = 0;

        } else if (RB_IS_DURATION_VALID(startEITOffset)) {

            *pStartBodyOffset = startEITOffset;

            /* SGT = 2mn using the EIT value */
            if (startEITOffset > startGT)
                *pStartGTOffset = startEITOffset - startGT;
            else
                /* Minimum = start of the file = 0 */
                /* *pStartGTOffset = XDURATION_MAX; */
                *pStartGTOffset = 0;

            /* if the EIT offset is used and the SREX is before it, don't use the SREX */
            if ((RB_IS_DURATION_VALID(*pStartREXOffset)) && (startEITOffset < *pStartREXOffset))
                /* Minimum = start of the file = 0 */
                /* *pStartGTOffset = XDURATION_MAX; */
                *pStartGTOffset = XDURATION_MAX;

        } else { /*  startEITOffset & startSkevtOffset not valid */

            // in Dual TV - it's an error
            /* It must be the first event, but */
            /* the record module returns 0 for the the startSkevtOffset */
            /* so => ASSERT */
            //stat = X_ERROR;
            //XDEBUG_ASSERT(stat == X_OK);

      //TBD: in RCM_2sr it is OK
        }

    } else { /* MANUAL MODE */

        if (RB_IS_DURATION_VALID(startSkevtOffset)) {

            *pStartBodyOffset = startSkevtOffset;

            if (!RB_IS_DURATION_VALID(*pStartGTOffset)) {
                /* Calculate the SGT Offset, using the SKEVT Offset and the setup SGT*/
                if (startSkevtOffset - startGT > 0)
                    *pStartGTOffset = startSkevtOffset - startGT;
                else
                    /* Minimum = start of the file = 0 */
                    /* *pStartGTOffset = XDURATION_MAX; */
                    *pStartGTOffset = 0;
            }

        } else if (RB_IS_DURATION_VALID(startEITOffset)) {

            /* body = EIT */
            *pStartBodyOffset = startEITOffset;

            /* Use of SGT if valid and before EIT offset, else use of SGTsetup if before EIT offset*/
            if (RB_IS_DURATION_VALID(*pStartGTOffset)) {
                if (startEITOffset < *pStartGTOffset)
                    /* Minimum = start of the file = 0 */
                    /* *pStartGTOffset = XDURATION_MAX; */
                    *pStartGTOffset = XDURATION_MAX;
            } else {
                if (startEITOffset > startGT)
                    *pStartGTOffset = startEITOffset - startGT;
                else
                    /* Minimum = start of the file = 0 */
                    /* *pStartGTOffset = XDURATION_MAX; */
                    *pStartGTOffset = 0;
            }

            /* Use of SREX if valid and before EIT offset */
            if (RB_IS_DURATION_VALID(*pStartREXOffset)) {
                if (startEITOffset < *pStartREXOffset)
                    /* Minimum = start of the file = 0 */
                    /* *pStartGTOffset = XDURATION_MAX; */
                    *pStartGTOffset = XDURATION_MAX;
            }

        } else { /*  startEITOffset & startSkevtOffset not valid */
            // in Dual TV - it's an error
            /* It must be the first event, but */
            /* the record module returns 0 for the the startSkevtOffset */
            /* so => ASSERT */
            //stat = X_ERROR;
            //XDEBUG_ASSERT(stat == X_OK);

      //TBD: in RCM_2sr it is OK

        }

    } /* end if isAutoSGT */

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateEndOffsets ( _in_        XCATHANDLE  cat_handle,
                                        _in_        XPROGHANDLE prog_handle,
                                        _in_        XDURATION   endSkevtOffset,
                                        _in_        XDURATION   endEITOffset,
                                        _in_        XDURATION   fileDuration,
                                        _in_out_    XDURATION   *pEndBodyOffset,
                                        _in_out_    XDURATION   *pEndGTOffset,
                                        _in_out_    XDURATION   *pEndREXOffset) {
/*!<
    \Description: Calculate the EGT and the End Body of an event.
    \Parameters:
        \- XCATHANDLE : handle of the catalog to use.
        \- XPROGHANLDE : prog handle of the event to insert.
        \- XDURATION : End Skevt Offset
        \- XDURATION : End EIT Offset
        \- XDURATION : File Duration
        \- XDURATION* : in out : End Body Offset
        \- XDURATION* : in out : End GT Offset
        \- XDURATION* : in out : End REX Offset
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbCalculateEndOffsets")
    XSTATUS         cat_lock_stat=X_ERROR;
    XSTATUS         stat = X_OK;                        /* status */
    XBOOL           isAutoEGT = XFALSE;                 /* Mode for EGT */
    XDURATION       endGT = XDURATION_MAX;              /* end GT in xsetup */
    XUCHAR          fileName[XFILE_NAME_MAX_LEN];       /* name of the file of the current RB */
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    F_XBOOKING_TYPE event_booking_type = F_XBOOKING_TYPE_UNDEF;
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* Get the Mode of recording - AUTO or MANUAL - */
    if (stat == X_OK)
    {
#ifdef XTVSER_FEATURE_EGT_EXTENSION
        stat=CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &isAutoEGT);
#else
        stat = XSETUP_GetEndAutoRecordGuardTime(&isAutoEGT);
#endif /* XTVSER_FEATURE_EGT_EXTENSION */
    }

    /* Get the Setup Guard Time values */
    if (stat == X_OK)
    {
#ifdef XTVSER_FEATURE_EGT_EXTENSION
        stat=CATALOG_GetProgStopGuardTime (cat_handle, prog_handle, &endGT);
#else
        stat = XSETUP_GetEndRecordGuardTime(&endGT);
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &event_booking_type);
    if((stat == X_OK)&&(2*MILI_PER_MIN < endGT)&&(F_XBOOKING_TYPE_CSER == (event_booking_type&F_XBOOKING_TYPE_CSER)))
    {
        endGT = 2*MILI_PER_MIN;/* force PT event max EGT to 2 min */
        XDEBUG_LOW_REPORT_1(0u,"RLG> Set EGT: 2min for prog_hndl: %d", prog_handle);
    }
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */
#endif /* XTVSER_FEATURE_EGT_EXTENSION */
    }
    /* Get the file duration, use of the current event prog_handle to find the RB filename ?? */
    if (stat == X_OK)
        stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, fileName);

    /* Compute the Offset End of the Body */
    if (isAutoEGT == XTRUE) {

        if ((RB_IS_DURATION_VALID(endSkevtOffset)) && (RB_IS_DURATION_VALID(endEITOffset))) {

            *pEndBodyOffset = max(endEITOffset, endSkevtOffset);

            /* EGT = 2mn using the SKEVT value */
            if (endSkevtOffset + endGT < fileDuration)
                *pEndGTOffset = endSkevtOffset + endGT;
            else
                *pEndGTOffset = XDURATION_MAX;

            /* if the EIT offset is used and the EGT is after it, don't use the EGT */
            if ((*pEndBodyOffset == endEITOffset) && (RB_IS_DURATION_VALID(*pEndGTOffset)) && (*pEndBodyOffset > *pEndGTOffset))
                *pEndGTOffset = XDURATION_MAX;

            /* if the EIT offset is used and the EREX is after it, don't use the EREX */
            if ((*pEndBodyOffset == endEITOffset) && (RB_IS_DURATION_VALID(*pEndREXOffset)) && (*pEndBodyOffset > *pEndREXOffset))
                *pEndREXOffset = XDURATION_MAX;

        } else if (RB_IS_DURATION_VALID(endSkevtOffset)) {

            *pEndBodyOffset = endSkevtOffset;

            /* EGT = 2mn using the SKEVT value */
            if (endSkevtOffset + endGT < fileDuration)
                *pEndGTOffset = endSkevtOffset + endGT;
            else
                *pEndGTOffset = XDURATION_MAX;

        } else if (RB_IS_DURATION_VALID(endEITOffset)) {

            *pEndBodyOffset = endEITOffset;

            /* EGT = 2mn using the EIT value */
            if (endEITOffset + endGT < fileDuration)
                *pEndGTOffset = endEITOffset + endGT;
            else
                *pEndGTOffset = XDURATION_MAX;

            /* if the EIT offset is used and the EREX is after it, don't use the EREX */
            if ((RB_IS_DURATION_VALID(*pEndREXOffset)) && (endEITOffset > *pEndREXOffset))
                *pEndREXOffset = XDURATION_MAX;
        }
    } else { /* MANUAL MODE */

        if (RB_IS_DURATION_VALID(endSkevtOffset)) {

            *pEndBodyOffset = endSkevtOffset;

            if (!RB_IS_DURATION_VALID(*pEndGTOffset)) {
                /* Calculate the EGT Offset, using the SKEVT Offset and the setup EGT*/
                if (endSkevtOffset + endGT < fileDuration)
                    *pEndGTOffset = endSkevtOffset + endGT;
                else
                    *pEndGTOffset = XDURATION_MAX;
            }

        } else if (RB_IS_DURATION_VALID(endEITOffset)) {

            /* body = EIT */
            *pEndBodyOffset = endEITOffset;

            /* Use of EGT if valid and after EIT offset, else use of EGTsetup if after EIT offset*/
            if (RB_IS_DURATION_VALID(*pEndGTOffset)) {
                if (endEITOffset > *pEndGTOffset)
                    *pEndGTOffset = XDURATION_MAX;
            } else {
                if (endEITOffset + endGT < fileDuration)
                    *pEndGTOffset = endEITOffset + endGT;
                else
                    *pEndGTOffset = XDURATION_MAX;
            }

            /* Use of EREX if valid and before EIT offset */
            if (RB_IS_DURATION_VALID(*pEndREXOffset)) {
                if (endEITOffset + *pEndREXOffset < fileDuration)
                    *pEndGTOffset = XDURATION_MAX;
            }
        }
    } /* end if isAutoEGT */

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateStartOffsetsUsingPrevItem (  _in_        XCATHANDLE  cat_handle,
                                                        _in_        XPROGHANDLE prog_handle,
                                                        _in_out_    XDURATION   *pCurrStartSkevtOffset,
                                                        _in_out_    XDURATION   *pCurrStartEITOffset) {
/*!<
    \Description:  To calculate the missing start offsets
    \Parameters:
        \- XCATHANDLE : cat_handle of the current processed RB
        \- XPROGRAM_ID : progId of the current event.
        \- XDURATION* : Start Skevt Offset of the current event.
        \- XDURATION* : Start EIT Offset of the current event.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbCalculateStartOffsetsUsingPrevItem")
    XSTATUS         stat = X_OK;            /* status */
    XSTATUS         handle_stat = X_OK;     /* status */
    XSTATUS         cat_lock_stat=X_ERROR;
    XPROGHANDLE     prev_prog_handle;       /* prog_handle of the previous event */
    XPROGRAM_ID     prevProgId;             /* prog_id of the previous event */
    XPROGRAM_ID     currProgId;             /* prog_id of the current event */
    XBOOL           isBackToBack = XTRUE;   /* If the events are back to back */
    XULONG          currIndex = 0;          /* pvr_index of the current event in the catalog */
    XULONG          size = 0;               /* size of the catalog handle */
    int             pvr_index = 0;              /* pvr_index of search */

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* Get the pvr_index of this event */
    if (stat == X_OK)
        stat = XCATALOG_GetIndex(cat_handle, prog_handle, &currIndex);

    /* Get the prog Id of this event */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &currProgId);

    /* Get the catalog size */
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &size);

    /* Loop for each event before the treated event */
    for(pvr_index = (int)(currIndex - 1); pvr_index >= 0; pvr_index--) {

        /* Get the pvr_index of this previous event */
        handle_stat = XCATALOG_GetItem(cat_handle, &prev_prog_handle, pvr_index);

        /* Get the prog Id of this pevious event */
        if (handle_stat == X_OK)
            stat = XCATALOG_GetPropNumber (cat_handle, prev_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &prevProgId);

        if (stat == X_OK)
            stat = RbIsEventsBackToBack(cat_handle, prev_prog_handle, prog_handle, &isBackToBack);

        /* Check if this previous event is a RB event and if it's not the same as the treated one */
        /* And then use its offsets */
        if ((handle_stat == X_OK)
            && (prevProgId != currProgId)
            && (CATALOG_IsReviewBuffer(cat_handle, prev_prog_handle))
            && (isBackToBack == XTRUE)) {

                if ((stat == X_OK) && (!RB_IS_DURATION_VALID(*pCurrStartEITOffset))) {
                stat = XCATALOG_GetPropNumber (cat_handle, prev_prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *)pCurrStartEITOffset);
                    XDEBUG_HIGH_REPORT_1(0u,"1- StartEIT set to EndEit of the previous event\n", (XULONG *)pCurrStartEITOffset);
                }

                if ((stat == X_OK) && (!RB_IS_DURATION_VALID(*pCurrStartSkevtOffset))) {
                stat = XCATALOG_GetPropNumber (cat_handle, prev_prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG *)pCurrStartSkevtOffset);
                    XDEBUG_HIGH_REPORT_1(0u,"2- StartSkevt set to EndSkevt of the previous event\n", (XULONG *)pCurrStartEITOffset);
                }

            break;
        }
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbCalculateEndOffsetsUsingNextItem (    _in_        XCATHANDLE  cat_handle,
                                                        _in_        XPROGHANDLE prog_handle,
                                                        _in_out_    XDURATION   *pCurrEndSkevtOffset,
                                                        _in_out_    XDURATION   *pCurrEndEITOffset) {
/*!<
    \Description:  To calculate the missing start offsets
    \Parameters:
        \- XCATHANDLE : cat_handle of the current processed RB
        \- XPROGRAM_ID : progId of the current event.
        \- XDURATION* : End Skevt Offset of the current event.
        \- XDURATION* : End EIT Offset of the current event.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbCalculateEndOffsetsUsingNextItem")
    XSTATUS         stat = X_OK;            /* status */
    XSTATUS         handle_stat = X_OK;     /* status */
    XSTATUS         cat_lock_stat=X_ERROR;
    XPROGHANDLE     next_prog_handle;       /* prog_handle of the next event */
    XPROGRAM_ID     nextProgId;             /* prog_id of the next event */
    XPROGRAM_ID     currProgId;             /* prog_id of the current event */
    XBOOL           isBackToBack = XTRUE;   /* If the events are back to back */
    XULONG          currIndex = 0;          /* pvr_index of the current event in the catalog */
    XULONG          size = 0;               /* size of the catalog handle */
    XDURATION       startNextOffset = XDURATION_MAX;    /* Offset of the start of the next event */
    int             pvr_index = 0;              /* pvr_index of search */

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* Get the pvr_index of this event */
    if (stat == X_OK)
        stat = XCATALOG_GetIndex(cat_handle, prog_handle, &currIndex);

    /* Get the prog Id of this event */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &currProgId);

    /* Get the catalog size */
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &size);

    /* Loop for each event after the treated event */
    for(pvr_index = ((int)currIndex + 1); pvr_index < (int)size; pvr_index++)
    {
        handle_stat = XCATALOG_GetItem(cat_handle, &next_prog_handle, pvr_index);

        /* Get the pvr_index of this next event */
        if (handle_stat == X_OK)
            stat = XCATALOG_GetPropNumber (cat_handle, next_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &nextProgId);

        if (stat == X_OK)
            stat = RbIsEventsBackToBack(cat_handle, next_prog_handle, prog_handle, &isBackToBack);

        /* Check if this next event is a RB event and if it's not the same as the treated one */
        /* And then use its offsets */
        if ((handle_stat == X_OK)
            && (nextProgId != currProgId)
            && (CATALOG_IsReviewBuffer(cat_handle, next_prog_handle))
            && (isBackToBack == XTRUE)) {

                if ((stat == X_OK) && (!RB_IS_DURATION_VALID(*pCurrEndEITOffset))) {
                    /* if the next event start is set to BOF 0 don't use it */
                    stat = XCATALOG_GetPropNumber (cat_handle, next_prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *) &startNextOffset);
                    if ((startNextOffset != 0) && RB_IS_DURATION_VALID(startNextOffset)) {
                        *pCurrEndEITOffset = startNextOffset;
                        XDEBUG_HIGH_REPORT_1(0u,"1- EndEit set to StartEit %d of the next event\n", (XULONG *)pCurrEndEITOffset);
                    } else {
                        XDEBUG_HIGH_REPORT_1(0u,"1- EndEit not set to StartEit of the next event because StartEit = %d\n",startNextOffset);
                    }
                }

                if ((stat == X_OK) && (!RB_IS_DURATION_VALID(*pCurrEndSkevtOffset))) {
                    /* if the next event start is set to BOF 0 don't use it */
                    stat = XCATALOG_GetPropNumber (cat_handle, next_prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *) &startNextOffset);
                    if ((startNextOffset != 0) && RB_IS_DURATION_VALID(startNextOffset)) {
                        *pCurrEndSkevtOffset = startNextOffset;
                        XDEBUG_HIGH_REPORT_1(0u,"2- EndSkevt set to StartSkevt %d of the next event\n", (XULONG *)pCurrEndEITOffset);
                    } else {
                        XDEBUG_HIGH_REPORT_1(0u,"2- EndSkevt not set to StartSkevt of the next event because StartSkevt = %d\n",startNextOffset);
                    }

                }
            break;
        }
    }

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindOffsetState ( _in_    XDURATION       LastSavePoint,
                                    _in_    XDURATION       startGTOffset,
                                    _in_    XDURATION       startREXOffset,
                                    _in_    XDURATION       startBodyOffset,
                                    _in_    XDURATION       endBodyOffset,
                                    _in_    XDURATION       endREXOffset,
                                    _in_    XDURATION       endGTOffset,
                                    _out_   RECORD_STATE    *pStateLSP) {
/*!<
    \Description: Find the State of an event with an offset.
    \Parameters:
        \- XDURATION : Last Save Point Offset
        \- XDURATION : Start GT Offset
        \- XDURATION : Start REX Offset
        \- XDURATION : Start Body Offset
        \- XDURATION : End Body Offset
        \- XDURATION : End REX Offset
        \- XDURATION : End GT Offset
        \- RECORD_STATE : State of the event at the Last Save Point Offset
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFindOffsetState")
    XSTATUS         stat = X_OK;                /* status */

    /* init of the state */
    *pStateLSP = E_RECORD_STATE_LAST;

    /* If after the SGT Offset => State SGT */
    if ((RB_IS_DURATION_VALID(startGTOffset)) && (LastSavePoint >= startGTOffset)) {
        *pStateLSP = E_RECORD_STATE_SGT;
    }

    /* If after the SREX Offset => State SREX */
    if ((RB_IS_DURATION_VALID(startREXOffset)) && (LastSavePoint >= startREXOffset)) {
        *pStateLSP = E_RECORD_STATE_SREX;
    }

    /* If after the Start Body Offset => state BODY */
    if ((RB_IS_DURATION_VALID(startBodyOffset)) && (LastSavePoint >= startBodyOffset)) {
        *pStateLSP = E_RECORD_STATE_BODY;
    }

    /* If after the Body Offset and EndREX valid => State EREX */
    if ((RB_IS_DURATION_VALID(endBodyOffset)) && (RB_IS_DURATION_VALID(endREXOffset)) && (LastSavePoint >= endBodyOffset)) {
        *pStateLSP = E_RECORD_STATE_EREX;
    }

    /* If after the Body state and EndREX not valid => State EGT */
    if ((RB_IS_DURATION_VALID(endBodyOffset)) && (!RB_IS_DURATION_VALID(endREXOffset)) && (LastSavePoint >= endBodyOffset)) {
        *pStateLSP = E_RECORD_STATE_EGT;
    }

    /* If after the EndREX Offset => State EGT */
    if (RB_IS_DURATION_VALID(endREXOffset) && (RB_IS_DURATION_VALID(endGTOffset)) && (LastSavePoint >= endREXOffset)) {
        *pStateLSP = E_RECORD_STATE_EGT;
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInsertIntervalInArray (   _in_out_    RBIntervalElement   *pArray,
                                            _in_out_    int                 *pStartIndexOnArray,
                                            _in_        XDURATION           offset,
                                            _in_        RBEventElement      event) {
/*!<
    \Description: Insert an interval in the array of intervals.
                - A new interval is added if needed.
                - A new event is added in an existing interval if the offset is
                approximately the same.
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
        \- int* : in : pointer to an pvr_index of the array used to indicate where to
                start the insertion - optimizsation -
                  out : real pvr_index of the insertion
        \- XDURATION : Start Offset of the interval to insert.
        \- RBEventElement : event to insert in this interval.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbInsertIntervalInArray")
    XSTATUS     stat = X_OK;                    /* status */
    int         indexOnIntervals = 0 ;          /* first pvr_index on the intervals */
    int         indexOnIntervalsToShift = 0;    /* second pvr_index on the intervals to shift them */

    XDEBUG_HIGH_REPORT_3(0u,"Start : Try to Insert Event:%d, State:%d, offset: %d\n",
                            event.progId, event.state, offset);

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    /* if the pvr_index of insertion indicates that an interval will be add in a wrong time order : ASSERT */
    if (*pStartIndexOnArray != 0)
        XDEBUG_ASSERT (pArray[*pStartIndexOnArray-1].startIntervalOffset < offset);

    for (indexOnIntervals = *pStartIndexOnArray; indexOnIntervals < RbNumIntervalsInArray+1; indexOnIntervals++) {

        /* Insert in an existing interval */
        if (RB_IS_SAME_OFFSET(offset, pArray[indexOnIntervals].startIntervalOffset) == XTRUE) {

                XDEBUG_HIGH_REPORT_4(0u,"Insert Event:%d, State:%d in the existing interval: %d with the offset: %d\n",
                                event.progId, event.state, indexOnIntervals, pArray[indexOnIntervals].startIntervalOffset);

                stat = RbInsertEventInInterval(&pArray[indexOnIntervals], event);

            break;

        } else if (offset < pArray[indexOnIntervals].startIntervalOffset) {

            /* A new interval must be inserted */
            if (RbNumIntervalsInArray >= RB_MAX_INTERVALS) {
                stat = X_ERROR;
                XDEBUG_ASSERT_ZERO("Try to insert more than RB_MAX_INTERVALS in the array !!");
                return RB_STAT(stat);
            }

            /* Shift of all the intervals after indexOnIntervals to insert the new one */
            for (indexOnIntervalsToShift = RbNumIntervalsInArray;
                indexOnIntervalsToShift > indexOnIntervals;
                indexOnIntervalsToShift--) {

                memcpy(&pArray[indexOnIntervalsToShift], &pArray[indexOnIntervalsToShift-1], sizeof(RBIntervalElement));

            }

            /* Insert a new interval at this position */
            pArray[indexOnIntervals].startIntervalOffset = offset;
            pArray[indexOnIntervals].event[0] = event;
            pArray[indexOnIntervals].event[1].state = E_RECORD_STATE_LAST;
            XDEBUG_HIGH_REPORT_4(0u,"Insert Event:%d, State:%d in a new interval: %d with the offset: %d\n",
                            event.progId, event.state, indexOnIntervals, pArray[indexOnIntervals].startIntervalOffset);

            /* Update RbNumIntervalsInArray */
            RbNumIntervalsInArray++;
            XDEBUG_HIGH_REPORT_1(0u,"Num of Intervals in the array : %d\n", RbNumIntervalsInArray);

            break;
        }
    }

    /* return the Index value */
    if (stat == X_OK)
        *pStartIndexOnArray = indexOnIntervals;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbInsertEventInInterval (   _in_out_    RBIntervalElement   *pIntervalToUpdate,
                                            _in_        RBEventElement      newEvent) {
/*!<
    \Description: Insert an event in an interval and sort it by priority. Shift
                of the illegal state event which gives the event array limit.
    \Parameters:
        \- RBIntervalElement* : pointer to the interval to update.
        \- newEvent : The event element to insert.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbInsertEventInInterval")
    XSTATUS         stat = X_OK;                /* status */
    int             indexOnEvents = 0;          /* first pvr_index on events */
    int             indexOnEventsToShift = 0;   /* second pvr_index on events to shift them */
    int             comparePriorityResult = 0;  /* compare priority result */
    XBOOL           isTimeAvailable = XFALSE; /*is time initialized*/
    XBOOL           isRecordAvailable = XFALSE; /*is time initialized*/

    /* if the pInterval is not allocated returns an error */
    XDEBUG_ASSERT (pIntervalToUpdate != XNULL);

    if (stat == X_OK) {
        stat = XUTIL_IsTimeAvailable (&isTimeAvailable);
        stat = XUTIL_IsRecordingAvailable (&isRecordAvailable);
    }

    /* Check if this event already exists in this interval */
    /* And if so, delete the old one => allow to be compatible to all configurations : no rex, no gt */
    /* But if the old one is PAST_EGT, don't delete and don't enter the new one */
    for (indexOnEvents = 0; pIntervalToUpdate -> event[indexOnEvents].state != E_RECORD_STATE_LAST; indexOnEvents++) {

        if (pIntervalToUpdate -> event[indexOnEvents].progId == newEvent.progId) {
            /* delete the event in the interval */
            /* if the old one is PAST_EGT, don't delete and don't enter the new one */
            if (pIntervalToUpdate -> event[indexOnEvents].state != E_RECORD_STATE_PAST_EGT) {
                pIntervalToUpdate -> event[indexOnEvents].state = E_RECORD_STATE_UNDEF;
            } else {
                XDEBUG_LOW_REPORT_2(0u," Try to insert the event %d in state %d, but END state already in this interval !",
                    newEvent.progId, newEvent.state);
                return RB_STAT(stat);
            }
            break;

        }

    }

    /* When entering in this function, must assume that there's already an event in this interval */
    /* if there is already this event in the interval and if the state is PAST_EGT, don't enter the new state */
    /* AND that the last event has a state ILLEGAL */
    for (indexOnEvents = 0; indexOnEvents < RB_MAX_EVENTS_IN_INTERVAL; indexOnEvents++) {

        /* Check if this is the last one */
        if (pIntervalToUpdate -> event[indexOnEvents].state != E_RECORD_STATE_LAST) {

            if (pIntervalToUpdate->event[indexOnEvents].progId != XPROGRAM_ID_ILLEGAL) {
                if ((isTimeAvailable == XFALSE)|| (isRecordAvailable == XFALSE)) {
                    comparePriorityResult = RbComparePriority(newEvent, pIntervalToUpdate->event[indexOnEvents]);
                } else {
                    stat = PSC_RCM_ComparePriority(pIntervalToUpdate->event[indexOnEvents].progId, pIntervalToUpdate->event[indexOnEvents].state,
                                                newEvent.progId, newEvent.state, &comparePriorityResult);
                }
            } else {
                /* the priority is newEvent */
                comparePriorityResult = -1;
            }

            if ((stat == X_OK) && (comparePriorityResult < 0)) {

                /* the new event has a higher priority */
                /* looking for the last event in this interval */
                indexOnEventsToShift = indexOnEvents;

                while ((pIntervalToUpdate -> event[indexOnEventsToShift].state != E_RECORD_STATE_LAST)
                        &&(indexOnEventsToShift<RB_MAX_EVENTS_IN_INTERVAL))
                    indexOnEventsToShift++;

                /* Shift of the ILLEGAL event */
                if (indexOnEventsToShift != RB_MAX_EVENTS_IN_INTERVAL) {
                    pIntervalToUpdate->event[indexOnEventsToShift+1].state = E_RECORD_STATE_LAST;
                } else {
                    /* it's the last event in the event array in this interval */
                    /* no shift of ILLEGAL needed */
                }

                /* Shift of the events */
                for (; indexOnEventsToShift > indexOnEvents; indexOnEventsToShift--) {
                    pIntervalToUpdate->event[indexOnEventsToShift].progId = pIntervalToUpdate->event[indexOnEventsToShift-1].progId;
                    pIntervalToUpdate->event[indexOnEventsToShift].state = pIntervalToUpdate->event[indexOnEventsToShift-1].state;
                    pIntervalToUpdate->event[indexOnEventsToShift].valid = pIntervalToUpdate->event[indexOnEventsToShift-1].valid;
                }

                /* Insert the new event */
                pIntervalToUpdate->event[indexOnEvents].progId = newEvent.progId;
                pIntervalToUpdate->event[indexOnEvents].state = newEvent.state;
                pIntervalToUpdate->event[indexOnEvents].valid = newEvent.valid;
                break;

            } else if (comparePriorityResult == 0) {
                stat = X_ERROR;
                break;
            }

        } else {
            /* Insert here the event */
            pIntervalToUpdate -> event[indexOnEvents].progId = newEvent.progId;
            pIntervalToUpdate -> event[indexOnEvents].state = newEvent.state;
            pIntervalToUpdate -> event[indexOnEvents].valid = newEvent.valid;
            /* Shift of the ILLEGAL event */
            pIntervalToUpdate -> event[indexOnEvents+1].state = E_RECORD_STATE_LAST;
            break;
        }
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbAddRelevantEventsInEachIntervals (    _in_out_    RBIntervalElement   *pArray) {
/*!<
    \Description: Complete the array with the events needed in each interval.
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbAddRelevantEventsInEachIntervals")
    XSTATUS         stat = X_OK;                    /* status */
    XPROGRAM_ID     progId;                         /* ProgId of the event to insert */
    XBOOL           isEventFound = XFALSE;          /* Indicates that an event is found in an interval */
    int             indexOnInterval = 0;            /* Index on Interval */
    int             indexOnEvent = 0;               /* Index on Event */
    int             indexOnSpecificInterval = 0;    /* Index on the Interval to process */
    int             indexOnSpecificEvent = 0;       /* Index on the Event to process */

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    /* Looking at all the Intervals */
    for (indexOnInterval=0; indexOnInterval < RbNumIntervalsInArray; indexOnInterval++) {

        XDEBUG_LOW_REPORT_1(0u,"Process of Interval %d \n", indexOnInterval);

        /* Looking at all the Events */
        for (indexOnEvent=0; pArray[indexOnInterval].event[indexOnEvent].state != E_RECORD_STATE_LAST; indexOnEvent++) {
            /* Event to check */
            progId = pArray[indexOnInterval].event[indexOnEvent].progId;
            XDEBUG_HIGH_REPORT_1(0u,"Process of event %d \n", progId);

            /* If this event is in state END or UNDEF, no need to add it to the other intervals */
            if ((pArray[indexOnInterval].event[indexOnEvent].state == E_RECORD_STATE_PAST_EGT) ||
                (pArray[indexOnInterval].event[indexOnEvent].state == E_RECORD_STATE_UNDEF)) {
                continue;
            }

            /* Looking at the next intervals */
            for (indexOnSpecificInterval = indexOnInterval+1; indexOnSpecificInterval < RbNumIntervalsInArray ; indexOnSpecificInterval++) {
                /* Looking at the events in the next intervals */
                for (indexOnSpecificEvent = 0; pArray[indexOnSpecificInterval].event[indexOnSpecificEvent].state != E_RECORD_STATE_LAST; indexOnSpecificEvent++) {
                    /* progId found, no need to continue to the next events */
                    if (pArray[indexOnSpecificInterval].event[indexOnSpecificEvent].progId == progId) {
                        isEventFound = XTRUE;
                        break;
                    }
                }

                if (isEventFound == XTRUE) {
                    /* progId found, no need to continue to the next intervals */
                    isEventFound = XFALSE;
                    break;
                } else {
                    /* progId not found in this interval, need to add it */
                    if (stat == X_OK) {
                        XDEBUG_LOW_REPORT_1(0u,"Insert event %d \n", progId);
                        stat = RbInsertEventInInterval( &pArray[indexOnSpecificInterval],
                                                        pArray[indexOnInterval].event[indexOnEvent]);
                    }
                }

            } /* end of for indexOnSpecificInterval */
        } /* end of for indexOnEvent */
    } /* end of for indexonInterval */

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFilterIntervalsInArray(   _in_        XCATHANDLE          cat_handle,
                                            _in_out_    RBIntervalElement   *pArray) {
/*!<
    \Description:  Filter the intervals using the SFRB indication.
                   2nd Process of the RB Array of Intervals.
    \Parameters:
        \- XCATHANDLE : handle of the catalog.
        \- RBIntervalElement* : pointer to the array to update.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFilterIntervalsInArray")
    XSTATUS         stat = X_OK;                    /* status */
    XSTATUS         handle_stat = X_OK;             /* status of the prog handle */
    XSTATUS         cat_lock_stat=X_ERROR;
    XPROGHANDLE     prog_handle;                    /* prog handle of the event to process */
    XPROGRAM_ID     progId;                         /* progId of the event to process */
    XDURATION       lastSavePoint = XDURATION_MAX;  /* Last Save Point for the event to process */
    XBOOL           isSaveRequested = XFALSE;       /* SFRB for the event to process */
    XULONG              size = 0;                       /* size of the items in this cat handle */
    int             pvr_index = 0;                      /* pvr_index in this cat handle */
    /*int               indexSameContent = 0;   */                  /* pvr_index in the list of prog Id of same content */
    /*XPROGRAM_ID       programList[XPVR_MAX_PROGRAM_RECORDINGS];*/ /* list of events with same content */
    /*int               numEvents = 0;          */                  /* number of events with same content */

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* Get the number of items in the catalog */
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle, &size);

    /* Loop for each item */
    for (pvr_index = 0; pvr_index < size; pvr_index++) {

        /* Get the program handle of this item */
        if (stat == X_OK) {
            handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, pvr_index);
            stat = handle_stat;
        }

        /* Get the program id of this event */
        if (stat == X_OK)
            stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &progId);

        XDEBUG_HIGH_REPORT_1(0u,"Process of event %d \n", progId);

        /* 1st filter : SFRB : isSaveRequested */
        /* Get if this event is save requested from RB */
        if (stat == X_OK)
            stat = CATALOG_IsSaveRequestFromRB(cat_handle, prog_handle, &isSaveRequested);

        /* 2nd filter : Last Save Point : lastSavePoint */
        /* Get the last save point offset of this event */
        if (stat == X_OK)
            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG*) &lastSavePoint);

        /* DANT: TODO: this third filter doesn't work : */
        /* the RB saved is a FG and the function XPVR_ResolveSameContent compares only BGs !! */
        /* 3rd filter : Same Content : isSaveRequested and lastSavePoint reseted if needed */
        /*if ((isSaveRequested == XTRUE) || (lastSavePoint != 0)) {
            if (stat == X_OK)
                stat = XPVR_ResolveSameContent (progId , &numEvents, programList);*/

            /* if progId is in this list, must filter it out */
            /* and to filter it, put the lastSavePoint to 0 and SFRB to 0 ONLY in the local variables here */
            /* HERE NOT DELETE THIS EVENT */
        /*  if (stat == X_OK) {
                for (indexSameContent = 0; indexSameContent<numEvents; indexSameContent++) {
                    if (progId == programList[indexSameContent]) {
                        isSaveRequested = XFALSE;
                        lastSavePoint = 0;
                    }
                }
            }

        }*/

        /* If event not saved with/without last save point, remove it or remove it partially */
        if (isSaveRequested == XFALSE)
            stat = RbRemoveEventFromArray(pArray, progId, lastSavePoint);

        if (handle_stat == X_OK)
            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

    } /* end of for */

    /* Unlock the catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRemoveEventFromArray (    _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         progId,
                                            _in_        XDURATION           lastSavePoint) {
/*!<
    \Description:  Remove an event from the array (lastSavePoint == XDURATION_MAX)
                or from a few intervals (lastSavePoint != XDURATION_MAX)
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
        \- XPROGRAM_ID : progId of the event to remove.
        \- XDURATION : last save point in case of event part rec.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbRemoveEventFromArray")
    XSTATUS         stat = X_OK;            /* status */
    XBOOL           allowDelete = XFALSE;   /* flag to indicate is it's possible to delete an event */
    int             indexOnInterval = 0;    /* pvr_index on the intervals */
    int             indexOnEvent = 0;       /* pvr_index on the events */

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    XDEBUG_HIGH_REPORT_1(0u,"Remove of event %d \n", progId);

    /* loop in all the intervals */
    for (indexOnInterval=0; indexOnInterval < RbNumIntervalsInArray; indexOnInterval++) {

        /* loop in all the events */
        for (indexOnEvent=0; pArray[indexOnInterval].event[indexOnEvent].state!=E_RECORD_STATE_LAST; indexOnEvent++) {

            /* find the correct progId */
            if (pArray[indexOnInterval].event[indexOnEvent].progId == progId) {
                /* Update allowDelete */
                if (lastSavePoint != 0) {
                    if (RB_IS_SAME_OFFSET(lastSavePoint, pArray[indexOnInterval].startIntervalOffset) == XTRUE) {
                        /* from this interval , can delete */
                        allowDelete = XTRUE;
                    }
                }

                /* Check if remove is allowed */
                /* allowed if the lastSavePoint is not relevant = Not SFRB */
                /* or allowed if the lastSavePoint relevant after this point */
                if (pArray[indexOnInterval].event[indexOnEvent].state == E_RECORD_STATE_PAST_EGT) {
                    /* last entry for this event */
                    /* delete it (must be after the last save point) and return */
                    pArray[indexOnInterval].event[indexOnEvent].state = E_RECORD_STATE_UNDEF;
                    return RB_STAT(stat);

                } else if ((lastSavePoint == 0) || (allowDelete == XTRUE))  {
                    pArray[indexOnInterval].event[indexOnEvent].state = E_RECORD_STATE_UNDEF;
                }
            }

        } /* end of for event */

    } /* end of for interval */

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbRemoveGapsInArray(    _in_        XCATHANDLE          cat_handle,
                                        _in_out_    RBIntervalElement   *pArray,
                                        _out_       XBOOL               *doneChanges) {
/*!<
    \Description:  Remove the discontinuities of an event in the array.
                   3rd Process of the RB Array of Intervals.
    \Parameters:
        \- XCATHANDLE : handle of the RB catalog view.
        \- RBIntervalElement* : pointer to the array to update.
        \- XBOOL : If the process did some changes in the array.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbRemoveGapsInArray")
    XSTATUS         stat = X_OK;                                /* status */
    XSTATUS         handle_stat = X_OK;                         /* status of the prog handle */
    XSTATUS         cat_lock_stat=X_ERROR;
    XPROGHANDLE     prog_handle;                                /* prog handle of the treated event */
    XPROGRAM_ID     progId = XPROGRAM_ID_ILLEGAL;               /* progId of the treated event */
    XPROGRAM_ID     tempProgId = XPROGRAM_ID_ILLEGAL;           /* progId of the event compared */
    XBOOL           discontinuous = XFALSE;                     /* flag to indicate if there was discontinuity */
    XBOOL           deletion = XFALSE;                          /* flag to indicate if there was deletion */
    int             indexOnInterval = 0;                        /* pvr_index on the intervals */
    int             indexOnEvent = 0;                           /* pvr_index on the events */
    int             discontIndexOnInterval = 0;                 /* pvr_index on the intervals for discontinuous management */
    int             discontIndexOnEvent = 0;                    /* pvr_index on the events for discontinuous management */
    XULONG          size = 0;                                   /* number of items in this view */
    int             pvr_index = 0;                                  /* pointed pvr_index in this view */
    int             num_loops = 0;                              /* number of loops */
    int             highestInterval = RB_MAX_INTERVALS;         /* Highest Priority interval for an event */
    int             highestEvent = RB_MAX_EVENTS_IN_INTERVAL;   /* Highest Priority interval for an event */
    int             intervalLastDeletion = 0;                   /* Last interval in which the event was deleted */
    int             comparePriorityResult = 0;                  /* compare priority result */
    XBOOL           isTimeAvailable = XFALSE; /*is time initialized*/
    XBOOL           isRecordAvailable = XFALSE;

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    if (stat == X_OK) {
        stat = XUTIL_IsTimeAvailable (&isTimeAvailable);
        stat = XUTIL_IsRecordingAvailable (&isRecordAvailable);
    }

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_HIGH_REPORT_0(0u,"Removing gaps .....");

    /* Init */
    *doneChanges = XFALSE;

    /* Loop RB_MAX_EVENTS_IN_INTERVAL times or until no changes done*/
    for (num_loops = 0; num_loops < RB_MAX_EVENTS_IN_INTERVAL; num_loops++) {

        if (stat == X_OK)
            stat = XCATALOG_GetNumItems (cat_handle,  &size);

        /* Init of the deletion flag */
        deletion = XFALSE;

        XDEBUG_HIGH_REPORT_1(0u,"Loop %d \n", num_loops);

        /* Loop in all the events in this handle */
        for (pvr_index = 0; pvr_index < size; pvr_index++) {

            /* Get the prog handle */
            if (stat == X_OK) {
                handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, pvr_index);
                stat = handle_stat;
            }

            /* Get the progId */
            stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &progId);

            XDEBUG_HIGH_REPORT_1(0u,"Process Id %d \n", progId);

            /* Inits */
            highestInterval = RB_MAX_INTERVALS;         /* no highest interval */
            highestEvent = RB_MAX_EVENTS_IN_INTERVAL;   /* no highest event */
            discontinuous = XFALSE;
            intervalLastDeletion = 0;

            /* loop in all the intervals */
            for (indexOnInterval=0; indexOnInterval < RbNumIntervalsInArray; indexOnInterval++) {

                /* Find the highest event in this interval : the first one not undef and valid */
                if (stat == X_OK)
                    stat = RbGetHigherEventInInterval(pArray[indexOnInterval], &tempProgId, &indexOnEvent); /* 4TH PROCESS */

                /* Check if there's dicontinuity */
                if (tempProgId == XPROGRAM_ID_ILLEGAL) {
                    /* there's discontinuity because progId was not found in this interval and highest is defined */
                    if (highestInterval != RB_MAX_INTERVALS) {
                        discontinuous = XTRUE;
                        continue;
                    }
                }

                /* if the event is valid, compare the priority */
                if (tempProgId == progId) {

                    /* first assignation */
                    if (highestInterval == RB_MAX_INTERVALS) {

                        highestInterval = indexOnInterval;
                        highestEvent = indexOnEvent;

                    } else {

                        if (pArray[highestInterval].event[highestEvent].progId == XPROGRAM_ID_ILLEGAL) {
                            comparePriorityResult = 1;
                        } else if (pArray[indexOnInterval].event[indexOnEvent].progId == XPROGRAM_ID_ILLEGAL) {
                            comparePriorityResult = -1;
                        } else {
                            if ((isTimeAvailable == XFALSE) || (isRecordAvailable == XFALSE)) {
                                comparePriorityResult = RbComparePriority(pArray[highestInterval].event[highestEvent], pArray[indexOnInterval].event[indexOnEvent]);
                            } else {
                                stat = PSC_RCM_ComparePriority(pArray[indexOnInterval].event[indexOnEvent].progId,
                                                    pArray[indexOnInterval].event[indexOnEvent].state,
                                                    pArray[highestInterval].event[highestEvent].progId,
                                                    pArray[highestInterval].event[highestEvent].state,
                                                    &comparePriorityResult);
                            }
                        }

                        if ((stat == X_OK) && (comparePriorityResult < 0)) {

                        /* the old one has the higher priority */
                        if (discontinuous == XTRUE) {
                            /* delete this one */
                            /*pArray[indexOnInterval].event[indexOnEvent].state = E_RECORD_STATE_UNDEF;*/
                            /* 4TH PROCESS: Mark this one */
                            pArray[indexOnInterval].event[indexOnEvent].valid = XFALSE;
                            /* indicates that a deletion occured */
                            deletion = XTRUE;
                            XDEBUG_HIGH_REPORT_1(0u,"Mark as not valid in interval %d \n", indexOnInterval);
                            /* continue in the next interval */
                            /* NOTE: THE DISCONTINUITY IS NOT RESETED BECAUSE THERE IS ALWAYS A GAP ! */
                        }

                    } else {

                        /* the new one has the higher priority */
                        if (discontinuous == XTRUE) {
                            /* delete the old ones which were not deleted */
                            for (discontIndexOnInterval = intervalLastDeletion ; discontIndexOnInterval < indexOnInterval; discontIndexOnInterval++) {
                                stat = RbGetHigherEventInInterval(pArray[discontIndexOnInterval], &tempProgId, &discontIndexOnEvent); /* 4TH PROCESS */
                                if (tempProgId == progId) {
                                    /*pArray[discontIndexOnInterval].event[discontIndexOnEvent].state = E_RECORD_STATE_UNDEF;*/
                                    /* 4TH PROCESS: Mark this one */
                                    pArray[discontIndexOnInterval].event[discontIndexOnEvent].valid = XFALSE;
                                    /* indicates that a deletion occured */
                                    deletion = XTRUE;
                                    XDEBUG_HIGH_REPORT_1(0u,"Mark as not valid in interval %d \n", discontIndexOnInterval);
                                }
                            }
                            /* save of the last deleted interval for optimization */
                            intervalLastDeletion = discontIndexOnInterval;
                            /* IN THIS CASE THE DISCONTINUITY CAN BE RESETED BECAUSE ALL THE OLD EVENTS WERE DELETED */
                            discontinuous = XFALSE;
                            break;
                        }

                        highestInterval = indexOnInterval;
                        highestEvent = indexOnEvent;
                        }
                    }

                } else {
                    /* the highest in this interval is not the searched event */
                    /* if the searched event was already found once, it will have a discontinuity */
                    if (highestInterval != RB_MAX_INTERVALS)
                        discontinuous = XTRUE;
                }

            } /* end of for interval */

            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        }

        /* If a deletion occured, update the flag doneChanges */
        /* And if no deletion occured, can exit the main loop */
        if (deletion == XTRUE)
            *doneChanges = XTRUE;
        else
            break;
    } /* end of for items */

    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    if (stat==X_OK)
        stat=cat_lock_stat;

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillGapsInArray(  _in_out_    RBIntervalElement   *pArray) {
/*!<
    \Description:  Fill the empty intervals in the array with relevant events
                   to optimize the cut and save process.
                   4th Process of the RB Array of Intervals.
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFillGapsInArray")
    XSTATUS         stat = X_OK;                                            /* status */
    int             indexOnInterval = 0;                                    /* pvr_index on the intervals */
    int             indexOnEvent = 0;                                       /* pvr_index on the events */
    int             intervalStartGap = RB_MAX_INTERVALS;                    /* First Empty Interval of a gap */
    int             intervalEndGap = RB_MAX_INTERVALS;                      /* The Interval after the last empty interval of a gap */
    int             intervalEndTreatmentForFirstLimit = RB_MAX_INTERVALS;   /* The interval after the treatment of the first limit */
    int             intervalEndTreatmentForSecondLimit = RB_MAX_INTERVALS;  /* The interval after the treatment of the second limit */
    XPROGRAM_ID     eventFirstLimitOfGap = XPROGRAM_ID_ILLEGAL;             /* The prog Id of the first limit of the gap */
    XPROGRAM_ID     eventSecondLimitOfGap = XPROGRAM_ID_ILLEGAL;            /* The prog Id of the secons limit of the gap */
    XPROGRAM_ID     tempProgId = XPROGRAM_ID_ILLEGAL;                       /* Temporary prog id */
    XBOOL           treatNextGap = XFALSE;                                  /* If XTRUE Can jump to the process of the next gap */
    XBOOL           isFullFillMethod = XTRUE;                               /* If XTRUE Can Fill with an event all the intervals with this
                                                                               event not valid inside, without any checks */

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);

    XDEBUG_HIGH_REPORT_0(0u,"Filling gaps .....");

    /* loop in all the intervals */
    for (indexOnInterval=0; indexOnInterval < RbNumIntervalsInArray; indexOnInterval++) {

        /* - 1 - Define the Limits: Prog Id and Intervals */
        /* eventFirstLimitOfGap, eventSecondLimitOfGap, intervalStartGap, intervalEndGap */

        /* Find the highest event in this interval : the first one not undef and valid */
        if (stat == X_OK)
            stat = RbGetHigherEventInInterval(pArray[indexOnInterval], &tempProgId, &indexOnEvent);

        if (tempProgId == XPROGRAM_ID_ILLEGAL) {
            /* a gap is found */
            treatNextGap = XFALSE;

            /* Init */
            intervalStartGap = indexOnInterval;
            intervalEndTreatmentForFirstLimit = indexOnInterval;
            if ((stat == X_OK) && (indexOnInterval != 0)) {
                stat = RbGetHigherEventInInterval(pArray[indexOnInterval-1], &eventFirstLimitOfGap, &indexOnEvent);
            } else {
                /* If the array starts with a gap */
                eventFirstLimitOfGap = XPROGRAM_ID_ILLEGAL;
            }

            /* Find the eventSecondLimitOfGap */
            for (intervalEndGap = indexOnInterval; intervalEndGap < RbNumIntervalsInArray; intervalEndGap++) {

                if (stat == X_OK) {
                    stat = RbGetHigherEventInInterval(pArray[intervalEndGap], &tempProgId, &indexOnEvent);
                }

                if (tempProgId != XPROGRAM_ID_ILLEGAL) {
                    eventSecondLimitOfGap = tempProgId;
                    break;
                } else if (intervalEndGap == RbNumIntervalsInArray-1) {
                    /* reached of the end of the array */
                    eventSecondLimitOfGap = XPROGRAM_ID_ILLEGAL;
                }
            }

            /* A: eventFirstLimitOfGap */
            /* B: eventSecondLimitOfGap */
            /*   |---A---|---0---| ...... |---0---|---B---| */
            /*                |                         |        */
            /*             intervalStartGap           intervalEndGap */


            /* - 2 - Try to fill with eventFirstLimitOfGap from intervalStartGap to intervalEndGap */
            if (eventFirstLimitOfGap != XPROGRAM_ID_ILLEGAL) {

                isFullFillMethod = XFALSE;
                if (stat == X_OK)
                    stat = RbFillGapForwardInLimits (pArray, eventFirstLimitOfGap, eventSecondLimitOfGap, intervalStartGap, intervalEndGap,
                                            &intervalEndTreatmentForFirstLimit, isFullFillMethod);

                if (stat == X_OK) {
                    if (intervalEndTreatmentForFirstLimit == intervalEndGap) {
                        /* the gap is filled */
                        treatNextGap = XTRUE;
                        /* continue in the next intervals looking for first event continuity, if there's not valid events */
                        stat = RbFillFirstEventForward (pArray, eventFirstLimitOfGap, intervalEndGap, &intervalEndTreatmentForFirstLimit);
                    }
                }
            }

            /* - 3 - Try to fill with eventSecondLimitOfGap from intervalEndGap to intervalStartGap */
            if ((eventSecondLimitOfGap != XPROGRAM_ID_ILLEGAL) && (treatNextGap == XFALSE)) {

                /* The second will have the possibility to run over the first event */
                isFullFillMethod = XTRUE;
                if (stat == X_OK)
                    stat = RbFillGapBackwardInLimits (pArray, eventFirstLimitOfGap, eventSecondLimitOfGap, intervalStartGap, intervalEndGap,
                                            &intervalEndTreatmentForSecondLimit, isFullFillMethod);

                if (stat == X_OK) {
                    if ((intervalEndTreatmentForSecondLimit == (intervalStartGap-1)) && (intervalStartGap != 0)) {
                        /* the gap is filled */
                        treatNextGap = XTRUE;
                        /* continue in the next intervals looking for first event continuity, if there's not valid events */
                        stat = RbFillSecondEventBackward (pArray, eventSecondLimitOfGap, intervalStartGap, &intervalEndTreatmentForSecondLimit);
                    } else if (intervalEndTreatmentForSecondLimit == 0) {
                        /* the gap is filled */
                        treatNextGap = XTRUE;
                    }
                }
            }

            /* - 4 - Try to fill again with eventFirstLimitOfGap from intervalStartGap to intervalEndGap */
            /* but this time for with the first event */
            if ((eventFirstLimitOfGap != XPROGRAM_ID_ILLEGAL) && (treatNextGap == XFALSE)) {

                isFullFillMethod = XTRUE;
                if (stat == X_OK)
                    stat = RbFillGapForwardInLimits (pArray, eventFirstLimitOfGap, eventSecondLimitOfGap, intervalEndTreatmentForFirstLimit, intervalEndGap,
                                            &intervalEndTreatmentForFirstLimit, isFullFillMethod);

                if (stat == X_OK) {
                    if (intervalEndTreatmentForFirstLimit == intervalEndGap) {
                        /* the gap is filled */
                        treatNextGap = XTRUE;
                        /* continue in the next intervals looking for first event continuity, if there's not valid events */
                        stat = RbFillFirstEventForward (pArray, eventFirstLimitOfGap, intervalEndGap, &intervalEndTreatmentForFirstLimit);
                    }
                }
            }
        /* continue to the next gap */
        indexOnInterval = intervalEndGap;

        } /* end of gap found */

    } /* end of for intervals */

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillGapForwardInLimits (  _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventFirstLimitOfGap,
                                            _in_        XPROGRAM_ID         eventSecondLimitOfGap,
                                            _in_        int                 intervalStartGap,
                                            _in_        int                 intervalEndGap,
                                            _out_       int                 *pIntervalEndTreatmentForFirstLimit,
                                            _in_        XBOOL               isFullFillMethod) {
/*!<
    \Description: Fill a gap with the First Limit of this Gap, Forward
                wihin the intervals and using the method passedin parameter
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
        \- XPROGRAM_ID : Prog Id of the first limit of the gap
        \- XPROGRAM_ID : Prog Id of the second limit of the gap
        \- int : Interval of the beginning of the gap
        \- int : Interval of the end of the gap
        \- int* : out : Last interval filled
        \- XBOOL : method : XTRUE Force the insertion of the first limit event
                            XFALSE Let the interval free for the secont limit event
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFillGapForwardInLimits")
    XSTATUS         stat = X_OK;                            /* status */
    int             indexOnEvent = 0;                       /* Index on events */
    XPROGRAM_ID     tempProgId = XPROGRAM_ID_ILLEGAL;       /* Temporary Prog Id for treatment */
    XBOOL           foundEventFirstLimitOfGap = XFALSE;     /* If found the first limit of Gap in one of the gap intervals */

    /* Loop in the Gap, will return the pvr_index on the last interval processed */
    for (*pIntervalEndTreatmentForFirstLimit = intervalStartGap; *pIntervalEndTreatmentForFirstLimit < intervalEndGap;
                                                                 (*pIntervalEndTreatmentForFirstLimit)++) {

        /* Loop in all the events of this interval */
        /* Do not look at the flag "Valid" */
        foundEventFirstLimitOfGap = XFALSE;

        for (indexOnEvent = 0; indexOnEvent < RB_MAX_EVENTS_IN_INTERVAL; indexOnEvent++) {

            /* Get the first not valid event in this interval */
            if (stat == X_OK)
                RbFindByIndexEventNotValidInInterval(pArray[*pIntervalEndTreatmentForFirstLimit], &tempProgId, &indexOnEvent);

            /* If it's the first limit event, restore it */
            if (tempProgId == eventFirstLimitOfGap) {
                /* restore it */
                pArray[*pIntervalEndTreatmentForFirstLimit].event[indexOnEvent].valid = XTRUE;
                /* to continue the search */
                foundEventFirstLimitOfGap = XTRUE;
                /* to quit the loop of events */
                break;

            /* If it's the second limit event, stop here if Method is not full fill */
            } else if (pArray[*pIntervalEndTreatmentForFirstLimit].event[indexOnEvent].progId == eventSecondLimitOfGap) {
                if (isFullFillMethod == XFALSE)
                    /* stop here to give a chance to the second limit to save intervals */
                    break;
            } else {
            }

        } /* end of for event */

        /* If the first event limit is not found in this interval, stop the process */
        if (foundEventFirstLimitOfGap == XFALSE) {
            break;
        }
    } /* end of for interval */

    /* *pIntervalEndTreatmentForFirstLimit is the interval after the last first event */
    /* But if the loop reached the end, must update the pvr_index */
    /*if (foundEventFirstLimitOfGap == XTRUE) {
        *pIntervalEndTreatmentForFirstLimit = intervalEndGap;
    }*/

    return RB_STAT(stat);

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillGapBackwardInLimits ( _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventFirstLimitOfGap,
                                            _in_        XPROGRAM_ID         eventSecondLimitOfGap,
                                            _in_        int                 intervalStartGap,
                                            _in_        int                 intervalEndGap,
                                            _out_       int                 *pIntervalEndTreatmentForSecondLimit,
                                            _in_        XBOOL               isFullFillMethod) {
/*!<
    \Description: Fill a gap with the First Limit of this Gap, Forward
                wihin the intervals and using the method passedin parameter
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
        \- XPROGRAM_ID : Prog Id of the first limit of the gap
        \- XPROGRAM_ID : Prog Id of the second limit of the gap
        \- int : Interval of the beginning of the gap
        \- int : Interval of the end of the gap
        \- int* : out : Last interval filled
        \- XBOOL : method : XTRUE Force the insertion of the first limit event
                            XFALSE Let the interval free for the secont limit event
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFillGapBackwardInLimits")
    XSTATUS         stat = X_OK;                            /* status */
    int             indexOnEvent = 0;                       /* Index on events */
    XPROGRAM_ID     tempProgId = XPROGRAM_ID_ILLEGAL;       /* Temporary Prog Id for treatment */
    XBOOL           foundEventSecondLimitOfGap = XFALSE;    /* If found the second limit of Gap in one of the gap intervals */

    /* Loop in the Gap, will return the pvr_index on the last interval processed */
    for (*pIntervalEndTreatmentForSecondLimit = (intervalEndGap-1); *pIntervalEndTreatmentForSecondLimit >= intervalStartGap;
                                                                    (*pIntervalEndTreatmentForSecondLimit)--) {

        /* Loop in all the events of this interval */
        /* Do not look at the flag "Valid" */
        foundEventSecondLimitOfGap = XFALSE;

        for (indexOnEvent = 0; indexOnEvent < RB_MAX_EVENTS_IN_INTERVAL; indexOnEvent++) {

            /* Get the first not valid event in this interval */
            if (stat == X_OK)
                RbFindByIndexEventNotValidInInterval(pArray[*pIntervalEndTreatmentForSecondLimit], &tempProgId, &indexOnEvent);

            /* If it's the second limit event, restore it */
            if (tempProgId == eventSecondLimitOfGap) {
                /* restore it */
                pArray[*pIntervalEndTreatmentForSecondLimit].event[indexOnEvent].valid = XTRUE;
                /* to continue the search */
                foundEventSecondLimitOfGap = XTRUE;
                /* to quit the loop of events */
                break;

            /* If it's the first limit event, stop here if Method is not full fill */
            } else if (pArray[*pIntervalEndTreatmentForSecondLimit].event[indexOnEvent].progId == eventFirstLimitOfGap) {
                if (isFullFillMethod == XFALSE)
                    /* stop here to give a chance to the second limit to save intervals */
                    break;
            } else {
            }

        } /* end of for event */

        /* If the second event limit is not found in this interval, stop the process */
        if (foundEventSecondLimitOfGap == XFALSE) {
            break;
        }
    } /* end of for interval */

    /* *pIntervalEndTreatmentForFirstLimit is the interval after the last first event */
    /* But if the loop reached the end, must update the pvr_index */
    /*if ((foundEventSecondLimitOfGap == XFALSE) && ((intervalStartGap-1) != 0)) {
        *pIntervalEndTreatmentForSecondLimit = (intervalStartGap-1);
    }*/

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillFirstEventForward (   _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventFirstLimitOfGap,
                                            _in_        int                 intervalEndGap,
                                            _out_       int                 *pIntervalEndTreatmentForFirstLimit) {
/*!<
    \Description: Fill the next intervals after the gap with the first event if
                it is in this interval as "not valid" and higher than the valid ones
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
        \- XPROGRAM_ID : Prog Id of the first limit of the gap
        \- int : Interval of the end of the gap - start interval in this function
        \- int* : out : Last interval filled
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFillFirstEventForward")
    XSTATUS         stat = X_OK;                            /* status */
    int             indexOnEvent = 0;                       /* Index on events */
    XPROGRAM_ID     tempProgId = XPROGRAM_ID_ILLEGAL;       /* Temporary Prog Id for treatment */
    XBOOL           foundEventFirstLimitOfGap = XFALSE;     /* If found the first limit of Gap in one of the gap intervals */
    XPROGRAM_ID     validProgId = XPROGRAM_ID_ILLEGAL;      /* Valid prog Id in an interval */
    int             validIndexOnEvent = RB_MAX_INTERVALS;   /* Index of the valid prog id in this interval */

    for (*pIntervalEndTreatmentForFirstLimit = intervalEndGap; *pIntervalEndTreatmentForFirstLimit < RbNumIntervalsInArray;
                                                               (*pIntervalEndTreatmentForFirstLimit)++) {


        foundEventFirstLimitOfGap = XFALSE;

        /* What's the pvr_index of the valid event ? */
        if (stat == X_OK)
            stat = RbGetHigherEventInInterval(pArray[*pIntervalEndTreatmentForFirstLimit], &validProgId, &validIndexOnEvent);

        /* Loop in all the events of this interval */
        /* Do not look at the flag "Valid" */

        for (indexOnEvent = 0; indexOnEvent < RB_MAX_EVENTS_IN_INTERVAL; indexOnEvent++) {

            if (stat == X_OK)
                RbFindByIndexEventNotValidInInterval(pArray[*pIntervalEndTreatmentForFirstLimit], &tempProgId, &indexOnEvent);

                if (indexOnEvent > validIndexOnEvent) {
                    /* no need to continue the search, the valid event has a higher priority */
                    break;
                }

                if (tempProgId == eventFirstLimitOfGap) {
                    /* restore it */
                    pArray[*pIntervalEndTreatmentForFirstLimit].event[indexOnEvent].valid = XTRUE;
                    foundEventFirstLimitOfGap = XTRUE;
                    break;
                }

        } /* end of for event */

        if (foundEventFirstLimitOfGap == XFALSE) {
            break;
        }

    } /* end of for interval after the gap */

    /* *pIntervalEndTreatmentForFirstLimit is the interval after the last first event */
    /* But if the loop reached the end, must update the pvr_index */
    if (foundEventFirstLimitOfGap == XTRUE) {
        *pIntervalEndTreatmentForFirstLimit = RbNumIntervalsInArray;
    }

    return RB_STAT(stat);
}

 /*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFillSecondEventBackward ( _in_out_    RBIntervalElement   *pArray,
                                            _in_        XPROGRAM_ID         eventSecondLimitOfGap,
                                            _in_        int                 intervalStartGap,
                                            _out_       int                 *pIntervalEndTreatmentForSecondLimit) {
/*!<
    \Description: Fill the previous intervals before the gap with the second event if
                it is in this interval as "not valid" and higher than the valid ones
    \Parameters:
        \- RBIntervalElement* : pointer to the array to update.
        \- XPROGRAM_ID : Prog Id of the second limit of the gap
        \- int : Interval of the start of the gap - start interval in this function
        \- int* : out : Last interval filled
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFillSecondEventBackward")
    XSTATUS         stat = X_OK;                            /* status */
    int             indexOnEvent = 0;                       /* Index on events */
    XPROGRAM_ID     tempProgId = XPROGRAM_ID_ILLEGAL;       /* Temporary Prog Id for treatment */
    XBOOL           foundEventSecondLimitOfGap = XFALSE;    /* If found the second limit of Gap in one of the gap intervals */
    XPROGRAM_ID     validProgId = XPROGRAM_ID_ILLEGAL;      /* Valid prog Id in an interval */
    int             validIndexOnEvent = RB_MAX_INTERVALS;   /* Index of the valid prog id in this interval */

    for (*pIntervalEndTreatmentForSecondLimit = (intervalStartGap-1); *pIntervalEndTreatmentForSecondLimit >= 0;
                                                                      (*pIntervalEndTreatmentForSecondLimit)--) {


        foundEventSecondLimitOfGap = XFALSE;

        /* What's the pvr_index of the valid event ? */
        if (stat == X_OK)
            stat = RbGetHigherEventInInterval(pArray[*pIntervalEndTreatmentForSecondLimit], &validProgId, &validIndexOnEvent);

        /* Loop in all the events of this interval */
        /* Do not look at the flag "Valid" */

        for (indexOnEvent = 0; indexOnEvent < RB_MAX_EVENTS_IN_INTERVAL; indexOnEvent++) {

            if (stat == X_OK)
                RbFindByIndexEventNotValidInInterval(pArray[*pIntervalEndTreatmentForSecondLimit], &tempProgId, &indexOnEvent);

                if (indexOnEvent > validIndexOnEvent) {
                    /* no need to continue the search, the valid event has a higher priority */
                    break;
                }

                if (tempProgId == eventSecondLimitOfGap) {
                    /* restore it */
                    pArray[*pIntervalEndTreatmentForSecondLimit].event[indexOnEvent].valid = XTRUE;
                    foundEventSecondLimitOfGap = XTRUE;
                    break;
                }

        } /* end of for event */

        if (foundEventSecondLimitOfGap == XFALSE) {
            break;
        }

    } /* end of for interval after the gap */

    /* *pIntervalEndTreatmentForSecondLimit is the interval before the first event */
    /* But if the loop reached the start, must update the pvr_index */
    if (foundEventSecondLimitOfGap == XTRUE) {
        *pIntervalEndTreatmentForSecondLimit = 0;
    }

    return RB_STAT(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbDisplayArray( _in_    RBIntervalElement   *pArray) {
/*!<
    \Description:  Debug Display of the array of intervals
    \Parameters:
        \- RBIntervalElement* : pointer to the array to display.
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbDisplayArray")
    XSTATUS         stat = X_OK;            /* status */
#ifdef PSC_DEBUG_ON
    int             indexOnInterval = 0;    /* pvr_index on the intervals */
    int             indexOnEvent = 0;       /* pvr_index on the events */
    XSTRING         str[30];                /* string to print the states */
    XPROGRAM_ID     progId = XPROGRAM_ID_ILLEGAL;
    int             progIdIndex = 0;
#endif

    /* if the array is not allocated returns an error */
    XDEBUG_ASSERT (pArray != XNULL);
    UNUSED_ARG(*pArray)

#ifdef PSC_DEBUG_ON

    XDEBUG_HIGH_REPORT_1(0u,"\n\nDisplay of The Array of Intervals for Cut and Save Process, size:%d\n", RbNumIntervalsInArray);
    /* loop in all the intervals */
    for (indexOnInterval=0; indexOnInterval < RbNumIntervalsInArray; indexOnInterval++) {
        XDEBUG_HIGH_REPORT_3(0u,"Interval: %d, Offset: %d, Offset(Min): %d \n", indexOnInterval, pArray[indexOnInterval].startIntervalOffset, pArray[indexOnInterval].startIntervalOffset/MILI_PER_MIN);
        /* loop in all the events */
        /* - 1 - Print All the valid Events */
        for (indexOnEvent=0; pArray[indexOnInterval].event[indexOnEvent].state!=E_RECORD_STATE_LAST; indexOnEvent++) {
            if ((pArray[indexOnInterval].event[indexOnEvent].state!=E_RECORD_STATE_UNDEF)
                &&(pArray[indexOnInterval].event[indexOnEvent].valid!=XFALSE)) {
                switch (pArray[indexOnInterval].event[indexOnEvent].state) {
                    case E_RECORD_STATE_SGT:
                        strcpy ((char*)str, "SGT");
                        break;
                    case E_RECORD_STATE_EGT:
                        strcpy ((char*)str, "EGT");
                        break;
                    case E_RECORD_STATE_BODY:
                        strcpy ((char*)str, "BODY");
                        break;
                    case E_RECORD_STATE_SREX:
                        strcpy ((char*)str, "SREX");
                        break;
                    case E_RECORD_STATE_EREX:
                        strcpy ((char*)str, "EREX");
                        break;
                    case E_RECORD_STATE_PAST_EGT:
                        strcpy ((char*)str, "END");
                        break;
                    default:
                        break;
                }
            XDEBUG_HIGH_REPORT_4(0u,"    %d Event: %d, State: %s, Valid: %d \n", indexOnEvent,
                                                            pArray[indexOnInterval].event[indexOnEvent].progId,
                                                            str,
                                                            pArray[indexOnInterval].event[indexOnEvent].valid);
            }
        }
        /* - 2 - Print All the no valid Events */
        for (indexOnEvent=0; pArray[indexOnInterval].event[indexOnEvent].state!=E_RECORD_STATE_LAST; indexOnEvent++) {
            if ((pArray[indexOnInterval].event[indexOnEvent].state!=E_RECORD_STATE_UNDEF)
                &&(pArray[indexOnInterval].event[indexOnEvent].valid!=XTRUE)) {
                switch (pArray[indexOnInterval].event[indexOnEvent].state) {
                    case E_RECORD_STATE_SGT:
                        strcpy ((char*)str, "SGT");
                        break;
                    case E_RECORD_STATE_EGT:
                        strcpy ((char*)str, "EGT");
                        break;
                    case E_RECORD_STATE_BODY:
                        strcpy ((char*)str, "BODY");
                        break;
                    case E_RECORD_STATE_SREX:
                        strcpy ((char*)str, "SREX");
                        break;
                    case E_RECORD_STATE_EREX:
                        strcpy ((char*)str, "EREX");
                        break;
                    case E_RECORD_STATE_PAST_EGT:
                        strcpy ((char*)str, "END");
                        break;
                    default:
                        break;
                    }
                XDEBUG_HIGH_REPORT_4(0u,"    %d Event: %d, State: %s, Valid: %d \n", indexOnEvent,
                                                            pArray[indexOnInterval].event[indexOnEvent].progId,
                                                            str,
                                                            pArray[indexOnInterval].event[indexOnEvent].valid);
            }
        }
        /* - 3 - Print All the UNDEF */
        /*for (indexOnEvent=0; pArray[indexOnInterval].event[indexOnEvent].state!=E_RECORD_STATE_LAST; indexOnEvent++) {
            if (pArray[indexOnInterval].event[indexOnEvent].state==E_RECORD_STATE_UNDEF) {
                switch (pArray[indexOnInterval].event[indexOnEvent].state) {
                    case E_RECORD_STATE_UNDEF:
                        strcpy ((char*)str, "UNDEF");
                        break;
                }
            XDEBUG_HIGH_REPORT_4(0u,"    %d Event: %d, State: %s, Valid: %d \n", indexOnEvent,
                                                            pArray[indexOnInterval].event[indexOnEvent].progId,
                                                            str,
                                                            pArray[indexOnInterval].event[indexOnEvent].valid);
            }
        }*/
        XDEBUG_HIGH_REPORT_0(0u,"\n");
    }

    for (indexOnInterval=0; indexOnInterval < RbNumIntervalsInArray; indexOnInterval++) {
        /* loop in all the events */
        stat = RbGetHigherEventInInterval(pArray[indexOnInterval], &progId, &progIdIndex);
        XDEBUG_HIGH_REPORT_2(0u,"%d|%d", indexOnInterval, progId);
    }
            XDEBUG_HIGH_REPORT_0(0u,"\n");
#endif
    return RB_STAT(stat);
}



PKGFUNC XSTATUS RbUpdateStartingPoint ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGRAM_ID    ProgId,
                                        _in_ RECORD_STATE   rec_stat )
{

    XDEBUG_DEFINE_FUNC("RbUpdateStartingPoint")

    XSTATUS         stat = X_OK;
    XSTATUS         cat_lock_stat = X_OK;
    XSTATUS         handle_stat = X_ERROR;
    XPROGHANDLE     prog_handle;
    XULONG          body_start_time;

    /* Lock catalog */
    if (stat == X_OK){
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    XDEBUG_LOW_REPORT_1(0u,"Inside prog id %d\n",ProgId );


    /* If cut point is body update the start time property to the start of body */
    if(rec_stat==E_RECORD_STATE_BODY)
    {
        XDEBUG_LOW_REPORT_0(0u,"CutPoint is BODY" );
        if (stat == X_OK) {
            handle_stat = XCATALOG_FindById (cat_handle,&prog_handle,ProgId);
            stat=handle_stat;
        }

        if (stat==X_OK)
        {
            stat = XCATALOG_GetPropNumber(
                        cat_handle,
                        prog_handle,
                        E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME,
                        &body_start_time );

            XDEBUG_LOW_REPORT_2(0u," BODY START TIME of prog %d is %d\n", ProgId, body_start_time );
        }
        if(stat==X_OK)
        {
            stat=XCATALOG_SetPropNumber(
                        cat_handle,
                        prog_handle,
                        E_XCATALOG_PROP_RECORD_TIME,
                        body_start_time );

            XDEBUG_LOW_REPORT_1(0u," Record Time is updated to %d\n", body_start_time );
        }

        if (handle_stat == X_OK)
            XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    }

    /* Unlock catalog */
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock(cat_handle);


    if (cat_lock_stat != X_OK)
        stat = cat_lock_stat;

    return stat;

}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbGetHigherEventInInterval( _in_    RBIntervalElement   interval,
                                            _out_   XPROGRAM_ID         *pProgId,
                                            _out_   int                 *pIndexOnEvent) {
/*!<
    \Description: Get the Higher Priority Event in an interval
                  Does NOT return the event if state is E_RECORD_STATE_PAST_EGT
    \Parameters:
        \- RBIntervalElement : Interval for the search
        \- XPROGRAM_ID: progId of the higher priority Event in this interval
        \- int: pvr_index on the event in the interval
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbGetHigherEventInInterval")
    XSTATUS         stat = X_OK;            /* status */
    int             tempIndexOnEvent = 0;       /* pvr_index on the events */

    /* Init */
    *pProgId = XPROGRAM_ID_ILLEGAL;
    *pIndexOnEvent = RB_MAX_EVENTS_IN_INTERVAL;

    /* check the interval validity */
    if (interval.startIntervalOffset == XDURATION_MAX)
        return X_ERROR;

    /* loop in all the intervals */
    /* Don't return a prog_id for the state E_RECORD_STATE_PAST_EGT, UNDEF or not Valid */
    for (tempIndexOnEvent=0; interval.event[tempIndexOnEvent].state != E_RECORD_STATE_LAST; tempIndexOnEvent++) {
        if ((interval.event[tempIndexOnEvent].state != E_RECORD_STATE_UNDEF) &&
            (interval.event[tempIndexOnEvent].state != E_RECORD_STATE_PAST_EGT) &&
            (interval.event[tempIndexOnEvent].valid == XTRUE)) { /* 4TH PROCESS */
            *pProgId = interval.event[tempIndexOnEvent].progId;
            *pIndexOnEvent = tempIndexOnEvent;
            break;
        }
    }

    return RB_STAT(stat);

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RbFindByIndexEventNotValidInInterval(   _in_     RBIntervalElement  interval,
                                                        _out_    XPROGRAM_ID        *pProgId,
                                                        _in_out_ int                *pIndexOnEvent) {
/*!<
    \Description: Find a not valid event in an interval
                  Does NOT return the event if state is E_RECORD_STATE_PAST_EGT
    \Parameters:
        \- RBIntervalElement : Interval for the search
        \- XPROGRAM_ID: found progId
        \- int: in: start pvr_index to find the evebt, out:pvr_index on the event
                    in the interval
    \Returns: X_OK on successful completion.
\*----------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC("RbFindByIndexEventNotValidInInterval")
    XSTATUS         stat = X_OK;            /* status */

    /* Init */
    *pProgId = XPROGRAM_ID_ILLEGAL;

    /* check the interval validity */
    if (interval.startIntervalOffset == XDURATION_MAX)
        return X_ERROR;

    /* loop in intervals */
    /* Don't return a prog_id for the state E_RECORD_STATE_PAST_EGT, UNDEF, Valid */
    for ( ; interval.event[*pIndexOnEvent].state != E_RECORD_STATE_LAST; (*pIndexOnEvent)++) {
        if ((interval.event[*pIndexOnEvent].state != E_RECORD_STATE_UNDEF) &&
            (interval.event[*pIndexOnEvent].state != E_RECORD_STATE_PAST_EGT) &&
            (interval.event[*pIndexOnEvent].valid == XFALSE)) {
            *pProgId = interval.event[*pIndexOnEvent].progId;
            break;
        }
    }

    /* If prog Id illegal, return an illegal pvr_index */
    if (*pProgId == XPROGRAM_ID_ILLEGAL)
        *pIndexOnEvent = RB_MAX_EVENTS_IN_INTERVAL;

    return RB_STAT(stat);

}

/*----------------------------------------------------------------------------*/
/* Will be substitued by a RCM function */
/*  1: event 2 has the higher priority */
/* -1: event 1 has the higher priority */
PRVFUNC int  RbComparePriority( _in_    RBEventElement  event1,
                                    _in_    RBEventElement  event2) {

    /* Higher Priority Body */
    if (event1.state == E_RECORD_STATE_BODY)
        return -1;

    if ((event1.state != E_RECORD_STATE_BODY) && (event2.state == E_RECORD_STATE_BODY))
        return 1;

    /* Then END Extension */
    if (event1.state == E_RECORD_STATE_EREX)
        return -1;

    if ((event1.state != E_RECORD_STATE_EREX) && (event2.state == E_RECORD_STATE_EREX))
        return 1;

    /* Then END Guard Time */
    if (event1.state == E_RECORD_STATE_EGT)
        return -1;

    if ((event1.state != E_RECORD_STATE_EGT) && (event2.state == E_RECORD_STATE_EGT))
        return 1;

    /* Then START Extension */
    if (event1.state == E_RECORD_STATE_SREX)
        return -1;

    if ((event1.state != E_RECORD_STATE_SREX) && (event2.state == E_RECORD_STATE_SREX))
        return 1;

    /* Then START Guard Time */
    if (event1.state == E_RECORD_STATE_SGT)
        return -1;

    if ((event1.state != E_RECORD_STATE_SGT) && (event2.state == E_RECORD_STATE_SGT))
        return 1;

    /* Else return event1 */
    return -1;
}
