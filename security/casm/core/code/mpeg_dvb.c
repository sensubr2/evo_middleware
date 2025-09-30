/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without    whose
*  prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE X
*  Task/Module Name    :  CA Interface
*  File Name           :  CA_MPEG.c
*  Author              :  Bernard Wozny
*  Originated          :  January 2000
*
*  Description         :  Functions to support MPEG/DVB enquiries
*                          and stream information for verifier
*
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    02.01.96 - v1.0        Initial version.
*
*  $Revision:   1.70  $$Author:   karthickr  $$Date:   Jul 25 2007 17:26:42  $
*
******************************************************************************/
/*lint -e652*/

/* General includes */
#include <string.h>
#include <stdio.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ucos.h"
#include "coredbg.h"

/* Intramodule includes */
#include "_n3t008.h"
#include "n3t009.h"
/* #include "ndsibip.h" - - Not supported in Verifier API. Instead using ibt004 */
#include "ibt004.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#include "ca_core.h"
#include "pmtclass.h"
#include "casm_ev.h"
#include "can3app.h"
#include "gca_int.h"
#include "caoshndl.h"

#include "mpeg_dvb.h"
#include "sub_mon.h"
#include "casmott.h"

#ifdef BISS_SUPPORT
#include "bissdesc.h"
#endif /*BISS_SUPPORT*/

#ifdef CI_SUPPORT
#include "ci_ca.h"
#endif /*CI_SUPPORT*/

/*lint +e652*/
/*-----------------------------------------------
*  SECTION ::  DEFINES
*-----------------------------------------------*/
#define INVALID_INDEX                    (0xFF)
#define MAX_MPEG_ELEMENTARY_STREAMS      (10)
#define VERIFIER_TASK_TIMEOUT            (100)
#define TIMER_TICKS_PER_SEC              (50)
#define TIMER_DELAY                      (TIMER_TICKS_PER_SEC * 2)
#define INVALID_ALARM_HANDLE             (NULL)
#define MAX_STREAM_TYPE                  (10)
#define CA_table_id                      (0x01)
#define PM_table_id                      (0x02)
#define EITPF_table_id                   (0x4E)
#define NOT_PRESENT                      (0xFFFF)
#define RESERVED                         (0xFFFF)
#define DEFAULT_RECM_CASID               (0x9FF)
#define SIZEOF_TABLE_ID                  (1)
#define SIZEOF_SECTION_LENGTH            (2)
#define SIZEOF_CONDITIONAL_ACCESS_HEADER (8)
/* Undocumented Core API to clear IRD NVRAM */
#define ONES                             (0xFF)
#define NDS_SPECIAL_CASID_ONES           (0x0FFFF)
#define MAX_NDS_CAS_IDS_WHITE_LIST_SIZE     (20)
#define SET_FLAG(flags, bit)                 (flags |= 1 << bit)
#define RESET_FLAG(flags, bit)               (flags &= ~(1 << bit))
#define FLAG_SET(flags, bit)                 (flags & 1 << bit)
#define FREE_DESCRAMBLER(p_descrambler)      (p_descrambler->es_pid = 0; p_descrambler->stream_status = NOT_AVAILABLE)
#define DESCRAMBLER_FREE(p_descrambler)      (p_descrambler->es_pid == 0)
#define DESCRAMBLER_ALLOCATED(p_descrambler) (p_descrambler->es_pid)
#define SERVICE_CMP(SERVICE_A, SERVICE_B)    (ServiceCmp((const X_SERVICE_REF *)SERVICE_A, (const X_SERVICE_REF *)SERVICE_B))
#define NEW(type)                            (type *)NewObject(sizeof(type))
#define DELETE(pobject)                      (DeleteObject(pobject))
#ifdef ENABLE_LP64_SUPPORT
#define CHECK_BIT(value, mask)               (((uintptr_t)value & (uintptr_t)mask) == 0 ? FALSE : TRUE)
#else
#define CHECK_BIT(value, mask)               (((unsigned int)value & (unsigned int)mask) == 0 ? FALSE : TRUE)
#endif

#define MAX_SERVICE_PER_SLOT                 256
#define SERVICE_BITMAP_INVALID_SLOT_ID      0xFFFF
#ifdef ENABLE_LP64_SUPPORT
#define SUB_TABLE_VERSION_CHANGED(__HANDLE__)   ((((uintptr_t)(__HANDLE__))& SUB_TABLE_NEW_VERSION)==SUB_TABLE_NEW_VERSION)
#else
#define SUB_TABLE_VERSION_CHANGED(__HANDLE__)   ((((int)(__HANDLE__))& SUB_TABLE_NEW_VERSION)==SUB_TABLE_NEW_VERSION)
#endif

/*-----------------------------------------------
* SECTION:: EXTERN FUNCTIONS
*-----------------------------------------------*/

extern void NCIEraseNdsNvram( UBYTE value);
extern UBYTE FindFecmIndexWithConnection(TAG connection);

extern void CaTableKillFecmTimer(UBYTE indx);
extern void CaTableDisableFecm(UBYTE indx);

extern OS_EVENT *CASM_EV_QUEUE;

#ifdef DISPLAY_CLEAR_MODE_OSD
extern struct osd_msg_state current_osd_msg;
#endif

#ifdef CI_SUPPORT
extern BOOLEAN CheckCamInserted(USHORT ci_slot);
extern BOOLEAN IsCamInitialized(void);
#endif /* CI_SUPPORT */

static TAG SetSubscrtiptionMonAlarm(void);

extern void ProcessClearModeOsd(TAG connection, UBYTE osd_number);

#ifdef OCT_USED
extern void CreateSGWUrlDesc(UBYTE *sgw_url_desc, UBYTE *server_path, ULONG *bytes_added);
extern void CreateGenericUriDesc(UBYTE *uri_desc, UBYTE *server_path, ULONG *bytes_added);
extern void CORE_GetSecureGatewayAddr(BOOLEAN *info_available, UBYTE *SGWAddr);
#endif /*OCT_USED*/
/*-----------------------------------------------
* SECTION:: ENUMS
*-----------------------------------------------*/

typedef enum {NOT_AVAILABLE, CLEAR, SCRAMBLED, NUM_STREAM_STATES} STREAM_STATUS;

/*Subscrtiptional Monitoring Status*/

typedef enum
{
    SM_INVALID_STATE = 0x0,
    SM_PPV_CONFIG_RECEIVED = 0x01,
    SM_TDT_RECEIVED = 0x02,
    /*
    SM_BITMAP_SLOT_READ = 0x04,
    SM_ALARM_SET = 0x08,
    */ /*Reserved for future use */
    SM_CW_CHECK_CHANGED = 0x10,
    SM_CAM_UNROUTED = 0x20
}SUBSCRIPTION_MONITORING_STATUS;

#ifdef FEATURE_MEDIACAS_SUPPORT
// This notification tells mediacas engine that parsing of PMT is completed.
// Mediacas engine proceeds with creating session after PMT parsing is completed
// This notification is used only for mediacas feature in Android
extern STATUS X_ServiceComponentInfoPMTParsed(NDS_ULONG x_connection);
#endif


extern GCA_STATUS GetSubscriptionStatusFromSlot(USHORT slot_id, void *service_bitmap_slot_data,
                                                SUBSCRIPTION_STATUS* subscrtiption_status, ULONG ca_service_id);

void SubMonAlarmCBFunc(void *vPtr);

static TAG f_alarm_cb_handle = NULL;

#ifdef CI_BCM7325_SUPPORT
static TAG f_last_cam_service_xconnection;
static BOOLEAN f_check_slot_for_subscription = FALSE;
#endif
static BOOLEAN f_app_clear_mode_viewing_by_control = FALSE;

/*This variable will be set temporarily to ignore clearbit value for FTA content to view */
UBYTE temp_clear_mode_viewing_allowed = CLEAR_MODE_VIEWING_NOT_ALLOWED;

static ULONG f_subscription_mon_status = (ULONG)SM_INVALID_STATE;

#ifdef MONITOR_SUBSCRIPTION_STATUS
static void SubmonHandleControlWordChanged(void);
static GCA_STATUS GetSubscriptionStatus(void);
#endif

static void ReadSlotandSetAlarm(void);

/*-----------------------------------------------
* SECTION:: STRUCTURES
*-----------------------------------------------*/



/*
TS_program_map_section() {
    table_id                     8    uimsbf
    section_syntax_indicator     1    bslbf
    '0'                             1    bslbf
    reserved                     2    bslbf
    section_length                12    uimsbf
    program_number                16    uimsbf
    reserved                     2    bslbf
    version_number                 5    uimsbf
    current_next_indicator         1    bslbf
    section_number                 8    uimsbf
    last_section_number             8    uimsbf
    reserved                     3    bslbf
    PCR_PID                        13    uimsbf
    reserved                     4    bslbf
    program_info_length            12    uimsbf
    for (i=0; i<N; i++) {
        descriptor()
    }
    for (i=0;i<N1;i++) {
        stream_type                 8    uimsbf
        reserved                 3    bslbf
        elementary_PID            13    uimsnf
        reserved                 4    bslbf
        ES_info_length            12    uimsbf
        for (i=0; i<N2; i++) {
            descriptor()
        }
    }
    CRC_32                        32    rpchof
}
*/
/*
CA_descriptor() {
    descriptor_tag             8    uimsbf
    descriptor_length         8  uimsbf
    CA_system_ID            16    uimsbf
    reserved                 3    bslbf
    CA_PID                    13    uimsbf
    for ( i=0; i<N; i++) {
        private_data_byte     8    uimsbf
    }
}
*/

typedef struct
{
    UBYTE table_id[1];
    UBYTE section_length[2];
    UBYTE reserved[2];
    UBYTE version_number[1];
    UBYTE section_number[1];
    UBYTE last_section_number[1];
    UBYTE descriptors[1];
} CONDITIONAL_ACCESS_HEADER;

typedef struct
{
    UBYTE table_id[1];
    UBYTE section_length[2];
    UBYTE program_number[2];
    UBYTE version_number[1];
    UBYTE section_number[1];
    UBYTE last_section_number;
    UBYTE PCR_PID[2];
    UBYTE program_info_length[2];
    UBYTE outer_descriptors[1];
} PROGRAM_MAP_SECTION_HEADER;

typedef struct
{
    UBYTE table_id[1];
    UBYTE section_length[2];
    UBYTE service_id[2];
    UBYTE version_number[1];
    UBYTE section_number[1];
    UBYTE last_section_number;
    UBYTE transport_stream_id[2];
    UBYTE original_network_id[2];
    UBYTE segment_last_section_number[1];
    UBYTE last_table_id[1];
    /* event descriptor loop starts here - first event in section follows */
    UBYTE event_id[2];
    UBYTE start_time[5];
    UBYTE duration[3];
    UBYTE descriptors_loop_length[2];
    UBYTE descriptors[1];
} EVENT_INFORMATION_SECTION_HEADER;

struct object_and_tag
{
    HANDLE tag[1];
};

X_APP_ID default_app =
{
    0xFFFFFFFF,
    0xFFFFFFFF
};

/* dummy es_descriptor for use in those calls to X_ServiceComponentInfo */
/* where a real es_descriptor would not be applicable */

static X_ES_DESCRIPTOR null_es_descriptor =
{
    0xFFFF,
    0xFFFF,
    0,
    NULL
};

typedef struct
{
    TAG connection;
    USHORT id;
    HANDLE CAT_handle;
} CA_SYSTEM;

typedef struct CwStatusData
{
    NDS_ULONG x_connection;
    X_SERVICE_REF service;
    NDS_ULONG stream_number;
    NDS_ULONG stream_type;
    CA_STREAM_OPERATION operation;
    NDS_BYTE cw_status;
}CA_PL_SET_CONTROL_WORD_STATUS;


typedef struct component
{
    struct component *next;
    STREAM_STATUS stream_status;
    struct service *parent_service;
    ULONG stream_type;
    USHORT es_pid;
    USHORT passage_pid;
    BOOLEAN is_set_by_core;
} COMPONENT;

typedef struct service
{
    struct service *next;
    TAG connection;
    SERVICE_REF dvb_reference;
    HANDLE pmt_handle;
    CA_STREAM_OPERATION x_operation;
    COMPONENT *components;
    UBYTE scrambled_components;
} SERVICE;

/*
* ESINFO: Structure to store the PID ,its Timer handle and related contents.
*         This is feature is required for scrambled service but no ecm's,
*         basically forcing it to a FTA service.
*/

typedef struct _stream_info
{
    ULONG   streamtype;  /*streamtype of the PID*/
    ULONG   es_pid;      /*stream pid number*/ /*USHORT is reserved*/
}STREAM_INFO;

typedef struct _es_info
{
    struct _es_info *next;
    STREAM_INFO             streams[MAX_STREAM_TYPE];
    ULONG                   ecm_pid;/*USHORT is reserved*/
    HANDLE                  timerhandle; /*timer handle for that pid*/
    TAG                     xconnection; /*xconnection for the service*/
}ES_INFO;

/*
* SERVICE_BITMAP_INFO: Structure to store number of service bitmap blocks and
*                      record length given by verifier.
*/
typedef struct tag_service_bitmap_info
{
    USHORT number_of_service_bitmap_blocks;
    USHORT service_bitmap_block_record_length;
}SERVICE_BITMAP_INFO;



/*-----------------------------------------------
* SECTION:: STATIC GLOBAL VARIABLES
*-----------------------------------------------*/

/* CQ1273989-Live and Playback Issue in Core component for FTA service which has NDS CA descriptor or Third party CA Descriptor */
static ES_INFO *f_decoder_es_info = NULL;
static SERVICE *services = NULL; /* head of services linked list */

static SERVICE_BITMAP_INFO service_bitmap_info = {0};
static SUBSCRIPTION_STATUS subscription_status  = CA_VALID_SUBSCRIPTION;

static DVB_EVENT_REF        whitelisted_FTA_services[NUM_WHITELIST_FTA_SERVICES] = {0};

/*-----------------------------------------------
* SECTION:: STATIC FUNCTIONS
*-----------------------------------------------*/
static void ProcessCATable(TAG connection);
static void ParseCATForUSBCamCaSystem(const CA_SYSTEM *CA_system);
static void NewCATDescriptor(const CA_SYSTEM *CA_system);
static void ProcessPMTSubTable(HANDLE pmt_context);
static void DisableService(TAG connection);
static void ParsePMT(SERVICE *pservice);
static SERVICE *GetService(TAG connection);
static GCA_STATUS GetServiceScrambledStatusFromPMT(SERVICE *pservice,
                               ULONG *pscrambledstatus);
static void RemoveEsInfoEntryEsPid(TAG xconnection, ULONG stream_type, USHORT es_pid);
static void ResetEsInfoStreams(ES_INFO *p_dec_es_info);
static void RemoveEsInfoEntryEcmPid(TAG xconnection, USHORT ecm_pid);
static void RemoveEsInfoEntryXconnection(TAG xconnection);
static void AddEsInfoEntry(TAG xconnection, ULONG stream_type, USHORT es_pid, USHORT ecm_pid);
static void ECMRequestTimerExpired(HANDLE id);
static void DoNotAvailable(COMPONENT *, const DVB_ES_INFO *, const CA_DESCRIPTOR *);
static void DoClear(COMPONENT *, const DVB_ES_INFO *, const CA_DESCRIPTOR *);
static void DoScrambled(COMPONENT *, const DVB_ES_INFO *, const CA_DESCRIPTOR *);

static BOOLEAN IsViewingPermitted(SERVICE *pservice, COMPONENT *pcomponent);
static BOOLEAN IsWhitelistedService(SERVICE *pservice);
static BOOLEAN IsClearModeOSDRequiredForEnhancedServices(COMPONENT *pcomponent);
static BOOLEAN IsAlreadyProcessedPID(SERVICE *pservice, USHORT component_index, COMPONENT *component);
static void ProcessClearModePermission(SERVICE *pservice);
/* extern void CaN3AppCallbackPFAcquired(HANDLE table_tag); */
/* static void ProcessEITPFSubTable(HANDLE eitpf_handle); */

static USHORT GetServiceSubscriptionSlotId(ULONG ca_service_id, USHORT max_slots);

/*-----------------------------------------------
* SECTION:: GLOBAL VARIABLES
*-----------------------------------------------*/
UBYTE clear_mode_viewing_allowed = CLEAR_MODE_VIEWING_ALLOWED;
CA_SYSTEM CA_system              = {NULL, 0, NULL};
CA_SYSTEM RECM_CA_system         = {NULL, DEFAULT_RECM_CASID, NULL};
OS_EVENT  *ca_sem;

/*-----------------------------------------------
* SECTION::FUNCTIONS
*-----------------------------------------------*/

NDS_STATUS GetLiveXconnection(TAG *connection);
#ifdef CI_SUPPORT
void StartCIService(TAG connection);
void ProcessCaDescAndRouteCAM(const UBYTE *p_descriptor,USHORT descriptors_length,SERVICE *pservice,BOOLEAN scrambled_other);
#endif /* CI_SUPPORT */

void (* const StreamActionFn[])(COMPONENT *, const DVB_ES_INFO *, const CA_DESCRIPTOR *) =
{
    DoNotAvailable,
    DoClear,
    DoScrambled
};


/*-----------------------------------------------
* SECTION:: FEATURE SPECIFIC
*-----------------------------------------------*/
#ifdef BISS_SUPPORT
/* Added for BISS Support */
static BOOLEAN Session_Enabled = FALSE;
static BOOLEAN biss_enabled = TRUE;
static BOOLEAN is_biss_service = FALSE;
void NotifyAPPBISSService(SERVICE_REF *service_ref,void *x_connection);
#endif /*BISS_SUPPORT*/

BOOLEAN CheckNdsCaId(USHORT ca_system_id);

#define MAX_COUNT_UNKNOWN_CASYSID 16

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
/* List of ca system id supported by the CAM(s) */
extern CAM_CA_SYSTEM_ID_LIST Cam_Ca_System_Id_List;
#ifndef MAX_USB_CAM_EMM_PIDS
#define MAX_USB_CAM_EMM_PIDS    10
#endif
static USHORT f_num_emm_pids;
static USHORT f_emm_pid_list[MAX_USB_CAM_EMM_PIDS] ={0};
#endif
static USHORT f_unknown_CA_SystemIDs[MAX_COUNT_UNKNOWN_CASYSID];          /*array to stor non NDS CASysIDs*/

static void NotifyAPPForPMTUpdate(SERVICE_REF *service_ref,void *x_connection);

/*******************************************************************************
 *
 *  Function Name :NewObject
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void *NewObject(ULONG sizeof_object)
{
    /*ULive01917555-Image got killed on changing the enhanced Interactive application from the HE*/
    volatile struct object_and_tag *pnew;
    HANDLE object_tag;

    object_tag = CORE_MAlloc(sizeof_object + sizeof(HANDLE));
    pnew = CORE_MLock(object_tag);

    /* for later delete, store tag */
    pnew->tag[0] = object_tag;

    return &pnew->tag[1]; /* return pointer to start of object skipping tag */
}
/*******************************************************************************
 *
 *  Function Name :DeleteObject
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void DeleteObject(void *pobject)
{
    HANDLE *phandle = pobject;

    /* recover tag */
    phandle--; /* decrement ptr sizeof(HANDLE) e.g. 4 bytes */

    CORE_MUnlock(*phandle);
    CORE_MFree(*phandle);
}

/*******************************************************************************
 *
 *  Function Name : ServiceCmp
 *  Description   : Replaces the use of memcmp in the SERVICE_CMP macro to
 *                  compare two X_SERVICE_REFs
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : int; 0 = identical, 1 = non identical
 *
 ******************************************************************************/
static int ServiceCmp(const X_SERVICE_REF *service1, const X_SERVICE_REF *service2)
{
    if((service1->network_id == service2->network_id) &&
        (service1->service_id == service2->service_id) &&
        (service1->xponder_id == service2->xponder_id))
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

/*******************************************************************************
 *
 *  Function Name : CompareServiceRef
 *  Description   : Compares service references
 *
 *  Parameters    :    NDS_X_SERVICE_REF
 *  Changes       :
 *  Returns       : int; 0 = not identical, 1 = identical
 *
 ******************************************************************************/
int X_CompareServiceRef(X_SERVICE_REF *service1, X_SERVICE_REF *service2)
{
    return(SERVICE_CMP(service1, service2) ? 0 : 1);
}

/*******************************************************************************
 *
 *  Function Name : SetNumDvbDescramblers
 *  Description   : Set number of descramblers supported by the CA module
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
NDS_STATUS X_SetMaxNumComponents(int max_components)
{
    /*
     * num_descramblers value passed in is disregarded
     */

     /*CQ1501149-CLONE of 1493527: Enhancement of 10+ audio and 10+ subtitle support in Core*/
     CORE_SetMaxEcmComponentsToSvm(max_components);

    return OK;
}

#ifdef DISPLAY_CLEAR_MODE_OSD
/*******************************************************************************
 *
 *  Function Name : ProcessClearModeOsd
 *  Description   : This function is used to display & clear OSD8
 *
 *  Parameters    :connection(IN) & osd_number(IN)
 *                      osd_number = 0 means clear osd8 and = 8 means display osd8
 *  Changes       :
 *  Returns       :none
 *
 ******************************************************************************/
void ProcessClearModeOsd(TAG connection, UBYTE osd_number)
{
    PL_CA_OSD_MSG ca_msg_payload = {0, 0, 0, 0};

    current_osd_msg.clear_mode_status = osd_number;
    if (current_osd_msg.number == 0)
    {
        ca_msg_payload.extra_info = connection;
        ca_msg_payload.msg_number = osd_number;
        CORE_PostApplicationEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
    }
}
#endif

/*CQ1471487 : X_SetClearModePermission() now posts an event to casm to change the verifier context to casm context */
/*******************************************************************************
 *
 *  Function Name : X_SetClearModePermission
 *  Description   : Informs the application whether clear mode viewing is allowed or not.
 *
 *  Parameters    : clear_mode_status
                    0 - Viewing of clear mode not allowed
                    1 - Viewing of clear mode allowed
 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/
NDS_STATUS X_SetClearModePermission(NDS_BYTE clear_mode_status)
{
    CASM_PL_SET_CLEAR_MODE_PERMISSION pld;

    pld.clear_mode_status = clear_mode_status;

    SendCasmEvent(CA_EV_SET_CLEAR_MODE_PERMISSION,
                           &pld,
                           sizeof(CASM_PL_SET_CLEAR_MODE_PERMISSION));

    return OK;
}

/*CQ1471487 : This function is called from casm context to set the clear mode allowed by the CA module */
/*******************************************************************************
 *
 *  Function Name : SetClearModePermission
 *  Description   : Set clear mode allowed by CA module
 *
 *  Parameters    : IN : CASM_PL_SET_CLEAR_MODE_PERMISSION *pld_clear_mode_status - pointer to payload data for extracting
                         the clear mode status passed by the verifier through CASM event.
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
void SetClearModePermission(CASM_PL_SET_CLEAR_MODE_PERMISSION *pld_clear_mode_status)
{
    SERVICE *pservice;
    COMPONENT *pcomponent;
    BOOLEAN fta_service=TRUE;

    clear_mode_viewing_allowed = pld_clear_mode_status->clear_mode_status;

    for (pservice = services; pservice; pservice = pservice->next)
    {
        if (
            /*
             * prevention of clear mode viewing not relevant to
             * record operation
             */
            (pservice->x_operation != STREAM_OP_RECORD) &&
            /*
             * this last condition added for more
             * speedier rejection of services yet to acquire PMT
             */
             #ifdef ENABLE_LP64_SUPPORT
		(uintptr_t)pservice->pmt_handle & SUB_TABLE_AVAILABLE
		#else
		(int)pservice->pmt_handle & SUB_TABLE_AVAILABLE
		#endif


        )
        {
            /* We will process Clear mode permission based on Service status.
            If any of the component is scrambled we won't process it  */
            for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
            {
                if (pcomponent->stream_status == SCRAMBLED)
                {
                    fta_service = FALSE;
                    break;
                }
            }
            if(fta_service == TRUE)
            {
                ProcessClearModePermission(pservice);
            }

        }
    }
}



/*******************************************************************************
 *
 *  Function Name : SetCwStatus
 *  Description   : Sends control word status to the IRD whenever the status changes
 *                       We just post all the information to the CASM event queue as otherwise there was
 *                       the possibility of waiting for the ca_sem semaphore forever.
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
NDS_STATUS X_SetCwStatus(
    NDS_ULONG x_connection,
    X_SERVICE_REF service,
    NDS_ULONG stream_number,
    NDS_ULONG stream_type,
    STREAM_OPERATION operation,
    NDS_BYTE cw_status
)
{

    CA_PL_SET_CONTROL_WORD_STATUS CwStatusData;

    CwStatusData.x_connection = x_connection;
    CwStatusData.service = service;
    CwStatusData.stream_number = stream_number;
    CwStatusData.stream_type = stream_type;
    CwStatusData.operation = (CA_STREAM_OPERATION)operation;
    CwStatusData.cw_status = cw_status;

    SendCasmEvent(CA_EV_SET_CONTROL_WORD_STATUS, &CwStatusData, sizeof(CwStatusData));  /* This is handled in CaN3HandleX_SetCwStatus() below */

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CaN3HandleX_SetCwStatus
 *  Description   : This is the handler for X_SetCwStatus()
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
void CaN3HandleX_SetCwStatus(void *payload)
{
    CA_PL_SET_CONTROL_WORD_STATUS *cw_status = (CA_PL_SET_CONTROL_WORD_STATUS *)payload;
    SERVICE *pservice;
    USHORT es_pid;
    UBYTE check_mask = 0;
    UBYTE err;
    /* CLONE of 1462239: [TVB] HDCP enable via CW status */
#ifdef CASM_HDCP_FROM_MV_CW_STATUS
    BOOLEAN hdcp_info             = FALSE;
    BOOLEAN image_constrain_info  = FALSE;
#endif /* CASM_HDCP_FROM_MV_CW_STATUS */

    OSSemPend(ca_sem, VERIFIER_TASK_TIMEOUT, &err);
    if(err == OS_NO_ERR)
    {
        if (
            (pservice = GetService((TAG)cw_status->x_connection)) &&
            /*
             * for non-XTV case, extra qualification is required, so check
             * service ref in payload with that stored in retrieved service object
             */
            (SERVICE_CMP(&pservice->dvb_reference, &cw_status->service) == 0)
        )
        {
            /* Check the anti-taping bit 1 of cw_status */
            switch (cw_status->operation)
            {
                case STREAM_OP_PLAY_PREENCRYPTED_VOD:
                case STREAM_OP_PLAY_LIVE:
                case STREAM_OP_OTT_PLAY_LIVE:
                case STREAM_OP_PLAY_BACK:
                    es_pid = (USHORT)cw_status->stream_number;
                    RemoveEsInfoEntryEsPid((TAG)cw_status->x_connection, cw_status->stream_type, es_pid);

                    if (CA_STREAM_TYPE_VIDEO_MASK == cw_status->stream_type)
                    {
                        /* only relevant to video stream */
#ifndef ENABLE_MACROVISION_THROUGH_CCI
                        CORE_SetMacrovisionAntiTaping ( (TAG)cw_status->x_connection, !CHECK_BIT(cw_status->cw_status, VALID_TAPING_CW_MASK) );
#endif /* !ENABLE_MACROVISION_THROUGH_CCI */

#ifdef CASM_HDCP_FROM_MV_CW_STATUS
                        /* Refer Macrovision enable bit (1st) for HDCP also - TVB requirement */
                        if(!CHECK_BIT(cw_status->cw_status, VALID_TAPING_CW_MASK))
                        {
                            hdcp_info = TRUE;
                        }
                        if(TRUE != hdcp_info)
                        {
                            /* If HDCP is not enabled, apply image constrain */
                            image_constrain_info = TRUE;
                        }
                        /* Call CORE function to apply HDCP enable/diable along with image constrain */
                        CORE_SetCopyProtection((TAG)cw_status->x_connection,
                                               hdcp_info,
                                               image_constrain_info);
#endif /* CASM_HDCP_FROM_MV_CW_STATUS */
                    }

                    check_mask = VALID_CW_MASK;
                    break;
                case STREAM_OP_RECORD:
                        check_mask = VALID_RECORDING_CW_MASK;
                    break;
                default:
                    break;
            }

            if CHECK_BIT(cw_status->cw_status, check_mask)
            {
                CORE_CaStartDecoding((TAG)cw_status->x_connection, (USHORT)cw_status->stream_number);
#ifdef MONITOR_SUBSCRIPTION_STATUS
                if(NOT_OK == GetSubscriptionStatus())
                {
                    SubmonHandleControlWordChanged();
                }

#endif /*MONITOR_SUBSCRIPTION_STATUS */
            }
            else
            {
                CORE_CaStopDecoding((TAG)cw_status->x_connection, (USHORT)cw_status->stream_number);
            }
        }

        OSSemPost(ca_sem);
    }
}

/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

int CA_DisableService(TAG connection)
{
    PL_CASM_SYNC_RETURN return_payload = { 0 };
    ULONG return_event = 0;
    STATUS status = NOT_OK;
    UBYTE err;

    status = OSQEasyPostSyncTimeout(&connection,
                                    sizeof(connection),
                                    CASM_EV_QUEUE,
                                    OSGetTaskID(),
                                    CASM_TASK,
                                    CA_EV_DISABLE_EMM,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);

    if((status != OK) || (return_payload.status != OK))
    {
        CASM_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "CA_DisableService()",
                      "Unable to process the CA_EV_DISABLE_EMM event in CASM task"));
    }

    /* XTV case - disable the CAT as xconnection about to be destroyed */
    OSQPostPayload(CASM_EV_QUEUE, CA_EV_DISABLE_CAT, &connection, sizeof(connection));

    OSSemPend(ca_sem, 0 /* wait indefinately */, &err);

    DisableService(connection);

#ifdef DISPLAY_CLEAR_MODE_OSD
    ProcessClearModeOsd(connection, CLEAR_OSD_AREA);
#endif
	CaResetECMSet();
    OSSemPost(ca_sem);
    return OK;
}

/* For solving the EMM Reception Problem after IP to satellite Mode */
void CA_ForceDisableAndEnableCAT(void)
{
    GCA_STATUS status = OK;
    TAG connection = NULL;
    PL_CASM_SYNC_RETURN return_payload = { 0 };
    ULONG return_event = 0;

    /*ULive01731121: Kernel Oops seen for NSK EMM filter(CASM changes).*/
    status = OSQEasyPostSyncTimeout(&connection,
                                    sizeof(connection),
                                    CASM_EV_QUEUE,
                                    OSGetTaskID(),
                                    CASM_TASK,
                                    CA_EV_DISABLE_EMM,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);

    if((status != OK) || (return_payload.status != OK))
    {
        CASM_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "CA_Disable_CAT()",
                      "Unable to process the CA_EV_DISABLE_EMM event in CASM task"));
    }

    status = OSQPostPayload(CASM_EV_QUEUE, CA_EV_FORCE_DISABLE_CAT, NULL, 0);

    if( status == OK)
    {
        status = OSQPostPayload(CASM_EV_QUEUE, CA_EV_ENABLE_CAT, &connection, sizeof(connection));
    }
}

static void DisableService(TAG connection)
{
    SERVICE *pservice, **ppservice;
    COMPONENT *pcomponent, *pnext_component;
    UBYTE fecm_index;
#if CORE >= 40
    ULONG common_xconn;
#endif
    CA_PL_SERVICE_DISABLED payload;

#ifdef CI_SUPPORT
    NDS_STATUS ret_status ;
#endif /*CI_SUPPORT*/
#ifdef ENABLE_DEMUX_SHARING
    CA_STREAM_OPERATION x_operation =  STREAM_OP_INVALID;
#endif
#ifdef BISS_SUPPORT
    BOOLEAN session_state = FALSE;
    NDS_STATUS status ;
    UBYTE invalid_biss_word[MAX_BISS_KEY_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    if (connection != (TAG)STARTUP_XCONNECTION)
    {
        GetBISSSessionStatus(&session_state); /*Added for BISS */
    }
#endif /*BISS_SUPPORT*/

    for (
        ppservice = &services, pservice = services;
        pservice;
        ppservice = &pservice->next, pservice = pservice->next
    )
    {
        if ( ( pservice->connection == connection) &&
             ( (pservice->connection) != (TAG)STARTUP_XCONNECTION ) )
        {
#ifdef ENABLE_DEMUX_SHARING
            /*Store the x_operation since we are deleting the service associated with xconn.*/
            x_operation = pservice->x_operation;
#endif
            /* kill PMT monitoring */
            CORE_DisableSISubTable(pservice->pmt_handle);

            /* Disable purchasing PPV (only for live) */
            if (pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
                || (pservice->x_operation == STREAM_OP_LIVE_USB_CAM)
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
               )
            {
                payload.connection = connection;
                OSQPostPayload(CASM_EV_QUEUE, CA_EV_SERVICE_DISABLED, &payload, sizeof(payload));
            }
#ifdef CI_SUPPORT
#if CORE >= 40
            if(pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
            {
#ifndef CI_BCM7325_SUPPORT  /* Not required to unroute CAM on each channel change for 7325 Chip. */
                if(IsSlotRouted(0))
                {
                    ret_status = CamUnRouting(pservice->connection);
                }
#else
                if(IsSlotRouted(0))
                {
                    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DisableService","(CASM): Calling  HDICiStopDescramble(0)"));

                /* NDS service stop descrambling here instead of at CAMChannelChange() */
                #if CORE >= 40
                    HDICiStopDescramble(0);
                #else
                    HDICiStopDescramble();
                #endif
                }
#endif /* CI_BCM7325_SUPPORT */
            }
#endif /* CORE>=40 */
#endif /*CI_SUPPORT*/

            RemoveEsInfoEntryXconnection(connection);
            /* disable all ICAM filters */
            X_ServiceComponentInfo(
                (NDS_ULONG)pservice->connection,
                0 /* data destination handle */, default_app,
                pservice->dvb_reference, 0, 0, (STREAM_OPERATION)(pservice->x_operation),
                NDS_REMOVE_ALL, &null_es_descriptor
            );

            /* remove every component object from linked list */
#ifdef BISS_SUPPORT
            if (connection != (TAG)STARTUP_XCONNECTION)
            {
                for (pcomponent = pservice->components;pcomponent;pcomponent = pnext_component)
                {
                    if((session_state == TRUE) &&
                       ((pservice->x_operation == STREAM_OP_PLAY_LIVE) ||(pservice->x_operation == STREAM_OP_PLAY_BACK)|| (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)))
                    {
                        /* Set the Invalid Biss Session word befor tuning away from BISS service */
                        status = setBissSessionWord((NDS_ULONG)pservice->connection, pcomponent->es_pid,invalid_biss_word);

                        /* Stop the Descrambler */
                        status = stopBissDescrambler((NDS_ULONG)pservice->connection, pcomponent->es_pid);
                    }
                    pnext_component = pcomponent->next;
                    DELETE(pcomponent);
                }

                /*Reset the BISS Session status to FALSE*/
                if((session_state == TRUE)&&(pservice->x_operation == STREAM_OP_PLAY_LIVE)||(pservice->x_operation == STREAM_OP_PLAY_BACK)|| (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
                {
                    SetBISSSessionStatus(FALSE);
                }
                if(is_biss_service == TRUE)
                {
                    is_biss_service = FALSE;
                }
            }
#else
            for (
                pcomponent = pservice->components;
                pcomponent;
                pnext_component = pcomponent->next, DELETE(pcomponent), pcomponent = pnext_component
            );

#endif /*BISS_SUPPORT*/
            fecm_index = FindFecmIndexWithConnection(pservice->connection);
            if(fecm_index != INVALID_INDEX)
            {
                CaTableKillFecmTimer(fecm_index);
                CaTableDisableFecm(fecm_index);
            }

            /* remove service object from linked list */
            *ppservice = pservice->next;
            DELETE(pservice);
            break; /* escape from for loop */
        }
    }


    /*In the old code (in #else) there is an inconsistency in the xconnection handling while requesting for the CAT table from the stream.
    CASM uses any xconnection which is currently connected to the front_end. This xconn is selected when another
    xconnection is disabled by SVM which was in use by CASM. But Core internally uses the common xconnection to
    request for CAT. This inconsistency caused the CASM to get the CAT from an xconnection which it is not using.
    So it uses the wrong EMM PID (which could be a PES PID) in the stream. This causes the EMM thread to process
    an invalid packet and it crashes.

    Now CASM is forced to use the Common xconecction for the CAT_Table so that Core and CASM will be in sync.*/

    /* [UPDATE] ULive02391994: Due to timing of DBMAN and SERV-MON tasks, this code was scheduling CA Table acquisition
       on the previous common-table xconn. Commenting this code as the subsequent call to CASM EnableService
       (From function ActionCAEnableService) is scheduling for CA table acquistion. */
/*
    common_xconn = CORE_GetGlobalSIConnection();
    if(common_xconn != CA_XCONNECTION_INVALID)
    {
        OSQPostPayload(CASM_EV_QUEUE, CA_EV_ENABLE_CAT, (void *)&common_xconn, sizeof(common_xconn));
    }
*/

#ifdef ENABLE_DEMUX_SHARING
    if ((connection != (TAG)STARTUP_XCONNECTION)
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
       /* with unified image allow CloseCASession code only for IPMC live and playback connections.*/
       && (TRUE == CORE_IsBoxInIPMultiCastOTTMode()) && (STREAM_OP_INVALID != x_operation) && (STREAM_OP_OTT_PLAY_LIVE != x_operation)
#endif
    )
    {
       CloseCASession (connection);
    }
#endif

}

/*******************************************************************************
 *
 *  Function Name : CA_Enable_CAT
 *  Description   : Posts a message to CASM to enable CAT using the given xconn
 *
 *  Parameters    : xconnection to be used by CASM
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CA_Enable_CAT(ULONG xconn)
{
    OSQPostPayload(CASM_EV_QUEUE, CA_EV_ENABLE_CAT, &xconn, sizeof(xconn));
}

/*******************************************************************************
 *
 *  Function Name : CA_Disable_CAT
 *  Description   : Posts a message to CASM to disable CAT if it is using
 *                  the given xconnection for CAT
 *  Parameters    : xconnection being disabled
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CA_Disable_CAT(ULONG xconn)
{
    STATUS status = NOT_OK;
    PL_CASM_SYNC_RETURN return_payload = { 0 };
    ULONG return_event = 0;

    /*ULive01731121: Kernel Oops seen for NSK EMM filter(CASM changes).*/
    status = OSQEasyPostSyncTimeout(&xconn,
                                    sizeof(xconn),
                                    CASM_EV_QUEUE,
                                    OSGetTaskID(),
                                    CASM_TASK,
                                    CA_EV_DISABLE_EMM,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);

    if((status != OK) || (return_payload.status != OK))
    {
        CASM_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "CA_Disable_CAT()",
                      "Unable to process the CA_EV_DISABLE_EMM event in CASM task"));
    }

    OSQPostPayload(CASM_EV_QUEUE, CA_EV_DISABLE_CAT, &xconn, sizeof(xconn));
}

static SERVICE *GetService(TAG connection)
{
    SERVICE *pservice;

    for (pservice = services; pservice; pservice = pservice->next)
    {
        if (pservice->connection == connection)
            break;
    }
    return pservice;
}

static int EnableService(TAG connection, TAG shared_xconnection, CA_STREAM_OPERATION x_operation,
    const SERVICE_REF *service_ref, USHORT elementary_pids[])
{
    int i, j, elementary_pids_flags = 0;
#ifndef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
    COMPONENT **ppcomponent;
    int descrambler_flags = 0;
#endif
    COMPONENT *pcomponent;
    SUB_TABLE_ID sub_table_id = {0};
    UBYTE err;
#if CORE >= 40
    ULONG common_xconn;
#endif
    SERVICE *pservice = NULL;
    CA_PL_SERVICE_ENABLED pl_service_enabled;
    BOOLEAN new_service_enabled = FALSE;

    OSSemPend(ca_sem, 0, &err);
    CASM_DBG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "EnableService()",
                          "stream type = %d xconn = %d",x_operation,connection));


    pservice = GetService(connection);

    if(NULL != pservice)
    {
        /* check for parameter violations except for playback xconnection as its not necessary */
        if (
            ((pservice->x_operation != STREAM_OP_PLAY_BACK) && (SERVICE_CMP(&pservice->dvb_reference, service_ref)))||
            (pservice->x_operation != x_operation)
        )
        {
            /* release semaphore before exit*/
            OSSemPost(ca_sem);
            return NOT_OK;
        }
    }
    else
    {
        /* Construct new service object */
        pservice = NEW(SERVICE);

        if (NULL != pservice)
        {
            /* initialise elements of new service struct */
            pservice->connection = connection;
            pservice->dvb_reference = *service_ref; /* copy service reference */
            pservice->x_operation = x_operation;
            pservice->components = NULL;
            pservice->scrambled_components = 0;
            pservice->pmt_handle = NULL;

            /* Request PMT subtable of selected service - sooner rather than later.
            We need to do this only if the list of PIDs is not NULL, otherwise we are
            in an xconnection suitable only for acquiring tables and EMMs */

            /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  */
            if ( (elementary_pids[0] != NOT_PRESENT) || ((TAG)STARTUP_XCONNECTION != connection))
            {
                sub_table_id.sub_table_id_mask = EXTENSIONS_1;
                sub_table_id.table_id = PM_table_id;
                sub_table_id.table_id_extensions.extension_1 = service_ref->service_id;

                if ((pservice->pmt_handle = CORE_EnableSISubTable(connection, REDUNDANT,
                    &sub_table_id, ProcessPMTSubTable)) == NULL)
                {
                    /* FAILED TO SCHEDULE REQUIRED PROGRAM MAP SUB-TABLE */
                    /* clean up service object */
                    DELETE(pservice);
                    OSSemPost(ca_sem);
                    return NOT_OK; /* CANNOT PROCEED - ERROR */
                }
                new_service_enabled = TRUE;
            }

            /* add to start of list */
            pservice->next = services;
            services = pservice;

            /* For live viewing case */
            if (pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
                || (pservice->x_operation == STREAM_OP_LIVE_USB_CAM)
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
               )
            {
                /* A hook into purchasing PPV and ECM processing code. */
                pl_service_enabled.connection = connection;
                pl_service_enabled.program_number = service_ref->service_id;
                  pl_service_enabled.transport_stream_id = service_ref->xponder_id;
                  pl_service_enabled.original_network_id = service_ref->network_id;
                OSQPostPayload(CASM_EV_QUEUE, CA_EV_SERVICE_ENABLED,
                    &pl_service_enabled, sizeof(pl_service_enabled));
            }

            /*In the old code (in #else) there is an inconsistency in the xconnection handling while requesting for the CAT table from the stream.
            CASM uses any xconnection which is currently connected to the front_end. This xconn is selected when another
            xconnection is disabled by SVM which was in use by CASM. But Core internally uses the common xconnection to
            request for CAT. This inconsistency caused the CASM to get the CAT from an xconnection which it is not using.
            So it uses the wrong EMM PID (which could be a PES PID) in the stream. This causes the EMM thread to process
            an invalid packet and it crashes.

            Now CASM is forced to use the Common xconecction for the CAT_Table so that Core and CASM will be in sync.*/

            common_xconn = CORE_GetGlobalSIConnection();
            if(common_xconn != CA_XCONNECTION_INVALID)
            {
                OSQPostPayload(CASM_EV_QUEUE, CA_EV_ENABLE_CAT, (void *)&common_xconn, sizeof(common_xconn));
            }

#ifdef ENABLE_DEMUX_SHARING
            if ((connection != (TAG)STARTUP_XCONNECTION)
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
                /* with unified image allow CreateCASession code only for IPMC live and playback connections.*/
                && (TRUE == CORE_IsBoxInIPMultiCastOTTMode()) && (STREAM_OP_OTT_PLAY_LIVE != pservice->x_operation)
#endif
           )
           {
                 CreateCASession (connection, shared_xconnection, SESSION_TYPE_BROADCAST);
            }
#endif

        }
    }

    /* Only proceed if pservice struct exists */
    if (pservice)
    {
        if (pservice->components) /* update of PID list */
        {
            for (
                i = 0, pcomponent = pservice->components;
                pcomponent; /* non-null TEST CONDITION */
                i++, pcomponent = pcomponent->next
            )
            {
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
                pcomponent->is_set_by_core = FALSE; /*On an update, reset all pids to FALSE, only if set by Core in the elementary_pid list the flag will be made TRUE. */
#endif
                /* elementary_pids is checked for NOT_PRESENT instead of 0*/

                /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format */

                for (j = 0; elementary_pids[j] != NOT_PRESENT; j++)
                {
                    if (pcomponent->es_pid == elementary_pids[j])
                    {
                        /* a match has been found */
                        SET_FLAG(elementary_pids_flags, j);
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
                        pcomponent->is_set_by_core = TRUE;
#else
                        SET_FLAG(descrambler_flags, i);
#endif
                        /* do not break; continue with rest of pid array in case of repeat entries */
                    }
                }
            }

#ifndef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
            for (
                i = 0, ppcomponent = &pservice->components;
                *ppcomponent != NULL;
                i++
            )
            {
                pcomponent = *ppcomponent;
                if (!FLAG_SET(descrambler_flags, i)) /* no match found */
                {
                       X_ServiceComponentInfo(
                            (NDS_ULONG)connection,
                            0 /* data destination handle */,
                            default_app, *service_ref, (NDS_ULONG)pcomponent->es_pid,
                            pcomponent->stream_type, (STREAM_OPERATION)(pservice->x_operation), NDS_REMOVE, &null_es_descriptor
                        );
                    /* skip this component in component linked list */
                    *ppcomponent = pcomponent->next;
                    /* free memory used for this component description */
                    DELETE(pcomponent);
                }
                else
                {
                  ppcomponent = &pcomponent->next;
                }
            }
#endif
        }

        /* We might be having number of components as '0' for whatever reasons
            one example being a call to APIStopVideoDecoding()
            We need to process PMT  anyway to re-check all the component pids. */
        if(new_service_enabled == FALSE)
        {
            #ifdef ENABLE_LP64_SUPPORT
            ProcessPMTSubTable((HANDLE)((uintptr_t)pservice->pmt_handle & ~SUB_TABLE_NEW_VERSION)); /* reset NEW VERSION flag */
	     #else
	     ProcessPMTSubTable((HANDLE)((int)pservice->pmt_handle & ~SUB_TABLE_NEW_VERSION)); /* reset NEW VERSION flag */
	     #endif
        }
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
        /* New components are added to the beginning of the pcomponent list. This order MUST be maintained because when adding the
             components to Verifer (via ParsePMT=>Stream_action_fn=>X_ServiceComponentInfo) we need to add the new components
             first and then remove the older ones. Refer CQ2390493 */
#endif
        /* elementary_pids is checked for NOT_PRESENT instead of 0*/
        /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  */

        for (j = 0; elementary_pids[j] != NOT_PRESENT; j++)
        {
            /* final loop through pid array for unassigned pids */
            if (!FLAG_SET(elementary_pids_flags, j))
            {
                if ((pcomponent = NEW(COMPONENT)) != NULL)
                {
                    /* add new component to start of component list */
                    pcomponent->next = pservice->components;
                    pservice->components = pcomponent;
                    /* save ES PID, and initialise remaining members */
                    pcomponent->es_pid = elementary_pids[j];
                    pcomponent->parent_service = pservice;
                    pcomponent->stream_status = NOT_AVAILABLE;
                    pcomponent->stream_type = 0;
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
                    pcomponent->is_set_by_core = TRUE;
#endif
                }
            }
        }

        OSSemPost(ca_sem);
        return OK;
    }

    OSSemPost(ca_sem);
    return NOT_OK;
}

int CA_EnableLiveService(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
       return EnableService(connection, shared_xconnection, STREAM_OP_PLAY_LIVE, service_ref, elementary_pids);
}

int CA_EnableService(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_PLAY_LIVE, service_ref, elementary_pids);
}

#ifdef ENABLE_IP_ABR_SCRAMBLED
int CA_EnableServiceOTT(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_OTT_PLAY_LIVE, service_ref, elementary_pids);
}
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

int CA_EnableServiceVOD(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_PLAY_PREENCRYPTED_VOD, service_ref, elementary_pids);
}


int CA_EnableServicePlayback(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_PLAY_BACK, service_ref, elementary_pids);
}

int CA_EnableServiceRecord(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_RECORD, service_ref, elementary_pids);
}

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
int CA_EnableServiceUsbCam(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_LIVE_USB_CAM, service_ref, elementary_pids);
}
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */

int CA_EnableServiceContentStreaming(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_CONTENT_STREAMING, service_ref, elementary_pids);
}

int CA_EnableServiceTranscode(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_TRANSCODE, service_ref, elementary_pids);
}

int CA_EnableStreamToVerticalDevice(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE, service_ref, elementary_pids);
}

int CA_EnableLiveStreamToHorizontalDevice(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableService(connection, shared_xconnection, STREAM_OP_LIVE_STREAMING_TO_HORIZONTAL_DEVICE, service_ref, elementary_pids);
}

#ifdef ENABLE_DRM_ABR
int DRM_EnableServiceOTT(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
		USHORT elementary_pids[])
{
	int i;

	for (i = 0; elementary_pids[i]; i++)
	{
		CORE_CaStartDecoding(connection, elementary_pids[i]);
	}
	return OK;
}
#endif /* ENABLE_DRM_ABR */

static void ProcessPMTSubTable(HANDLE pmt_handle)
{
    if (!SUB_TABLE_VERSION_CHANGED(pmt_handle))
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessPMTSubTable", "pmt_handle 0x%X", pmt_handle));
        OSQPostPayload(CASM_EV_QUEUE, CA_EV_PMT_STATUS, &pmt_handle, sizeof(pmt_handle));
    }

    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessPMTSubTable",
                "PMT version Update not Processed in casm pmt_handle 0x%X. PMT will be processed only when servmon requests",
                pmt_handle));
    }
}

int CA_GetPurchaseDataBundle(TAG connection, const DVB_EVENT_REF *event_ref)
{
    CA_PL_GET_PURCHASE_BUNDLE payload;
    payload.connection = connection;
    memcpy(&payload.event_ref, event_ref, sizeof(DVB_EVENT_REF));
    OSQEasyPost(&payload, sizeof(CA_PL_GET_PURCHASE_BUNDLE), CASM_EV_QUEUE, OSGetTaskID(), CASM_TASK, CA_EV_GET_PURCHASE_BUNDLE);
    return OK;
}



/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static ULONG GetCAStreamType(const DVB_ES_INFO *ES_info)
{
    ULONG stream_type;
    const USHORT ES_info_length = TRIM_USHORT(ES_info->length, BITS_IN_ES_INFO_LENGTH);

    switch (ES_info->stream_type)
    {
        case MPEG_1_VIDEO:
        case MPEG_2_VIDEO:
        case MPEG_4_VIDEO:
        case MPEG_4_PART2_VIDEO:
        case HEVC_VIDEO:
                stream_type = CA_STREAM_TYPE_VIDEO_MASK;
            break;
        case MPEG_1_AUDIO:
        case MPEG_2_AUDIO:
        case MPEG_4_AUDIO:
        case MPEG_4_AAC_AUDIO:
        case MPEG_2_AAC_AUDIO:
        case STREAM_ATSC_AC3:
                stream_type = CA_STREAM_TYPE_AUDIO_MASK;
            break;
        case DSMCC_DATA:
                stream_type = CA_STREAM_TYPE_DSMCC_MASK;
            break;
        case ASYNC_DATA_232:
                stream_type = CA_STREAM_TYPE_LOWSPEED_MASK;
            break;
        case STREAM_PRIVATE_DATA:
                if (FindDescriptor(ES_info->descriptors,
                    ES_info_length, DT_SUBTITLES) != NULL)
                {
                    stream_type = CA_STREAM_TYPE_SUBTITLES_MASK;
                    break;
                }
                if (FindDescriptor(ES_info->descriptors,
                    ES_info_length, DT_TELETEXT) != NULL)
                {
                    stream_type = CA_STREAM_TYPE_TELETXT_MASK;
                    break;
                }
                if (FindDescriptor(ES_info->descriptors,
                    ES_info_length, DT_PRIVATE_TRIGGER) != NULL)
                {
                    stream_type = CA_STREAM_TYPE_TRIGGER_MASK;
                    break;
                }
                if (FindDescriptor(ES_info->descriptors,
                    ES_info_length, DT_AC3_DVB_AUDIO) != NULL)
                {
                    stream_type = CA_STREAM_TYPE_AUDIO_MASK;
                    break;
                }
                if (FindDescriptor(ES_info->descriptors,
                    ES_info_length, DT_AC3_PLUS_DVB_AUDIO) != NULL)
                {
                    stream_type = CA_STREAM_TYPE_AUDIO_MASK;
                    break;
                }

                /* NO BREAK: deliberate drop through */
        default:
                stream_type = CA_STREAM_TYPE_UNKNOWN_MASK;
    } /* switch (ES_info->stream_type) */

    return stream_type;
}


static void DoNotAvailable(COMPONENT *pcomponent, const DVB_ES_INFO *NotUsed1,
    const CA_DESCRIPTOR *NotUsed2)
{
    NotUsed1 = NotUsed1;
    NotUsed2 = NotUsed2;
    switch(pcomponent->stream_status)
    {
        case SCRAMBLED:
                /* SCRAMBLED -> CLEAR transition; remove ECM stream */
                X_ServiceComponentInfo(
                    (NDS_ULONG)pcomponent->parent_service->connection,
                    0 /* data destination handle */,
                    default_app,
                    pcomponent->parent_service->dvb_reference,
                    (NDS_ULONG)pcomponent->es_pid,
                    pcomponent->stream_type,
                    (STREAM_OPERATION)(pcomponent->parent_service->x_operation),
                    NDS_REMOVE,
                    &null_es_descriptor
                );
                if(pcomponent->parent_service->scrambled_components > 0)
                {
                    pcomponent->parent_service->scrambled_components--;
                }
            /* NO break; drop through into CLEAR case */
            /* OSD 8 handling and start/stop decoding changed to service based from component based */
        case CLEAR:
        case NOT_AVAILABLE:
            /* NOT_AVAILABLE -> NOT_AVAILABLE transition -> do nothing */
        default:
                pcomponent->stream_type = 0;
            break;
    }
}


static void DoClear(COMPONENT *pcomponent, const DVB_ES_INFO *ES_info,
    const CA_DESCRIPTOR *NotUsed2)
{
    NotUsed2 = NotUsed2;
    pcomponent->stream_type = GetCAStreamType(ES_info);
    switch(pcomponent->stream_status)
    {
        case SCRAMBLED:
                /* SCRAMBLED -> CLEAR transition; remove ECM stream */
                X_ServiceComponentInfo(
                    (NDS_ULONG)pcomponent->parent_service->connection,
                    0 /* data destination handle */,
                    default_app,
                    pcomponent->parent_service->dvb_reference,
                    (NDS_ULONG)pcomponent->es_pid,
                    pcomponent->stream_type,
                    (STREAM_OPERATION)(pcomponent->parent_service->x_operation),
                    NDS_REMOVE,
                    &null_es_descriptor
                );
                if(pcomponent->parent_service->scrambled_components > 0)
                {
                    pcomponent->parent_service->scrambled_components--;
                }
            /* NO break; drop through into NOT_AVAILABLE & default case */
        /*lint -fallthrough*/
         /* OSD 8 handling and start/stop decoding changed to service based from component based */
        case NOT_AVAILABLE:
                /* allow taping - in case previously disallowed */
        case CLEAR: /* CLEAR -> CLEAR transition; */
        /*lint -fallthrough*/
        default:
            break;
    }
}


static void DoScrambled(COMPONENT *pcomponent, const DVB_ES_INFO *ES_info,
    const CA_DESCRIPTOR *CA_descriptor)
{
    X_ES_DESCRIPTOR es_description;
    STREAM_ACTION stream_action;

    switch(pcomponent->stream_status)
    {
    case SCRAMBLED:
        stream_action = NDS_UPDATE;
        break;
    case CLEAR:
        if (clear_mode_viewing_allowed)
        {
            CORE_CaStopDecoding(
                pcomponent->parent_service->connection,
                pcomponent->es_pid);
        }
#ifdef DISPLAY_CLEAR_MODE_OSD
        else
        {
            ProcessClearModeOsd(
                pcomponent->parent_service->connection,
                VIEWING_PERMITTED);
        }
#endif
    /*lint -fallthrough*/

    /* NO break; drop though into NOT_AVAILABLE & default case */
    case NOT_AVAILABLE:
#ifdef DISPLAY_CLEAR_MODE_OSD
        if ((NOT_AVAILABLE == pcomponent->stream_status)
            && (VIEWING_PROHIBITED == current_osd_msg.clear_mode_status))
        {
            ProcessClearModeOsd(
                pcomponent->parent_service->connection,
                VIEWING_PERMITTED);
        }
#endif /* #ifdef DISPLAY_CLEAR_MODE_OSD */
    /*lint -fallthrough*/

    default:
        /* about to add new ECM stream -> determine stream type */
        pcomponent->stream_type = GetCAStreamType(ES_info);
        /* increment scrambled ES count */
        pcomponent->parent_service->scrambled_components++;
        stream_action = NDS_ADD;
        break;

    }

    /*
      * PASSAGE: if the component is Passage scrambled, then then legacy
      * elementary stream PID (es_pid) must be replaced with that of the
      * Passage substitute component.
      * However, the ECM PID and private data all refer to the original data.
      * The passage_pid for this component was discovered in ParsePMT.
      */
    if (pcomponent->passage_pid != 0)
    {
        es_description.es_pid = pcomponent->passage_pid;
    }
    else
    {
        es_description.es_pid = pcomponent->es_pid;
    }

    es_description.ecm_pid = TRIM_USHORT(CA_descriptor->CA_PID, BITS_IN_CA_PID);
    es_description.es_private_data_len = (CA_descriptor->length -
        SIZEOF_CA_SYSTEM_ID) - SIZEOF_CA_PID;
    es_description.es_private_data = (NDS_BYTE *)CA_descriptor->private_data_byte;

#if CORE >= 40
    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DoScrambled","CCA DoScrambled ecm_pid:%d; espid:%d for conn:%d action:%d",
                            es_description.ecm_pid,
                            pcomponent->es_pid,
                            pcomponent->parent_service->connection, stream_action));
#endif

/* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
/* PURPOSE: To configure ECM and EMM PID when descrambler in SWTSP PLAY CHAIN */
#if defined(FEATURE_DAI_SDK_SWTSP) || defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
    /* Set most specific PMT table CA descriptor ECM pid corresponding of ES component to core/shim */
    if (CA_STREAM_TYPE_VIDEO_MASK == pcomponent->stream_type)
    {
        CORE_CaSwtspConfigureCAPid (pcomponent->parent_service->connection,
                                    es_description.ecm_pid,
                                    SWTSP_CA_PID_TYPE_VIDEO_ECM);
    }
    else if (CA_STREAM_TYPE_AUDIO_MASK == pcomponent->stream_type)
    {
        CORE_CaSwtspConfigureCAPid (pcomponent->parent_service->connection,
                                    es_description.ecm_pid,
                                    SWTSP_CA_PID_TYPE_AUDIO_ECM);
    }
#endif
/* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

    X_ServiceComponentInfo(
        (NDS_ULONG)pcomponent->parent_service->connection,
        0 /* data destination handle */,
        default_app,
        pcomponent->parent_service->dvb_reference,
        /*
          * I presume that this remains the legacy PID.
          */
        (NDS_ULONG)pcomponent->es_pid,
        pcomponent->stream_type,
        (STREAM_OPERATION)(pcomponent->parent_service->x_operation),
        stream_action,
        &es_description);
        if((pcomponent->parent_service->x_operation == STREAM_OP_PLAY_LIVE) ||
           (pcomponent->parent_service->x_operation == STREAM_OP_PLAY_BACK))
        {
            AddEsInfoEntry(pcomponent->parent_service->connection,
                           pcomponent->stream_type,
                           pcomponent->es_pid,
                           es_description.ecm_pid);
        }
}

/* CQ1273989-Live and Playback Issue in Core component for FTA service which has NDS CA descriptor or Third party CA Descriptor */
/******************************************************************************
 *
 *  Function Name : AddEsInfoEntry
 *  Description   : This function swtiches on the timer and stores the required information
 *                  related pid and its timer handle.
 *
 *  Parameters    :IN: USHORT es_pid,
 *                 IN: ULONG stream_type ,TAG xconnection
 *
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void AddEsInfoEntry(TAG xconnection, ULONG stream_type, USHORT es_pid, USHORT ecm_pid)
{
    ES_INFO     *p_dec_es_info = NULL;
    ES_INFO     *p_dec_es_info_next = NULL;
    ES_INFO     *p_dec_es_info_this = NULL;
    UBYTE       stream_indx;

    p_dec_es_info   = f_decoder_es_info;

    while(NULL != p_dec_es_info)
    {
        if ((xconnection == p_dec_es_info->xconnection) && (ecm_pid == p_dec_es_info->ecm_pid))
        {
            for (stream_indx = 0; stream_indx < MAX_STREAM_TYPE; stream_indx++)
            {
                if ((p_dec_es_info->streams[stream_indx].streamtype == 0) && (p_dec_es_info->streams[stream_indx].es_pid == NOT_PRESENT))
                {

                    p_dec_es_info->streams[stream_indx].es_pid       = es_pid;
                    p_dec_es_info->streams[stream_indx].streamtype   = stream_type;
                    break;
                }
            }

            break;
        }

        p_dec_es_info   = p_dec_es_info->next;
    }

    do
    {
        if(NULL != p_dec_es_info)
        {
            break;
        }

        p_dec_es_info = NEW(ES_INFO);
        if (NULL == p_dec_es_info)
        {
            break;
        }

        memset(p_dec_es_info, 0x00, sizeof(ES_INFO));
        for (stream_indx = 0; stream_indx < MAX_STREAM_TYPE; stream_indx++)
        {
            p_dec_es_info->streams[stream_indx].es_pid       = NOT_PRESENT;
            p_dec_es_info->streams[stream_indx].streamtype   = 0;
        }

        p_dec_es_info->timerhandle  = CORE_SetAlarm(TIMER_DELAY, ECMRequestTimerExpired);
        if(INVALID_ALARM_HANDLE == p_dec_es_info->timerhandle)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddEsInfoEntry",
                "SUSPICIOUS!!! Alarm is not available"));
            DELETE(p_dec_es_info);
            break;
        }

        p_dec_es_info->ecm_pid      = ecm_pid;
        p_dec_es_info->xconnection  = xconnection;
        p_dec_es_info->streams[0].es_pid       = es_pid;
        p_dec_es_info->streams[0].streamtype   = stream_type;
        p_dec_es_info_next = f_decoder_es_info;

        while(NULL != p_dec_es_info_next)
        {
            p_dec_es_info_this = p_dec_es_info_next;
            p_dec_es_info_next = p_dec_es_info_next->next;
        }

        if(NULL == p_dec_es_info_this)
        {
            f_decoder_es_info = p_dec_es_info;
        }
        else
        {
            p_dec_es_info_this->next = p_dec_es_info;
        }

        p_dec_es_info->next  = p_dec_es_info_next;
    } while(0);
}/*End of AddEsInfoEntry*/

static void RemoveEsInfoFromList(ES_INFO *p_dec_es_info)
{
    ES_INFO     *p_dec_es_info_next = NULL;
    ES_INFO     *p_dec_es_info_this = NULL;

    p_dec_es_info_next = f_decoder_es_info;

    while (NULL != p_dec_es_info_next)
    {
        if(p_dec_es_info == p_dec_es_info_next)
        {
            break;
        }

        p_dec_es_info_this = p_dec_es_info_next;
        p_dec_es_info_next = p_dec_es_info_next->next;
    }

    if(NULL == p_dec_es_info_this)
    {
        f_decoder_es_info = p_dec_es_info_next->next;
    }
    else
    {
        p_dec_es_info_this->next = p_dec_es_info_next->next;
    }

    DELETE(p_dec_es_info);
}

/******************************************************************************
 *
 *  Function Name : RemoveEsInfoEntryEsPid
 *  Description   : If ECM is received the added entry is removed from the array
 *                  and the timer handle is cancelled
 *
 *  Parameters    :IN: USHORT stream_pid: elementry stream pid that is to be removed
 *
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void RemoveEsInfoEntryEsPid(TAG xconnection, ULONG stream_type, USHORT es_pid)
{
    ES_INFO     *p_dec_es_info = NULL;
    BOOLEAN     b_find_es_pid = 0;
    UBYTE       stream_indx;
    UBYTE       remaining_pids = 0;

    p_dec_es_info = f_decoder_es_info;
    while (NULL != p_dec_es_info)
    {
        if (xconnection == p_dec_es_info->xconnection)
        {
            remaining_pids = 0;
            for (stream_indx = 0; stream_indx < MAX_STREAM_TYPE; ++stream_indx)
            {
                if ((p_dec_es_info->streams[stream_indx].es_pid == es_pid)
                    && (p_dec_es_info->streams[stream_indx].streamtype == stream_type))
                {
                    p_dec_es_info->streams[stream_indx].es_pid       = NOT_PRESENT;
                    p_dec_es_info->streams[stream_indx].streamtype   = 0;
                    b_find_es_pid = TRUE;
                }
                else if ((p_dec_es_info->streams[stream_indx].streamtype != 0)
                    || (p_dec_es_info->streams[stream_indx].es_pid != NOT_PRESENT))
                {
                    ++remaining_pids;
                }
            }

            if(b_find_es_pid)
            {
                break;
            }
        }

        p_dec_es_info  = p_dec_es_info->next;
    }

    if((remaining_pids == 0)&& (p_dec_es_info != NULL))
    {
        if(INVALID_ALARM_HANDLE != p_dec_es_info->timerhandle)
        {
            CORE_CancelAlarm(p_dec_es_info->timerhandle);
            p_dec_es_info->timerhandle = INVALID_ALARM_HANDLE;
        }

        RemoveEsInfoFromList(p_dec_es_info);
    }
}/*End of RemoveEsInfoEntry*/

static void ResetEsInfoStreams(ES_INFO *p_dec_es_info)
{
    UBYTE   stream_indx;

    for (stream_indx = 0; stream_indx < MAX_STREAM_TYPE; ++stream_indx)
    {
        p_dec_es_info->streams[stream_indx].es_pid      = NOT_PRESENT;
        p_dec_es_info->streams[stream_indx].streamtype  = 0;
    }
}

/******************************************************************************
 *
 *  Function Name : RemoveEsInfoEntryEcmPid
 *  Description   : Remove all the es info for the given xconnection and ECM PID
 *
 *  Parameters    :IN: Handle ID: contains timer handle
 *
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void RemoveEsInfoEntryEcmPid(TAG xconnection, USHORT ecm_pid)
{
    ES_INFO *p_dec_es_info = NULL;

    p_dec_es_info = f_decoder_es_info;
    while (NULL != p_dec_es_info)
    {
        if ((xconnection == p_dec_es_info->xconnection)
            && (ecm_pid == p_dec_es_info->ecm_pid))
        {
            ResetEsInfoStreams(p_dec_es_info);
            break;
        }

        p_dec_es_info  = p_dec_es_info->next;
    }

    if(NULL != p_dec_es_info)
    {
        if(INVALID_ALARM_HANDLE != p_dec_es_info->timerhandle)
        {
            CORE_CancelAlarm(p_dec_es_info->timerhandle);
            p_dec_es_info->timerhandle = INVALID_ALARM_HANDLE;
        }

        RemoveEsInfoFromList(p_dec_es_info);
    }
}

/******************************************************************************
 *
 *  Function Name : RemoveEsInfoEntryXconnection
 *  Description   : Remove all the es info for the given xconnection
 *
 *  Parameters    :IN: Handle ID: contains timer handle
 *
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void RemoveEsInfoEntryXconnection(TAG xconnection)
{
    ES_INFO     *p_dec_es_info = NULL;
    ES_INFO     *p_dec_es_info_next = NULL;

    p_dec_es_info = f_decoder_es_info;

    while (NULL != p_dec_es_info)
    {
        if (xconnection == p_dec_es_info->xconnection)
        {
            ResetEsInfoStreams(p_dec_es_info);
            if(INVALID_ALARM_HANDLE != p_dec_es_info->timerhandle)
            {
                CORE_CancelAlarm(p_dec_es_info->timerhandle);
                p_dec_es_info->timerhandle = INVALID_ALARM_HANDLE;
            }

            p_dec_es_info_next = p_dec_es_info ->next;
            RemoveEsInfoFromList(p_dec_es_info);
            p_dec_es_info = p_dec_es_info_next;
        }
        else
        {
            /*CQ1285842-Box Hangs when left idle for few minutes after reboot*/
            p_dec_es_info = p_dec_es_info->next;
        }
    }
}/*End of RemoveEsInfoEntryXconnection*/

/******************************************************************************
 *
 *  Function Name : ECMRequestTimerExpired
 *  Description   : The Timer expired waiting for ECM,which was started in AddEsInfoEntry()
 *
 *  Parameters    :IN: Handle ID: contains timer handle
 *
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void ECMRequestTimerExpired(HANDLE id)
{
    CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ECMRequestTimerExpired"," timerid=0x%x",id));

    SendCasmEvent(CA_EV_TIMER_EXPIRED, &id, sizeof(ULONG));

}/*End of ECMRequestTimerExpired*/

/******************************************************************************
 *
 *  Function Name : Handle_ECMTimedOut
 *  Description   : When the timer expires waiting for ECM ,the PID's entry is retrived and
 *                  start decoding the same.
 *
 *  Parameters    :IN:payload : contains timer handle
 *
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
void HandleECMTimedOut(void *payload)
{
    ES_INFO     *p_dec_es_info = NULL;
    HANDLE timer_id  = *(HANDLE *)payload;
    UBYTE       stream_indx;

    p_dec_es_info   = f_decoder_es_info;

    while (NULL != p_dec_es_info)
    {
        if (timer_id == p_dec_es_info->timerhandle)
        {
            for (stream_indx = 0; stream_indx < MAX_STREAM_TYPE; ++stream_indx)
            {
                if ((0 != p_dec_es_info->streams[stream_indx].streamtype)
                    && (NOT_PRESENT != p_dec_es_info->streams[stream_indx].es_pid))
                {
                    CORE_CaStartDecoding(p_dec_es_info->xconnection, p_dec_es_info->streams[stream_indx].es_pid);
                }
            }

            RemoveEsInfoEntryEcmPid(p_dec_es_info->xconnection,
                                    p_dec_es_info->ecm_pid);
            break;
        }

        p_dec_es_info = p_dec_es_info->next;
    }
}/*End of Handle_ECMTimedOut*/

void ActionParsePMT(void *ppmt_handle)
{
    SERVICE *pservice;
    UBYTE err;

    OSSemPend(ca_sem, 0, &err);

    if (err == OS_NO_ERR)
    {
        /* find the xconnection whose PMT has arrived */
        for (pservice = services; pservice; pservice = pservice->next)
        {
            if (HANDLE_CMP(*(HANDLE *)ppmt_handle, pservice->pmt_handle) == 0)
            {
                /* update status byte of handle */
                pservice->pmt_handle = *(HANDLE *)ppmt_handle;
                ParsePMT(pservice);
                break;
            }
        }
    }
    OSSemPost(ca_sem);
}

/*******************************************************************************
 *
 *  Function Name : GetServiceScrambledStatusFromPMT
 *  Description   : Returns a bitfield that says the scrambled status of the components
 *                       in the current service after parsing thro' the PMT.
 *
 *  Parameters    : SERVICE *pservice [i/p] - The PMT of the current service.
 *                  ULONG *pscrambledstatus [o/p] - A bitfield specifing the scrambled status of
 *                                    the components in the current service is returned.
 *                  The bitfields are defined by CA_STREAM_TYPE_***
 *                  definitions in ApiCaGen.h
 *
 *  Changes       :  For CQ241572
 *  Returns       :  GCA_OK
 *                   GCA_NOT_AVAILABLE: If PMT is not acquired.
 *
 ******************************************************************************/
static GCA_STATUS GetServiceScrambledStatusFromPMT(SERVICE *pservice,
                                         ULONG *pscrambledstatus)
{
    UBYTE *program_map_section, *end_of_section;
    const PROGRAM_MAP_SECTION_HEADER *pmt_header;
    const UBYTE *ES_info;
    const DVB_ES_INFO *ES_info_header;
    CA_DESCRIPTOR *default_CA_descriptor, *CA_descriptor;
    BOOLEAN scrambled_other = FALSE;
    USHORT program_info_length, ES_info_length;
    GCA_STATUS status = GCA_OK;

   #ifdef ENABLE_LP64_SUPPORT
    if (pservice && ((uintptr_t)pservice->pmt_handle & SUB_TABLE_AVAILABLE))
   #else
    if (pservice && ((int)pservice->pmt_handle & SUB_TABLE_AVAILABLE))
   #endif
    {
        /* zero scrambled ES count if new version of PMT */
	#ifdef ENABLE_LP64_SUPPORT
        if ((uintptr_t)pservice->pmt_handle & SUB_TABLE_NEW_VERSION)
	#else
	if ((int)pservice->pmt_handle & SUB_TABLE_NEW_VERSION)
	#endif
        {
            pservice->scrambled_components = 0;
        }

        if ((program_map_section = CORE_LockSISubTable(pservice->pmt_handle)) != NULL)
        {
            pmt_header = (PROGRAM_MAP_SECTION_HEADER *)(void*)program_map_section;
            program_info_length = TRIM_USHORT(pmt_header->program_info_length, BITS_IN_PROGRAM_INFO_LENGTH);

            /* Locate and record CA descriptor contained in outer descriptor loop */
            if(pservice->x_operation == STREAM_OP_PLAY_PREENCRYPTED_VOD)
            {
                default_CA_descriptor = FindCaDescriptor(pmt_header->outer_descriptors,
                                                         program_info_length,
                                                         RECM_CA_system.id,
                                                         &scrambled_other);
            }
            else
            {
                /* Checking the outer loop for CA descriptor */
                default_CA_descriptor = FindOtherNDSCaDescriptor(pmt_header->outer_descriptors,
                                                         program_info_length,&scrambled_other);

            }

            ES_info = pmt_header->outer_descriptors + program_info_length;

            end_of_section = program_map_section + GET_12BIT(pmt_header->section_length)
                                          - SIZEOF_CRC_32;

            while (ES_info < end_of_section) /* pointer comparison */
            {
                ES_info_header = (DVB_ES_INFO *)(void*)ES_info;

                ES_info_length = TRIM_USHORT(ES_info_header->length, BITS_IN_ES_INFO_LENGTH);

                /* CA system ID is unique per project, code below is executed
                * only for projects using P2 cards to cater to the P1 cards existing on the field
                */

                CA_descriptor   = FindOtherNDSCaDescriptor(ES_info_header->descriptors,
                ES_info_length,&scrambled_other);

                /*
                * did not succeed to find specific CA descriptor for this PID
                * therefore, return default CA descriptor, if it exists, from
                * outer descriptor loop
                */
                if (CA_descriptor == NULL)
                {
                    CA_descriptor = default_CA_descriptor;
                }

                /* If CA desc is found for this component, get the collective scrambled
                status by getting the stream type, like CA_STREAM_TYPE_XXX  */
                if (CA_descriptor)
                {
                    *pscrambledstatus |= GetCAStreamType(ES_info_header);
                }

                ES_info = ES_info_header->descriptors + ES_info_length;
            }
        }
        else
        {
            /* valid PMT subtable does not exist for the pmt_handle */
            *pscrambledstatus = 0;
            status = GCA_NOT_AVAILABLE;
         }

        /* UNLOCK PMT SUB-TABLE */
        CORE_UnlockSISubTable(pservice->pmt_handle);
    }
    else
    {
        /* PMT not available */
        *pscrambledstatus = 0;
        status = GCA_NOT_AVAILABLE;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : search_for_non_NDSCaDescriptor
 *  Description   : if it is found in ParsePMT that ES scrambled with CA system other then
 *                  the current CA System, search for all other CA System IDs
 *                  (this info will be posted to application as payload according
 *                  to requirement of TeleColumbus)
 *
 *  Parameters    :IN: const UBYTE *p_descriptor, USHORT descriptors_length, USHORT count_unknown_CAsysID
 *
 *  Changes       :count_unknown_CAsysID, f_unknown_CA_SystemIDs[]
 *  Returns       :none
 *
 ******************************************************************************/
void search_for_non_NDSCaDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length, USHORT *count_unknown_CAsysID)
{
    CA_DESCRIPTOR *p_ca_descriptor;
    USHORT indx=0;
    BOOLEAN copy_to_buffer = TRUE;

    while (((*count_unknown_CAsysID) < MAX_COUNT_UNKNOWN_CASYSID) && ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL))
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)(void*)p_descriptor;

        if (CA_system.id != (GET_USHORT(p_ca_descriptor->CA_system_ID)))
        {
            copy_to_buffer = TRUE;

            for(indx = 0; indx < (*count_unknown_CAsysID); indx++)
            {
                if( f_unknown_CA_SystemIDs[indx] == (GET_USHORT(p_ca_descriptor->CA_system_ID)))
                {
                    copy_to_buffer = FALSE;
                    break;
                }

            }

            if(copy_to_buffer == TRUE )
            {
                f_unknown_CA_SystemIDs[*count_unknown_CAsysID] = (GET_USHORT(p_ca_descriptor->CA_system_ID));
                (*count_unknown_CAsysID)++;
            }

        }
        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }
}

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
/******************************************************************************
 *
 *  Function Name : CA_SearchForNonNDSCaEcmPid
 *  Description   : This will search the non nds ecm pid
 *
 *  Parameters    :IN: const UBYTE *p_descriptor, USHORT descriptors_length, USHORT count_unknown_CAsysID
 *
 *  Changes       :count_unknown_CAsysID, ecm_pid
 *  Returns       :none
 *
 ******************************************************************************/
 
void CA_SearchForNonNDSCaEcmPid(const UBYTE *p_descriptor, USHORT descriptors_length, USHORT *count_unknown_CAsysID,USHORT *ecm_pid)
{
    CA_DESCRIPTOR *p_ca_descriptor;
    USHORT indx=0;
    BOOLEAN copy_to_buffer = TRUE;

    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_SearchForNonNDSCaEcmPid()", "Entry"));
    while (((*count_unknown_CAsysID) < MAX_COUNT_UNKNOWN_CASYSID) && ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL))
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)(void*)p_descriptor;

        if (CA_system.id != (GET_USHORT(p_ca_descriptor->CA_system_ID)))
        {
            copy_to_buffer = TRUE;

            for(indx = 0; indx < (*count_unknown_CAsysID); indx++)
            {
                if( f_unknown_CA_SystemIDs[indx] == (GET_USHORT(p_ca_descriptor->CA_system_ID)))
                {
                    copy_to_buffer = FALSE;
                    break;
                }

            }

            if(copy_to_buffer == TRUE )
            {
                *ecm_pid = TRIM_USHORT(p_ca_descriptor->CA_PID, BITS_IN_CA_PID);
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_SearchForNonNDSCaEcmPid()", "ecm_pid 0x%x",*ecm_pid));
                ecm_pid++;
                (*count_unknown_CAsysID)++;
            }
        }
        p_descriptor += p_ca_descriptor->length + SIZEOF_DESCRIPTOR_HEADER;
    }
}

/******************************************************************************
 *
 *  Function Name : CA_GetEMMPidsForUsbCam
 *  Description   : This will get EMM pids suppported for given USB CAM parsed during CAT table processing
 *
 *  Parameters    :IN: USHORT *num_pids, USHORT *emm_pid
 *
  *  Returns       :none
 *
 ******************************************************************************/
void  CA_GetEMMPidsForUsbCam(USHORT *num_pids, USHORT *emm_pid)
{
    USHORT indx =0;

    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_GetEMMPidsForUsbCam()", "Entry"));

    *num_pids = f_num_emm_pids;

    for ( indx=0; indx < f_num_emm_pids; indx++)
    {
          *emm_pid = f_emm_pid_list[indx];
           CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_GetEMMPidsForUsbCam()", "emm_pid 0x%x",*emm_pid));
           emm_pid++;
    }
}
#endif

#ifdef CI_SUPPORT
/******************************************************************************
 *
 *  Function Name: ProcessCaDescAndRouteCAM
 *  Description     : Set CA for CAM based on the presence of  NDS CA system id or
 *                              CA system ID in the CAM list
 *
 *  Parameters   :(IN) UBYTE *p_descriptor,USHORT descriptors_length,SERVICE *pservice
 *
 *  Changes       :
 *  Returns         :
 *
 ******************************************************************************/
void ProcessCaDescAndRouteCAM(const UBYTE *p_descriptor,USHORT descriptors_length,SERVICE *pservice,BOOLEAN scrambled_other)
{
#ifdef CI_BCM7325_SUPPORT
    BOOLEAN cam_enable_status = FALSE;
    BOOLEAN slot_state = FALSE;
#endif
    /* Check if any NDS ca system id is present */
    if (CheckNdsCaSystemId(p_descriptor,descriptors_length) == TRUE)
    {
        (void)SetNdsCaForCam();
    }
    else if (CheckCamCaSystemId(p_descriptor,descriptors_length) == TRUE)   /* Check third party CA system ID availability in the CAM list, only if NDS CA system id is not present (CQ875984)*/
    {
        (void) SetCamCaForCam(TRUE);

#if CORE >= 40
        if(pservice->x_operation == STREAM_OP_PLAY_LIVE
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
           || pservice->x_operation == STREAM_OP_LIVE_USB_CAM
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
           || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
        {
            /* If CAM CAS ID present in the Outer loop descriptor, then the Slot should be routed */
            if(!IsSlotRouted(0))
            {
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCaDescAndRouteCAM()", "CamRouting"));
                (void)CamRouting(pservice->connection);
#ifdef CI_BCM7325_SUPPORT
                f_last_cam_service_xconnection = pservice->connection;
#endif
            }
            else
            {
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCaDescAndRouteCAM()", "IsSlotRouted FALSE"));
            }
        }
#endif /* CORE>=40 */
    }
#if CORE >= 40
#ifdef CI_BCM7325_SUPPORT
    else if (scrambled_other)
    {
            GetCamStatus(&cam_enable_status);
            CamGetSlotState(0, &slot_state);

            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT()", "GetCamStatus - %d", cam_enable_status));

            /* If CAM CAS ID present then the Slot should be routed */
            if((!IsSlotRouted(0)) && cam_enable_status && (slot_state == TRUE))
            {

               (void) CamRouting(pservice->connection);
                f_last_cam_service_xconnection = pservice->connection;
            }
    }
#endif /* CI_BCM7325_SUPPORT */
#endif
}
#endif

/******************************************************************************
 *
 *  Function Name   : CaSetControlClearModePermission
 *  Description     : This function sets or resets the FTA viewing required
 *                    condition.CQ958176.
 *
 *  Parameter       : state
 *  Returns         : none
 *
 ******************************************************************************/
GCA_STATUS CaSetControlClearModePermission (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services)
{
    GCA_STATUS status = GCA_OK;

    if(CA_ALLOW_SELECTIVE_SERVICE_VIEWING == state)
    {
        if((NULL != event_ref) && (0 != no_of_services) && (no_of_services <= NUM_WHITELIST_FTA_SERVICES))
        {
            /* Reset the existing list and copy the new list into the global variable */
            memset(whitelisted_FTA_services, 0x00, sizeof(whitelisted_FTA_services));
            memcpy(whitelisted_FTA_services, event_ref, sizeof(DVB_EVENT_REF)*no_of_services);
        }
        else
        {
            status = GCA_INVALID_PARAMETERS;
        }
    }
    else if(CA_ALLOW_CLEAR_MODE_VIEWING == state)
    {
        f_app_clear_mode_viewing_by_control = TRUE;
    }
    else
    {
        f_app_clear_mode_viewing_by_control = FALSE;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name   : CaGetControlClearModePermission
 *  Description     : This function returns if the FTA viewing required or not.
 *                    CQ958176.
 *
 *  Parameter       : void
 *  Returns         : f_app_clear_mode_viewing_by_control
 *
 ******************************************************************************/
BOOLEAN CaGetControlClearModePermission (void)
{
    return (f_app_clear_mode_viewing_by_control);
}

/******************************************************************************
 *
 *  Function Name   : ParsePMT
 *  Description     :
 *
 *
 *  Parameter       :IN: SERVICE *pservice
 *
 *  Changes     :
 *  Returns       :
 *
 ******************************************************************************/
void ParsePMT(SERVICE *pservice)
{
    PL_UNKNOWN_CAS app_payload;
    STREAM_STATUS new_state;
    CA_DESCRIPTOR *default_CA_descriptor;
    CA_DESCRIPTOR *CA_descriptor;
    CA_DESCRIPTOR *Passage_descriptor;
    COMPONENT *pcomponent;
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
    COMPONENT *pcomponent_previous;
#endif
    const PROGRAM_MAP_SECTION_HEADER *pmt_header;
    const DVB_ES_INFO *ES_info_header = {0};
    const UBYTE *ES_info;
    UBYTE * program_map_section ;
    UBYTE *    end_of_section;
    USHORT count_unknown_CAsysID = 0;          /*variable to count no. of non NDS CASysIDs)*/
    USHORT elementary_PID;
    USHORT program_info_length;
    USHORT ES_info_length = 0;
    USHORT component_index = 0;
    BOOLEAN outer_loop_scrambled_other = FALSE;
    BOOLEAN scrambled_other = FALSE;
    BOOLEAN fta_service = TRUE;
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
    BOOLEAN is_pid_in_pmt = FALSE;
#endif
#ifdef CI_SUPPORT
    UBYTE *ci_pmt;
    USHORT ci_pmt_length;
    BOOLEAN check_cam_inserted = FALSE;
    BOOLEAN slot_state = FALSE;
    BOOLEAN disable_anti_taping = FALSE;
#endif /*CI_SUPPORT*/
#ifdef CI_BCM7325_SUPPORT
    NDS_STATUS status = NOT_OK;
#endif
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
    BOOLEAN usbCamDetected = FALSE;
    BOOLEAN notifyUnknownCas = FALSE;
#endif  /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
    if(pservice->x_operation == STREAM_OP_LIVE_USB_CAM )
    {
        ParsePMTForUSBCAM(pservice);
        return;
    }
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */

    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParsePMT", "x_operation=[%d] ",pservice->x_operation));
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
    if(pservice->x_operation == STREAM_OP_PLAY_LIVE)
    {
        usbCamDetected = CheckUsbCamPresence() && IsCamInitialized();
        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", "usbCamDetected [%d]", usbCamDetected));
    }
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
#ifdef ENABLE_LP64_SUPPORT
    if (pservice && ((uintptr_t)pservice->pmt_handle & SUB_TABLE_AVAILABLE))
#else
    if (pservice && ((int)pservice->pmt_handle & SUB_TABLE_AVAILABLE))
#endif
    {
        /* zero scrambled ES count if new version of PMT */
    #ifdef ENABLE_LP64_SUPPORT
        if ((uintptr_t)pservice->pmt_handle & SUB_TABLE_NEW_VERSION)
    #else
    if ((int)pservice->pmt_handle & SUB_TABLE_NEW_VERSION)
    #endif
        {
            pservice->scrambled_components = 0;
        }

        if ((program_map_section = CORE_LockSISubTable(pservice->pmt_handle)) != NULL)
        {
            pmt_header = (PROGRAM_MAP_SECTION_HEADER *)(void*)program_map_section;

#if defined (CI_SUPPORT) 
            if(pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
            {
                /* Reset the list of pid to the cam */
                (void) ResetPidForCam();
            }
            ci_pmt=program_map_section;
            ci_pmt_length=TRIM_USHORT(pmt_header->section_length,BITS_IN_SECTION_LENGTH);
#endif /* defined (CI_SUPPORT) */
            program_info_length = TRIM_USHORT(pmt_header->program_info_length, BITS_IN_PROGRAM_INFO_LENGTH);

            /* Locate and record CA descriptor contained in outer descriptor loop */
            if(pservice->x_operation == STREAM_OP_PLAY_PREENCRYPTED_VOD)
            {
                default_CA_descriptor = FindCaDescriptor(pmt_header->outer_descriptors,
                                                         program_info_length,
                                                         RECM_CA_system.id,
                                                         &outer_loop_scrambled_other);
            }
            else
            {
                /* Find exact match of the current CAS ID in the PMT
                * If not found, for Playback, select the first CASID in the NDS range
                */
                default_CA_descriptor = FindCaDescriptor(pmt_header->outer_descriptors,
                    program_info_length, CA_system.id, &outer_loop_scrambled_other);
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " FindCaDescriptor called for CA_system.id=%d", CA_system.id));

#if defined (CI_BCM7325_SUPPORT) && defined (CORE_BCM_NON_ASIC) && !defined (ENABLE_USBCAM_SUPPORT)
                /* If CAM was routed earlier and if entering the NDS System, then unroute CAM */
                if(IsSlotRouted(0) &&
                    (((default_CA_descriptor == NULL) && (outer_loop_scrambled_other == FALSE)) ||
                    (CheckNdsCaSystemId(pmt_header->outer_descriptors, program_info_length) == TRUE)))
                {
                    status = CamUnRouting(f_last_cam_service_xconnection);
                }
#endif /* defined (CI_BCM7325_SUPPORT) && defined (CORE_BCM_NON_ASIC) && !defined (ENABLE_USBCAM_SUPPORT) */

#ifdef BISS_SUPPORT
                if((default_CA_descriptor != NULL) && (GET_USHORT(default_CA_descriptor->CA_system_ID) == BISS_CA_SYSTEM_ID))
                {
                     default_CA_descriptor = NULL ;
                     if((pservice->x_operation == STREAM_OP_PLAY_LIVE)||(pservice->x_operation == STREAM_OP_PLAY_BACK)||(pservice->x_operation == STREAM_OP_RECORD)||(pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
                     {
                         NotifyAPPBISSService(&(pservice->dvb_reference),pservice->connection);
                         if(pservice->x_operation == STREAM_OP_PLAY_BACK)
                         {
                            (void)CORE_SetEncryptionMode((ULONG) pservice->connection);
                         }

                         is_biss_service = TRUE;
                     }
                }
                else
                {
                     is_biss_service = FALSE;
                }
#endif /*BISS_SUPPORT*/

                /* PMT notification is only for xconnection using
                 * the decoder i.e., being viewed, this xconnection
                 * is needed.
                 */
                if( ( pservice->x_operation == STREAM_OP_PLAY_LIVE )||
                    ( pservice->x_operation == STREAM_OP_PLAY_BACK )||
                    (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
                    )
                {
                    NotifyAPPForPMTUpdate(&(pservice->dvb_reference),pservice->connection);
                }

                /* CA system ID is unique per project, code below is executed
                 * only for projects using P2 cards to cater to the P1 cards existing on the field
                 */

                if ((pservice->x_operation == STREAM_OP_PLAY_BACK) && (default_CA_descriptor == NULL)
#ifdef BISS_SUPPORT
                    && (is_biss_service != TRUE)
#endif /*BISS_SUPPORT*/
                )
                {
                /* Consider this after looking for any other NDS CASID */
                    outer_loop_scrambled_other = FALSE;
                    default_CA_descriptor = FindOtherNDSCaDescriptor(pmt_header->outer_descriptors,
                                        program_info_length,&outer_loop_scrambled_other);
                }
            }
#if defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT)
            if(pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
            {
                ProcessCaDescAndRouteCAM( pmt_header->outer_descriptors, program_info_length, pservice, outer_loop_scrambled_other);
            }
#endif /*defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT) */

#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
            pcomponent_previous = pservice->components;

            /* The below for loop, goes through all the component PIDs, checks whether they are present in PMT or not, if scrambled adds to verifer.
                It expects that new components (which were not previously added )are at the beginning of the pcomponent list. This order MUST be
                maintained because when adding the components to Verifer (via ParsePMT=>Stream_action_fn=>X_ServiceComponentInfo) we
                need to add the new components first and then remove the older ones. Refer CQ2390493 */
#endif

            for (pcomponent = pservice->components; pcomponent ; pcomponent = pcomponent->next)
            {
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " for loop stream_type=%d.", pcomponent->stream_type));
                CA_descriptor = NULL;
                elementary_PID = pcomponent->es_pid;
                component_index++;
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
                is_pid_in_pmt = FALSE;
#endif
                /* Blocking the same pid to process more than once
                For eg: same pid will be coming twice for teletext magazine with teletext subtitle */
                if(TRUE == IsAlreadyProcessedPID(pservice,component_index,pcomponent))
                    continue;

                /*
                  * Assume that this is not a Passage component.
                  */
                pcomponent->passage_pid = 0;
                new_state = NOT_AVAILABLE; /* reset new_state to worst case */
                ES_info = pmt_header->outer_descriptors + program_info_length;

                end_of_section = program_map_section + GET_12BIT(pmt_header->section_length)
                    - SIZEOF_CRC_32;
                while (ES_info < end_of_section) /* pointer comparison */
                {
                    ES_info_header = (DVB_ES_INFO *)(void*)ES_info;
                    ES_info_length = TRIM_USHORT(ES_info_header->length, BITS_IN_ES_INFO_LENGTH);
                    if (elementary_PID == TRIM_USHORT(ES_info_header->elementary_PID, BITS_IN_PID))
                    {
                        /*** ELEMENTARY STREAM PID FOUND! ***/
                        /* move new state from NOT_AVAILABLE to CLEAR
                         * until determination of scrambled status is made */

                        new_state = CLEAR;
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
                        is_pid_in_pmt = TRUE;
#endif
                        /*
                         * Prior to entry to FindCaDescriptor(), scrambled_other reset to
                         * result of previous search for CA descriptors in Program Map
                         * section's outer descriptor loop.
                         */
                        scrambled_other = outer_loop_scrambled_other;

#ifndef CORE_BCM_NON_ASIC

                        /* CQ 779082: Third Party stream with CAM CASID in inner descriptor only was not considered at all
                        * and therby didn't get AV through those CAMs
                        */
                        if ((CA_descriptor = FindCaDescriptor(ES_info_header->descriptors,
                            ES_info_length, CA_system.id, &scrambled_other)) == NULL)
#endif /* CORE_BCM_NON_ASIC */
                        {
                            /* CQ 779082: Need to consider inner descriptor loop also for CAM CAS ID and process accordingly */
#if defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT)
                            if(pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
                            {
                                /* Add this ES pid to the list that might used by the CAM to descramble 3rd party service */
                                AddPidForCam(TRIM_USHORT(ES_info_header->elementary_PID, BITS_IN_PID));

                                ProcessCaDescAndRouteCAM( ES_info_header->descriptors, ES_info_length, pservice, scrambled_other);
                            }
#endif /* defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT) */
#ifdef CORE_BCM_NON_ASIC
                            if ((CA_descriptor = FindCaDescriptor(ES_info_header->descriptors,
                                ES_info_length, CA_system.id, &scrambled_other)) == NULL)
#endif /* CORE_BCM_NON_ASIC */
                             {
                                /* CA system ID is unique per project, code below is executed
                                 * only for projects using P2 cards to cater to the P1 cards existing on the field
                                 */
                                if ((pservice->x_operation == STREAM_OP_PLAY_BACK)
#ifdef BISS_SUPPORT
                                && (is_biss_service != TRUE)
#endif /* BISS_SUPPORT */
                                )
                                {
                                    scrambled_other = outer_loop_scrambled_other;
                                    CA_descriptor   = FindOtherNDSCaDescriptor(ES_info_header->descriptors,
                                                  ES_info_length,&scrambled_other);
                                }

                                /*
                                 * did not succeed to find specific CA descriptor for this PID
                                 * therefore, return default CA descriptor, if it exists, from
                                 * outer descriptor loop
                                 */
                                if (CA_descriptor == NULL)
                                {
                                    CA_descriptor = default_CA_descriptor;
                                }
                            }
                        }
                        /*
                         * We've found the loop of the PMT that deals with this PID.
                         * We need to check if there is a Passage descriptor in the loop.
                         */
                        if ((Passage_descriptor = FindPassageDescriptor(ES_info_header->descriptors,
                              ES_info_length, CA_system.id)) != NULL)
                        {
                            /*
                            * Found a Passage descriptor.
                            */
                            pcomponent->passage_pid = TRIM_USHORT(Passage_descriptor->CA_PID, BITS_IN_PID);
#ifdef DEBUG_PASSAGE
                            printf("ParsePMT: Found PassPid 0x%04X\n", pcomponent->passage_pid);
#endif
                        }
                        break;
                    }
                    ES_info = ES_info_header->descriptors + ES_info_length;
                }
                /*
                 * NO CA DESCRIPTOR => elementary stream either in clear or
                 * scrambled on OTHER (not ACTUAL) CA system.
                 */

                if(ES_info <= end_of_section)
                {
                    if (CA_descriptor)
                    {
                        new_state = SCRAMBLED;
                        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " case1 SCRAMBLED fta_service %d", fta_service));

                        if(fta_service == TRUE)
                        {
                            fta_service = FALSE;
                        }
                    }
                    else if (scrambled_other)
                    {
                        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " case2 scrambled_other IsCamCaPresent = %d", IsCamCaPresent()));

                        /* If the CA system id of the current service is supported by the CAM then
                        behave as if the service was in the clear */
#ifdef CI_SUPPORT
                        if (((pservice->x_operation == STREAM_OP_PLAY_LIVE)||(pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)) && (IsCamCaPresent() == TRUE))
                        {
                            new_state = CLEAR;
                            fta_service = FALSE;

                            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", "(CI_SUPPORT) scrambled_other"));

                            app_payload.ca_system_id = f_unknown_CA_SystemIDs;
                            app_payload.no_of_unknown_CAsysID = count_unknown_CAsysID;
                            /*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
                            app_payload.xconnection = pservice->connection;

                            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT"," Sending EV_CA_UNKNOWN_CAS. no. of unknown CAS - %d & f_unknown_CA_SystemIDs=%d", 
                               count_unknown_CAsysID, f_unknown_CA_SystemIDs));

                            /*Notify APP that ES scrambled with other CA system */
                            CaOsEventSendToApp(EV_CA_UNKNOWN_CAS, &app_payload, sizeof(PL_UNKNOWN_CAS));
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
                            /*
                              * Notify Core once for this use case for Unknown CAS and it will inturn notify the XPVR
                              */
                            if(notifyUnknownCas == FALSE)
                            {
                                notifyUnknownCas = TRUE;
                                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParsePMT", " Set CORE_SetUnknownCAS"));
                                CORE_SetUnknownCAS((ULONG) pservice->connection);
                            }
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
                        }
                        else
#endif /*CI_SUPPORT*/
                        {
                            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", "handling CAM not present"));
#if defined (CI_SUPPORT)
                            /*ULive00770856 :This if condition is added for the scenario where
                            CI Slot is not there and we try to tune a third party scrambled service OR
                            If CAM is present CA ID in current service is not same as CA ID in CAM
                            */
                            if (((OK == CamGetSlotState(0, &slot_state)) &&
                                (slot_state == FALSE)) || (FALSE == IsCamCaPresent()))
                            {
                                fta_service = FALSE;
                                disable_anti_taping = TRUE;
                                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " case fta_service is false IsCamCaPresent=%d", IsCamCaPresent()));
                            }
#endif /* defined (CI_SUPPORT) */
                            new_state = CLEAR; /* ES scrambled with other CA system */

                            if (((pservice->x_operation == STREAM_OP_PLAY_LIVE)||(pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
#ifdef BISS_SUPPORT
                            && (is_biss_service != TRUE)
#endif /* BISS_SUPPORT */
#if defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT)
                            && (!IsSlotRouted(0) || (GetCamState() >= CAM_CA_REGISTERED))
#endif /* CI_SUPPORT */
                            )
                            {
                                /*Check in the Outer loop*/
                                search_for_non_NDSCaDescriptor(pmt_header->outer_descriptors, program_info_length,&count_unknown_CAsysID);

                                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT"," outer Desc count_unknown_CAsysID=%d , f_unknown_CA_SystemIDs=%d", 
                                   count_unknown_CAsysID, f_unknown_CA_SystemIDs[0]));

                                /*Check in the inner loop*/
                                search_for_non_NDSCaDescriptor(ES_info_header->descriptors, ES_info_length,&count_unknown_CAsysID);

                                app_payload.ca_system_id = f_unknown_CA_SystemIDs;
                                app_payload.no_of_unknown_CAsysID = count_unknown_CAsysID;
                                /*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
                                app_payload.xconnection = pservice->connection;

                                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT","  ES_info_header desc count_unknown_CAsysID=%d , f_unknown_CA_SystemIDs=%d \n", 
                                   count_unknown_CAsysID, f_unknown_CA_SystemIDs[0]));

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
                                if (usbCamDetected == FALSE)
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
                                {
                                    /*Notify APP that ES scrambled with other CA system */
                                    CaOsEventSendToApp(EV_CA_UNKNOWN_CAS, &app_payload, sizeof(PL_UNKNOWN_CAS));
                                }

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
                                /*
                                  * Notify Core once for this use case for Unknown CAS and it will inturn notify the XPVR
                                  */
                                if ( (notifyUnknownCas == FALSE) && (usbCamDetected == TRUE) )
                                {
                                     notifyUnknownCas = TRUE;
                                     CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " Set CORE_SetUnknownCAS"));
                                     CORE_SetUnknownCAS((ULONG) pservice->connection);
                                }
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */

                            }
                        }
                    }
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
                        if (pcomponent->is_set_by_core == FALSE)
                        {
                            new_state = NOT_AVAILABLE;
                        }
                        else
#endif
                        {
                            StreamActionFn[new_state](pcomponent, ES_info_header,CA_descriptor);
                            /* OSD8 handling moved to ProcessClearModePermission */
                            /* update stream status, after performing action */
                            pcomponent->stream_status = new_state;
                        }

                    }
#ifdef COMPONENT_INFO_TO_VERIFIER_ALTERNATE_HANDLING
                    if ((is_pid_in_pmt == FALSE) || (pcomponent->is_set_by_core == FALSE))
                    {
                        /* We reach here for PIDs not present in the PMT, or not set by Core. Remove from verifier and delete from Casm service structure */
                        StreamActionFn[new_state](pcomponent, ES_info_header,CA_descriptor);

                        /* skip this component in component linked list */
                        if (pcomponent_previous == pcomponent) /*first element in list*/
                        {
                            pservice->components = pcomponent->next;
                            pcomponent_previous = pcomponent->next;
                        }
                        else
                        {
                            pcomponent_previous->next = pcomponent->next;
                        }

                        /* free memory used for this component description */
                        DELETE(pcomponent);
                        component_index --;
                    }
                    else
                    {
                        pcomponent_previous =  pcomponent;
                    }
#endif
                }
#ifdef FEATURE_MEDIACAS_SUPPORT
                X_ServiceComponentInfoPMTParsed(pservice->connection);
#endif
/* CQ 779082: Do the unrouting only after considering CAM CAS ID in the inner descriptor loop also */
#if !defined (CORE_BCM_NON_ASIC) &&  defined (CI_BCM7325_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT)
                /* If CAM was routed earlier and if entering the NDS System or FTA, then unroute CAM */
                if(IsSlotRouted(0) &&
                ((((outer_loop_scrambled_other == FALSE) && (scrambled_other == FALSE))
                || ((CheckNdsCaSystemId(pmt_header->outer_descriptors, program_info_length) == TRUE) ||
                    (CheckNdsCaSystemId(ES_info_header->descriptors, ES_info_length) == TRUE) )
                )))
                {
                    status = CamUnRouting(f_last_cam_service_xconnection);
                }
#endif /* #if !defined (CORE_BCM_NON_ASIC) &&  defined (CI_BCM7325_SUPPORT) */


#if defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT)
            check_cam_inserted = CheckCamInserted(0); /* We are currently supporting one slot */
            if(((pservice->x_operation == STREAM_OP_PLAY_LIVE) || (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)) &&
               (check_cam_inserted == TRUE) &&
               (IsCamCaPresent() == TRUE))
            {
                    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParsePMT", " IsCamCaPresent TRUE and CamChangeChannel"));
                /* Notify the CAM with PMT */
                CamChangeChannel(ci_pmt,ci_pmt_length);
            }
#endif /*CI_SUPPORT*/
            if(fta_service == TRUE)
            {
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT"," fta_service is TRUE"));
                /* disable CCI and macrovision when we switch to currently decoding FTA service */
                if((pservice->x_operation == STREAM_OP_PLAY_LIVE) || (pservice->x_operation == STREAM_OP_PLAY_PREENCRYPTED_VOD) || (pservice->x_operation == STREAM_OP_PLAY_BACK)|| (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
                {
                    CORE_SetMacrovisionAntiTaping ( (TAG)pservice->connection, FALSE );
                    CORE_SetCciData((ULONG)pservice->connection, (UBYTE)FALSE);
                }
                ProcessClearModePermission(pservice);
            }
            else
            {
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " fta_service is FALSE"));
#if defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT)
                /*ULive00770856 :This is an exception handling in case of
                CI Slot is not there and we try to tune a third party scrambled service OR
                If CAM is present CA ID in current service is not same as CA ID in CAM
                */
                if(TRUE == disable_anti_taping)
                {
                    /* disable CCI and macrovision when we switch to currently decoding FTA service */
                    if((pservice->x_operation == STREAM_OP_PLAY_LIVE) || (pservice->x_operation == STREAM_OP_PLAY_PREENCRYPTED_VOD) || (pservice->x_operation == STREAM_OP_PLAY_BACK)|| (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
                    {
                        CORE_SetMacrovisionAntiTaping ( (TAG)pservice->connection, FALSE );
                        CORE_SetCciData((ULONG)pservice->connection, (UBYTE)FALSE);
                    }
                }
#endif /*CI_SUPPORT*/

                for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
                {
                    /* Start decoding of clear component in a scrambled service */
                    if(pcomponent->stream_status == CLEAR)
                     {
                        CORE_CaStartDecoding(
                            pcomponent->parent_service->connection,
                            pcomponent->es_pid);
                     }
                }
            }/* end (fta_service == TRUE) */
        }
        /* UNLOCK PMT SUB-TABLE */
        CORE_UnlockSISubTable(pservice->pmt_handle);
    }
    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", " End for %d", pservice->x_operation));

}

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
void ParsePMTForUSBCAM(SERVICE *pservice)
{
    PL_UNKNOWN_CAS app_payload;
    STREAM_STATUS new_state;
    CA_DESCRIPTOR *default_CA_descriptor;
    CA_DESCRIPTOR *CA_descriptor;
    CA_DESCRIPTOR *Passage_descriptor;
    COMPONENT *pcomponent;
    const PROGRAM_MAP_SECTION_HEADER *pmt_header;
    const DVB_ES_INFO *ES_info_header = {0};
    const UBYTE *ES_info;
    UBYTE *program_map_section ;
    UBYTE *end_of_section;
    USHORT count_unknown_CAsysID = 0;          /*variable to count no. of non NDS CASysIDs)*/
    USHORT elementary_PID;
    USHORT program_info_length;
    USHORT ES_info_length = 0;
    USHORT component_index = 0;
    BOOLEAN outer_loop_scrambled_other = FALSE;
    BOOLEAN scrambled_other = FALSE;
#ifdef CI_SUPPORT
    UBYTE *ci_pmt;
    USHORT ci_pmt_length;
    BOOLEAN check_cam_inserted = FALSE;
    BOOLEAN slot_state = FALSE;
    BOOLEAN disable_anti_taping = FALSE;
#endif /*CI_SUPPORT*/
    BOOLEAN usbCamDetected = FALSE;
    BOOLEAN notifyUnknownCas = FALSE;

    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM"," Start for %d ", pservice->x_operation));

    if (pservice && ((int)pservice->pmt_handle & SUB_TABLE_AVAILABLE))
    {
        usbCamDetected = CheckUsbCamPresence() && IsCamInitialized();

        /* zero scrambled ES count if new version of PMT */
        if ((int)pservice->pmt_handle & SUB_TABLE_NEW_VERSION)
        {
            pservice->scrambled_components = 0;
        }

        if ((program_map_section = CORE_LockSISubTable(pservice->pmt_handle)) != NULL)
        {
            pmt_header = (PROGRAM_MAP_SECTION_HEADER *)(void*)program_map_section;

            if((pservice->x_operation == STREAM_OP_LIVE_USB_CAM) && (usbCamDetected == TRUE))
            {
                /* Reset the list of pid to the cam */
                (void) ResetPidForCam();
            }
            ci_pmt=program_map_section;
            ci_pmt_length=TRIM_USHORT(pmt_header->section_length,BITS_IN_SECTION_LENGTH);

            program_info_length = TRIM_USHORT(pmt_header->program_info_length, BITS_IN_PROGRAM_INFO_LENGTH);

            
            /* Find exact match of the current CAS ID in the PMT
            * If not found, for Playback, select the first CASID in the NDS range
            */
            default_CA_descriptor = FindCaDescriptor(pmt_header->outer_descriptors,
                program_info_length, CA_system.id, &outer_loop_scrambled_other);

            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM", " FindCaDescriptor called for CA_system.id=%d ", CA_system.id));

            if((pservice->x_operation == STREAM_OP_LIVE_USB_CAM) && (usbCamDetected == TRUE))
            {
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParsePMTForUSBCAM", " ProcessCaDescAndRouteCAM 1 called usbCamDetected=%d", usbCamDetected));
                ProcessCaDescAndRouteCAM(pmt_header->outer_descriptors, program_info_length, pservice, outer_loop_scrambled_other);
            }

            for (pcomponent = pservice->components; pcomponent ; pcomponent = pcomponent->next)
            {
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM"," -> for loop "));
                CA_descriptor = NULL;
                elementary_PID = pcomponent->es_pid;
                component_index++;
                /* Blocking the same pid to process more than once
                For eg: same pid will be coming twice for teletext magazine with teletext subtitle */
                if(TRUE == IsAlreadyProcessedPID(pservice,component_index,pcomponent))
                    continue;

                /*
                  * Assume that this is not a Passage component.
                  */
                pcomponent->passage_pid = 0;
                new_state = NOT_AVAILABLE; /* reset new_state to worst case */
                ES_info = pmt_header->outer_descriptors + program_info_length;

                end_of_section = program_map_section + GET_12BIT(pmt_header->section_length)
                    - SIZEOF_CRC_32;
                while (ES_info < end_of_section) /* pointer comparison */
                {
                    ES_info_header = (DVB_ES_INFO *)(void*)ES_info;
                    ES_info_length = TRIM_USHORT(ES_info_header->length, BITS_IN_ES_INFO_LENGTH);
                    if (elementary_PID == TRIM_USHORT(ES_info_header->elementary_PID, BITS_IN_PID))
                    {
                        /*** ELEMENTARY STREAM PID FOUND! ***/
                        /* move new state from NOT_AVAILABLE to CLEAR
                         * until determination of scrambled status is made */

                        new_state = CLEAR;
                        /*
                         * Prior to entry to FindCaDescriptor(), scrambled_other reset to
                         * result of previous search for CA descriptors in Program Map
                         * section's outer descriptor loop.
                         */
                        scrambled_other = outer_loop_scrambled_other;

#ifndef CORE_BCM_NON_ASIC
                        /* CQ 779082: Third Party stream with CAM CASID in inner descriptor only was not considered at all
                        * and therby didn't get AV through those CAMs
                        */
                        if ((CA_descriptor = FindCaDescriptor(ES_info_header->descriptors,
                            ES_info_length, CA_system.id, &scrambled_other)) == NULL)
#endif /* CORE_BCM_NON_ASIC */
                        {

                            if((pservice->x_operation == STREAM_OP_LIVE_USB_CAM) && (usbCamDetected == TRUE))
                            {
                                /* Add this ES pid to the list that might used by the CAM to descramble 3rd party service */
                                AddPidForCam(TRIM_USHORT(ES_info_header->elementary_PID, BITS_IN_PID));
                                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM", " - AddPidForCam and ProcessCaDescAndRouteCAM 2 for scrambled_other %d",scrambled_other));
                                ProcessCaDescAndRouteCAM(ES_info_header->descriptors, ES_info_length, pservice, scrambled_other);
                            }

                            /* CQ 779082: Need to consider inner descriptor loop also for CAM CAS ID and process accordingly */
#ifdef CORE_BCM_NON_ASIC
                            if ((CA_descriptor = FindCaDescriptor(ES_info_header->descriptors,
                                ES_info_length, CA_system.id, &scrambled_other)) == NULL)
#endif /* CORE_BCM_NON_ASIC */
                             {
                                /*
                                 * did not succeed to find specific CA descriptor for this PID
                                 * therefore, return default CA descriptor, if it exists, from
                                 * outer descriptor loop
                                 */
                                if (CA_descriptor == NULL)
                                {
                                    CA_descriptor = default_CA_descriptor;
                                }
                            }
                        }
                        /*
                         * We've found the loop of the PMT that deals with this PID.
                         * We need to check if there is a Passage descriptor in the loop.
                         */
                        if ((Passage_descriptor = FindPassageDescriptor(ES_info_header->descriptors,
                              ES_info_length, CA_system.id)) != NULL)
                        {
                            /*
                             * Found a Passage descriptor.
                             */
                            pcomponent->passage_pid = TRIM_USHORT(Passage_descriptor->CA_PID, BITS_IN_PID);
                            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM", " Found PassPid 0x%04X", pcomponent->passage_pid));
                        }
                        break;
                    }
                    ES_info = ES_info_header->descriptors + ES_info_length;
                }
                /*
                 * NO CA DESCRIPTOR => elementary stream either in clear or
                 * scrambled on OTHER (not ACTUAL) CA system.
                 */

                if(ES_info <= end_of_section)
                {
                    if (CA_descriptor)
                    {
                        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM", "case 1 -> SCRAMBLED"));
                        new_state = SCRAMBLED;
                    }
                    else if (scrambled_other)
                    {
                        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM","case 2 -> scrambled_other & IsCamCaPresent()=%d", IsCamCaPresent()));
                        new_state = CLEAR; /* ES scrambled with other CA system */
                        if (IsCamCaPresent() == FALSE)
                        {
                            /*Check in the Outer loop*/
                            search_for_non_NDSCaDescriptor(pmt_header->outer_descriptors, program_info_length,&count_unknown_CAsysID);
                            /*Check in the inner loop*/
                            search_for_non_NDSCaDescriptor(ES_info_header->descriptors, ES_info_length,&count_unknown_CAsysID);

                            app_payload.ca_system_id = f_unknown_CA_SystemIDs;
                            app_payload.no_of_unknown_CAsysID = count_unknown_CAsysID;
                            /*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
                            app_payload.xconnection = pservice->connection;

                            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParsePMTForUSBCAM", " notify EV_CA_UNKNOWN_CAS with f_unknown_CA_SystemIDs=%d", f_unknown_CA_SystemIDs[0]));

                            /*Notify APP that ES scrambled with other CA system */
                            CaOsEventSendToApp(EV_CA_UNKNOWN_CAS, &app_payload, sizeof(PL_UNKNOWN_CAS));
                        }
                    }
                    
                    StreamActionFn[new_state](pcomponent, ES_info_header,CA_descriptor);
                    /* OSD8 handling moved to ProcessClearModePermission */
                    /* update stream status, after performing action */
                    pcomponent->stream_status = new_state;

                }
            }/* end for loop */

            if((pservice->x_operation == STREAM_OP_LIVE_USB_CAM) && (usbCamDetected == TRUE))
            {
                check_cam_inserted = IsCamInitialized(); /* We are currently supporting one slot */
                CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM", "CheckCamInserted check_cam_inserted %d",check_cam_inserted));
                if((check_cam_inserted == TRUE) && (IsCamCaPresent() == TRUE))
                {
                    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM"," IsCamCaPresent TRUE and CamChangeChannel"));
                    /* Notify the CAM with PMT */
                    CamChangeChannel(ci_pmt,ci_pmt_length);
                }
            }

            for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
            {
                /* Start decoding of clear component in a scrambled service */
                if(pcomponent->stream_status == CLEAR)
                 {
                    CORE_CaStartDecoding(pcomponent->parent_service->connection, pcomponent->es_pid);
                 }
            }
        }
        /* UNLOCK PMT SUB-TABLE */
        CORE_UnlockSISubTable(pservice->pmt_handle);
    }
    CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMTForUSBCAM"," End for %d ", pservice->x_operation));
}
#endif

/******************************************************************************
 *
 *  Function Name: ProcessClearModePermission
 *  Description     : Allow the clear(FTA) services only if it meets the required conditions
 *                          1. Clear mode bit should be set.
 *                          2. Brodcaster(Project) explicitly required to allow some components even
 *                              when clear mode bit is not set
 *  Parameter       :IN: SERVICE *pservice
 *
 *  Changes         :none
 *  Returns          :none
 *
 ******************************************************************************/
static void ProcessClearModePermission(SERVICE *pservice)
{
    BOOLEAN viewing_allowed = FALSE;
    BOOLEAN subscription_present = TRUE;
    COMPONENT *pcomponent;

    /*temp_clear_mode_viewing_allowed variable will be set temporarily to ignore clearbit value for FTA content to view */
    if((clear_mode_viewing_allowed) || (temp_clear_mode_viewing_allowed))
    {
#ifdef MONITOR_SUBSCRIPTION_STATUS
        /*
         * CQ1729479:
         * When it comes to view FTA recorded content, irrespective of
         * subscription status,  decoding should be initiated & viewing
         * should be permitted from CASM.
         */
        /* CQ 773123 */
        if((pservice->x_operation != STREAM_OP_PLAY_BACK) && (GetSubscriptionStatus() != OK))
        {
#ifdef BLOCK_THIRD_PARTY_FTA_SERVICES
            if (IsService3rdParty(pservice->dvb_reference.network_id))
            {
                subscription_present = FALSE;
            }
            else
            {
                subscription_present = TRUE;
            }
#else
            subscription_present = FALSE;
#endif
        }
#endif /*MONITOR_SUBSCRIPTION_STATUS */
       /* CQ767564 */
        /* Viewing should be permitted if clear mode viewing is allowed and
           there are no components exists for a service as PMT will not have
            any information about elementary streams */
        if(pservice->components == NULL)
        {
             viewing_allowed = TRUE;
        }

        for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
        {
            if(((subscription_present == TRUE) || (TRUE == IsWhitelistedService(pservice))) && (pcomponent->stream_status != NOT_AVAILABLE))
            {
                CORE_CaStartDecoding(pservice->connection, pcomponent->es_pid);
                viewing_allowed = TRUE;
            }
            else
            {
                CORE_CaStopDecoding(pservice->connection, pcomponent->es_pid);
            }
        }
    }
    else
    {
        for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
        {
            if(TRUE == IsViewingPermitted(pservice, pcomponent) && (pcomponent->stream_status != NOT_AVAILABLE) )
            {
                CORE_CaStartDecoding(pservice->connection, pcomponent->es_pid);
                /* In case of enhanced interactive service we will allow only dsmcc component if ALLOW_CLEAR_DSMCC
                is defined. Still we need to post OSD8 as AV is bllocked. Same for teletext also*/
                if(FALSE == IsClearModeOSDRequiredForEnhancedServices(pcomponent))
                {
                    viewing_allowed = TRUE;
                }
            }
            else
            {
                CORE_CaStopDecoding(pservice->connection, pcomponent->es_pid);
            }
        }
    }
#ifdef DISPLAY_CLEAR_MODE_OSD
    if(pservice->x_operation != STREAM_OP_RECORD)
    {
        if(viewing_allowed)
        {
            ProcessClearModeOsd(pservice->connection,VIEWING_PERMITTED);
        }
        else
        {
            ProcessClearModeOsd(pservice->connection,VIEWING_PROHIBITED);
        }
    }
#endif
}
/******************************************************************************
 *
 *  Function Name: GetNumScrambledElemStreams
 *  Description     :  To get the no: of scrambled elements of Live or playback services
 *  Parameter       :IN: SERVICE *pservice
 *
 *  Changes         :none
 *  Returns          :no: of scrambled elements of Live or playback services
 *
 ******************************************************************************/
int GetNumScrambledElemStreams(TAG xconn)
{
    SERVICE *pservice;
    int number_scrambled_streams = 0;
    UBYTE err;

    OSSemPend(ca_sem, 0, &err);

    for (pservice = services; pservice; pservice = pservice->next)
    {
        /* We return the scrambledStreams of the first xconnection using
        the decoder. This need to be updated to support more than one
        decoder (picture in picture). */
        if (
            (pservice->x_operation == STREAM_OP_PLAY_LIVE) ||
            (pservice->x_operation == STREAM_OP_PLAY_BACK) ||
            (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
        )
        {
			/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
			if(xconn == pservice->connection)
			{
				number_scrambled_streams = pservice->scrambled_components;
				break;
			}

        }
    }

    OSSemPost(ca_sem);

    return number_scrambled_streams;
}


void ActionSetCASystemId(void *payload)
{
    /*
     * check CA system id supplied by card for special value
     * defined in NDS_SPECIAL_CASID_XXX for purposes of clearing
     * IRD NVRAM to a value defined in XXX - e.g ONES = 0xFF
     */

    SUB_TABLE_ID sub_table_id = {0};
    BOOLEAN CA_uninitialised = (CA_system.id == 0);

    CA_system.id = *(USHORT *)payload;
   /* Moved ParsePMT call to ExtractCardStatusParams as this function will get called
       from verifier only if there is a mismatch in casid */
    switch(CA_system.id)
    {
        /* more cases could be added here */
        case NDS_SPECIAL_CASID_ONES:
                /* UNDOCUMENTED CORE API - clears NVRAM to specified value */
                NCIEraseNdsNvram(ONES);
            break;
        default:
            if ((CA_system.CAT_handle == NULL) && CA_uninitialised)
            {
                CA_system.connection = (TAG)STARTUP_XCONNECTION; /* see defn in ca_core.h */
                sub_table_id.sub_table_id_mask = EXTENSIONS_NONE;
                sub_table_id.table_id = CA_table_id;
                CA_system.CAT_handle = CORE_EnableSISubTable(CA_system.connection, REDUNDANT,
                    &sub_table_id, ProcessCATable);
            }
		#ifdef ENABLE_LP64_SUPPORT
            		else if ((uintptr_t)CA_system.CAT_handle & SUB_TABLE_AVAILABLE)
		#else
			else if ((int)CA_system.CAT_handle & SUB_TABLE_AVAILABLE)
		#endif
            {
                /* change of CA service ID - disable current EMM PID */
                X_CATInvalid((NDS_ULONG)CA_system.connection);
                NewCATDescriptor(&CA_system);
            }
            break;
    }
}


USHORT GetCASystemId(void)
{
    return CA_system.id;
}


NDS_STATUS NDS_SetRecmCasID(NDS_USHORT recm_cas_id)
{
    RECM_CA_system.id = recm_cas_id;
    return OK;
}
void ActionEnableCAT(void *payload)
{
    SUB_TABLE_ID sub_table_id = {0};
    TAG connection = *(TAG *)payload;
    if  (CA_system.CAT_handle == NULL) /* CAT not enabled */
    {
        CA_system.connection = connection; /* NULL for non-XTV Core */
        /* if connection invalid, CORE_EnableSISubTable() returns NULL handle */
        sub_table_id.sub_table_id_mask = EXTENSIONS_NONE;
        sub_table_id.table_id = CA_table_id;
        CA_system.CAT_handle = CORE_EnableSISubTable(CA_system.connection, REDUNDANT,
            &sub_table_id, ProcessCATable);
    }
}

void ActionDisableCAT(void *payload)
{
    TAG connection = *(TAG *)payload;
    /*Does not get disabled for non-XTV Core 3.1.
      Disable only if the xconnection from the payload is the one used by CA_System*/
    if ((CA_system.connection) && (CA_system.connection == connection))
    {
        CORE_DisableSISubTable(CA_system.CAT_handle);
        CA_system.connection = NULL;
        CA_system.CAT_handle = NULL;
    }
}

/*ULive01731121: Kernel Oops seen for NSK EMM filter(CASM changes).*/
STATUS ActionDisableEMM(void *payload)
{
    TAG connection = *(TAG *)payload;
    /*Does not get disabled for non-XTV Core 3.1.
      Disable only if the xconnection from the payload is the one used by CA_System*/

    if ((CA_system.connection) && (CA_system.connection == connection))
    {
        X_CATInvalid((NDS_ULONG)CA_system.connection);
    }

return OK;
}


/*For the  EMM Reception Problem after IP to satellite Mode*/
void ActionForceDisableCAT(void *payload)
{
    payload = payload;

    X_CATInvalid((NDS_ULONG)CA_system.connection);
    CORE_DisableSISubTable(CA_system.CAT_handle);
    CA_system.connection = NULL;
    CA_system.CAT_handle = NULL;
}


static void ProcessCATable(HANDLE handle)
{
    /* CALLED IN CORE (DBMAN) TASK */
    OSQPostPayload(CASM_EV_QUEUE, CA_EV_CAT_STATUS, &handle, sizeof(handle));
}

void ActionCATStatus(void *payload)
{
    HANDLE handle = *(HANDLE *)payload;

    if (HANDLE_CMP(CA_system.CAT_handle, handle) == 0)
    {
        CA_system.CAT_handle = handle;
        if (CHECK_BIT(handle, SUB_TABLE_ERROR))
        {
            X_CATInvalid((NDS_ULONG)CA_system.connection);
        }
        else /* SUB_TABLE_NEW_VERSION | SUB_TABLE_AVAILABLE */
        {
            NewCATDescriptor(&CA_system);

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
            if(CheckUsbCamPresence() && IsCamInitialized())
            {
                ParseCATForUSBCamCaSystem(&CA_system);
            }
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
        }
    }
}
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
/******************************************************************************
 *
 *  Function Name : ParseCATForUSBCamCaSystem
 *  Description   : This will process the CAT table and extract the EMM pid which matches with casid
 *                          supported  by USB CAM
 *  Parameters    :IN: const CA_SYSTEM *CA_sys
 *
 *  Returns       :none
 *
 ******************************************************************************/
static void ParseCATForUSBCamCaSystem(const CA_SYSTEM *CA_sys)
{
     CONDITIONAL_ACCESS_HEADER *ca_header = NULL;
     CA_DESCRIPTOR *CA_descriptor = NULL;
     BOOLEAN other_CA_system_found = FALSE; /* NOT USED */
     X_CA_DESCRIPTOR ca_descriptor;
     USHORT section_length = 0;
     USHORT descriptors_length = 0;
     UBYTE *conditional_access_section = NULL;
     HANDLE  cat_handle;
     USHORT indx = 0;

     /*reset the EMM pid count and list*/
     f_num_emm_pids =0;
     memset(f_emm_pid_list,0,sizeof(f_emm_pid_list));

     /*loop through each cas id supported by USB CAM and check if  CA descriptor matching the casid is available*/
    for (indx = 0; indx < Cam_Ca_System_Id_List.number_of_ca_system_id; indx++)
    {
        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParseCATForUSBCamCaSystem", " ca_id - 0x%X", Cam_Ca_System_Id_List.cam_ca_system_id[indx]));

        cat_handle = CA_sys->CAT_handle;

         /* first lock CA table */
        if ((conditional_access_section = CORE_LockSISubTable(cat_handle)) != NULL)
        {
            while (conditional_access_section)
            {
                 /*
                  * on successful exit from FindCaDescriptor(), descriptor points
                  * to the selected CA descriptor
                  */

                 ca_header = (CONDITIONAL_ACCESS_HEADER *)(void*)conditional_access_section;

                 section_length = TRIM_USHORT(ca_header->section_length, BITS_IN_SECTION_LENGTH);

                 descriptors_length = section_length - (((SIZEOF_CONDITIONAL_ACCESS_HEADER - SIZEOF_TABLE_ID)
                     - SIZEOF_SECTION_LENGTH) - SIZEOF_CRC_32);

                  if ((CA_descriptor = FindCaDescriptor(ca_header->descriptors, descriptors_length,
                                                        Cam_Ca_System_Id_List.cam_ca_system_id[indx], &other_CA_system_found)) != NULL)
                  {
                       ca_descriptor.ca_pid = TRIM_USHORT(CA_descriptor->CA_PID, BITS_IN_PID);
                       ca_descriptor.cat_private_data_len = (CA_descriptor->length -
                                                         SIZEOF_CA_SYSTEM_ID) - SIZEOF_CA_PID;
                       ca_descriptor.cat_private_data = CA_descriptor->private_data_byte;

                       CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParseCATForUSBCamCaSystem", " ca_descriptor.ca_pid 0x%X", ca_descriptor.ca_pid));

                       f_emm_pid_list[f_num_emm_pids] = ca_descriptor.ca_pid ;
                       f_num_emm_pids++;
                       break;
                   }
                  else
                  {
                     /* CA_system_id not specified in this section => repeat process for next section */
                      conditional_access_section = CORE_NextSISubTableSection(cat_handle);
                  }
            }

            /* release CA table */
            CORE_UnlockSISubTable(cat_handle);
        }
    }

}
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */
static void NewCATDescriptor(const CA_SYSTEM *CA_sys)
{
    CONDITIONAL_ACCESS_HEADER *ca_header;
    CA_DESCRIPTOR *CA_descriptor;
    BOOLEAN other_CA_system_found; /* NOT USED */
    X_CA_DESCRIPTOR ca_descriptor;
    USHORT section_length, descriptors_length;
    UBYTE *conditional_access_section;

    /* first lock CA table */
    if ((conditional_access_section = CORE_LockSISubTable(CA_sys->CAT_handle)) != NULL)
    {

        while (conditional_access_section)
        {
            /*
             * on successful exit from FindCaDescriptor(), descriptor points
             * to the selected CA descriptor
             */

            ca_header = (CONDITIONAL_ACCESS_HEADER *)(void*)conditional_access_section;

            section_length = TRIM_USHORT(ca_header->section_length, BITS_IN_SECTION_LENGTH);

            descriptors_length = section_length - (((SIZEOF_CONDITIONAL_ACCESS_HEADER - SIZEOF_TABLE_ID)
                - SIZEOF_SECTION_LENGTH) - SIZEOF_CRC_32);


            if ((CA_descriptor = FindCaDescriptor(ca_header->descriptors, descriptors_length,
                CA_sys->id, &other_CA_system_found)) != NULL)
            {
                ca_descriptor.ca_pid = TRIM_USHORT(CA_descriptor->CA_PID, BITS_IN_PID);
                ca_descriptor.cat_private_data_len = (CA_descriptor->length -
                                                     SIZEOF_CA_SYSTEM_ID) - SIZEOF_CA_PID;
                ca_descriptor.cat_private_data = CA_descriptor->private_data_byte;

                /* N3-T008 interface function call */
                X_NewCATDescriptor(
                    (NDS_ULONG)CA_sys->connection,
                     &ca_descriptor
                );

/* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
/* PURPOSE: To configure ECM and EMM PID when descrambler in SWTSP PLAY CHAIN */
#if defined(FEATURE_DAI_SDK_SWTSP) || defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
                /* Set CAT table CA descriptor EMM pid to core/shim */
                CORE_CaSwtspConfigureCAPid (CA_sys->connection,
                                            ca_descriptor.ca_pid,
                                            SWTSP_CA_PID_TYPE_EMM);
#endif
/* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

                break; /* return from CA_ProcessCATable() function */
            }
            else
            {
                /* CA_system_id not specified in this section => repeat process for next section */
                conditional_access_section = CORE_NextSISubTableSection(CA_sys->CAT_handle);
            }
        }

        /* release CA table */
        CORE_UnlockSISubTable(CA_sys->CAT_handle);
    }
}


/* THE FOLLOWING FUNCTIONS ARE SIMPLY STUBBED TO ALLOW N3 JUPITER VERIFIER TO BE LINKED */
/* THE FUNCTIONALITY THAT THEY ARE SUPPOSED TO OFFER HAS NOT BEEN IMPLEMENTED */
/* ALTERNATIVE MECHANISMS ARE IN PLACE TO ACQUIRE AND FORWARD FECM DATA BETWEEN CORE, */
/* VERIFER AND APPLICATION SOFTWARE */
NDS_STATUS X_CALoadFecm(NDS_ULONG x_connection, X_FECM_KEY fecm, API_PRIORITY api_apriority)
{
    x_connection = x_connection;
    fecm = fecm;
    api_apriority = api_apriority;
    return(OK);
}

NDS_STATUS X_CAFreeFecm(NDS_ULONG x_connection, X_FECM_KEY fecm)
{
    x_connection = x_connection;
    fecm = fecm;

    return(OK);
}

NDS_STATUS X_CAReadFecm(NDS_ULONG x_connection, X_FECM_KEY fecm, NDS_ULONG stream_number,
    NDS_ULONG stream_type, NDS_BYTE *fecm_buffer, NDS_USHORT *length)
{
    x_connection = x_connection;
    fecm = fecm;
    stream_number = stream_number;
    stream_type = stream_type;
    fecm_buffer = fecm_buffer;
    length = length;

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : isCurrentServiceScrambled
 *  Description   : Returns a bitfield that says if any video or audio
 *                  elementary streams are scrambled
 *
 *  Parameters    : ULONG *scrambledStreams [OUT]: It returns the scrambled status
 *                  of each of the components in the currently running service
 *                  The bitfields are defined by CA_STREAM_TYPE_***
 *                  definitions in ApiCaGen.h
 *  Changes       :
 *  Returns       : GCA_OK
 *                      GCA_NOT_AVAILABLE
 *
 *
 ******************************************************************************/
/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
int isCurrentServiceScrambled(ULONG *scrambledStreams, TAG connection)
{
    SERVICE *pservice;
    GCA_STATUS status = GCA_OK;
    UBYTE err;

    OSSemPend(ca_sem, 0, &err);


    /* CQ241572: If PMT is acquired, parse thro' the PMT to find the scrambled
                          status of the stream */
    if (scrambledStreams == NULL)
    {
        status = GCA_INVALID_PARAMETERS;
    }
    else if (services == NULL)
    {
        status = GCA_NOT_AVAILABLE;
    }
    else
    {
		/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
		*scrambledStreams = 0;
        for (pservice = services; pservice; pservice = pservice->next)
        {
            if ((pservice->x_operation == STREAM_OP_PLAY_LIVE) ||
                (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE) ||
                     (pservice->x_operation == STREAM_OP_PLAY_BACK))
            {
                if(connection == pservice->connection)
				{
					status = GetServiceScrambledStatusFromPMT(pservice, scrambledStreams);

				    /* For NULL Consumer, there will be no valid PMT handle so continue with the next
				     * valid xconnection
				     */
				    if(GCA_OK == status)
				    {
				    	break;
				    }
				}
            }
        }
    }

    OSSemPost(ca_sem);

    return status;
}

CA_STREAM_OPERATION GetXconnOperation(TAG connection)
{
    SERVICE *this_service = services;


    for (this_service = services; this_service != NULL; this_service = this_service->next)
    {
        if (this_service->connection == connection)
        {
            return (this_service->x_operation);
        }
    }
    /* shouldn't get here */
    return (CA_OP_PLAY_LIVE);
}


SERVICE_REF * GetXconnServiceReference(TAG connection)
{
    SERVICE *this_service = services;


    for (this_service = services; this_service != NULL; this_service = this_service->next)
    {
        if (this_service->connection == connection)
        {
            return &(this_service->dvb_reference);
        }
    }
    /* shouldn't get here */
    return (NULL);
}

/*******************************************************************************
 *
 *  Function Name : CheckNdsCaId
 *  Description   : Check if parameter is an NDS ca system ID.
 *
 *  Parameters    : USHORT ca_system_id: CAId to be checked.
 *  Changes       :
 *  Returns       : TRUE if the system ID is an NDS one, FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN CheckNdsCaId(USHORT ca_system_id)
{
    BOOLEAN status=FALSE;
    USHORT nds_cas_white_list[MAX_NDS_CAS_IDS_WHITE_LIST_SIZE] = {0};
    USHORT nds_cas_white_list_size = MAX_NDS_CAS_IDS_WHITE_LIST_SIZE;
    USHORT list_index = 0;

    if ( ((ca_system_id >= NDS_CA_SYSTEM_ID_LOW) && (ca_system_id <= NDS_CA_SYSTEM_ID_HIGH)) ||
            (ca_system_id == CA_system.id))  /* Comvient CAS ID is 0x1708, which is not within NDS range */
    {
        status=TRUE;
    }

    /* NDS CAS whitelist feature is to check the NDS CAS IDs for which decscrambling need to be allowed */
    if((status == TRUE)&&(CLIENT_IsNDSCasWhiteListEnabled() == TRUE))
    {
        /* Get the list of NDS CAS-IDs and compare with the given CAS-ID */
        if(CLIENT_GetNDSCasWhiteList(nds_cas_white_list,&nds_cas_white_list_size) == OK)
        {
            for(list_index=0;list_index < nds_cas_white_list_size;list_index++)
            {
                if(ca_system_id == nds_cas_white_list[list_index])
                {
                    /* Caller of this should not disables NDS CAM if it is whitelisted NDS CAS-ID*/
                    status=FALSE;
                    break;
                }
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : NotifyAPPForPMTUpdate
 *  Description   : Notifies APP on arrival on new PMT.
 *
 *  Parameters    : SERVICE_REF *service_ref. service triplet
 *                  void *x_connection xconnection
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void NotifyAPPForPMTUpdate(SERVICE_REF *service_ref, void *x_connection)
{
    PL_CA_NEW_PMT_UPDATE app_payload;

    app_payload.xconnection   = x_connection;

    app_payload.event_ref.service_id            = service_ref->service_id;
    app_payload.event_ref.transport_stream_id   = service_ref->xponder_id;
    app_payload.event_ref.original_network_id   = service_ref->network_id;
    app_payload.event_ref.event_id              = 0;

      /*Send the event to App to indicate arrival of new PMT. */
     CaOsEventSendToApp(EV_CA_NEW_PMT_UPDATE, &app_payload, sizeof(PL_CA_NEW_PMT_UPDATE));
}

#ifdef BISS_SUPPORT
/*******************************************************************************
 *
 *  Function Name : NotifyAPPBISSService
 *  Description   : Notifies APP about biss CA system found.
 *
 *  Parameters    : SERVICE_REF *service_ref. service triplet
 *  Changes       : void *x_connection xconnection
 *  Returns       :
 *
 ******************************************************************************/
void NotifyAPPBISSService(SERVICE_REF *service_ref, void *x_connection)
{
    PL_CA_NEW_BISS_PROGRAM app_payload;

    app_payload.xconnection   = x_connection;

    app_payload.event_ref.service_id            = service_ref->service_id;
    app_payload.event_ref.transport_stream_id   = service_ref->xponder_id;
    app_payload.event_ref.original_network_id   = service_ref->network_id;
    app_payload.event_ref.event_id              = 0;

      /*Send the APP the current tuned service is BISS Service */
     CaOsEventSendToApp(EV_CA_NEW_BISS_PROGRAM, &app_payload, sizeof(PL_CA_NEW_BISS_PROGRAM));
}


GCA_STATUS ApplyBISSSessionWord(UBYTE *session_word,DVB_EVENT_REF *event_ref,TAG connection)
{
    GCA_STATUS  status = NOT_OK;
    SERVICE *pservice;
    COMPONENT *pcomponent;
    NDS_STATUS nds_status;
    if(event_ref == NULL)
    {
        /*For ILLEGAL PARAMETER also we are sending status NOT_OK*/
        return(status);
    }

    /*As service is BISS service ,hence first stop decoding of all components and start the BISS Session */
    for (pservice = services; pservice; pservice = pservice->next)
    {
        if((biss_enabled)
         && (pservice->connection == connection)
         && (pservice->dvb_reference.service_id == event_ref->service_id)
         && (pservice->dvb_reference.xponder_id == event_ref->transport_stream_id)
         && (pservice->dvb_reference.network_id == event_ref->original_network_id))
        {
            for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
            {
                CORE_CaStopDecoding(pservice->connection, pcomponent->es_pid);
            }

            status = OK;
            SetBISSSessionStatus(TRUE);

            for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
            {

                nds_status = setBissSessionWord((NDS_ULONG)pservice->connection, pcomponent->es_pid, session_word);

                if (nds_status != NDS_OK)
                {
                    status = NOT_OK;
                }

                CORE_CaStartDecoding(pservice->connection, pcomponent->es_pid);
            }
        }
    }

    return(status);
}

void SetBISSSessionStatus(BOOLEAN session_status)
{
    if(session_status != Session_Enabled)
    {
        Session_Enabled = session_status;
    }
}

void GetBISSSessionStatus(BOOLEAN *session_status)
{
    *session_status = Session_Enabled;
}

/*******************************************************************************
 *
 *  Function Name : EnableBiss
 *  Description   : On SC insertion biss_enabled is set to true and on removal it is set to false and
 *                          stop the decoding
 *  Parameters    : BOOLEAN biss_enabling
 *  Returns       : NONE
 *
 ******************************************************************************/
void EnableBiss(BOOLEAN biss_enabling)
{
    TAG connection;
    SERVICE *pservice;
    COMPONENT *pcomponent;

    biss_enabled = biss_enabling;

    if(is_biss_service == TRUE) /*Current Service is BISS */
    {
        /* Get the Current Xconnection */
        connection = (void *)CORE_GetDefaultDecXconn();

        pservice = GetService(connection);

        if(pservice)
        {
             if(FALSE == biss_enabled)
             {
                 for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
                 {
                     CORE_CaStopDecoding(connection, pcomponent->es_pid);
                 }
             }
         }
     }
}
#endif /*BISS_SUPPORT*/

/*******************************************************************************
 *
 *  Function Name : X_SetCciData
 *  Description   : Receiving the CCI byte from verifier and calling Core API.
 *  Parameters    : NDS_ULONG x_connection
 *                  NDS_BYTE cci_byte
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
NDS_STATUS X_SetCciData(NDS_ULONG x_connection, NDS_BYTE cci_byte)
{
    CORE_SetCciData(x_connection, cci_byte);
    return OK;
}

#ifdef CI_SUPPORT
/*******************************************************************************
 *
 *  Function Name : StartCIService
 *  Description     : Depending on the aconnection, Get the service information and
                  do the appropriate Routing for the CI service.
 *  Parameters      : TAG connection
 *  Returns         : Nothing
 *
 ******************************************************************************/
void StartCIService(TAG connection)
{
    SERVICE* service;

    service = GetService(connection);

    ParsePMT(service);
}


/*******************************************************************************
 *
 *  Function Name : GetLiveXconnection
 *  Description     : Gets the Live xconn value
 *  Parameters      : TAG *connection
 *  Returns         : OK - Success
 *                NOT_OK - Error
 *
 ******************************************************************************/
NDS_STATUS GetLiveXconnection(TAG *connection)
{
    SERVICE *pservice = services;
    NDS_STATUS status = NOT_OK;

    for (pservice = services; pservice != NULL; pservice = pservice->next)
    {
        if (pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
        {
            status = OK;
            *connection = pservice->connection;
            break;
        }
    }

    return status;
}
#endif /* #ifdef CI_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : ParsePMTOnSmartCardInsertion
 *  Description   : Parses the PMT if you removed the sc and inserted it again
 *
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       :none
 *
 ******************************************************************************/
void ParsePMTOnSmartCardInsertion(void)
{
    SERVICE *pservice;

    for (pservice = services; pservice; pservice = pservice->next)
    {
        ParsePMT(pservice);
    }

}

/*******************************************************************************
 *
 *  Function Name : SetServiceBitmapRecords()
 *  Description   : Called after getting PPV config parameters from verifier
 *                  stores number of service bitmap blocks and there record
 *                  length
 *  Parameters    : USHORT number_of_service_bitmap_blocks,
 *                  USHORT service_bitmap_block_record_length
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetServiceBitmapRecords(USHORT number_of_service_bitmap_blocks,
                                 USHORT service_bitmap_block_record_length)
{
#ifdef MONITOR_SUBSCRIPTION_STATUS
    ULONG temp_var = (ULONG)SM_TDT_RECEIVED|(ULONG)SM_PPV_CONFIG_RECEIVED;
#endif/*MONITOR_SUBSCRIPTION_STATUS */

    service_bitmap_info.number_of_service_bitmap_blocks = number_of_service_bitmap_blocks;
    service_bitmap_info.service_bitmap_block_record_length = service_bitmap_block_record_length;

#ifdef MONITOR_SUBSCRIPTION_STATUS
    f_subscription_mon_status|=(ULONG)SM_PPV_CONFIG_RECEIVED;

    if((f_subscription_mon_status&temp_var) == temp_var)
    {
        ReadSlotandSetAlarm();
    }
#endif/*MONITOR_SUBSCRIPTION_STATUS */
}

/*******************************************************************************
 *
 *  Function Name :GetServiceBitmapRecords()
 *  Description   :Called by the Application to get the service bit map info
 *  Parameters    :USHORT number_of_service_bitmap_blocks
 *                 USHORT service_bitmap_block_record_length
 *  Changes       :
 *  Returns       : returns status OK
 *
 ******************************************************************************/
GCA_STATUS GetServiceBitmapRecords(USHORT *number_of_service_bitmap_blocks,
                                   USHORT *service_bitmap_block_record_length)
{
    GCA_STATUS ret_status = GCA_OK;

    *number_of_service_bitmap_blocks = service_bitmap_info.number_of_service_bitmap_blocks;
    *service_bitmap_block_record_length = service_bitmap_info.service_bitmap_block_record_length;

    return ret_status;
}

#ifdef MONITOR_SUBSCRIPTION_STATUS
/*******************************************************************************
 *
 *  Function Name : GetSubscriptionStatus()
 *  Description   : Gets the subscription status of the box and return, also
 *                  used for a timer recovery mechanism.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK if BOX has valid subscription else return NOT_OK
 *
 ******************************************************************************/
static GCA_STATUS GetSubscriptionStatus(void)
{
    GCA_STATUS ret_status = GCA_OK;

    if(CA_INVALID_SUBSCRIPTION == subscription_status )
    {
        ret_status = NOT_OK;
    }

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "GetSubscriptionStatus()",
              "ret_status = %s ",ret_status==OK?"OK":"NOT_OK"));

    return ret_status;
}
#endif/*MONITOR_SUBSCRIPTION_STATUS */

/*******************************************************************************
 *
 *  Function Name : UpdateSubscriptionStatus
 *  Description   : Iterates through and reads all the available subscription
 *                  Slots to find a valid subscription, else sets the subscription
 *                  to NO / Invalid subscription.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
void UpdateSubscriptionStatus()
{

    UBYTE uni_buffer[256];
    USHORT iterator;
    BOOLEAN subscription_found = FALSE;
    SUBSCRIPTION_STATUS subscription_status_from_card = CA_INVALID_SUBSCRIPTION;
    GCA_STATUS subscrtiption_read_status;

/*
    Lets set the subscription to invalid first, then we will read the card
    and set the correct values
*/

    subscription_status  = CA_INVALID_SUBSCRIPTION;

/*
    Now iterate through all the available card slots and then find if subscription is valid or
    Not
*/
    for(iterator=0;((iterator < service_bitmap_info.number_of_service_bitmap_blocks)&& (FALSE == subscription_found )); iterator++)
    {
        subscrtiption_read_status = GetSubscriptionStatusFromSlot(iterator,
                                                                  (void *)uni_buffer,
                                                                  &subscription_status_from_card, INVALID_CA_SERVICE_ID);
        if(subscrtiption_read_status == GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "UpdateSubscriptionStatus()",
                      "subscription_status_from_card = %d slot_id = %d ",subscription_status_from_card,iterator));

            if(CA_VALID_SUBSCRIPTION == subscription_status_from_card)
            {
                subscription_found = TRUE;
                subscription_status  = CA_VALID_SUBSCRIPTION;
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "UpdateSubscriptionStatus()",
                      "Error we couldn't read the card properly"));
        }
    }

}

/* CQ978520 */
/***************************************************************************************************
*
*  Function Name : GetServiceSubscriptionStatus
*
****************************************************************************************************/
/*!
*  \brief            This function is used to get the subscription status for a given ca service id.
*
*  \param[in]        service_id       service id for which the subscrition needs to be
*  \param[in\out]    subscription_status   out parameter indicating the subscription
*                    status of the service.
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_UNSPECIFIED
****************************************************************************************************/
GCA_STATUS GetServiceSubscriptionStatus(ULONG ca_service_id,SUBSCRIPTION_STATUS* service_subscription_status)
{

    USHORT slot_id = SERVICE_BITMAP_INVALID_SLOT_ID;
    GCA_STATUS status =  GCA_NOT_AVAILABLE;
    UBYTE uni_buffer[256];
    USHORT max_slots = 0;

    max_slots = service_bitmap_info.number_of_service_bitmap_blocks;

    *service_subscription_status  = CA_INVALID_SUBSCRIPTION;
    /*
     * the bitmap length is 32 bytes,so 1 slot can accomdate subscription information for 256 (0-255)ca service.
     * max slot vale is retrived from verifer but in case verifier is unable to
     * get max slots we are using the fall back mechanish
     * Fall back mechanism: divide ca_service_id by 256 to get slot id corresponds to it.*/

    if (max_slots == 0)
    {
        slot_id = ca_service_id / (ULONG)MAX_SERVICE_PER_SLOT;
    }
    else
    {
        slot_id = GetServiceSubscriptionSlotId(ca_service_id, max_slots); /* CQ01503267 */
    }

    if(slot_id != SERVICE_BITMAP_INVALID_SLOT_ID)
    {
        status = GetSubscriptionStatusFromSlot(slot_id, uni_buffer,
                                  service_subscription_status, ca_service_id);
    }

    return status;
}


/* CQ01503267 */
/***************************************************************************************************
*
*  Function Name : GetServiceSubscriptionSlotId
*
****************************************************************************************************/
/*!
*  \brief            This function is used to get the slot number of subscription status for a given ca service id.
*
*  \param[in]        service_id       service id for which the subscrition needs to be
*                    max_slots        maximum number of slots aviliable
*  \return           slot_id             out parameter indicating the subscription
***************************************************************************************************/
static USHORT GetServiceSubscriptionSlotId(ULONG ca_service_id, USHORT max_slots)
{
    UBYTE *base_id_desc = NULL;
    USHORT slot_id = 0;
    UBYTE service_bitmap_slot_data[256];
    ULONG base_service_id = 0;
    GCA_STATUS status =  GCA_NOT_AVAILABLE;

    do
    {
        if((status = CaApi_ReadCardSlot((int)slot_id, SLOT_SERVICE_BITMAP_BLOCK,
                          (unsigned char *)service_bitmap_slot_data)) == GCA_OK)
        {
            base_id_desc = (UBYTE *)service_bitmap_slot_data;

            base_service_id = ((base_id_desc[2] << 24)|(base_id_desc[3] << 16)
                         |(base_id_desc[4] << 8)|(base_id_desc[5]));

            /*checking if ca_service_id is within the range of (base_service_id ,base_service_id+256 )*/

            if((ca_service_id >= base_service_id)&&
                     (ca_service_id < (base_service_id + MAX_SERVICE_PER_SLOT)))
            {
                break;
            }

        }
        slot_id++;
    }
    while (slot_id < max_slots );

    return slot_id;
}


/*******************************************************************************
 *
 *  Function Name : IsAlreadyProcessedPID
 *  Description   : Checks whether the component is already processed or not. For eg in case of
 *                        teletext magazine with teletext subtitles we will treat it as 2 components.
 *                        For ParsePMT it is not required to process it twice.
 *
 *  Parameters    : SERVICE *pservice,
 *                        USHORT component_index, component_index = 1 means first component
 *                        COMPONENT *component
 *  Changes       :
 *  Returns       : True if already processed else False
 *
 ******************************************************************************/
static BOOLEAN IsAlreadyProcessedPID(SERVICE *pservice, USHORT component_index, COMPONENT *component)
{
    USHORT pid_count = 0;
    COMPONENT *pcomponent;
    BOOLEAN already_processed_pid = FALSE;

    if(component_index > 1)
    {
        pid_count = component_index - 1;
        pcomponent = pservice->components;
        while(pid_count > 0 &&  pcomponent)
        {
                if(pcomponent->es_pid == component->es_pid)
                {
                    already_processed_pid = TRUE;
                    component->stream_status =  pcomponent->stream_status;
                    component->stream_type = pcomponent->stream_type;
                    break;
                }
                pid_count--;
                if(pid_count > 0)
                {
                    pcomponent = pcomponent->next;
                }
            }

    }
    return already_processed_pid;
}
/*******************************************************************************
 *
 *  Function Name : IsViewingPermitted
 *  Description   : Checks whether a free channel is available for viewing or
 *                  not checks the various flags and methods like clear mode
 *                  viewing if component is
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
static BOOLEAN IsViewingPermitted(SERVICE * pservice, COMPONENT *pcomponent)
{
    BOOLEAN ret_value = FALSE;

    if(
           ((pcomponent->parent_service->x_operation == STREAM_OP_RECORD)
           /* Check if it is a third party encrypted service */
           /* In that case it is up to the CAM to take the control of the stream and MMI */
#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
          || ((IsCamCaPresent() == TRUE) && (pcomponent->parent_service->x_operation == STREAM_OP_LIVE_USB_CAM))
#endif /* CI_SUPPORT && ENABLE_USBCAM_SUPPORT */

#if defined (CI_SUPPORT) && !defined (ENABLE_USBCAM_SUPPORT)
#ifndef BLOCK_CI_SERVICES_IF_CLEARMODE_BIT_NOT_SET
           || (IsCamCaPresent() == TRUE)
#endif
#endif /*CI_SUPPORT*/
#ifdef ALLOW_CLEAR_DSMCC
          || (pcomponent->stream_type == CA_STREAM_TYPE_DSMCC_MASK)
#endif
#ifdef ALLOW_CLEAR_TELETEXT
          || (pcomponent->stream_type == CA_STREAM_TYPE_TELETXT_MASK)
#endif /* If Teletext is FTA, allow to display */
          /* CQ958176 - Check if FTA is required to be viewed. */
          || (TRUE == CaGetControlClearModePermission())
    )
#ifdef MONITOR_SUBSCRIPTION_STATUS
    && (OK == GetSubscriptionStatus())
#endif /* MONITOR_SUBSCRIPTION_STATUS */
    )
    {
        ret_value = TRUE;
    }
    else if(TRUE == IsWhitelistedService(pservice))
    {
        ret_value = TRUE;
    }

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "IsViewingPermitted()",
              "Exiting ret_val = %s ",ret_value==TRUE?"TRUE":"FALSE"));

    return ret_value;
}

#if (defined (ALLOW_CLEAR_DSMCC) || defined (ALLOW_CLEAR_TELETEXT))


/*******************************************************************************
 *
 *  Function Name   : GetNumOfComponents
 *  Description        : Returns No: of components in the given service
 *  Parameters        : SERVICE * pservice
 *  Changes            :
 *  Returns             : No: of components in the given service
 *
 ******************************************************************************/
static USHORT GetNumOfComponents(SERVICE *pservice)
{
    COMPONENT *pcomponent;
    USHORT num_components = 0;

    for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
    {
        num_components++;
    }
    return(num_components);
}

#endif

/*******************************************************************************
 *
 *  Function Name   : IsClearModeOSDRequired
 *  Description        : Checks whether OSD 8 should get displayed or not
 *                             OSD 8 should get displayed on enhanced intearctive service(FTA)
 *                             irrespective of ALLOW_CLEAR_DSMCC .
 *                             Same for ALLOW_CLEAR_TELETEXT also
 *  Parameters        : pcomponent
 *  Changes            :
 *  Returns             : TRUE if required else FALSE
 *
 ******************************************************************************/
static BOOLEAN IsClearModeOSDRequiredForEnhancedServices(COMPONENT *pcomponent)
{

    BOOLEAN ret_value = FALSE;

#ifdef ALLOW_CLEAR_DSMCC
          if ((pcomponent->stream_type == CA_STREAM_TYPE_DSMCC_MASK) &&
            (GetNumOfComponents(pcomponent->parent_service) > 1) &&
            (FALSE == CaGetControlClearModePermission()))
            /* CQ958176 - Check if FTA is required to be viewed. */
                ret_value = TRUE;
#endif
#ifdef ALLOW_CLEAR_TELETEXT
          if((pcomponent->stream_type == CA_STREAM_TYPE_TELETXT_MASK) &&
            (GetNumOfComponents(pcomponent->parent_service) > 1) &&
            (FALSE == CaGetControlClearModePermission()))
            /* CQ958176 - Check if FTA is required to be viewed. */
                ret_value = TRUE;
#endif/* If Teletext is FTA, allow to display */

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "IsClearModeOSDRequired()",
              "Exiting ret_val = %s ",ret_value==TRUE?"TRUE":"FALSE"));

    return ret_value;
}

/*******************************************************************************
 *
 *  Function Name : HandleTDTAvailablity
 *  Description   : Set the sub_mon_status to received and also check if PPV
 *                  config has been received or not. If received starts reading
 *                  card slots for getting subscription status and also starts
 *                  alarm for next read
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
void HandleTDTAvailablity(void)
{
    /*First make a note that time is available now*/
    ULONG temp_var = (ULONG)SM_TDT_RECEIVED;

    f_subscription_mon_status|=temp_var;

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "HandleTDTAvailablity()",
              "Entering sub_mon_status = %d ",f_subscription_mon_status));
    temp_var = (ULONG)SM_TDT_RECEIVED|(ULONG)SM_PPV_CONFIG_RECEIVED;

    if((f_subscription_mon_status&temp_var) == temp_var)
    {
        /*We have time as well slot information now we can go ahead and check
          all the available subscriptions*/
        if(NULL != f_alarm_cb_handle)
        {
            /*
              If alarm is already set means we are getting TDT update from
              Core we need to cancel the alarm so that its created again
            */

            CORE_CancelAlarm(f_alarm_cb_handle);

            f_alarm_cb_handle = NULL;
        }

        ReadSlotandSetAlarm();
    }
}

/*******************************************************************************
 *
 *  Function Name : ReadSlotandSetAlarm
 *  Description   :
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
static void ReadSlotandSetAlarm(void)
{
    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "ReadSlotandSetAlarm",
              "Entering"));

    UpdateSubscriptionStatus();

    /*
    We might have set alarm for next day specified time earlier
    But there might be a CW status change or unavailability of card
    Hence we would have set alarm but card needs read now.
    */

    if(f_alarm_cb_handle == NULL)
    {
       CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "ReadSlotandSetAlarm",
              "Setting alarm"));

       f_alarm_cb_handle = SetSubscrtiptionMonAlarm();
    }
    else
    {
   	#ifdef ENABLE_LP64_SUPPORT
	 CASM_DBG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "ReadSlotandSetAlarm",
                  "Alarm already set with tag 0x%x ",(uintptr_t)f_alarm_cb_handle));
	#else
        CASM_DBG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "ReadSlotandSetAlarm",
                  "Alarm already set with tag 0x%x ",(int)f_alarm_cb_handle));
	#endif
    }
}

#ifdef CI_BCM7325_SUPPORT
/*******************************************************************************
 *
 *  Function Name : SubmonCamUnrouting
 *  Description   : Subscription monitoring timer had expired while in CAM service.
 *                  While in CAM service, there is no point in updating the service
 *                  bit map records as the verifier would not have received the EMM.
 *                  CAM Unroutes when going to home service. So delegate work to
 *                  ReadSlotandSetAlarm()
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
void SubmonCamUnrouting(void)
{
    ULONG temp_var = (ULONG)SM_CAM_UNROUTED;

    f_subscription_mon_status|=temp_var;

    CASM_DBG((CORE_SEVERITY_NONE,
               INS_FILE_LINE,
               "SubmonCamUnrouting()",
               "Calling  ReadSlotandSetAlarm() sub_mon_status = %d ",f_subscription_mon_status));

    ReadSlotandSetAlarm();
}
#endif

/*******************************************************************************
 *
 *  Function Name : Submon_HandleTimerExpired
 *  Description   : timer expire handler. handles event
 *                  CA_EV_SUB_MONITOR_TIMER_EXPIRED, delegates work to
 *                  ReadSlotandSetAlarm()
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/

void SubmonHandleTimerExpired(void)
{
    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "Submon_HandleTimerExpired",
              "Entering"));

#ifdef CI_BCM7325_SUPPORT
    if (IsSlotRouted(0))
    {
        SetSlotStateForSubscription(TRUE);
    }
    else
#endif
    {
        ReadSlotandSetAlarm();
    }

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "Submon_HandleTimerExpired",
              "Exiting"));
}

/*******************************************************************************
 *
 *  Function Name : SubMonAlarmCBFunc
 *  Description   : RTC or Timer callback function, called by RTC context
 *                  We post the event to casm and just return. Make global
 *                  alarm callback handle to NULL to check for any error
 *                  condition during next channel zap
 *
 *  Parameters    : VOID * vptr - we don't use this just used to maintain
 *                  the prototype with other ctimer callback function
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
void SubMonAlarmCBFunc(void *vPtr)
{
    vPtr = vPtr; /*Just to keep the compilers and pc lint mouth shut*/

    /*We got the alarm cb now reset the timer*/

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "SubMonAlarmCBFunc()",
              "Entering"));

    f_alarm_cb_handle = NULL;

    (void)OSQEasyPost(NULL, 0, CASM_EV_QUEUE, OSGetTaskID(),
                      CASM_TASK, CA_EV_SUB_MONITOR_TIMER_EXPIRED);

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "SubMonAlarmCBFunc()",
              "Exiting"));

}

#ifdef MONITOR_SUBSCRIPTION_STATUS
/*******************************************************************************
 *
 *  Function Name : Submon_handleControlWordChanged
 *  Description   : Sends self event to casm to check the subscription status
 *                  if its invalid. Whenever there is a CW generated and there
 *                  was no valid subscription status we read the card again.
 *                  This will trigger the card reading event by casm.
 *
 *  Parameters    : VOID
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
static void SubmonHandleControlWordChanged(void)
{
   ULONG temp_var = (ULONG)SM_CW_CHECK_CHANGED;

   if(!(f_subscription_mon_status&temp_var))
   {
        f_subscription_mon_status|=temp_var;

        (void)OSQEasyPost(NULL, 0, CASM_EV_QUEUE, OSGetTaskID(),
                      CASM_TASK, CA_EV_SUB_MONITOR_CONTROL_WORD_CHANGED);
   }
}
#endif

/*******************************************************************************
 *
 *  Function Name : Submon_HandleCWChanged
 *  Description   : CASM task handler for reading card slots when there is a
 *                  control word change after having a invalid subscription
 *                  Lets try our luck now.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : Nothing void function
 *
 ******************************************************************************/
void SubmonHandleCWChanged(void)
{
    ULONG temp_var = (ULONG)SM_CW_CHECK_CHANGED;

    temp_var = ~temp_var;

    f_subscription_mon_status&=temp_var;

    ReadSlotandSetAlarm();

}

/*******************************************************************************
 *
 *  Function Name : SetSubscrtiptionMonAlarm()
 *  Description   : Sets alarm for subscription monitoring. If we want to check
 *                  for alarm with current day we find the difference between
 *                  alarm time and current time else we find the difference
 *                  between next day alarm time and current time.
 *
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : TAG
 *
 ******************************************************************************/
static TAG SetSubscrtiptionMonAlarm(void)
{
    struct tm ansi_time;
    ULONG alarm_time;
    ULONG time_hour = 0;
    ULONG time_mins = 0;
    TAG ret_tag = NULL;

    if(OK == CORE_GetCurrentTime(&ansi_time))
    {
        if(ansi_time.tm_hour < SUB_MON_ALARM_TIME_IN_HOURS )
        {
            alarm_time =(ULONG)((SUB_MON_ALARM_TIME_IN_HOURS  - ansi_time.tm_hour) * (CASM_MINUTES_IN_HOUR*CASM_SECONDS_IN_MINUTE));
            if(0 != ansi_time.tm_min)
            {
                time_mins = (ULONG)((CASM_MINUTES_IN_HOUR - ansi_time.tm_min)* CASM_SECONDS_IN_MINUTE);
                alarm_time-=(CASM_MINUTES_IN_HOUR*CASM_SECONDS_IN_MINUTE);
                alarm_time+= time_mins;
            }
        }
        else
        {
            time_hour = (ULONG)(((CASM_HOURS_IN_DAY - ansi_time.tm_hour) /*Hours left in this day*/ + SUB_MON_ALARM_TIME_IN_HOURS ) * (CASM_MINUTES_IN_HOUR*CASM_SECONDS_IN_MINUTE));

            if(0 != ansi_time.tm_min)
            {
                time_mins = (ULONG)((CASM_MINUTES_IN_HOUR - ansi_time.tm_min)* CASM_SECONDS_IN_MINUTE);
                time_hour-= (ULONG)((CASM_MINUTES_IN_HOUR*CASM_SECONDS_IN_MINUTE));
            }
            else
            {
                time_mins = 0;
            }

            alarm_time = time_mins + time_hour;
        }

        /*Convert Alarm time to ticks, this is what timer understands*/
        alarm_time *= TIMER_TICKS_PER_SEC;
        /*Set the alarm now*/
        ret_tag = CORE_SetAlarm(alarm_time,SubMonAlarmCBFunc);
    }

    return ret_tag;
}

#ifdef CI_BCM7325_SUPPORT
/******************************************************************************
 *
 *  Function Name : GetSlotStateForSubscription
 *  Description   : This function parses the PMT for live service and posts and event
 *                   for unknown cas ids.
 *
 *
 *  Parameters    :None
 *
 *  Changes       :
 *  Returns       :BOOLEAN - The slot state. Returns TRUE if the slot has to be
 *                            checked for subscription. Returns FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN GetSlotStateForSubscription(void)
{
    return f_check_slot_for_subscription;
}

/******************************************************************************
 *
 *  Function Name : SetSlotStateForSubscription
 *  Description   : This function sets the slot state for checking subscription
 *                  monitoring.
 *
 *  Parameters    :IN: BOOLEAN state - Sets TRUE if the slot has to be checked for
                                subscription status. This is set while in CAM service
                                Set FALSE otherwise.
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void SetSlotStateForSubscription(BOOLEAN state)
{
    f_check_slot_for_subscription = state;
}
#endif /*CI_BCM7325_SUPPORT*/

/******************************************************************************
 *
 *  Function Name : CA_NotifySGWInfoUpdate
 *  Description   : This function informs CASM about SGW address update in CORE
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CA_NotifySGWInfoUpdate(void)
{
#ifdef OCT_USED
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_NotifySGWInfoUpdate","Setting SGW info to CASM"));

    /* Post an evet CASM. CASM will read SGW from CORE and updates to Verifier */
    SendCasmEvent(CA_EV_SET_SGW_ADDRESS, NULL, 0);
#endif /* OCT_USED */
}

#ifdef OCT_USED
/******************************************************************************
 *
 *  Function Name : SetSGWAddrssToVerifier
 *  Description   : This function gets SGW URL and sets the same to verifier.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetSGWAddrssToVerifier(void)
{
 /* Project needs to write a stubs in target stubs.c untill verifier changes are
    available in CaApi_SetRemoteHostParameters() for updating the SGW address. */

    NDS_STATUS nds_status = NOT_OK;
    BOOLEAN info_available = FALSE;
    ULONG bytes_added = 0;
    UBYTE sga_addr[MAX_SERVER_PATH_LENGTH] = {0};
    UBYTE sgw_url_desc[MAX_URI_DESCRIPTOR_LENGTH] = {0};

    /* Get SGW URL from CORE */
    CORE_GetSecureGatewayAddr(&info_available, sga_addr);
    if(TRUE != info_available)
    {
        CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetSGWAddrssToVerifier","SGW info is not available"));
    }
    else
    {
        /* Frame URI_DESCRIPTOR */
        CreateGenericUriDesc(sgw_url_desc, sga_addr, &bytes_added);

        /* Give URI_DESCRIPTOR to verifier */
        nds_status = CaApi_SetRemoteHostParameters(sgw_url_desc, bytes_added);
        if(OK != nds_status)
        {
            CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetSGWAddrssToVerifier","CaApi_SetRemoteHostParameters failed with status: %d",nds_status));
        }
    }
}
#endif

void SetTempClearmodeViewingPermission(UBYTE value)
{
    temp_clear_mode_viewing_allowed = value;
}

GCA_STATUS GetSubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subs_status)
{
    GCA_STATUS status =  GCA_NOT_AVAILABLE;

    if(NULL != subs_status)
    {
        *subs_status = subscription_status;
        status = GCA_OK;
    }

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "GetSubscriptionMonitoringStatus()",
              "ret_status = %u [%s]", status, (subscription_status==CA_VALID_SUBSCRIPTION) ? "CA_VALID_SUBSCRIPTION" : "CA_INVALID_SUBSCRIPTION"));

    return status;
}

static BOOLEAN IsWhitelistedService(SERVICE *pservice)
{
    BOOLEAN is_whitelisted_fta = FALSE;

#ifdef WHITELISTED_FTA_SERVICE_VIEWING
    UBYTE   index;

    if(NULL != pservice)
    {
        for(index=0; index < NUM_WHITELIST_FTA_SERVICES; ++index)
        {
            /* service_id is 0 means, list has ended.
                The service list set by user is less than the array max.
             */
            if(0 == whitelisted_FTA_services[index].service_id)
            {
                break;
            }

            if((pservice->dvb_reference.service_id == whitelisted_FTA_services[index].service_id) &&
                (pservice->dvb_reference.xponder_id == whitelisted_FTA_services[index].transport_stream_id) &&
                (pservice->dvb_reference.network_id == whitelisted_FTA_services[index].original_network_id))
            {
                is_whitelisted_fta = TRUE;
                break;
            }
        }

        CASM_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "IsWhitelistedService()",
                    "return : %s, service_id : %u, xponder_id : %u, network_id : %u",
                    (is_whitelisted_fta==TRUE)?"TRUE":"FALSE",
                    pservice->dvb_reference.service_id,
                    pservice->dvb_reference.xponder_id,
                    pservice->dvb_reference.network_id ));

    }
#endif /* WHITELISTED_FTA_SERVICE_VIEWING */

    return is_whitelisted_fta;
}

