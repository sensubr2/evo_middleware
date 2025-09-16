/*
  Copyright (C) 2019  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Purpose: Pvr PLE(PLAY LIST ENGINE) Session interface
  ===========================================================================
\*****************************************************************************/

#ifndef PLE_SESSION_H
#define PLE_SESSION_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "nds/xstd.h"

#include "system_common.h"
#include "systemlocator.h"
#include "systemobject_common.h"

#include "pvr.h"
#include "type.h"
#include "apitype.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pvr.h"
#include "xclient.h"
#include "pscser_common.h"

#include "type.h"
#include "xtvtypes.h"

/*===========================================================================*/
/**  @brief  Initialization of the PLE COMMON INTERFACE.
*/
#define SUBT_HANDLE_ILLEGAL       (0xFFFFFFFFU) /*!< @brief An illegal value for a substitution handle. */

#define PLE_HANDLE_ILLEGAL        ((PLE_HANDLE)0xFFFFFFFF) /* illegal ple handle value */
#define PLE_XPROGRAM_ID_ILLEGAL   XPROGRAM_ID_ILLEGAL      /*!< @brief illegal program ID value */
#define PLE_XCATHANDLE_ILLEGAL    XCATHANDLE_ILLEGAL       /*!< @brief illegal catalog handle value */

#define PLE_IF_JOB                    1U
#define PLE_CFG_FILE            "ple.cfg"

extern uint32_t PVR_main_diag_segment_id;

typedef uint32_t   PLE_HANDLE;
typedef XULONG     PLE_XPROGRAM_ID;
typedef void       *PLE_XCATHANDLE;
typedef uint32_t   PLE_PLAY_HANDLE;

typedef enum PLE_RETURN_STATUS_
{
        PLE_STAT_VAL_OK = 0,
        PLE_STAT_VAL_FAILURE,
        PLE_STAT_VAL_NOT_FOUND,
        PLE_STAT_VAL_NOT_SUPPORTED,
        PLE_STAT_VAL_PARAM_ERROR,
        PLE_STAT_VAL_MEMORY_ALLOCATION_ERROR,
        PLE_STAT_VAL_LAST                  /* Last value of the enum */
} PLE_RETURN_STATUS;

/* VRM JOB return status values. */
#define PLE_STATUS_OK                       (SYSTEM_MAKE_COMPONENT_STATUS( \
    PLE_COMP_ID, PLE_IF_JOB, SEVERITY_NONE,   PLE_STAT_VAL_OK)) /*!< @brief Success status for the PLE API*/

#define PLE_STATUS_NOT_FOUND                (SYSTEM_MAKE_COMPONENT_STATUS( \
    PLE_COMP_ID, PLE_IF_JOB, SEVERITY_WARNING, PLE_STAT_VAL_NOT_FOUND)) /*!< @brief Not Found status */

#define PLE_STATUS_FAILURE                  (SYSTEM_MAKE_COMPONENT_STATUS( \
    PLE_COMP_ID, PLE_IF_JOB, SEVERITY_SEVERE, PLE_STAT_VAL_FAILURE)) /*!< @brief General failure status for PLE API */

typedef uint32_t   SUBST_HANDLE;

/** @brief Reason of instruction */
typedef enum SESSION_STOP_INSTRUCTION_REASON_tag
{
    SESSION_STOP_REASON_UNDEF = 0,
    SESSION_STOP_REASON_LIVE_STOPPED_BY_RBPLAY,    /*!< @brief Live has been stopeed because of start of RB Play  */
    SESSION_STOP_REASON_LIVE_LAST
} SESSION_STOP_INSTRUCTION_REASON;


/** @brief SUBST_CREATED_PAYLOAD payload */
typedef struct SUBST_CREATED_PAYLOAD_TAG
{
    SUBST_HANDLE    subst_handle;    /*!< @brief Substitution handle */
    xint64_t transition_pts;
} SUBST_CREATED_PAYLOAD;

/** @brief SUBST_DESTROYED_PAYLAOD payload */
typedef struct SUBST_DESTROYED_PAYLAOD_TAG
{
    SUBST_HANDLE    subst_handle;    /*!< @brief Substitution handle */
} SUBST_DESTROYED_PAYLAOD;

/** @brief SUBST_SWITCHED_PAYLAOD payload */
typedef struct SUBST_SWITCHED_PAYLAOD_TAG
{
    SUBST_HANDLE    subst_handle_out;    /*!< @brief Substitution switched out handle */
    SUBST_HANDLE    subst_handle_in;    /*!< @brief Substitution switched in  handle */
} SUBST_SWITCHED_PAYLAOD;

/** @brief FORCE_SET_POSITION_PAYLAOD payload */
typedef struct FORCE_SET_POSITION_PAYLAOD_TAG
{
    xint64_t abs_shrec_position;
} FORCE_SET_POSITION_PAYLAOD;

typedef struct PLE_EVENT_DATA_
{
    PLE_HANDLE hPle;
    union ple_ {
        SUBST_CREATED_PAYLOAD      subst_created; /* payload for substitution created event */
        SUBST_DESTROYED_PAYLAOD    subst_destroyed; /* payload for substitution destroyed event */
        SUBST_SWITCHED_PAYLAOD     subst_switched; /* payload for substitution switched event */
        FORCE_SET_POSITION_PAYLAOD force_set_position; /* payload for force set position event */
        bool                       bstart_live_in_subst; /* boolean flag that indicates if we start in subst or not*/
    } ple;        /* Specific information per event */
} PLE_EVENT_DATA;

/** @brief Events that the ple module notifies on */
typedef enum PLE_EVENT_TAG
{
    PLE_EVENT_UNDEF = 0,
    PLE_EVENT_SESSION_STOPPED,                /* session has been stopped        */
    PLE_EVENT_SESSION_DESTROYED,              /* session has been destroyed or is failed    */
    PLE_EVENT_SESSION_HALTED,                 /* session has been halted    */
    PLE_EVENT_SUBST_CREATED,                  /* substitution has been created    */
    PLE_EVENT_SUBST_DESTROYED,                /* substitution has been destroyed    */
    PLE_EVENT_SUBST_SWITCHED,                 /* substitution has been switched    */
    PLE_EVENT_GO_ON_SET_POSITION,             /* the set position can take place*/
    PLE_EVENT_FORCE_SET_POSITION,             /* force the set position to the position where the exception occured*/
    PLE_EVENT_SET_POSITION_ERROR,             /* an error occurred during set position*/
    PLE_EVENT_RUN_MAIN,                       /* run the main mcon*/
    PLE_EVENT_LAST                            /* enum last value */
} PLE_EVENT;

/** @brief Events that the ple module notifies on */
typedef enum PLE_SUBST_STATUS
{
    PLE_SUBST_STATUS_UNDEF = 0,
    PLE_SUBST_STATUS_LIVE_TO_SUBST,              /* Live to Substitution transition        */
    PLE_SUBST_STATUS_SUBST_TO_LIVE,              /* Substitution to Live transition        */
    PLE_SUBST_STATUS_LAST                        /* enum last value */
} PLE_SUBST_STATUS;

/* Connection status definitions */
typedef enum PLE_SESSION_XCON_STATUS_
{
    PLE_SESSION_XCON_STATUS_UNDEFINED = 0,

    PLE_SESSION_XCON_STATUS_CONFIGURING,
    PLE_SESSION_XCON_STATUS_CONFIGURED,
    PLE_SESSION_XCON_STATUS_ACTIVATING,
    PLE_SESSION_XCON_STATUS_ACTIVE,
    PLE_SESSION_XCON_STATUS_STOPPING,
    PLE_SESSION_XCON_STATUS_STOPPED,
    PLE_SESSION_XCON_STATUS_RELEASING,

    PLE_SESSION_XCON_STATUS_LAST            /* Last value of the enum */
}PLE_SESSION_XCON_STATUS;

/* ple event listener */
typedef SYSTEM_STATUS (*PLE_CALLBACK) (PLE_EVENT ple_event, const PLE_EVENT_DATA *p_event_data);

#define PLE_CALLBACK_NULL    ((PLE_CALLBACK) NULL) /*!< @brief A null value for the ple event listener. */


/**  @brief parameters to start a ple session */
typedef struct PLE_PARAMS_{
    SYSTEMLOCATOR_Handle    source_locator; /* service locator of live or recording */
    XLOCATOR                dest_cfg;       /* destination xlocator to configure xconnection.*/
    PSC_RCM_JOB_HANDLE      hRcmJob;
    SYSTEMOBJECT_HANDLE     hLiveSCI;       /* Latest SCI for the live Job */
    XCATHANDLE              object_id;      /* main asset xcat object id. should be XCATHANDLE_ILLEGAL in case of live session*/
    PLE_HANDLE              hRecordPle;     /* ple record session.for RB play sessions only*/
    int32_t                 speed;          /* initial speed ( for playback) */
    PLE_CALLBACK            ple_cb;         /* callback to be notified on PLE_EVENTs */
    SYSTEMLOCATOR_Handle    rb_service_locator;    /* Service locator of the RBPlayback */
} PLE_PARAMS;


/* PLE session messages types */
typedef enum PLE_SESSION_MSG_TYPE_
{
    E_PLE_SESSION_MSG_TYPE_PMT_RECEIVED = E_PSC_NOTIFY_INTERNAL_PLE_MODULE_RANGE_START,
    /* Payload: long value - pmt_handle */
    E_PLE_SESSION_MSG_TYPE_PLE_INTERNAL = E_PSC_NOTIFY_INTERNAL_PLE_MODULE_RANGE_START + 1,
    /* Payload: long value - Ple event, void pointer - payload (Handles all Ple events type of E_PLE_MSG_TYPE and E_PLE_POS_MSG_TYPE)*/
    E_PLE_SESSION_MSG_TYPE_SUBST_STATUS = E_PSC_NOTIFY_INTERNAL_PLE_MODULE_RANGE_START + 2,
    /* Payload: enum value - PLE_SUBST_STATUS */

    /* max 5 !!! see E_PSC_NOTIFY_INTERNAL_PLE_MODULE_RANGE_END */
    E_PLE_SESSION_MSG_TYPE_LAST
} PLE_SESSION_MSG_TYPE;


/*===========================================================================*/

XSTATUS PLE_SESSION_Init(void);

XSTATUS PLE_SESSION_Term(void);

XBOOL   PLE_SESSION_IsInitialized(void);

XSTATUS PLE_SESSION_SendMessage(XMSG *p_msg);

XSTATUS PLE_SESSION_CreateLiveSession(const PLE_PARAMS *p_ple_params,
                             PLE_HANDLE    *p_hPle);

XSTATUS PLE_SESSION_AttachMcon( PLE_HANDLE hPle, XCONNECTION mcon );

XSTATUS PLE_SESSION_GetStartingEntry(PLE_HANDLE hPle, bool* pStartInSubst);

XSTATUS PLE_SESSION_UpdateLiveSessionSCI( PLE_HANDLE hPle, SYSTEMOBJECT_HANDLE hSCI);

XSTATUS PLE_SESSION_ReceiveMessage( _in_ XMSG *pMsg );

XSTATUS PLE_SESSION_SuspendSession(PLE_HANDLE  hPle);

XSTATUS PLE_SESSION_ResumeSession(PLE_HANDLE  hPle);

XSTATUS PLE_SESSION_StopSession(PLE_HANDLE  hPle, SESSION_STOP_INSTRUCTION_REASON instruction_reason);

XSTATUS PLE_SESSION_DestroySession(PLE_HANDLE hPle);

SYSTEM_STATUS PLE_SESSION_GetXConStatus (XCONNECTION xcon, PLE_SESSION_XCON_STATUS *p_ple_session_xcon_status);

XCATHANDLE PLE_GetCatalogHandle (void);

SYSTEM_STATUS PLE_CatalogSubstVerifyRequest (PLE_XPROGRAM_ID prog_id);

SYSTEM_STATUS PLE_BasicSubstPlayStart (PLE_HANDLE hPle,
                                                 PLE_XPROGRAM_ID prog_id,
                                                 XCONNECTION_HANDLE sharing_mcon,
                                                 PLE_PLAY_HANDLE *subst_play_handle);

SYSTEM_STATUS PLE_BasicSubstPlayStop (PLE_PLAY_HANDLE subst_play_handle);

void PLE_SESSION_ConfigureMcon(PLE_HANDLE hPle, XCONNECTION mcon);

#endif /*PLE_SESSION_H*/


