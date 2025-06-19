/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  STB Parental Module                                 *
*  File Name           :  Parental.c                                          *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This File handled all the parental related scenario *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.8  $$Author:   latishg  $$Date:   Jun 08 2007 20:16:56  $ *
*                                                                             *
******************************************************************************/
#include <time.h>
#include "string.h"

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "stream.h"
#include "parental.h"
#include "blocked.h"
#include "onsim.h"
#include "system.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "diagnostics.h"
#include "streamstate.h"
#include "remotebook.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"
#ifdef FEATURE_NETWORK_LIVE_PAUSE_SUPPORT
#include "service_common.h"
#include "favourites.h"
#include "profile.h"
#include "servicequery.h"
#endif /* FEATURE_NETWORK_LIVE_PAUSE_SUPPORT */

/*For Logger*/
#include "applog.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params)  EPGE_PARENTAL_DBG(params)
#else
 #define EPGE_DBG(params)
#endif

#ifdef FEATURE_CONTENT_PREDICTION
#define MILLI_SECOND   1000
#endif

/*
    PARENTAL RATING RELATED STATES
*/

typedef enum
{
    WAITING_FOR_LOCKED_CHANNEL,
    WAITING_FOR_OVERRIDE,
    EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN,
    EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN
} CURR_EVENT_PARENTAL_LOCK_STATE;

typedef struct _LAST_PROCESSED_PARENTAL_EVENT_INFO
{
    DVB_EVENT_REF   event_ref;
    UBYTE           evt_rating;
    BOOLEAN         is_parental_problem;
} LAST_PROCESSED_PARENTAL_EVENT_INFO;

static UBYTE f_user_restriction = CA_USER_RESTRICTIONS_DISABLED;

/*
    In Sytem there has three types of parental handling:-
    1. Verifier based :Parental AV decodeding and resume is handled by verifier once Event Parental
       rating (through ECM)) excess set value (in verifier) . In this scenario also, Engine still
       handles some scenario like two min duration .
    2. SI parental based (Legacy) : Here parental handling depends on SI (EIT-PF). Here complete handling
       is handled by Engine . Engine will wait of EIT PF notification then fetch paretenal rating
       from event and compares the value set (in verifier).
    3. Middleware parental based : Here Casm has resposibilty to fetch parenatal rating from ECM Or
       Middleware fetch the parentating through EIT PF (SI) and passed it to Engine . Engine need to
       compare and apply the parental rating restriction . Engine does not need to
       know this parenatal rating is fetched through SI or ECM . This resposbility has been moved to
       core and casm to retrive the parental rating and pass it to Engine.
*/

/*This FD define Legacy SI based parental rating where verifier does not handle stop/resume A/V
  decoding. It completely handled by Engine from fetching pareantal rating,to applying restriction
  and controlling AV */
#define IS_SI_PARENTAL_ENABLED   ((CLIENT_IsParentalRatingNotHandledByCA() == TRUE) && \
                                   (CLIENT_IsParentalRatingHandledbyMW() == FALSE))


/* (CLIENT_IsParentalRatingHandledbyMW()) function  New middleware based parental rating where verifier does not handle stop/resume A/V
  decoding if parental rating exceds than set value  . This is handled by combined verifier , casm, core
  and Engine . Here parenatal rating extraction either from SI/ECM is done by middleware and Engine
  has to apply parental rating and control AV */

/*******************************Link List Implementation*****************************************/

typedef struct OVERRIDDEN_EVENT_INFO_
{
    DVB_EVENT_REF event;
    struct OVERRIDDEN_EVENT_INFO_ *next;
}OVERRIDDEN_EVENT_INFO;

static OVERRIDDEN_EVENT_INFO *f_overridden_evt_list_head = NULL;

static OVERRIDDEN_EVENT_INFO *f_overridden_RB_evt_list_head = NULL;

#ifdef FEATURE_CONTENT_PREDICTION
static ULONG f_predictionTimerId = INVALID_TIMER_ID;
#endif
/*******************************Link List Implementation*****************************************/

/*
    STATIC VARS
*/
NDS_TIME                        f_unlock_timeout                 = {0,0};
CURR_EVENT_PARENTAL_LOCK_STATE  f_curr_event_parental_lock_state = WAITING_FOR_LOCKED_CHANNEL;

static LAST_PROCESSED_PARENTAL_EVENT_INFO f_last_processed_parental_evt_info = {{0}, 0};

/* This the timer started for Waiting for EIT_PF TimeOut  */
static TIMEUTIL_TIMER f_Parental_timer = {0, NULL, NULL};

/*State to know whether PMT is updated after every new tune*/
static BOOLEAN f_is_PMT_Updated = FALSE;

/********************************   STATIC FUNCTIOINS   **********************************/

static void    SetTimeout(TAG private_data);
static void    ClearTimeout(void);
static BOOLEAN WithinTimeout(void);

#ifdef FEATURE_CONTENT_PREDICTION
static STATUS
    StartPredictionTuneRestartTimer(void);
static void
    ProcessPredictionTuneRestartTimerProc (_in_ TAG user_data);
#endif
static PARENTAL_STATUS HandleChannelChange(PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleValidPinEntry(void);
static PARENTAL_STATUS HandleFromStandby(void);
static PARENTAL_STATUS HandleSmartCardRemoval(void *payload);
static PARENTAL_STATUS HandleSmartCardReady(void *payload);
static PARENTAL_STATUS HandleRatingProblem(PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleUserRatingChange(void);
static PARENTAL_STATUS HandleEventChange(PL_PARENTAL_EVENT *payload);
static STATUS ManuallyOverrideParentalRating(void);
static STATUS AutoOverrideParentalRating(TAG private_data);
static STATUS ResetAll(void);

static STATUS EnableRestrictions(void);
static STATUS DisableRestrictions(void);

static void SetState (TAG private_data, CURR_EVENT_PARENTAL_LOCK_STATE state);
static CURR_EVENT_PARENTAL_LOCK_STATE GetState (void);

static PARENTAL_STATUS HandleSIParentalRatingOnNewPMTUpdates(void);
static PARENTAL_STATUS HandleSIParentalRatingOnChannelChange(_in_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleSIParentalRatingOnEventChange(_in_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleSIParentalRatingOnServiceRunning(_in_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleSIParentalRatingOnPlaybackStart(_in_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleSIParentalRatingOnLiveTune(_in_ PL_PARENTAL_EVENT *payload);

static STATUS HandleParentalRatingTimeOut(_in_ TIMEUTIL_TIMER *timer);
static STATUS StartParentalTimer(void);
static STATUS StopParentalTimer(void);
static BOOLEAN IsLastProcessedParentalEvt(_in_ DVB_EVENT_REF *curr_event, _in_ UBYTE parental_rating);
static void SelfPostParentalRatingProblem(_in_ TAG tag, _in_ DVB_EVENT_REF *evt_ref);
static STATUS OverrideParentalRating(_in_ TAG tag);
static STATUS CacheOverriddenEvent(void);
static BOOLEAN IsSameService(DVB_EVENT_REF *eventRef1,DVB_EVENT_REF *eventRef2);
static STATUS AddEventToOverriddenList(_out_ OVERRIDDEN_EVENT_INFO **list_head, _in_ DVB_EVENT_REF *currentEvent);
static STATUS UpdateEventToOverriddenList(OVERRIDDEN_EVENT_INFO **list_head, DVB_EVENT_REF *currentEvent);
static void ClearOverriddenEventCachedList(OVERRIDDEN_EVENT_INFO **list_head);
static BOOLEAN IsEventAlreadyOverridden(LOCATOR *evt_loc);
static OVERRIDDEN_EVENT_INFO *CreateNode(void);
static STATUS AddToList(OVERRIDDEN_EVENT_INFO **list_head, DVB_EVENT_REF *currentEvent);
static STATUS UpdateToList(OVERRIDDEN_EVENT_INFO **list_head, DVB_EVENT_REF *currentEvent);
static BOOLEAN IsInList(OVERRIDDEN_EVENT_INFO *list_head, DVB_EVENT_REF *currentEvent);
static void DeleteAllNodes(OVERRIDDEN_EVENT_INFO **list_head);
static BOOLEAN IsPRHandlingRequiredForCurrentEvent(void);
static void ResetLastProcessedParentalEvtInfo(void);
static STATUS HideAVComponents(_in_ TAG private_data, _in_ BOOLEAN hide, _in_ BOOLEAN force_stop);
static BOOLEAN IsEitPfAvailable(LOCATOR *loc);
static UBYTE GetEventParentRatingFromPaylod(_out_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleParentalRatingForChannelChange(_in_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleMWParentalRatingHandling(_in_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleMWParentalRatingOnLiveTune(_in_ PL_PARENTAL_EVENT *payload);
static PARENTAL_STATUS HandleMWParentalRatingOnPlaybackStart(_in_ PL_PARENTAL_EVENT *payload);
static BOOLEAN IsViewingProblem(_in_ UBYTE p_rating);
static BOOLEAN IsAvShownOnTimeOut(void);
static BOOLEAN IsPMTUpdated(void);
static ULONG GetDefaultTimeoutForTimer(void);
static BOOLEAN IsAvAllowedForFTAService(void);
static UBYTE *State2Str(_in_ CURR_EVENT_PARENTAL_LOCK_STATE state);
static UBYTE *ParentalEvent2Str(_in_ PARENTAL_EVENT event);

/****************Functions Internal To AppEngine ******************************/

PARENTAL_STATUS PARENTAL_Handler(PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS  status = PARENTAL_STATUS_ERROR;

    EPGE_ENTRY_DBG(("PARENTAL_Handler() "));
    EPGE_DBG(("PARENTAL_Handler() EVENT[%d] [%s] Event_id[%d] ",
                payload->event,
                ParentalEvent2Str(payload->event),
                payload->evt_ref.loc.evt_ref.event_id));

    switch(payload->event)
    {
        case PARENTAL_EVENT_CHANNEL_CHANGE:
            status = HandleChannelChange(payload);
            break;

        case PARENTAL_EVENT_NEW_PMT_UPDATE:
            if (IS_SI_PARENTAL_ENABLED)
            {
               status = HandleSIParentalRatingOnNewPMTUpdates();
            }
            else
            {
                /*MISRA*/
            }
            break;

        case PARENTAL_EVENT_EIT_PF_CHANGE:
            status = HandleEventChange(payload);
            break;

        case PARENTAL_EVENT_VALID_PIN_ENTRY:
            status = HandleValidPinEntry();
            break;

        case PARENTAL_EVENT_FROM_STANDBY:
            ResetLastProcessedParentalEvtInfo();
            if (IS_SI_PARENTAL_ENABLED)
            {
                status = HandleSIParentalRatingOnChannelChange(payload);
            }
            else
            {
                /*MISRA*/
            }
            status = HandleFromStandby();
            break;

        case PARENTAL_EVENT_SMART_CARD_RESET:
            status = HandleSmartCardRemoval(payload);
            break;

        case PARENTAL_EVENT_SMART_CARD_READY:
            status = HandleSmartCardReady(payload);
            break;

        case PARENTAL_EVENT_RATING_PROBLEM:
            status = HandleRatingProblem(payload);
            break;

        case PARENTAL_EVENT_USER_RATING_CHANGE:
            if (CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
            {
                ResetLastProcessedParentalEvtInfo();
                status = HandleParentalRatingForChannelChange(payload);
            }
            else
            {
                /*MISRA*/
            }

            status = HandleUserRatingChange();
            break;

        case PARENTAL_EVENT_SERVICE_RUNNING:
            if (IS_SI_PARENTAL_ENABLED)
            {
                status = HandleSIParentalRatingOnServiceRunning(payload);
            }
            else
            {
                /*MISRA*/
            }
            break;

        case PARENTAL_EVENT_SERVICE_UNAVAILABLE:
            /*If the PAT/PMT is unavailable, clear the EIT PF timer if running in background.
            * This is to avaoid notifying EPG parental problem when PAT/PMT is unavailable*/
            if (IS_SI_PARENTAL_ENABLED)
            {
                status = StopParentalTimer();
            }
            else
            {
                /*MISRA*/
            }
            break;

        case PARENTAL_EVENT_MW_PARENTAL_RATING:
            if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
            {
                status = HandleMWParentalRatingHandling(payload);
            }
            else
            {
                /*MISRA*/
            }
            break;
        default:
            EPGE_ERROR_DBG((" PARENTAL_Handler :: Invalid Event "));
            break;
    }

    EPGE_DBG(("PARENTAL_Handler() status[%d]", status));
    EPGE_EXIT_DBG(("PARENTAL_Handler() "));
    return status;
}

void PARENTAL_Init(void)
{
    #ifdef CLIENT_PARENTAL_HANDLE_BY_MW
    #ifndef CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA
    #error "if CLIENT_PARENTAL_HANDLE_BY_MW defined Then CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA should be defined"
    #endif
    #endif

    #ifdef CLIENT_PARENTAL_HANDLE_BY_MW
    #ifdef CLIENT_DEFAULT_SI_PARENTAL_EITPF_TIMEOUT
    #error "if CLIENT_PARENTAL_HANDLE_BY_MW defined Then CLIENT_DEFAULT_SI_PARENTAL_EITPF_TIMEOUT should not be defined"
    #endif

    #ifdef CLIENT_SI_PARENTAL_SHOW_AV_ON_EITPF_TIMEOUT
    #error "if CLIENT_PARENTAL_HANDLE_BY_MW defined Then CLIENT_SI_PARENTAL_SHOW_AV_ON_EITPF_TIMEOUT should not be defined"
    #endif

    #ifdef CLIENT_ENABLE_SI_PARENTAL_RATING_FOR_FTA_SERVICE
    #error "if CLIENT_PARENTAL_HANDLE_BY_MW defined Then CLIENT_ENABLE_SI_PARENTAL_RATING_FOR_FTA_SERVICE should not be defined"
    #endif
    #endif
/*CLIENT_PARENTAL_HANDLE_BY_MW*/

}

BOOLEAN PARENTAL_IsParentalViewingProblem(void)
{
    BOOLEAN viewing_problem = FALSE;

    if (IS_SI_PARENTAL_ENABLED)
    {
        if (TRUE == IsAvAllowedForFTAService() || TRUE == IsPMTUpdated())
        {
            viewing_problem = f_last_processed_parental_evt_info.is_parental_problem;
        }
    }
    else if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        viewing_problem = f_last_processed_parental_evt_info.is_parental_problem;
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("PARENTAL_IsParentalViewingProblem:is_parental_problem[%d]", viewing_problem));
    return viewing_problem;
}

void PARENTAL_ClearParentalViewingProblem(void)
{
    PARENTAL_ClearParentalTimer();
    f_last_processed_parental_evt_info.is_parental_problem = FALSE;
    EPGE_DBG(("PARENTAL_ClearParentalViewingProblem:make parental problem as false"));
}

BOOLEAN PARENTAL_IsWaitingForOverride(void)
{
    BOOLEAN waiting = FALSE;

    EPGE_ENTRY_DBG(("PARENTAL_IsWaitingForOverride() "));

    if (GetState() == WAITING_FOR_OVERRIDE)
    {
        waiting = TRUE;
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("PARENTAL_IsWaitingForOverride() waiting[%d]", waiting));
    EPGE_EXIT_DBG(("PARENTAL_IsWaitingForOverride() "));

    return waiting;
}

void PARENTAL_ClearParentalTimer(void)
{
    StopParentalTimer();
}

void PARENTAL_HandleStreamStop(TAG private_data)
{
    CURR_EVENT_PARENTAL_LOCK_STATE state = GetState();

    EPGE_DBG(("PARENTAL_HandleStreamStop"));

    if ((state == EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN) ||
        (state == EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN))
    {
        SetTimeout(private_data);
    }

    PARENTAL_ClearParentalViewingProblem();

    SetState(private_data, WAITING_FOR_LOCKED_CHANNEL);

    EPGE_EXIT_DBG(("PARENTAL_HandleStreamStop"));
}

/****************************Static Functions *************************************/

STATUS HideAVComponents(_in_ TAG private_data, _in_ BOOLEAN hide, _in_ BOOLEAN force_stop)
{
    STATUS status = OK;
    XCONNECTION decoder_xconn = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XSTATUS xstatus = XSTATUS_ERROR;
    static BOOLEAN is_decoding_stopped =  FALSE;

    EPGE_ENTRY_DBG(("HideAVComponents"));

    EPGE_DBG(("HideAVComponents: hide[%d]", hide));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx((CONTEXT_ID)(ULONG)private_data, &decoder_xconn, &stream_type);
    EPGE_DBG(("HideAVComponents: ENGAPIStreamStateGetCurrentDecoderInfo() returned status [%d],"
                " current decoder_xconn [%d], stream_type [%d]", xstatus, decoder_xconn, stream_type));

    /*
     * In card removel case, with irrespective of stream status, we need to call stop
     * decoding to avoid the few seconds video display while insert it back.
     */
    if (xstatus == XSTATUS_OK)
    {
        if (TRUE == hide)
        {
            if ((TRUE == force_stop) || (stream_type != STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                status = STREAM_HideAVComponents(private_data, AV_BLOCK_REQ_MODULE_PARENTAL, TRUE);
                is_decoding_stopped = TRUE;
            }
        }
        else
        {
            if ((TRUE == is_decoding_stopped) || (stream_type !=  STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                status = STREAM_HideAVComponents(private_data, AV_BLOCK_REQ_MODULE_PARENTAL, FALSE);
                is_decoding_stopped = FALSE;
            }
        }
    }
    EPGE_DBG(("HideAVComponents: STREAM_HideAVComponents status [%d] is_decoding_stopped[%d]",
            status, is_decoding_stopped));

    EPGE_EXIT_DBG(("HideAVComponents with status [%d]", status));
    return status;
}

STATUS PARENTAL_GetUserRetriction(UBYTE *user_restrictions)
{
    STATUS status = ERROR;
    GCA_STATUS gca_status;

/*  Note : Since CLIENT_AreUserRestrictionsManagedByMW is enabled ,
     Verifier will not allow the disable the restriction . Restriction
     from verifier could be used only if Card Pin is used
*/
    if (CLIENT_AreUserRestrictionsManagedByMW() == FALSE)
    {
        if (GCA_OK == (gca_status = APICaUserRequestRestrictionsStatus(user_restrictions)))
        {
            status = OK;
        }
    }
    else
    {
      *user_restrictions = f_user_restriction;
      status = GCA_OK;
    }

    EPGE_DBG(("PARENTAL_IsUserRetrictionEnabled: status %d gca_status %d restriction Enabled [%d] ",
        status, gca_status, *user_restrictions ));
    return status;
}

 /****************************************************************************
 *
 *  Function Name : SetTimeout
 *  Description   : Sets a time CLIENT_ParentalRatingOverrideTimeout() in the
                    future and stores to be checked later.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
static void SetTimeout(TAG private_data)
{
    LONG timeout;
    BOOLEAN update = FALSE;

    EPGE_DBG(("SetTimeout() called"));

    if (OK == VIDEOGUARD_IsSystemStateUpdateRequired(private_data, &update) &&
        (TRUE == update))
    {
        TIMEUTIL_GetUtcNdsCurrentTime(&f_unlock_timeout);
        timeout = CLIENT_ParentalRatingOverrideTimeout();
        EPGE_DBG(("SetTimeout() timeout %d", timeout));
        APIAddSecondsToNdsTime(&f_unlock_timeout, timeout);
    }
}

/****************************************************************************
 *
 *  Function Name : ClearTimeout
 *  Description   : Sets f_unlock_timeout to the current time. This will
 *                  mean that if it is checked it will identify a timeout.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
static void ClearTimeout()
{
    EPGE_DBG(("ClearTimeout() timeout value is reset to current time"));
    TIMEUTIL_GetUtcNdsCurrentTime(&f_unlock_timeout);
    /* Go one second back in time so that timeout is garenteed to happen. */
    f_unlock_timeout.mutc--;
}

/****************************************************************************
 *
 *  Function Name : WithinTimeout
 *  Description   : Checks to see if the timeout has occurred.
 *
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : TRUE is we are within the timeout.
 *                  FALSE otherwise.
 *
 ******************************************************************************/
static BOOLEAN WithinTimeout()
{
    NDS_TIME current_time;
    BOOLEAN withintime = FALSE;

    LONG timediff = 0;
    TIMEUTIL_GetUtcNdsCurrentTime(&current_time);

    EPGE_DBG(("WithinTimeout()current time[sec:%u mjd:%u] unlock time[sec:%u mjd:%u]",
            current_time.mutc, current_time.mjd, f_unlock_timeout.mutc, f_unlock_timeout.mjd));

    timediff = APPBASE_TimeDiff(f_unlock_timeout, current_time);
    if(timediff > 0)
    {
        withintime = TRUE;
    }
    else
    {
        /*MISRA*/
    }
    EPGE_DBG(("WithinTimeout() withintime [%s]",withintime?"TRUE":"FALSE"));

    /* Return TRUE if the timeout hasn't occurred. */
    return (withintime);
}


/***********************************************************************************************
 *
 *  Function Name : HandleChannelChange
 *  Description   : Handles Channel change. In such a case 3 steps are required:
 *                  1. If the state is  EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN then
 *                     set the timeout to 2 minutes from current time. (SetTimeout())
 *                  2. Enable the restriction for every channel change.
 *                  3. Set the state to WAITING_FOR_LOCKED_CHANNEL for every channel change.
 *
 *     Engine should not enable restrictions during VOD channel change.
 *     Since VOD services are not part of BAT services and we are hard coding the original network
 *     ID for VOD service to 0xFFF1 in client.h
 *     So we have to handle the same in here.
 *     To handle the it we can put a check for
 *     1. If FEATURE_CABLE_VOD should be defined
 *     2. If (1) True then compare the Original network ID with VOD service network ID.
 *     If it match then don’t call EnableRestrictions(),
 *     If (1) & (2) fails, go for enable restriction as usual
 *
 *  Arguments In  : evt_loc
 *
 *  Modifies      : None
 *  Returns       : PARENTAL_STATUS_OK if Channel change is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/

static PARENTAL_STATUS HandleChannelChange(PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS ret_status = PARENTAL_STATUS_ERROR;
    BOOLEAN enable_restrictions = TRUE;
    BOOLEAN update = FALSE;
    STATUS status = ERROR;

    status = VIDEOGUARD_IsSystemStateUpdateRequired(payload->private_data, &update);

#ifdef FEATURE_CONTENT_PREDICTION
    if (TRUE == update)
    {
         StartPredictionTuneRestartTimer();
    }
#endif
    if ((EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN == GetState()) ||
        (EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN == GetState()))
    {
        if (OK == status)
        {
            if (TRUE == update)
            {
                SetTimeout(payload->private_data);
            }
            else
            {
            /* This case is to handle the scenario where PiP is high parental and tries to enable
                restrictions. This will enable restriction in main as well. To avoid this, we do not
                enable restriction during channel change for PiP if we are already in overridden state */
                enable_restrictions = FALSE;
                ret_status = PARENTAL_STATUS_OK;
            }
        }
    }
    else
    {
        /*MISRA*/
    }

#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
    if (payload->evt_ref.loc.srv_ref.original_network_id == CLIENT_GetNITCableVODotherNetworkId())
    {
        enable_restrictions=FALSE;
        ret_status = PARENTAL_STATUS_OK;
        EPGE_DBG(("HandleChannelChange() not called in HandleChannelChange() bcz of VOD service"));
    }
    else
    {
        EPGE_DBG(("HandleChannelChange() VOD other netword id is not matched and will enbale restriction for VOD service"));
    }
#endif /* FEATURE_CABLE_VOD */
#ifdef FEATURE_NETWORK_LIVE_PAUSE_SUPPORT
    if (!IsEitPfAvailable(&payload->evt_ref))
    {
        enable_restrictions = FALSE;
        ret_status = PARENTAL_STATUS_OK;
        EPGE_DBG(("HandleChannelChange(): set enable_restrictions to FALSE"));
    }
#endif

    if (enable_restrictions == TRUE)
    {
        if (OK == EnableRestrictions())
        {
            ret_status = PARENTAL_STATUS_OK;
            SetState(payload->private_data, WAITING_FOR_LOCKED_CHANNEL);
        }
        else
        {
            /*MISRA*/
        }
    }
    else
    {
        EPGE_DBG(("HandleChannelChange() enable_restrictions:%d", enable_restrictions));
    }

/* The below needs to be handled only for primary context */
    if ((OK == status) && (TRUE == update))
    {
        /*Clear overidden RB eventlist on channel change */
        if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
        {
            ClearOverriddenEventCachedList(&f_overridden_RB_evt_list_head);
        }

        /* ULive02385381: EIT-PF will not be present for Newtwork playback. Don't
        call HandleSIParentalRatingOnChannelChange */
        if (TRUE == CLIENT_IsParentalRatingNotHandledByCA())
        {
            ResetLastProcessedParentalEvtInfo();
            ret_status = HandleParentalRatingForChannelChange(payload);

        }
    }
    return ret_status;
}

/***********************************************************************************************
 *
 *  Function Name : IsEitPfAvailable
 *  Description   : If FEATURE_NETWORK_LIVE_PAUSE_SUPPORT is enabled and service belong to IP then
 *                  it means network playback is happening. In this case return FALSE as
 *                  EIT PF will not be present.
 *  Arguments In  : service loc
 *
 *  Modifies      : None
 *  Returns       : BOOLEAN value
 *
 **********************************************************************************************/
static BOOLEAN IsEitPfAvailable(LOCATOR *loc)
{
    BOOLEAN is_available = TRUE;
#ifdef FEATURE_NETWORK_LIVE_PAUSE_SUPPORT
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    if ((OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(loc, &epg_serv_info))
            && (IS_IP_DELIVERY(epg_serv_info.hybrid_serv_info.delivery_type)))
    {
        is_available = FALSE;
    }
#endif
    return is_available;
}

/***********************************************************************************************
 *
 *  Function Name : HandleValidPinEntry
 *  Description   : Handles the event when a valid PIN is entered by user to override parental rating.
 *                  This is the case of manually overriding the parental rating:
 *                  1. Set the state to EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN
 *                  2. Disable the restrictions
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : PARENTAL_STATUS_OK if PIN entry is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/
static PARENTAL_STATUS HandleValidPinEntry()
{
    PARENTAL_STATUS status = PARENTAL_STATUS_ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    TAG private_data = 0;

    if(OK == ManuallyOverrideParentalRating())
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(NULL,&stream_type);
        /* don't add playback event to cache list.*/
        if(stream_type != STREAM_TYPE_PLAYBACK)
        {
            CacheOverriddenEvent();
        }

        status = PARENTAL_STATUS_OK;
    }
    else
    {
        /*MISRA*/
    }

    if(CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
    {
        if (OK == VIDEOGUARD_GetDefaultPrivateData(&private_data))
        {
            OverrideParentalRating(private_data);
            VIDEOGUARD_PostClearScreenMessage(private_data);
        }
    }
    else
    {
        /*MISRA*/
    }
    return status;
}

/***********************************************************************************************
 *
 *  Function Name : HandleFromStandby
 *  Description   : Handles the event STB comes out from standby mode.
 *                  In this case we:
 *                  1. Clear the timeout.
 *                  2. Set the state to original (WAITING_FOR_LOCKED_CHANNEL).
 *                  3. Enable the restrictions.
 *                  All these steps are wrapped in a ResetAll( ) function
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : PARENTAL_STATUS_OK if event is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/
static PARENTAL_STATUS HandleFromStandby()
{
    PARENTAL_STATUS status = PARENTAL_STATUS_ERROR;

    if(OK == ResetAll())
    {
        if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
        {
            ClearOverriddenEventCachedList(&f_overridden_evt_list_head);
            ClearOverriddenEventCachedList(&f_overridden_RB_evt_list_head);
            EPGE_DBG(("HandleFromStandby() clearing RB cache list"));
        }
        status = PARENTAL_STATUS_OK;
    }
    else
    {
        /*MISRA*/
    }

    return status;
}

/***********************************************************************************************
 *
 *  Function Name : HandleSmartCardReady
 *  Description   : Handles the event when smart card is ready.
 *                  In this case we need to validate SI parental rating.
 *
 *
 *  Arguments In  : void *payload
 *
 *  Modifies      : None
 *  Returns       : PARENTAL_STATUS_OK if event is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/
static PARENTAL_STATUS HandleSmartCardReady(void *payload)
{
    PARENTAL_STATUS status = PARENTAL_STATUS_OK;

    if(CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
    {
        ResetLastProcessedParentalEvtInfo();
        /*Only need to handle SI based parental rating
         As for MG parental rating , wait for notification and
         then take action */
        if (FALSE == CLIENT_IsParentalRatingHandledbyMW())
        {
            status = HandleSIParentalRatingOnChannelChange(payload);
        }
    }
    else
    {
        /*MISRA*/
    }

    return status;
}


/***********************************************************************************************
 *
 *  Function Name : HandleSmartCardRemoval
 *  Description   : Handles the event when smart card is removed.
 *                  In this case we:
 *                  1. Clear the timeout.
 *                  2. Set the state to original (WAITING_FOR_LOCKED_CHANNEL).
 *                  3. Enable the restrictions.
 *                  All these steps are wrapped in a ResetAll( ) function
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : PARENTAL_STATUS_OK if event is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/
static PARENTAL_STATUS HandleSmartCardRemoval(void *payload)
{
    ULONG scrambledStreams = 0x00;
    PARENTAL_STATUS status = PARENTAL_STATUS_ERROR;

    /*Clear overidden RB event list and overidded DVB event list on card removal*/
    if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
    {
        ClearOverriddenEventCachedList(&f_overridden_evt_list_head);
        ClearOverriddenEventCachedList(&f_overridden_RB_evt_list_head);
        EPGE_DBG(("HandleSmartCardRemoval() clearing RB cache list"));
    }
    else
    {
        /*MISRA*/
    }


    if (CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
    {
        if (OK == APICaIsCurrentServiceScrambled(&scrambledStreams))
        {
            if ((scrambledStreams & CA_STREAM_TYPE_VIDEO_MASK)\
                || (scrambledStreams & CA_STREAM_TYPE_AUDIO_MASK))
            {
                HideAVComponents(((PL_PARENTAL_EVENT *)payload)->private_data, TRUE,TRUE);
            }
        }

        if(TRUE == CLIENT_IsParentalRatingHandledbyMW())
        {
          status = HandleMWParentalRatingHandling(payload);
        }

        if ((IS_SI_PARENTAL_ENABLED) && (CLIENT_IsSIParentalRatingEnabledForFTAService() == TRUE))
        {
            ResetLastProcessedParentalEvtInfo();
            status = HandleSIParentalRatingOnChannelChange(payload);
        }
    }

    if (OK == ResetAll())
    {
        status = PARENTAL_STATUS_OK;
    }
    else
    {
        /*MISRA*/
    }

    return status;
}

static BOOLEAN IsEventAlreadyOverridden(LOCATOR *evt_loc)
{
    BOOLEAN is_evt_found = FALSE;
    LOCATOR locator      = { 0 };

    EPGE_DBG(("IsEventAlreadyOverridden()"));

    if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
    {
        if (LOCATOR_TYPE_XTV_EVENT == evt_loc->loc_type)
        {
            EPGE_DBG(("IsEventAlreadyOverridden() LOCATOR_TYPE_XTV_EVENT"));
            ENGAPIXtvEimGetXTVEventSchedulerEventLocator(evt_loc, &locator);
        }
        else
        {
            locator = *evt_loc;
            EPGE_DBG(("IsEventAlreadyOverridden() LOCATOR_TYPE_DVB_EVENT"));
        }

        EPGE_DBG(("IsEventAlreadyOverridden: Loc[%d:%d:%d:%d]",
                locator.loc.evt_ref.event_id,
                locator.loc.evt_ref.service_id,
                locator.loc.evt_ref.transport_stream_id,
                locator.loc.evt_ref.original_network_id));

        is_evt_found = IsInList(f_overridden_RB_evt_list_head, &(locator.loc.evt_ref));
        EPGE_DBG(("IsEventAlreadyOverridden()RB list is_evt_found =[%d]", is_evt_found));

        if (FALSE == is_evt_found)
        {
            is_evt_found = IsInList(f_overridden_evt_list_head, &(locator.loc.evt_ref));
            EPGE_DBG(("IsEventAlreadyOverridden() Event List is_evt_found =[%d]", is_evt_found));
        }
    }

    return is_evt_found;
}

/***********************************************************************************************
 *
 *  Function Name : HandleRatingProblem
 *  Description   : Handles the event when a rating problem is received from CORE.
 *                  In this case the action depends on whether we are Within Timeout or not:
 *                  If within time out:
 *                  1. Automatically override the parental rating (without viewer intervention)
 *                  else
 *                  1. Notify the Application that a problem has occured.
 *                  2. Set the state appropriately (WAITING_FOR_OVERRIDE).
 *  Arguments In  : None
 *
 *  Returns       : PARENTAL_STATUS_OK if event is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/

static PARENTAL_STATUS HandleRatingProblem(PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS status = PARENTAL_STATUS_ERROR;
    UBYTE rating = 0;

#ifdef FEATURE_CONTENT_PREDICTION
    BOOLEAN update = FALSE;
    status = VIDEOGUARD_IsSystemStateUpdateRequired(payload->private_data, &update);
    if (TRUE == update)
    {
        if (INVALID_TIMER_ID != f_predictionTimerId)
        {
            TIMERUTIL_StopTimer(f_predictionTimerId);
            f_predictionTimerId = INVALID_TIMER_ID;
        }
    }
#endif

    /*
         if parental handle is handled by Middlware, then take a rating from context.
         Otherwise take the Rating from SI because Project Like DBS rely on SI rating
         Specific service .
    */
    if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        VIDEOGUARD_GetParentalRating(payload->private_data, &rating);
    }
    else
    {
        rating = GetEventParentRatingFromPaylod(payload);
    }
    EPGE_DBG(("HandleRatingProblem() rating[%d]", rating));

    if (WAITING_FOR_LOCKED_CHANNEL == GetState())
    {
        if((WithinTimeout()&& (rating  < CLIENT_GetRatingForForcedCAPIN())) ||
            (IsEventAlreadyOverridden(&(payload->evt_ref))))
        {
            if(OK == AutoOverrideParentalRating(payload->private_data))
            {
                if(CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
                {
                    OverrideParentalRating(payload->private_data);
                }
                status = PARENTAL_STATUS_OK;
            }
            else
            {
                /*MISRA*/
            }
        }
        else
        {
            SetState(payload->private_data, WAITING_FOR_OVERRIDE);
            status = PARENTAL_STATUS_REPORT_PROBLEM;
        }
    }
    else if( EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN == GetState() ||
                EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN == GetState() )
    {
        if(OK == AutoOverrideParentalRating(payload->private_data))
        {
            if(CLIENT_IsParentalRatingHandledbyMW() == TRUE)
            {
                OverrideParentalRating(payload->private_data);
            }
            status = PARENTAL_STATUS_OK;
        }
        else
        {
            /*MISRA*/
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleRatingProblem() Unhandled state:%d", GetState()));
    }

    return status;
}

/***********************************************************************************************
 *
 *  Function Name : HandleUserRatingChange
 *  Description   : Handles the changes to parental rating setting by user.
 *                 In this case we:
 *                  1. Clear the timeout.
 *                  2. Set the state to original (WAITING_FOR_LOCKED_CHANNEL).
 *                  3. Enable the restrictions.
 *                  All these steps are wrapped in a ResetAll( ) function
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : PARENTAL_STATUS_OK if event is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/

static PARENTAL_STATUS HandleUserRatingChange(void)
{
    PARENTAL_STATUS status = PARENTAL_STATUS_ERROR;

    if(OK == ResetAll())
    {
        status = PARENTAL_STATUS_OK;
    }
    else
    {
        /*MISRA*/
    }

    return status;
}

/*This function will check whether SI Parental Handling is required for current event or not.
 If SI Parental rating is hadled for FTA also this function will always return TRUE, else if current event
 is scrambled it will return TRUE and if current event is FTA it wll return FALSE*/
static BOOLEAN IsPRHandlingRequiredForCurrentEvent(void)
{
    BOOLEAN is_parental_rating = FALSE;

    if (IS_SI_PARENTAL_ENABLED)
    {
        if((IsAvAllowedForFTAService() == TRUE)  || (IsPMTUpdated() == FALSE) || \
           (VIDEOGUARD_IsCurrentServiceScrambled() == TRUE))
        {
            is_parental_rating = TRUE;
        }
    }
    else if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        if((IsAvAllowedForFTAService() == TRUE) || (VIDEOGUARD_IsCurrentServiceScrambled() == TRUE))
        {
            is_parental_rating = TRUE;
        }
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("IsPRHandlingRequiredForCurrentEvent f_is_PMT_Updated = %d is_parental_rating = [%s] ",
               f_is_PMT_Updated, is_parental_rating ? "TRUE":"FALSE"));
    return is_parental_rating;
}

/***********************************************************************************************
 *
 *  Function Name : HandleEventChange
 *  Description   :
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : PARENTAL_STATUS_OK if event is handeled properly.
 *                  PARENTAL_STATUS_ERROR otherwise.
 *
 **********************************************************************************************/
static PARENTAL_STATUS HandleEventChange(PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS status = PARENTAL_STATUS_ERROR;
    BOOLEAN enable_restrictions = TRUE;

    EPGE_DBG(("HandleEventChange()"));

    if(NULL != payload)
    {
        if (IS_SI_PARENTAL_ENABLED)
        {
            status = HandleSIParentalRatingOnEventChange(payload);
        }
        else
        {
            /*Its a CA basedproject so take care of already overridden events*/
            /*If event has been already overridden then dont enable restrictions again.*/
            if (TRUE == IsEventAlreadyOverridden(&(payload->evt_ref)))
            {
                enable_restrictions = FALSE;
                status = PARENTAL_STATUS_OK;
            }
        }

#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
        if(payload->evt_ref.loc.evt_ref.original_network_id == CLIENT_GetNITCableVODotherNetworkId())
        {
            enable_restrictions=FALSE;
            status = PARENTAL_STATUS_OK;
            EPGE_DBG(("EnableRestrictions() not called in HandleChannelChange() bcz of VOD service"));
        }
        else
        {
            EPGE_DBG(("HandleEventChange() VOD other netword id is not matched and will enbale restriction for VOD service"));
        }
#endif /* End FEATURE_CABLE_VOD */

        if(enable_restrictions == TRUE)
        {
            if(OK == EnableRestrictions())
            {
                status = PARENTAL_STATUS_OK;
            }
            else
            {
                /*MISRA*/
            }
        }
        else
        {
            /*MISRA*/
        }

        SetState(payload->private_data, WAITING_FOR_LOCKED_CHANNEL);
    }
    else
    {
        EPGE_ERROR_DBG(("HandleEventChange: Invalid parameter"));
    }
    return status;
}
/***********************************************************************************************
 *
 *  Function Name : ManuallyOverrideParentalRating
 *  Description   : Manually override the parental rating
 *                  1. Set the state to EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN
 *                  3. Disable the restrictions.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : OK if succesfully disabled the restictions.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS ManuallyOverrideParentalRating()
{
    STATUS status = ERROR;
    TAG private_data = 0;

    if (OK == VIDEOGUARD_GetDefaultPrivateData(&private_data))
    {
        SetState(private_data, EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN);
        status = DisableRestrictions();
    }

    return status;
}


/***********************************************************************************************
 *
 *  Function Name : AutoOverrideParentalRating
 *  Description   : Automatically override the parental rating
 *                  1. Set the state to EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN
 *                  2. Disable the restrictions.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : OK if succesfully disabled the restictions.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS AutoOverrideParentalRating(TAG private_data)
{
    STATUS status = ERROR;

    SetState(private_data, EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN);
    status = DisableRestrictions();

    return status;
}


/***********************************************************************************************
 *
 *  Function Name : ResetAll
 *
 *  Description   : 1. Clear the timeout.
 *                  2. Set the state to original (WAITING_FOR_LOCKED_CHANNEL).
 *                  3. Enable the restrictions.
 *
 *  Arguments In  : None
 *  Modifies      : None
 *
 *  Returns       : OK if succesful.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS ResetAll()
{
    STATUS status = ERROR;
    TAG private_data = 0;

    ClearTimeout();
    status = EnableRestrictions();

    if (OK == VIDEOGUARD_GetDefaultPrivateData(&private_data))
    {
        SetState(private_data, WAITING_FOR_LOCKED_CHANNEL);
    }

    return status;
}

/***********************************************************************************************
 *
 *  Function Name : EnableRestrictions
 *
 *  Description   : Enables the CA restrictions. Calls APICaUserEnableRestrictions
 *
 *  Arguments In  : None
 *  Modifies      : None
 *
 *  Returns       : OK if succesful.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS EnableRestrictions()
{
    STATUS status = ERROR;
    GCA_STATUS casm_status = GCA_NOT_AVAILABLE;

    EPGE_ENTRY_DBG(("EnableRestrictions() "));

    if (CLIENT_AreUserRestrictionsManagedByMW() == FALSE)
    {
        casm_status = APICaUserEnableRestrictions();
    }
    else
    {
       f_user_restriction = CA_USER_RESTRICTIONS_ENABLED;
       casm_status = GCA_OK;
    }

    if (GCA_OK == casm_status)
    {
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("EnableRestrictions() failed status[%d]", casm_status));
    }

    EPGE_DBG(("EnableRestrictions()status[%d]",status));
    EPGE_EXIT_DBG(("EnableRestrictions() "));
    return status;
}


/***********************************************************************************************
 *
 *  Function Name : DisableRestrictions
 *
 *  Description   : Disables the CA restrictions. Calls APICaUserDisableRestrictions
 *
 *  Arguments In  : None
 *  Modifies      : None
 *
 *  Returns       : OK if succesful.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS DisableRestrictions()
{
    STATUS status = ERROR;
    GCA_STATUS casm_status = GCA_NOT_AVAILABLE;

    EPGE_ENTRY_DBG(("DisableRestrictions() "));

/*  Note : Since CLIENT_AreUserRestrictionsManagedByMW is enabled ,
    Verifier will not allow the disable the restriction . Restriction
    from verifier could be used only if Card Pin is used
    */

    if (CLIENT_AreUserRestrictionsManagedByMW() == FALSE)
    {
        casm_status = APICaUserDisableRestrictions();
    }
    else
    {
        f_user_restriction = CA_USER_RESTRICTIONS_DISABLED;
        casm_status = GCA_OK;
    }

    if( GCA_OK == casm_status)
    {
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("DisableRestrictions() failed status[%d]", casm_status));
    }

    EPGE_DBG(("DisableRestrictions()status[%d]",status));
    EPGE_EXIT_DBG(("DisableRestrictions() "));
    return status;
}


/***********************************************************************************************
 *  Function Name : SetState
 *
 *  Description   : Sets the state (f_curr_event_parental_lock_state) to the state specified
 *
 *  Arguments In  : CURR_EVENT_PARENTAL_LOCK_STATE state - The state to be set.
 *
 *  Returns       : void
 *
 **********************************************************************************************/
static void SetState(TAG private_data, CURR_EVENT_PARENTAL_LOCK_STATE state)
{
    BOOLEAN update = FALSE;

    if (OK == VIDEOGUARD_IsSystemStateUpdateRequired(private_data, &update) &&
        (TRUE == update))
    {
        EPGE_DBG(("SetState() current state[%d] [%s] next state [%d] [%s]",
            f_curr_event_parental_lock_state ,
            State2Str(f_curr_event_parental_lock_state),
            state ,
            State2Str(state)));
        f_curr_event_parental_lock_state = state;
    }
}


/***********************************************************************************************
 *  Function Name : GetState
 *
 *  Description   : Returns the current state (f_curr_event_parental_lock_state).
 *
 *  Arguments In  : void.
 *
 *  Returns       : CURR_EVENT_PARENTAL_LOCK_STATE state - The current state.
 *
 **********************************************************************************************/
static CURR_EVENT_PARENTAL_LOCK_STATE GetState(void)
{
    EPGE_DBG(("GetState() current state[%d] [%s] ",
            f_curr_event_parental_lock_state ,
            State2Str(f_curr_event_parental_lock_state)));
    return f_curr_event_parental_lock_state;
}

/***********************************************************************************************
 *  Function Name : HandleSIParentalRatingOnPlaybackStart
 *
 *  Description   : Actions need to be taken on starting playback
 *
 *                      Get rating from XTV catalog.
 *                      Check if rating of the current event exceeds than rating in card,
 *                      a. if exceeds, enable parental problem, disable A/V and selfpost
 *                      b. if not,clear parental problem, enable A/V , and do selfpost.
 *
 *  Arguments In  : _in_ PL_PARENTAL_EVENT *payload
 *
 *  Returns       : PARENTAL_STATUS
 *
 *************************************************************************************************/
static PARENTAL_STATUS HandleSIParentalRatingOnPlaybackStart(_in_ PL_PARENTAL_EVENT *payload)
{
    STATUS          status                = ERROR;
    LOCATOR         serv_loc              = {0};
    BOOLEAN         is_viewing_problem    = FALSE;
    UBYTE           si_parental_rating    = 0;
    SCHEDULE_EVENT schedule_evt           ={{0}};
    PARENTAL_STATUS parental_status       = PARENTAL_STATUS_ERROR;

    StopParentalTimer();
    status = ENGAPIStreamStateGetCurrentDecoderLocator(&serv_loc);

    status = ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&serv_loc, &schedule_evt);
    si_parental_rating = schedule_evt.evt_grid_item.event_rating;

    if(!IsLastProcessedParentalEvt(&(serv_loc.loc.evt_ref), si_parental_rating) || (TRUE == payload->force))
    {
        if(status == OK)
        {
            f_last_processed_parental_evt_info.event_ref = serv_loc.loc.evt_ref;
            f_last_processed_parental_evt_info.evt_rating = si_parental_rating;

            EPGE_DBG(("HandleSIParentalRatingOnPlaybackStart:xtv_prog_id[%u]",serv_loc.loc.xtv_prog_id));

            is_viewing_problem = IsViewingProblem(si_parental_rating);
        }
        else
        {
            EPGE_ERROR_DBG(("HandleSIParentalRatingOnPlaybackStart: "
                "ENGAPIXtvEimGetXTVEventSchedulerEventInfo failed.return[%d]",status));
        }
         EPGE_DBG((" HandleSIParentalRatingOnPlaybackStart: si_parental_rating[%d]", si_parental_rating));

        if(is_viewing_problem == TRUE)
        {
            f_last_processed_parental_evt_info.is_parental_problem = TRUE;
            /* CQ#478943 Audio should not be heard for the playback without entering the PIN for a parental rated recorded event.*/
            status = HideAVComponents(payload->private_data, TRUE,FALSE);
            /*If PR is not enabled for FTA, then post PR problem only if PMT is updated*/
            if (TRUE == IsAvAllowedForFTAService() || IsPMTUpdated())
            {
               SelfPostParentalRatingProblem(payload->private_data, &(serv_loc.loc.evt_ref));
            }
        }
        else
        {
            f_last_processed_parental_evt_info.is_parental_problem = FALSE;
            status = HideAVComponents(payload->private_data, FALSE,FALSE);
            VIDEOGUARD_PostClearScreenMessage(payload->private_data);
        }
    }
    else
    {
        EPGE_DBG(("HandleSIParentalRatingOnPlaybackStart: Already processed event [%d:%d:%d:%d]",
            serv_loc.loc.evt_ref.event_id, serv_loc.loc.evt_ref.service_id,
            serv_loc.loc.evt_ref.transport_stream_id,
            serv_loc.loc.evt_ref.original_network_id));
    }

    if(status == OK)
    {
        parental_status = PARENTAL_STATUS_OK;
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("HandleSIParentalRatingOnPlaybackStart: return status [%d]",parental_status));
    return parental_status;
}

/***********************************************************************************************
 *  Function Name : HandleSIParentalRatingOnChannelChange
 *
 *  Description   : Actions need to be taken on channel change or playback
 *
 *  Arguments In  : _in_ PL_PARENTAL_EVENT *payload
 *
 *  Returns       : PARENTAL_STATUS
 *
 *************************************************************************************************/

static PARENTAL_STATUS HandleSIParentalRatingOnChannelChange(_in_ PL_PARENTAL_EVENT *payload)
{
    XCONNECTION     xconnection     = XCONNECTION_INVALID;
    STREAM_TYPE     stream_type     = STREAM_TYPE_NONE;
    PARENTAL_STATUS parental_status = PARENTAL_STATUS_OK;

    if (IsPRHandlingRequiredForCurrentEvent() == TRUE)
    {
        if (OK == VIDEOGUARD_GetDefaultPrivateData(&(payload->private_data)))
        {
            ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,&stream_type);
            EPGE_DBG(("HandleSIParentalRatingOnChannelChange:current stream_type [%d]",stream_type));

            if(stream_type == STREAM_TYPE_PLAYBACK)
            {
                parental_status = HandleSIParentalRatingOnPlaybackStart(payload);
            }
            else
            {
                parental_status = HandleSIParentalRatingOnLiveTune(payload);
            }
        }
    }
    else
    {
        EPGE_DBG(("HandleSIParentalRatingOnChannelChange: SI Parental Handling not required for Current Service"));
    }
    return parental_status;
}

static PARENTAL_STATUS HandleSIParentalRatingOnNewPMTUpdates(void)
{
    PARENTAL_STATUS  ret_status = PARENTAL_STATUS_OK;
    STATUS status = ERROR;
    TAG private_data = 0;

    EPGE_DBG(("HandleSIParentalRatingOnNewPMTUpdates:f_is_PMT_Updated=[%d] Current Parental Lock Status=[%d]",
        f_is_PMT_Updated, GetState()));

    status = VIDEOGUARD_GetDefaultPrivateData(&private_data);
    /*No need to handle PMT update if it is already handled once after channel change
          and if current parental lock state is other than WAITING_FOR_LOCKED_CHANNEL */
    if ((!f_is_PMT_Updated) && (WAITING_FOR_LOCKED_CHANNEL == GetState()) && (OK == status))
    {
        f_is_PMT_Updated = TRUE;
        /*If PR problem is not notified during channel change, then do it now if the
                 current event is scrambled*/
        if (TRUE == f_last_processed_parental_evt_info.is_parental_problem)
        {
            if (TRUE == IsPRHandlingRequiredForCurrentEvent())
            {
                SelfPostParentalRatingProblem(private_data, &f_last_processed_parental_evt_info.event_ref);
            }
            else
            {
                EPGE_DBG(("HandleSIParentalRatingOnNewPMTUpdates: SI Parental Handling not required for Current Service"));
                f_last_processed_parental_evt_info.is_parental_problem = FALSE;
                HideAVComponents(private_data, FALSE,FALSE);
                VIDEOGUARD_PostClearScreenMessage(private_data);
            }
        }
    }
    else
    {
        EPGE_DBG(("HandleSIParentalRatingOnNewPMTUpdates: PMT update handling not required "));
    }
    return ret_status;
}

/***********************************************************************************************
 *  Function Name : HandleSIParentalRatingOnLiveTune
 *
 *  Description   : Actions need to be taken on channel change
 *                  For LIVE:
 *                      1.Check if this service has EIT PF or EIT SCH by getting service information
 *                        from the scanned services.
 *                      2.For the services that don't have EIT, enable a/v.
 *                      3.For services that have EIT, try to get event ref from EIT PF or EIT SCH.
 *                        If we are not able to locate the event, EIT table is not available, so
 *                        start a timer to wait for EIT PF arrival(probably service only with PF).
 *                      4.If event ref available from EIT tables, query the parental rating
 *                         information from PF/SCH and if not getting the information, consider
 *                         service as not rated.
 *                      5.If we got rating information successfully from either EIT PF/ SCH
 *                      Check if rating of the current event exceeds than rating in card,
 *                      a. if exceeds, enable parental problem, disable a/v and selfpost
 *                      b. if not,clear parental problem, enable a/v , and do selfpost.
 *
 *  Arguments In  : _in_ PL_PARENTAL_EVENT *payload
 *
 *  Returns       : PARENTAL_STATUS
 *
 *************************************************************************************************/

static PARENTAL_STATUS HandleSIParentalRatingOnLiveTune(_in_ PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS parental_status       = PARENTAL_STATUS_ERROR;
    STATUS          status                = ERROR;
    LOCATOR         serv_loc              = {0};
    LOCATOR         evt_loc               = {0};
    BOOLEAN         is_viewing_problem    = FALSE;
    UBYTE           si_parental_rating    = 0;
    BOOLEAN         is_eit_info_available = TRUE;
    TUNING_STATUS   tuning_status         = TUNING_STATUS_NOT_AVAILABLE;
    DVB_SERVICE_INFO    svc_info          = {0};
    UBYTE tuner_index = 0;
    FRONTEND_TYPE front_end = INVALID_FRONTEND;
    DELIVERY_DESC del_desc = {0};

    status = ENGAPITransportStreamGetActiveDeliveryDescriptor(&del_desc);

    if (status != OK)
    {
        /*ULive01109214/ULive00975247 -Hiding AV before exiting to avoid showing AV for
          PR services before PIN POPUP*/
        HideAVComponents(payload->private_data, TRUE, FALSE);
        EPGE_DBG(("HandleSIParentalRatingOnLiveTune: Hiding AV  since the API"
            "ENGAPITransportStreamGetActiveDeliveryDescriptor returns [%d]", status));
        goto Exit;
    }

    front_end = (FRONTEND_TYPE)TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(del_desc.tag);

    for (; tuner_index < EPGE_MAX_NUM_TUNERS; tuner_index++)
    {
        status = ENGAPIDiagnosticsGetTuningStatus(front_end, tuner_index, &tuning_status);
        if ((status == OK) && (tuning_status == TUNING_STATUS_LOCKED))
            break;
    }

    /* PIN Entry icon not to be shown if the box not connected to signal cable.*/
    if (tuning_status == TUNING_STATUS_LOCKED)
    {
        StopParentalTimer();
        status = STREAMSTATE_GetCurrentLiveLocator(&serv_loc);

        /* ULive00871696: Service information was previously being retrieved from
            ONSIM which was incorrect for services in bouquet.
            Changed this to retrieve the svc info from DVBSIM_getDVBServiceInfo,
            which considers both BAT and stored 3rd party services. */
        status = DVBSIM_getDVBServiceInfo(&serv_loc, &svc_info);

        if (status == OK)
        {
            if(svc_info.serv_info.eitpf_flag == FALSE && svc_info.serv_info.eitsc_flag == FALSE )
                is_eit_info_available = FALSE;
        }
        else
        {
            /*Don't start the EITPF wait timer for the service
              those are not part of stored services. Example: VODPlayback.*/
            is_eit_info_available = FALSE;
        }

        EPGE_DBG(("HandleSIParentalRatingOnLiveTune:is_eit_info_available[%d] status[%d]",
            is_eit_info_available,status));
        /* Check for SI parental rating only if either EIT_PF or EIT_SCH is available.*/
        if (is_eit_info_available == TRUE)
        {
            EPGE_DBG(("HandleSIParentalRatingOnLiveTune: Svc_Loc [%d:%d:%d]",
                                    serv_loc.loc.srv_ref.service_id,
                                    serv_loc.loc.srv_ref.transport_stream_id,
                                    serv_loc.loc.srv_ref.original_network_id ));

            status = DVBEIM_GetCurrentEventLocator(&serv_loc, &evt_loc);

            EPGE_DBG(("HandleSIParentalRatingOnLiveTune: curr_evt[%d:%d:%d:%d]",
                evt_loc.loc.evt_ref.event_id,
                evt_loc.loc.evt_ref.service_id,
                evt_loc.loc.evt_ref.transport_stream_id,
                evt_loc.loc.evt_ref.original_network_id));

            if (status == OK)
            {
                DVBEIM_GetSIParentalRating(&evt_loc, &si_parental_rating);

                if (!IsLastProcessedParentalEvt(&(evt_loc.loc.evt_ref), si_parental_rating) ||
                    (TRUE == payload->force))
                {
                    f_last_processed_parental_evt_info.event_ref = evt_loc.loc.evt_ref;
                    f_last_processed_parental_evt_info.evt_rating = si_parental_rating;

                    if (FALSE == IsEventAlreadyOverridden(&evt_loc))
                    {
                        EPGE_DBG(("HandleSIParentalRatingOnLiveTune() not found in Event List"));
                        /* Check if Parental Rating is available in Schedule. */

                        is_viewing_problem = IsViewingProblem(si_parental_rating);
                        if (is_viewing_problem == TRUE)
                        {
                            f_last_processed_parental_evt_info.is_parental_problem = TRUE;
                            HideAVComponents(payload->private_data, TRUE,FALSE);
                            /*If PR is not enabled for FTA, then post PR problem only if PMT is updated*/
                            if (TRUE == IsAvAllowedForFTAService() || IsPMTUpdated())
                            {
                                SelfPostParentalRatingProblem(payload->private_data, &(evt_loc.loc.evt_ref));
                            }
                        }
                        else
                        {
                            f_last_processed_parental_evt_info.is_parental_problem = FALSE;
                            HideAVComponents(payload->private_data, FALSE,FALSE);
                            VIDEOGUARD_PostClearScreenMessage(payload->private_data);
                        }
                    }
                    else
                    {
                        EPGE_DBG(("HandleSIParentalRatingOnLiveTune: Parental problem"
                            " for this event is already over-ridden by the user."));
                        AutoOverrideParentalRating(payload->private_data);
                        HideAVComponents(payload->private_data, FALSE,FALSE);
                        /* add to the RB cache here */
                        if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
                        {
                            EPGE_DBG(("HandleSIParentalRatingOnLiveTune() Adding into RB List"));
                            AddEventToOverriddenList(&f_overridden_RB_evt_list_head,
                                &(evt_loc.loc.evt_ref));
                        }
                    }
                }
                else
                {
                    EPGE_DBG(("HandleSIParentalRatingOnLiveTune: Already notified event [%d:%d:%d:%d]",
                        evt_loc.loc.evt_ref.event_id, evt_loc.loc.evt_ref.service_id,
                        evt_loc.loc.evt_ref.transport_stream_id,
                        evt_loc.loc.evt_ref.original_network_id));
                }
            }
            else
            {
                EPGE_DBG(("HandleSIParentalRatingOnLiveTune:DVBEIM_GetCurrentEventLocator"
                    " Failed as PF/SCH not available now. Start Timer for EIT_PF Acquisition"));
                ResetLastProcessedParentalEvtInfo();
                HideAVComponents(payload->private_data, TRUE,FALSE);
                StartParentalTimer();
            }
        }
        else
        {
            EPGE_DBG(("HandleSIParentalRatingOnLiveTune:Show AV.EIT_PF/SCH not"
                " broadcasted for this service"));
            HideAVComponents(payload->private_data, FALSE, FALSE);
        }
    }
    else
    {
        /*Block AV if tuning status is not locked */
        HideAVComponents(payload->private_data, TRUE,FALSE);
        EPGE_DBG(("HandleSIParentalRatingOnLiveTune: Not processing SI parental "
            "problem as tuner not locked. tuning_status[%d]", tuning_status));
    }

    if (status == OK)
    {
        parental_status = PARENTAL_STATUS_OK;
    }
    else
    {
         /*MISRA*/
    }

Exit:

    EPGE_DBG(("HandleSIParentalRatingOnLiveTune:returns [%d]", parental_status));
    return parental_status;
}

/***********************************************************************************************
 *  Function Name : HandleSIParentalRatingOnEventChange
 *
 *  Description   : This function Handles SI parental rating related actions to be done on
 *                  getting EIT PF notification or when entering next event in RB playback.
 *                  On EIT PF change, get rating information from SI, compare with rating in card.
 *                  1. If exceeds,
 *                      a. check whether parental rating has been already notified for this event
 *                      b. If not notified, enable parental problem,block a/v, selfpost parental problem.
 *                      c. If laready notified, don't do any action as it was already done
 *                  2. If not exceeds clear parental problem, enable a/v and selfpost this notification
 *
 *  Arguments In  : _in_ PL_PARENTAL_EVENT *payload
 *
 *  Returns       : STATUS
 *
 **********************************************************************************************/

static PARENTAL_STATUS HandleSIParentalRatingOnEventChange(_in_ PL_PARENTAL_EVENT *payload)
{
    STATUS      status              = ERROR;
    LOCATOR     evt_loc             = {0};
    BOOLEAN     is_viewing_problem  = FALSE;
    UBYTE       si_parental_rating  = 0;
    PARENTAL_STATUS ret_status      = PARENTAL_STATUS_ERROR;
    SCHEDULE_EVENT schedule_evt     = {{0}};

    EPGE_DBG(("HandleSIParentalRatingOnEventChange()"));

    if (NULL == payload)
        goto Exit;

    StopParentalTimer();
    if (IsPRHandlingRequiredForCurrentEvent())
    {
        if ((payload->evt_ref.loc_type == LOCATOR_TYPE_DVB_EVENT) || (payload->evt_ref.loc_type == LOCATOR_TYPE_XTV_EVENT))
        {
            evt_loc = payload->evt_ref;

            EPGE_DBG(("HandleSIParentalRatingOnEventChange() : Evt_Loc.Loc type[%d]",
                            evt_loc.loc_type));
            EPGE_DBG(("HandleSIParentalRatingOnEventChange() : Evt_Loc[%d:%d:%d:%d]",
                            evt_loc.loc.evt_ref.event_id,
                            evt_loc.loc.evt_ref.service_id,
                            evt_loc.loc.evt_ref.transport_stream_id,
                            evt_loc.loc.evt_ref.original_network_id ));

            if (payload->evt_ref.loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&(payload->evt_ref), &evt_loc);
                ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&(payload->evt_ref), &schedule_evt);
                si_parental_rating = schedule_evt.evt_grid_item.event_rating;
            }
            else
            {
                DVBEIM_GetSIParentalRating(&evt_loc, &si_parental_rating);
            }

            EPGE_DBG(("HandleSIParentalRatingOnEventChange() : Evt_Loc[%d:%d:%d:%d]",
                            evt_loc.loc.evt_ref.event_id,
                            evt_loc.loc.evt_ref.service_id,
                            evt_loc.loc.evt_ref.transport_stream_id,
                            evt_loc.loc.evt_ref.original_network_id ));

            if (!IsLastProcessedParentalEvt(&evt_loc.loc.evt_ref, si_parental_rating))
            {
                 f_last_processed_parental_evt_info.event_ref = evt_loc.loc.evt_ref;
                 f_last_processed_parental_evt_info.evt_rating = si_parental_rating;

                if (TRUE == IsEventAlreadyOverridden(&evt_loc))
                {
                    EPGE_DBG(("HandleSIParentalRatingOnEventChange: Parental problem for this"
                        "event is already over-ridden by the user."));
                    AutoOverrideParentalRating(payload->private_data);
                    HideAVComponents(payload->private_data, FALSE,FALSE);
                    VIDEOGUARD_PostClearScreenMessage(payload->private_data);
                }
                else
                {
                    is_viewing_problem = IsViewingProblem(si_parental_rating);

                    if (is_viewing_problem == TRUE)
                    {
                        f_last_processed_parental_evt_info.is_parental_problem = TRUE;
                        HideAVComponents(payload->private_data, TRUE,FALSE);
                        SelfPostParentalRatingProblem(payload->private_data, &(evt_loc.loc.evt_ref));
                    }
                    else
                    {
                        f_last_processed_parental_evt_info.is_parental_problem = FALSE;
                        HideAVComponents(payload->private_data, FALSE,FALSE);
                        VIDEOGUARD_PostClearScreenMessage(payload->private_data);
                    }
                }
            }
            else
            {
                EPGE_DBG(("HandleSIParentalRatingOnEventChange: Already processed evt [%d:%d:%d:%d]",
                    evt_loc.loc.evt_ref.event_id, evt_loc.loc.evt_ref.service_id,
                    evt_loc.loc.evt_ref.transport_stream_id,
                    evt_loc.loc.evt_ref.original_network_id));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleSIParentalRatingOnEventChange:Invalid locator type passed"));
        }
    }
    else
    {
        EPGE_DBG(("HandleSIParentalRatingOnEventChange: Parental handling not required for current event"));
        HideAVComponents(payload->private_data, FALSE,FALSE);
    }

    if (status == OK)
    {
        ret_status = PARENTAL_STATUS_OK;
    }
    else
    {
        /*MISRA*/
    }
    EPGE_DBG((" HandleSIParentalRatingOnEventChange: return status[%d]",ret_status));

   Exit:
    return ret_status;
}

/***********************************************************************************************
 *  Function Name : HandleSIParentalRatingOnServiceRunning
 *
 *  Description   : This function Handles SI parental rating related actions to be done on getting
 *                  service running status. When there is a parental problem, removing RF feed will
 *                  present different OSD to user. On connecting RF back, check once again for
 *                  parental problem so that it will be notified again to EPG. If it is already
 *                  overridden by user, don't notify again.
 *
 *
 *  Arguments In  : _in_ PL_PARENTAL_EVENT *payload
 *
 *  Returns       : PARENTAL_STATUS
 *
 **********************************************************************************************/

static PARENTAL_STATUS HandleSIParentalRatingOnServiceRunning(_in_ PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS status = ERROR;

    if((EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN != GetState()) &&
        (EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN != GetState()))
    {
        if(IsPRHandlingRequiredForCurrentEvent() == TRUE)
        {
            status = HandleSIParentalRatingOnChannelChange(payload);
        }
        else
        {
            /* This statement is required in following scenario.
             * Assume, EIT is not available.
             * 1. In channel change handler, we are blocking the A/V components because of signal not locked.
             * 2. In PMT notification, we are not taking any action.
             * 3. In running status, suppose if "IsPRHandlingRequiredForCurrentEvent()" return FALSE,
             *    STB is going to black screen.
             */
            HideAVComponents(payload->private_data, FALSE,FALSE);
        }
    }
    else
    {
        /*MISRA*/
    }
    EPGE_DBG(("HandleSIParentalRatingOnServiceRunning: return status[%d]",status));
    return status;
}

/***********************************************************************************************
 *  Function Name : SelfPostParentalRatingProblem
 *
 *  Description   : selfposting the parental problem(AP_EV_EPG_RESTRICTION_PARENTAL_RATING) in EPGE so that it
 *                  will be handled in videoguard module,to be in sync with other viewing problem
 *                  (like handling parental problem from CA). Get current viewing status of the
 *                  system, update only parental problem.SI parental problem is always posted for
 *                  primary component of current service.
 *
 *  Arguments In  : _in_ DVB_EVENT_REF *evt_ref,_in_ BOOLEAN force
 *
 *  Returns       : void
 *
 **********************************************************************************************/

static void SelfPostParentalRatingProblem(_in_ TAG tag, _in_ DVB_EVENT_REF *evt_ref)
{
    LOCATOR                     service_locator             = {0};
    SERVICE_TYPE                service_type                = 0;
    PL_CADRM_VIEWING_STATUS  pl_event_viewing_status  = {{0}};
    XCONNECTION                 xconnection =   0xFFFF;

    EPGE_ENTRY_DBG(("SelfPostParentalRatingProblem()"));

    EPGE_DBG(("SelfPostParentalRatingProblem : Evt_Loc to be notified[%d:%d:%d:%d]",
                evt_ref->event_id, evt_ref->service_id, evt_ref->transport_stream_id, evt_ref->original_network_id));

    VIDEOGUARD_GetCurrentEventViewingStatus(tag, &pl_event_viewing_status);
    pl_event_viewing_status.generic_event_ref.event_ref.dvb_ref = *evt_ref;
    pl_event_viewing_status.encryption_type = VIDEOGUARD_GetEnryptionType((CONTEXT_ID)(ULONG)tag);

    EPGE_DBG(("SelfPostParentalRatingProblem: posting encryption_type %d", pl_event_viewing_status.encryption_type));
    /* Fix for ULive02372727: Popup should be displayed only after timeout */
    if(WithinTimeout()==FALSE)
    {
        if (pl_event_viewing_status.encryption_type == CADRM_ENCRYPTION_TYPE_CA)
        {
            pl_event_viewing_status.viewing_problem_ca[VIEWING_PROBLEM_WORD_0] |= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
        }
        else
        {
            pl_event_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] |= EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED;
        }
    }

    STREAMSTATE_GetCurrentDecoderServiceLocator(&service_locator);
    ENGAPIDvbSimGetServiceType(&service_locator, &service_type);

    if(service_type == SRVC_TYPE_PURE_INTERACTIVE)
    {
        pl_event_viewing_status.stream_types = CA_STREAM_TYPE_DSMCC_MASK;
    }
    else if((service_type == SRVC_TYPE_DIGITAL_RADIO) || (service_type == SRVC_TYPE_FM_RADIO))
    {
        pl_event_viewing_status.stream_types = CA_STREAM_TYPE_AUDIO_MASK;
    }
    else
    {
        pl_event_viewing_status.stream_types = CA_STREAM_TYPE_VIDEO_MASK;
    }

    /* To update the current viewing status with Parental rating. This is required because
     * we may get CA notifications before processing below selfposted notification*/
    VIDEOGUARD_SetSIParentalViewingProblem(tag, &pl_event_viewing_status);

    ENGAPIStreamStateGetCurrentDecoderInfoEx((CONTEXT_ID)(ULONG)tag, &xconnection, NULL);

    pl_event_viewing_status.xconnection = xconnection;

    EPGE_DBG(("SelfPostParentalRatingProblem: posting AP_EV_EPG_RESTRICTION_PARENTAL_RATING "));
    APISendSelfEvent(AP_EV_EPG_RESTRICTION_PARENTAL_RATING, &pl_event_viewing_status, sizeof(PL_CADRM_VIEWING_STATUS));

    EPGE_EXIT_DBG(("SelfPostParentalRatingProblem()"));
}


static BOOLEAN IsLastProcessedParentalEvt(_in_ DVB_EVENT_REF *curr_event, _in_ UBYTE parental_rating)
{
    BOOLEAN is_processed  = FALSE;

    is_processed = APPBASE_CompareDVBEventRef(curr_event, &f_last_processed_parental_evt_info.event_ref);

    if (TRUE == is_processed)
    {
        if (parental_rating != f_last_processed_parental_evt_info.evt_rating)
        {
            is_processed = FALSE;
            EPGE_DBG(("IsLastProcessedParentalEvt: Rating Changed old[%d] New[%d]",
                f_last_processed_parental_evt_info.evt_rating, parental_rating));
        }
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("IsLastProcessedParentalEvt: process [%s]", is_processed ? "TRUE":"FALSE"));
    return is_processed;
}

/* Start Timer for waiting for EIT-PF acquisition. */
static STATUS StartParentalTimer(void)
{
    ULONG wait_time = 0;

    wait_time = GetDefaultTimeoutForTimer();
    if (wait_time > 0)
    {
        TIMEUTIL_ClearTimer(&f_Parental_timer);
        f_Parental_timer.delay = wait_time;
        f_Parental_timer.timer_proc = HandleParentalRatingTimeOut;
        TIMEUTIL_SetTimer(&f_Parental_timer);
    }

    EPGE_DBG(("StartParentalTimer delay [%u]",wait_time));
    return OK;
}

/* Stop waiting Timer for EIT-PF acquisition,as we got EIT PF or channel changed */
static STATUS StopParentalTimer(void)
{
    EPGE_DBG(("StopParentalTimer:"));
    TIMEUTIL_ClearTimer(&f_Parental_timer);
    return(OK);
}

/***********************************************************************************************
 *  Function Name : HandleParentalRatingTimeOut
 *
 *  Description   : This function Handles SI parental rating related actions to be done when timer for EIT PF acquisition
 *                        expires. Based on client defined behaviour, choose whether to unblock a/v or block a/v
 *
 *
 *  Arguments In  : void
 *
 *  Returns       : STATUS
 *
 **********************************************************************************************/
static STATUS HandleParentalRatingTimeOut(_in_ TIMEUTIL_TIMER *timer)
{
    STATUS status = OK;
    LOCATOR srv_locator = {0};
    DVB_EVENT_REF evt_ref  = {0};
    TAG private_data = 0;

    EPGE_DBG(("HandleParentalRatingTimeOut()"));

    status = VIDEOGUARD_GetDefaultPrivateData(&private_data);

    if (IsAvShownOnTimeOut() && (OK == status))
    {
        EPGE_DBG(("HandleParentalRatingTimeOut(): EIT PF not acquired.unblock A/V, notify to EPG"));
        f_last_processed_parental_evt_info.is_parental_problem = FALSE;
        HideAVComponents(private_data, FALSE,FALSE);
        VIDEOGUARD_PostClearScreenMessage(private_data);
    }
    else if (OK == status)
    {
        /* Block the Video & Notify Parental Rating Problem to EPG*/
        EPGE_DBG(("HandleParentalRatingTimeOut(): EIT PF not acquired.Block A/V, notify parental problem to EPG"));
        f_last_processed_parental_evt_info.is_parental_problem = TRUE;
        HideAVComponents(private_data, TRUE,FALSE);
        STREAMSTATE_GetCurrentLiveLocator(&srv_locator);
        evt_ref.event_id = 0;
        evt_ref.service_id          = srv_locator.loc.srv_ref.service_id;
        evt_ref.original_network_id = srv_locator.loc.srv_ref.original_network_id;
        evt_ref.transport_stream_id = srv_locator.loc.srv_ref.transport_stream_id;

        if (!IsLastProcessedParentalEvt(&evt_ref, 0))
        {
            SelfPostParentalRatingProblem(private_data, &evt_ref);
        }
    }

    return status;
}

/*********************************Supportive functions Implemenation********************************/

static void ResetLastProcessedParentalEvtInfo(void)
{
    EPGE_DBG(("ResetLastProcessedParentalEvtInfo"));
    memset(&f_last_processed_parental_evt_info, 0, sizeof(LAST_PROCESSED_PARENTAL_EVENT_INFO));
}

static STATUS OverrideParentalRating(_in_ TAG tag)
{
    XCONNECTION     xconnection =0;
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;

    STATUS status = ERROR;

    f_last_processed_parental_evt_info.is_parental_problem = FALSE;

    /*Always start video decoding on parental PIN entry.
    * We would have started the playback from a decoding stopped state.
    * So regardless of live/playback, start video decoding*/

    status = HideAVComponents(tag, FALSE,FALSE);

    ENGAPIStreamStateGetCurrentDecoderInfo (&xconnection, &stream_type);

    EPGE_DBG(("HandleValidPinEntry:stream_type[%d]", stream_type));
    return status;
}

static STATUS CacheOverriddenEvent()
{
    STATUS  xstatus                     = ERROR;
    LOCATOR curr_decoded_evt_locator    = {0};
    LOCATOR curr_live_evt_locator       = {0};
    LOCATOR locator                     = {0};

    EPGE_DBG(("CacheOverriddenEvent"));

    if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
    {
        xstatus = ENGAPIStreamStateGetCurrentDecoderLocator(&curr_decoded_evt_locator);

        if (OK == xstatus)
        {
            if (LOCATOR_TYPE_XTV_EVENT == curr_decoded_evt_locator.loc_type)
            {
                EPGE_DBG(("CacheOverriddenEvent() LOCATOR_TYPE_XTV_EVENT"));

                xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&curr_decoded_evt_locator, &locator);
                curr_decoded_evt_locator = locator;

                locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                APPBASE_GetServiceReferenceFromLocator(&curr_decoded_evt_locator, &(locator.loc.srv_ref) );
                DVBEIM_GetCurrentEventLocator(&locator,&curr_live_evt_locator);

                EPGE_DBG(("CacheOverriddenEvent: curr_decode_loc[%d:%d:%d:%d] live_loc[%d:%d:%d:%d]",
                        curr_decoded_evt_locator.loc.evt_ref.event_id,
                        curr_decoded_evt_locator.loc.evt_ref.service_id,
                        curr_decoded_evt_locator.loc.evt_ref.transport_stream_id,
                        curr_decoded_evt_locator.loc.evt_ref.original_network_id,
                        curr_live_evt_locator.loc.evt_ref.event_id,
                        curr_live_evt_locator.loc.evt_ref.service_id,
                        curr_live_evt_locator.loc.evt_ref.transport_stream_id,
                        curr_live_evt_locator.loc.evt_ref.original_network_id));

                if (TRUE == APPBASE_CompareDVBEventRef(&(curr_decoded_evt_locator.loc.evt_ref),
                    &(curr_live_evt_locator.loc.evt_ref)))
                {
                    EPGE_DBG(("CacheOverriddenEvent() Current Service so add"
                        " it into f_overridden_evt_list_head list"));
                    /* update the event into list if the event is current event */
                    UpdateEventToOverriddenList(&f_overridden_evt_list_head,
                            &(curr_live_evt_locator.loc.evt_ref));
                }
                else
                {
                    EPGE_DBG(("CacheOverriddenEvent() This Not a Current evt. Don't add it"));
                }
            }
            else
            {
                EPGE_DBG(("CacheOverriddenEvent() LOCATOR_TYPE_DVB_SERVICE"));

                xstatus = ENGAPIDvbEimGetCurrentEventInfo(&curr_decoded_evt_locator);

                EPGE_DBG(("CacheOverriddenEvent:live_loc[%d:%d:%d:%d]",
                        curr_decoded_evt_locator.loc.evt_ref.event_id,
                        curr_decoded_evt_locator.loc.evt_ref.service_id,
                        curr_decoded_evt_locator.loc.evt_ref.transport_stream_id,
                        curr_decoded_evt_locator.loc.evt_ref.original_network_id));

                if (OK == xstatus)
                {
                    EPGE_DBG(("CacheOverriddenEvent() Adding event to list"));
                    /*Adding event to list*/
                    UpdateEventToOverriddenList(&f_overridden_evt_list_head,
                            &(curr_decoded_evt_locator.loc.evt_ref));
                }
            }

            if (OK == xstatus)
            {
                if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
                {
                    EPGE_DBG(("CacheOverriddenEvent() Adding event to RB list"));
                    AddEventToOverriddenList(&f_overridden_RB_evt_list_head,
                        &(curr_decoded_evt_locator.loc.evt_ref));
                }
            }
        }
    }

    return xstatus;
}

static BOOLEAN IsSameService(DVB_EVENT_REF *eventRef1, DVB_EVENT_REF *eventRef2)
{
    BOOLEAN is_same = FALSE;
    EPGE_DBG(("IsSameService()"));

    if((eventRef1->service_id == eventRef2->service_id)&&(eventRef1->original_network_id == eventRef2->original_network_id)
    &&(eventRef1->transport_stream_id == eventRef2->transport_stream_id))
    {
        is_same = TRUE;
    }

    EPGE_DBG(("IsSameService() is_same = %d", is_same));
    return is_same;
}

static void ClearOverriddenEventCachedList(OVERRIDDEN_EVENT_INFO **list_head)
{
    EPGE_DBG(("ClearOverriddenEventCachedList"));
    DeleteAllNodes(list_head);
}

static STATUS AddEventToOverriddenList(_out_ OVERRIDDEN_EVENT_INFO **list_head, _in_ DVB_EVENT_REF *currentEvent)
{
    STATUS status = ERROR;

    EPGE_DBG(("AddEventToOverriddenList"));

    EPGE_DBG(("AddEventToOverriddenList event_id [%d] service_id[%d] transport_stream_id[%d] original_network_id[%d]",
            currentEvent->event_id, currentEvent->service_id, currentEvent->transport_stream_id, currentEvent->original_network_id));

    status = AddToList(list_head, currentEvent);

    EPGE_DBG(("AddEventToOverriddenList status = %d", status));
    return status;
}

static STATUS UpdateEventToOverriddenList(OVERRIDDEN_EVENT_INFO **list_head, DVB_EVENT_REF *currentEvent)
{
    STATUS status = ERROR;

    EPGE_DBG(("UpdateEventToOverriddenList"));

    EPGE_DBG(("UpdateEventToOverriddenList event_id [%d] srvc_id[%d] TSid[%d] ntwk_id[%d]",
            currentEvent->event_id, currentEvent->service_id,
            currentEvent->transport_stream_id, currentEvent->original_network_id));

    status = UpdateToList(list_head, currentEvent);

    EPGE_DBG(("UpdateEventToOverriddenList status = %d", status));
    return status;
}

/*********************************Link List Implemenation********************************/

static OVERRIDDEN_EVENT_INFO *CreateNode(void)
{
    OVERRIDDEN_EVENT_INFO *node = NULL;

    EPGE_DBG(("CreateNode"));

    node = (OVERRIDDEN_EVENT_INFO *)APIMalloc(sizeof(OVERRIDDEN_EVENT_INFO));

    if( node != NULL)
    {
        node->next = NULL;
    }

    EPGE_DBG(("CreateNode node = %u",node));
    return node;
}

static STATUS AddToList(OVERRIDDEN_EVENT_INFO **list_head, DVB_EVENT_REF *currentEvent)
{
    STATUS                  status  = ERROR;
    OVERRIDDEN_EVENT_INFO   *node   = NULL;

    node = CreateNode();

    if (NULL != node)
    {
        /* copy the event reference in the list */
        memcpy (&(node->event), currentEvent, sizeof(DVB_EVENT_REF));

        /* adding at the beginning of the list */
        node->next  = *list_head;
        *list_head  = node;
        EPGE_DBG(("Added sucessfuly"));
        status = OK;
    }

    EPGE_DBG(("AddToList status = %d",status));

    return status;
}

static STATUS UpdateToList(OVERRIDDEN_EVENT_INFO **list_head, DVB_EVENT_REF *currentEvent)
{
    STATUS                  status          = ERROR;
    BOOLEAN                 isUpdated       = FALSE;
    OVERRIDDEN_EVENT_INFO   *current_node   = NULL;

    current_node = *list_head;

    while ((NULL != current_node) && (FALSE == isUpdated))
    {
        if (TRUE == IsSameService(&(current_node->event), currentEvent))
        {
            current_node->event.event_id = currentEvent->event_id;
            isUpdated = TRUE;
            status = OK;
            EPGE_DBG(("UpdateToList: Service found in Event LIst"));
        }
        current_node = current_node->next;
    }

    if (FALSE == isUpdated)
    {
        EPGE_DBG(("UpdateToList: Service Not found in Event LIst so add to list"));
        status = AddToList(list_head, currentEvent);
    }
    return status;
}

static BOOLEAN IsInList(OVERRIDDEN_EVENT_INFO *list_head, DVB_EVENT_REF *currentEvent)
{
    OVERRIDDEN_EVENT_INFO   *node   = NULL;
    BOOLEAN                 found   = FALSE;

    EPGE_DBG(("IsInList"));

    node = list_head;

    while ((NULL != node) && (FALSE == found))
    {
        if (TRUE == APPBASE_CompareDVBEventRef(currentEvent,&(node->event)))
        {
            EPGE_DBG(("IsInList Found in the List"));
            found = TRUE;
        }
        node = node->next;
    }
    return found;
}

static void DeleteAllNodes(OVERRIDDEN_EVENT_INFO **list_head)
{
    OVERRIDDEN_EVENT_INFO *node         = NULL;
    OVERRIDDEN_EVENT_INFO *temp_node    = NULL;

    EPGE_DBG(("DeleteAllNodes"));

    node = *list_head;

    while (node != NULL)
    {
        temp_node = node->next;
        APIFree(node);
        node = temp_node;
    }
    *list_head = NULL;
}
/*********************************Link List Implemenation********************************/

#ifdef FEATURE_CONTENT_PREDICTION
/* This Timer function is used to Handle Parental Rated Channels for Prediction Tune if the state is
   EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN. The Timer sets timeout to 2 minutes.
   If the timer expires, then this function calls Timer Callback function, which internally
   calls ENGAPIPredictionTuneRestart */
static STATUS
StartPredictionTuneRestartTimer(void)
{
    ULONG   delay   = 0;

    EPGE_DBG(("StartPredictionTuneRestartTimer"));
    delay = MILLI_SECOND * CLIENT_ParentalRatingOverrideTimeout();
    if (delay > 0)
    {
        if(f_predictionTimerId != INVALID_TIMER_ID)
        {
            TIMERUTIL_StopTimer(f_predictionTimerId);
            f_predictionTimerId = INVALID_TIMER_ID;
        }
        TIMERUTIL_StartTimer(&f_predictionTimerId, delay, (TIMER_CALLBACK)ProcessPredictionTuneRestartTimerProc, NULL);
    }
    return(OK);
}

static void ProcessPredictionTuneRestartTimerProc (_in_ TAG user_data)
{
    XSTATUS     xstatus        = XSTATUS_ERROR;
    EPGE_DBG(("ProcessPredictionTuneRestartTimerProc"));
    f_predictionTimerId = INVALID_TIMER_ID;
    EnableRestrictions();
    EPGE_DBG(("ProcessPredictionTuneRestartTimerProc: call ENGAPIPredictionTuneRestart()"));
    xstatus = ENGAPIPredictionTuneRestart();
    if(xstatus != XSTATUS_OK)
    {
        EPGE_ERROR_DBG(("ProcessPredictionTuneRestartTimerProc: Call to ENGAPIPredictionTuneRestart Failed!!!"));
    }
}
#endif

static UBYTE GetEventParentRatingFromPaylod(PL_PARENTAL_EVENT *payload)
{
    EXTENDED_EVENT_INFO event_extn_info = {0};
    SCHEDULE_EVENT evt_info = {{0}};
    UBYTE rating = 0;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type  = STREAM_TYPE_NONE;
    LOCATOR locator = {0};

    if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderInfoEx((CONTEXT_ID)(ULONG)payload->private_data,
                    &xconnection, &stream_type))
    {
        if (stream_type == STREAM_TYPE_PLAYBACK)
        {
            ENGAPIStreamStateGetCurrentDecoderLocatorEx((CONTEXT_ID)(ULONG)payload->private_data, &locator);
            ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&locator,&evt_info);
            rating = evt_info.evt_grid_item.event_rating;
        }
        else
        {
            DVBEIM_GetExtendedEventInfo(&(payload->evt_ref), &event_extn_info);
            rating = event_extn_info.event_rating;
        }
    }
    EPGE_DBG(("GetEventParentRatingFromPaylod() rating[%d]", rating));
    return rating;
}

static PARENTAL_STATUS HandleParentalRatingForChannelChange(PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS status = ERROR;

    if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        status = HandleMWParentalRatingHandling(payload);
    }
    else if ((IS_SI_PARENTAL_ENABLED) && (TRUE == IsEitPfAvailable(&payload->evt_ref)))
    {
        f_is_PMT_Updated = FALSE;
        status = HandleSIParentalRatingOnChannelChange(payload);
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("ProcessParentalRaingForChannelChange() status [%d]", status));
    return status;
}

static PARENTAL_STATUS HandleMWParentalRatingHandling(_in_ PL_PARENTAL_EVENT *payload)
{
    XCONNECTION     xconnection     = XCONNECTION_INVALID;
    STREAM_TYPE     stream_type     = STREAM_TYPE_NONE;
    PARENTAL_STATUS status = PARENTAL_STATUS_ERROR;
    CURR_EVENT_PARENTAL_LOCK_STATE current_state = WAITING_FOR_LOCKED_CHANNEL;

    if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderInfoEx((CONTEXT_ID)(ULONG)payload->private_data,
                    &xconnection, &stream_type))
    {
        /* get the current parental state*/
        current_state = GetState();

        EPGE_DBG(("HandleMWParentalRatingHandling: current stream_type [%d] current state [%d]",
            stream_type, current_state));

        /*Note : If the Event is currently overridden , No need to compare the rating.
        If the rating is rating is lower System will block Avand latter enable AV .
        this could be avoided to get the bad user experience*/

        if ((EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN != current_state) &&
            (EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN != current_state))
        {
            if(stream_type == STREAM_TYPE_PLAYBACK)
            {
                status = HandleMWParentalRatingOnPlaybackStart(payload);
            }
            else
            {
                status = HandleMWParentalRatingOnLiveTune(payload);
            }
       }
       else
       {
            EPGE_DBG(("HandleMWParentalRatingOnLiveTune: Not Need to compare "
                "Rating as thing is already overridden state"));
       }
    }

    EPGE_DBG((" HandleMWParentalRatingHandling :: status %d ", status));
    return status;
}

static PARENTAL_STATUS HandleMWParentalRatingOnLiveTune(_in_ PL_PARENTAL_EVENT *payload)
{
    PARENTAL_STATUS parental_status       = PARENTAL_STATUS_ERROR;
    STATUS          status                = OK;
    LOCATOR         evt_loc               = {0};
    BOOLEAN         is_viewing_problem    = FALSE;
    UBYTE           parental_rating       = 0;

    if (IsPRHandlingRequiredForCurrentEvent())
    {
        status =  VIDEOGUARD_GetParentalRating(payload->private_data, &parental_rating);
        if (status == OK)
        {
            StopParentalTimer();
            evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
            evt_loc.loc.evt_ref.event_id = 0;
            evt_loc.loc.evt_ref.service_id          = payload->evt_ref.loc.srv_ref.service_id;
            evt_loc.loc.evt_ref.original_network_id = payload->evt_ref.loc.srv_ref.original_network_id;
            evt_loc.loc.evt_ref.transport_stream_id = payload->evt_ref.loc.srv_ref.transport_stream_id;

            if (FALSE == IsEventAlreadyOverridden( &evt_loc))
            {
                EPGE_DBG(("HandleMWParentalRatingOnLiveTune() not found in Event List"));

                f_last_processed_parental_evt_info.event_ref = evt_loc.loc.evt_ref;
                f_last_processed_parental_evt_info.evt_rating = parental_rating;
                is_viewing_problem = IsViewingProblem(parental_rating);

                if (is_viewing_problem == TRUE)
                {
                    f_last_processed_parental_evt_info.is_parental_problem = TRUE;
                    HideAVComponents(payload->private_data, TRUE,FALSE);
                    SelfPostParentalRatingProblem(payload->private_data, &(evt_loc.loc.evt_ref));
                }
                else
                {
                    f_last_processed_parental_evt_info.is_parental_problem = FALSE;
                    HideAVComponents(payload->private_data, FALSE,FALSE);
                    VIDEOGUARD_PostClearScreenMessage(payload->private_data);
                }
            }
            else
            {
                EPGE_DBG(("HandleMWParentalRatingOnLiveTune: Parental problem"
                    " for this event is already over-ridden by the user."));
                AutoOverrideParentalRating(payload->private_data);
                HideAVComponents(payload->private_data, FALSE,FALSE);
                /* add to the RB cache here */
                if (TRUE == CLIENT_GetParentalRatingEventCacheEnabled())
                {
                    EPGE_DBG(("HandleMWParentalRatingOnLiveTune() Adding into RB List"));
                    AddEventToOverriddenList(&f_overridden_RB_evt_list_head,
                        &(evt_loc.loc.evt_ref));
                }

            }
        }
        else
        {
            /*Block AV if tuning status is not locked */
            HideAVComponents(payload->private_data, TRUE,FALSE);
            EPGE_DBG(("HandleMWParentalRatingOnLiveTune: Not processing parental "
                "problem Notification has not arrived from Core"));
            StartParentalTimer();
        }
    }
    else
    {
        EPGE_DBG(("HandleMWParentalRatingOnLiveTune: Its not for current event"));
    }

    if (status == OK)
    {
        parental_status = PARENTAL_STATUS_OK;
    }

    EPGE_DBG(("HandleMWParentalRatingOnLiveTune:returns [%d]", parental_status));
    return parental_status;
}

static PARENTAL_STATUS HandleMWParentalRatingOnPlaybackStart(_in_ PL_PARENTAL_EVENT *payload)
{
    STATUS          status                = ERROR;
    LOCATOR         serv_loc              = {0};
    BOOLEAN         is_viewing_problem    = FALSE;
    UBYTE           parental_rating         = 0;
    PARENTAL_STATUS parental_status       = PARENTAL_STATUS_ERROR;

    ENGAPIStreamStateGetCurrentDecoderLocatorEx((CONTEXT_ID)(ULONG)payload->private_data, &serv_loc);
    status = VIDEOGUARD_GetParentalRating(payload->private_data, &parental_rating);
    if(!IsLastProcessedParentalEvt(&(serv_loc.loc.evt_ref), parental_rating) || (TRUE == payload->force))
    {
        StopParentalTimer();
        if(status == OK)
        {
            f_last_processed_parental_evt_info.event_ref = serv_loc.loc.evt_ref;
            f_last_processed_parental_evt_info.evt_rating = parental_rating;

            EPGE_DBG(("HandleMWParentalRatingOnPlaybackStart :xtv_prog_id[%u]",serv_loc.loc.xtv_prog_id));
            is_viewing_problem = IsViewingProblem(parental_rating);

            if(is_viewing_problem == TRUE)
            {
                f_last_processed_parental_evt_info.is_parental_problem = TRUE;
                status = HideAVComponents(payload->private_data, TRUE,FALSE);
                SelfPostParentalRatingProblem(payload->private_data, &(serv_loc.loc.evt_ref));
            }
            else
            {
                f_last_processed_parental_evt_info.is_parental_problem = FALSE;
                status = HideAVComponents(payload->private_data, FALSE,FALSE);
                VIDEOGUARD_PostClearScreenMessage(payload->private_data);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleMWParentalRatingOnPlaybackStart: "
                "IsLastProcessedParentalEvt failed."));
            HideAVComponents(payload->private_data, TRUE,FALSE);
            StartParentalTimer();
        }
    }
    else
    {
        EPGE_DBG(("HandleMWParentalRatingOnPlaybackStart: Already processed event [%d:%d:%d:%d]",
            serv_loc.loc.evt_ref.event_id, serv_loc.loc.evt_ref.service_id,
            serv_loc.loc.evt_ref.transport_stream_id,
            serv_loc.loc.evt_ref.original_network_id));
    }

    if(status == OK)
    {
        parental_status = PARENTAL_STATUS_OK;
    }

    EPGE_DBG(("HandleMWParentalRatingOnPlaybackStart: return status [%d]", parental_status));
    return parental_status;
}

static BOOLEAN IsViewingProblem(_in_ UBYTE p_rating)
{
    UBYTE  ca_parental_rating = 0;
    BOOLEAN is_viewing_problem = FALSE;
    STATUS status = ERROR;

    if (p_rating > 0)
    {
        status = STORAGE_GetParentalRating (CA_SUPER_USER_ID,
            (UBYTE*)&ca_parental_rating);
        /*If card is not available then raise parental problem*/
        if (status == OK)
        {
            EPGE_DBG((" IsViewingProblem: ca_parental_rating [%d] p_rating[%d]",
                ca_parental_rating, p_rating));

            if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
            {
                if (p_rating > ca_parental_rating)
                    is_viewing_problem = TRUE;
            }
            else if (p_rating >= ca_parental_rating)
            {
                 is_viewing_problem = TRUE;
            }
        }
        else
        {
            is_viewing_problem = TRUE;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("IsViewingProblem:Querying "
            "rating for this event failed:Show AV. status[%d]", status));
    }

   EPGE_DBG(("IsViewingProblem :  [%s]", is_viewing_problem ? "TRUE" :"FALSE"));
   return is_viewing_problem;
}

static BOOLEAN IsAvAllowedForFTAService()
{
    STATUS status = ERROR;
    BOOLEAN is_allowed = FALSE;
    PARENTAL_RATING_CONFIG parenatal_config = {0};

    if (IS_SI_PARENTAL_ENABLED)
    {
        is_allowed = CLIENT_IsSIParentalRatingEnabledForFTAService();
    }
    else if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        status = CLIENT_GetParentalRatingConfig(&parenatal_config);
        if (status == OK)
        {
            is_allowed = parenatal_config.is_pr_enabled_for_FTA;
        }
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("IsAvAllowedForFTAService :  [%s]", is_allowed ? "TRUE" :"FALSE"));
    return is_allowed;
}

static ULONG GetDefaultTimeoutForTimer(void)
{
    STATUS status = ERROR;
    ULONG time_duration = 0;
    PARENTAL_RATING_CONFIG parenatal_config = {0};

    if (IS_SI_PARENTAL_ENABLED)
    {
        time_duration = CLIENT_DefaultEITPFTimeOutForSIParentalHandler();
    }
    else if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        status = CLIENT_GetParentalRatingConfig(&parenatal_config);
        if (status == OK)
        {
            time_duration = parenatal_config.default_timeout;
        }
    }
    else
    {
        /*MISRA*/
    }
    EPGE_DBG(("GetDefaultTimeoutForTimer time_duration : [%d]", time_duration));
    return time_duration;
}

static BOOLEAN IsAvShownOnTimeOut(void)
{
    STATUS status = ERROR;
    BOOLEAN is_allowed = FALSE;
    PARENTAL_RATING_CONFIG parenatal_config  = {0};

    if (IS_SI_PARENTAL_ENABLED)
    {
        is_allowed = CLIENT_IsAVShownOnEITPFTimeOutForSIParentalHandler();
    }
    else if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        status = CLIENT_GetParentalRatingConfig(&parenatal_config);
        if (status == OK)
        {
            is_allowed = parenatal_config.is_av_shown_on_timeOut;
        }
    }
    else
    {
        /*MISRA*/
    }

    EPGE_DBG(("IsAvShownOnTimeOut :  [%s]", is_allowed ? "TRUE" :"FALSE"));
    return is_allowed;
}

static BOOLEAN IsPMTUpdated(void)
{
    BOOLEAN is_PMT_Updated = FALSE;

    if (IS_SI_PARENTAL_ENABLED)
    {
        is_PMT_Updated = f_is_PMT_Updated;
    }

    EPGE_DBG(("IsPMTUpdated :  [%s]", is_PMT_Updated ? "TRUE" :"FALSE"));
    return is_PMT_Updated;
}

static UBYTE *State2Str(_in_ CURR_EVENT_PARENTAL_LOCK_STATE state)
{
#ifdef _DEBUG
    switch (state)
    {
        case WAITING_FOR_LOCKED_CHANNEL:
            return (UBYTE *)"WAITING_FOR_LOCKED_CHANNEL";
        case WAITING_FOR_OVERRIDE:
            return (UBYTE *)"WAITING_FOR_OVERRIDE";
        case EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN:
            return (UBYTE *)"EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_MANUAL_OVERRIDDEN";
        case EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN:
            return(UBYTE *)"EVENT_EXCEEDS_PARENTAL_LIMIT_BUT_AUTO_OVERRIDDEN";
        default:
            break;
     }
#endif
    return (UBYTE *)"unknown";
}

static UBYTE *ParentalEvent2Str(_in_ PARENTAL_EVENT event)
{
#ifdef _DEBUG
    switch (event)
    {
        case  PARENTAL_EVENT_CHANNEL_CHANGE:
        return (UBYTE *)"PARENTAL_EVENT_CHANNEL_CHANGE";
        case  PARENTAL_EVENT_NEW_PMT_UPDATE:
        return (UBYTE *)"PARENTAL_EVENT_NEW_PMT_UPDATE";
        case PARENTAL_EVENT_EIT_PF_CHANGE:
        return (UBYTE *)"PARENTAL_EVENT_EIT_PF_CHANGE";
        case  PARENTAL_EVENT_VALID_PIN_ENTRY:
        return (const char *)"PARENTAL_EVENT_VALID_PIN_ENTRY";
        case  PARENTAL_EVENT_FROM_STANDBY:
        return (UBYTE *)"PARENTAL_EVENT_FROM_STANDBY";
        case  PARENTAL_EVENT_SMART_CARD_RESET:
        return (UBYTE *)"PARENTAL_EVENT_SMART_CARD_RESET";
        case  PARENTAL_EVENT_SMART_CARD_READY:
        return (const char *)"PARENTAL_EVENT_SMART_CARD_READY";
        case  PARENTAL_EVENT_RATING_PROBLEM:
        return (UBYTE *)"PARENTAL_EVENT_RATING_PROBLEM";
        case  PARENTAL_EVENT_USER_RATING_CHANGE:
        return (UBYTE *)"PARENTAL_EVENT_USER_RATING_CHANGE";
        case  PARENTAL_EVENT_MW_PARENTAL_RATING:
        return (UBYTE *)"PARENTAL_EVENT_MW_PARENTAL_RATING";
        case  PARENTAL_EVENT_SERVICE_RUNNING:
        return (UBYTE *)"PARENTAL_EVENT_SERVICE_RUNNING";
        case  PARENTAL_EVENT_SERVICE_UNAVAILABLE:
        return (UBYTE *)"PARENTAL_EVENT_SERVICE_UNAVAILABLE";
        case  PARENTAL_EVENT_NONE:
        return (UBYTE *)"PARENTAL_EVENT_NONE";
        default:
        break;
     }
#endif
    return (UBYTE *)"unknown";
}

