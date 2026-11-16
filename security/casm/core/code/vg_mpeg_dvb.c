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
*  File Name           :  vg_mpeg_dvb.c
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
#include "ca_core.h"
#include "netutils.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vg_common.h"
#include "vgc_drm.h"
#include "sac_support.h"
#include "vg_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#include "pmtclass.h"
#include "casm_ev.h"
#include "can3app.h"
#include "gca_int.h"
#include "caoshndl.h"

#include "mpeg_dvb.h"
#include "sub_mon.h"
#include "casmott.h"

#include "vg_cadrm_api.h"
#include "vg_session.h"
#include "vg_constructor.h"
#include "vg_request.h"
#include "vg_freelist.h"
#include "vg_mpeg_dvb.h"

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
#define SET_FLAG(flags, bit)                 (flags |= 1 << bit)
#define RESET_FLAG(flags, bit)               (flags &= ~(1 << bit))
#define FLAG_SET(flags, bit)                 (flags & 1 << bit)
#define FREE_DESCRAMBLER(p_descrambler)      (p_descrambler->es_pid = 0; p_descrambler->stream_status = NOT_AVAILABLE)
#define DESCRAMBLER_FREE(p_descrambler)      (p_descrambler->es_pid == 0)
#define DESCRAMBLER_ALLOCATED(p_descrambler) (p_descrambler->es_pid)
#define SERVICE_CMP(SERVICE_A, SERVICE_B)    (ServiceCmp((const X_SERVICE_REF *)SERVICE_A, (const X_SERVICE_REF *)SERVICE_B))
#define NEW(type)                            (type *)NewObject(sizeof(type))
#define DELETE(pobject)                      (DeleteObject(pobject))
#define CHECK_BIT(value, mask)               (((unsigned int)value & (unsigned int)mask) == 0 ? FALSE : TRUE)

#define MAX_STREAM_DESC_LEN (6)
#define CA_DESCRIPTOR_LENGTH    (50)
#define STREAM_ACTION_NONE (0)
#define MAX_PMT_REQ_DESCP_LEN   (1024)
#define MAX_PMT_STREAM_REQ_DESCP_LEN (1024)
#define MAX_CAT_REQUEST_DESCP_LEN        (1024)
#define MAX_NDS_CAS_IDS_WHITE_LIST_SIZE     (20)

#define SUB_TABLE_VERSION_CHANGED(__HANDLE__)   ((((int)(__HANDLE__))& SUB_TABLE_NEW_VERSION)==SUB_TABLE_NEW_VERSION)

#ifdef OCT_USED
extern void CreateSGWUrlDesc(UBYTE *sgw_url_desc, UBYTE *server_path, ULONG *bytes_added);
extern void CreateGenericUriDesc(UBYTE *uri_desc, UBYTE *server_path, ULONG *bytes_added);
extern void CORE_GetSecureGatewayAddr(BOOLEAN *info_available, UBYTE *SGWAddr);
#endif /*OCT_USED*/

#ifdef CIVOL_WATER_MARKING_DYNAMIC_USED
extern ULONG WaterMark_API_CivolDynamicUpdate(UBYTE wm_index);
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */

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


static TAG f_alarm_cb_handle = NULL;

#ifdef CI_BCM7325_SUPPORT
static BOOLEAN f_check_slot_for_subscription = FALSE;
#endif

static BOOLEAN f_app_clear_mode_viewing_by_control = FALSE;
static ULONG f_subscription_mon_status = (ULONG)SM_INVALID_STATE;

#ifdef MONITOR_SUBSCRIPTION_STATUS
static void SubmonHandleControlWordChanged(void);
static GCA_STATUS GetSubscriptionStatus(void);
#endif

#if (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_PVR_WITH_DRM)
static int EnableServiceDrmContent(
                                            TAG connection,
                                            TAG shared_xconnection,
                                            CA_STREAM_OPERATION x_operation,
                                            const SERVICE_REF *service_ref,
                                            USHORT elementary_pids[]);

#endif

#ifdef ENABLE_MW_PARENTAL_HANDLING
static void VGSS_PostMinParentalRating(ULONG xconnection);
#endif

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
    struct service *parent_service;
    STREAM_STATUS stream_status;
    ULONG stream_type;
    USHORT passage_pid;
    USHORT es_pid;
    UBYTE  stream_action;
} COMPONENT;

typedef struct service
{
    struct service *next;
    TAG connection;
    TAG shared_xconnection;
    SERVICE_REF dvb_reference;
    HANDLE pmt_handle;
    CA_STREAM_OPERATION x_operation;
    COMPONENT *components;
    UBYTE num_ca_condition_identifiers;
    ULONG ca_condition_flag; /*says service is PSUEDO_CLEAR or CLEAR..if not set then service is SCRAMBLED...*/
} SERVICE;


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

static SERVICE *services = NULL; /* head of services linked list */
static SERVICE_BITMAP_INFO service_bitmap_info = {0};
static SUBSCRIPTION_STATUS subscription_status  = CA_VALID_SUBSCRIPTION;
static DVB_EVENT_REF        whitelisted_FTA_services[NUM_WHITELIST_FTA_SERVICES] = {0};

/*-----------------------------------------------
* SECTION:: GLOBAL VARIABLES
*-----------------------------------------------*/
UBYTE clear_mode_viewing_allowed = CLEAR_MODE_VIEWING_ALLOWED;

/*This variable will be set temporarily to ignore clearbit value for FTA content to view */
UBYTE temp_clear_mode_viewing_allowed = CLEAR_MODE_VIEWING_NOT_ALLOWED;
CA_SYSTEM CA_system              = {NULL, 0, NULL};
OS_EVENT  *ca_sem;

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

#define MAX_COUNT_UNKNOWN_CASYSID 16
static USHORT f_unknown_CA_SystemIDs[MAX_COUNT_UNKNOWN_CASYSID];  /*array to stor non NDS CASysIDs*/

/*-----------------------------------------------
* SECTION::FUNCTIONS
*-----------------------------------------------*/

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

void SubMonAlarmCBFunc(void *vPtr);
static TAG SetSubscrtiptionMonAlarm(void);
extern void ProcessClearModeOsd(TAG connection, UBYTE osd_number);
extern GCA_STATUS GetSubscriptionStatusFromSlot(USHORT slot_id, void *service_bitmap_slot_data,
                                                SUBSCRIPTION_STATUS* subscrtiption_status, ULONG ca_service_id);
NDS_STATUS GetLiveXconnection(TAG *connection);

static void ProcessCaDescriptorsRouteCAMUpdate(const UBYTE *p_descriptor,USHORT descriptors_length,SERVICE *pservice,USHORT *count_unknown_CAsysID);

#ifdef CI_SUPPORT
extern BOOLEAN CheckCamInserted(USHORT ci_slot);
extern BOOLEAN IsSlotRouted(USHORT slot_id);
extern BOOLEAN CheckCamCaId(USHORT ca_system_id);
void StartCIService(TAG connection);
void processCamRouting(BOOLEAN is_nds_casid_available, BOOLEAN is_cam_casid_available, SERVICE * pservice);

#endif /* CI_SUPPORT */

/*-----------------------------------------------
* SECTION:: STATIC FUNCTIONS
*-----------------------------------------------*/
static void ReadSlotandSetAlarm(void);
static void NewCATDescriptor(HANDLE handle, ULONG xconnection);
static void ProcessPMTSubTable(HANDLE pmt_context);
static void DisableService(TAG connection);
static void ParsePMT(SERVICE *pservice);
static SERVICE *GetService(TAG connection);
static BOOLEAN IsViewingPermitted(ULONG xconnection, SERVICE *pservice,STREAM_INFO *stream);
static BOOLEAN IsWhitelistedService(SERVICE *pservice);
static BOOLEAN IsClearModeOSDRequiredForEnhancedServices(SERVICE *pservice,STREAM_INFO *stream);
static BOOLEAN IsAlreadyProcessedPID(SERVICE *pservice, USHORT component_index, COMPONENT *component);
static void ProcessClearModePermission(PMT_RESPONSE *pmt_resp,SERVICE *pservice);
BOOLEAN CheckNdsCaId(USHORT ca_system_id);
static void NotifyAPPForPMTUpdate(SERVICE *pservice);
static void ConstructAndSendPMTRequest (SERVICE *pservice);
static ULONG ConstructPMTStreamDescriptorList (SERVICE *pservice, UBYTE *group_descp);
static ULONG ConstructPMTRequestDescriptorList  (SERVICE * pservice, UBYTE * requestDescpBuffer, ULONG request_identifier);
static void HandleCAAuthorizationStatus (VG_SESSION_RESPONSE_INFO *response_info, PMT_RESPONSE *pmt_resp, SERVICE *pservice);
static void HandleClearModeViewing(PMT_RESPONSE *pmt_resp,VG_SESSION_RESPONSE_INFO *response_info, SERVICE *pservice);
static void HandlePseudoClearStatus(SERVICE *pservice);
static void ProcessCACondition(PMT_RESPONSE *pmt_resp, VG_SESSION_RESPONSE_INFO *response_info, SERVICE *pservice);
static void ProcessCAScrambleStatus(PMT_RESPONSE *pmt_resp, VG_SESSION_RESPONSE_INFO *response_info, SERVICE *pservice);
static void  HandleOperationStatusUpdateForSubscription (void);
static void DisableFECMTable (SERVICE *pservice);
static void StopCAMDescrambler (SERVICE *pservice);
static void RemoveCompEntryForUnAvailableEsPids(SERVICE *pservice);
static void ResetNumCaConditionIdentifiers (SERVICE *pservice);
static BOOLEAN IsPidRequestedForAuthorisation(USHORT es_pid, SERVICE *pservice);
static BOOLEAN IsDrmAuthorized(SERVICE *pservice,VG_SESSION_RESPONSE_INFO *response_info );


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
    struct object_and_tag *pnew;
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
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "X_SetMaxNumComponents", "max_components=%d", max_components));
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

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessClearModeOsd",
                        "clear_mode_status=%d number=%d",
                        current_osd_msg.clear_mode_status,
                        current_osd_msg.number));

    current_osd_msg.clear_mode_status = osd_number;
    if (current_osd_msg.number == 0)
    {
        ca_msg_payload.extra_info = connection;
        ca_msg_payload.msg_number = osd_number;

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessClearModeOsd", "EV_CA_MSG_DISPLAY msg_number=%d", ca_msg_payload.msg_number));
        CORE_PostApplicationEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
    }
}
#endif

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

}

#if 0 /*For Pseudo clear implementation below function is required*/
/*******************************************************************************
 *
 *  Function Name : SendUnknownCASystemEventToAPP
 *  Description      :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void SendUnknownCASystemEventToAPP (SERVICE *pservice)
{
   PL_UNKNOWN_CAS app_payload;

   if ((pservice->x_operation == OP_PLAY_LIVE)||
      (pservice->x_operation == OP_OTT_PLAY_LIVE))
   {
      app_payload.ca_system_id = f_unknown_CA_SystemIDs;
      app_payload.no_of_unknown_CAsysID = 1;
      app_payload.xconnection = pservice->connection;

      (void)CaOsEventSendToApp(EV_CA_UNKNOWN_CAS, &app_payload, sizeof(PL_UNKNOWN_CAS));
   }
}
#endif

/*******************************************************************************
 *
 *  Function Name : HandlePseudoClearStatus
 *  Description      : This is to handle unknown CA system IDs. Route PIDs of unknown CA system IDs to CAM,
 *                          Notify APP that ES scrambled with other CA system if CAM is not available
 *  Parameters :SERVICE *pservice
 *  Changes    :
 *  Returns    :none
 *
 ******************************************************************************/
static void HandlePseudoClearStatus(SERVICE *pservice)
{
    PL_UNKNOWN_CAS                      app_payload;
    COMPONENT                           *pcomponent;
    const PROGRAM_MAP_SECTION_HEADER    *pmt_header;
    const DVB_ES_INFO                   *ES_info_header         = {0};
    const UBYTE                         *ES_info;
    UBYTE                               *program_map_section;
    UBYTE                               *end_of_section;
    USHORT                              count_unknown_CAsysID   = 0;/*variable to count no. of non NDS CASysIDs*/
    USHORT                              elementary_PID;
    USHORT                              program_info_length;
    USHORT                              ES_info_length          = 0;
    UBYTE                               *ci_pmt;
    USHORT                              ci_pmt_length;

#if CI_SUPPORT
    BOOLEAN                             check_cam_inserted      = FALSE;
#endif

    BOOLEAN                             b_inner_CA_descriptor_found = FALSE;
    UBYTE                               *end_of_inner_descriptor = NULL;
    UBYTE                               *inner_pdescriptor = NULL;
    DESCRIPTOR_HEADER                   *p_inner_descriptor_header = NULL;
    CA_DESCRIPTOR                       *inner_CA_descriptor = NULL;

    /*Parse PMT Again*/
    /*Handle CI Services*/
    if (pservice && ((uintptr_t)pservice->pmt_handle & SUB_TABLE_AVAILABLE))
    {
        CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandlePseudoClearStatus", "Service Info : SID[%d] TSID[%d] ONID[%d]: Stream_operation[%d]",
        pservice->dvb_reference.service_id, pservice->dvb_reference.xponder_id,pservice->dvb_reference.network_id,pservice->x_operation ));

        if ((program_map_section = CORE_LockSISubTable(pservice->pmt_handle)) != NULL)
        {
            pmt_header = (PROGRAM_MAP_SECTION_HEADER *)(void*)program_map_section;

#if CI_SUPPORT

            if(pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
            {
                /* Reset the list of pid to the cam */
                (void) ResetPidForCam();
            }
#endif

            ci_pmt=program_map_section;
            ci_pmt_length=TRIM_USHORT(pmt_header->section_length,BITS_IN_SECTION_LENGTH);
            program_info_length = TRIM_USHORT(pmt_header->program_info_length, BITS_IN_PROGRAM_INFO_LENGTH);

            if(pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
            {
                ProcessCaDescriptorsRouteCAMUpdate(pmt_header->outer_descriptors, program_info_length,
                                                                    pservice,&count_unknown_CAsysID);
            }
            /*INNER LOOP BEGINS*/
            for (pcomponent = pservice->components; pcomponent ; pcomponent = pcomponent->next)
            {
                elementary_PID = pcomponent->es_pid;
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

                        inner_pdescriptor = (UBYTE*)ES_info_header->descriptors;
                        end_of_inner_descriptor = (UBYTE*)(ES_info_header->descriptors + ES_info_length);

                        while (inner_pdescriptor < end_of_inner_descriptor)
                        {
                            p_inner_descriptor_header = (DESCRIPTOR_HEADER *)inner_pdescriptor;

                            if (p_inner_descriptor_header->tag != DT_CA)
                            {
                                inner_pdescriptor += p_inner_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;
                                continue;
                            }
                            inner_CA_descriptor = (CA_DESCRIPTOR*)inner_pdescriptor;
                            if (inner_CA_descriptor != NULL)
                            {
                                b_inner_CA_descriptor_found = TRUE;
                            }
                            inner_pdescriptor += p_inner_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;
                        }

                        if((pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE) &&
                            (TRUE == b_inner_CA_descriptor_found))
                        {
                        #if CI_SUPPORT

                            /* Add this ES pid to the list that might used by the CAM to descramble 3rd party service */
                            AddPidForCam(TRIM_USHORT(ES_info_header->elementary_PID, BITS_IN_PID));
                        #endif
                            ProcessCaDescriptorsRouteCAMUpdate(ES_info_header->descriptors, ES_info_length,
                                                                                    pservice,&count_unknown_CAsysID);
                            b_inner_CA_descriptor_found = FALSE;
                        }
                        break;
                    }
                    ES_info = ES_info_header->descriptors + ES_info_length;
                }

                if(ES_info <= end_of_section)
                {

                    if (((pservice->x_operation == STREAM_OP_PLAY_LIVE)||(pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
#if CI_SUPPORT

                        && ((IsCamCaPresent() == TRUE) || (!IsSlotRouted(0) || (GetCamState() >= CAM_CA_REGISTERED)))
#endif
                    )
                    {
                        app_payload.ca_system_id = f_unknown_CA_SystemIDs;
                        app_payload.no_of_unknown_CAsysID = count_unknown_CAsysID;
                        app_payload.xconnection = pservice->connection;
                        /*Notify APP that ES scrambled with other CA system */
                        CaOsEventSendToApp(EV_CA_UNKNOWN_CAS, &app_payload, sizeof(PL_UNKNOWN_CAS));
                    }
                }
            }

            #if CI_SUPPORT
            check_cam_inserted = CheckCamInserted(0); /* We are currently supporting one slot */
            CASM_CI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandlePseudoClearStatus", "IsCamCaPresent() [%d] , check_cam_inserted [%d]",
                    IsCamCaPresent(), check_cam_inserted));
            if(((pservice->x_operation == STREAM_OP_PLAY_LIVE) || (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)) &&
               (check_cam_inserted == TRUE) && (IsCamCaPresent() == TRUE))
            {
                /* Notify the CAM with PMT */
                CamChangeChannel(ci_pmt,ci_pmt_length);
            }

            /* Start decoding of clear component in a scrambled service */
            for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
            {
                CORE_CaStartDecoding(
                    pcomponent->parent_service->connection,
                    pcomponent->es_pid);
            }
            #endif
        }
        /* UNLOCK PMT SUB-TABLE */
        CORE_UnlockSISubTable(pservice->pmt_handle);
    }
//#endif /*CI_SUPPORT*/
}


/******************************************************************************
 *
 *  Function Name: ProcessCaDescriptorsRouteCAMUpdate
 *  Description     : Processes the CA Descriptors and Routes the CAM Updates
 *
 *  Parameters   :(IN) UBYTE *p_descriptor,USHORT descriptors_length,SERVICE *pservice,USHORT *count_unknown_CAsysID
 *
 *  Changes       :
 *  Returns         :
 *
 ******************************************************************************/
static void ProcessCaDescriptorsRouteCAMUpdate(const UBYTE *p_descriptor,USHORT descriptors_length,SERVICE *pservice,USHORT *count_unknown_CAsysID)
{
    CA_DESCRIPTOR *p_ca_descriptor;
    USHORT indx=0;
    BOOLEAN copy_to_buffer = TRUE;
    BOOLEAN is_nds_casid_available = FALSE;
    BOOLEAN is_cam_casid_available = FALSE;

    while (((*count_unknown_CAsysID) < MAX_COUNT_UNKNOWN_CASYSID) && ((p_descriptor = FindDescriptor(p_descriptor, descriptors_length, DT_CA)) != NULL))
    {
        p_ca_descriptor = (CA_DESCRIPTOR *)(void*)p_descriptor;

        if ((GET_USHORT(p_ca_descriptor->CA_system_ID) >= NDS_CA_SYSTEM_ID_LOW) && (GET_USHORT(p_ca_descriptor->CA_system_ID) <= NDS_CA_SYSTEM_ID_HIGH))
        {
            is_nds_casid_available = TRUE;
        }
#ifdef CI_SUPPORT

        else if(CheckCamCaId(GET_USHORT(p_ca_descriptor->CA_system_ID)) == TRUE)
        {
            is_cam_casid_available = TRUE;
        }
#endif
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

#ifdef CI_SUPPORT
    (void) processCamRouting(is_nds_casid_available,is_cam_casid_available,pservice);
#endif
}

#ifdef CI_SUPPORT

void processCamRouting(BOOLEAN is_nds_casid_available, BOOLEAN is_cam_casid_available, SERVICE * pservice)
{
        if(TRUE == is_nds_casid_available)
        {
            (void)SetNdsCaForCam();
        }
        if(TRUE == is_cam_casid_available)
        {
            (void) SetCamCaForCam(TRUE);
#if CORE >= 40
            if(pservice->x_operation == STREAM_OP_PLAY_LIVE || pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
            {
                /* If CAM CAS ID present in the Outer loop descriptor, then the Slot should be routed */
                if(!IsSlotRouted(0))
                {
                    (void)CamRouting(pservice->connection);
                }
            }
#endif /* CORE>=40 */
        }
}

#endif

/*******************************************************************************
 *
 *  Function Name : HandleClearModeViewing
 *  Description      :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void HandleClearModeViewing(PMT_RESPONSE *pmt_resp,VG_SESSION_RESPONSE_INFO *response_info, SERVICE *pservice)
{
	USHORT indx = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleClearModeViewing",
                    "operation_status: %x ca_operation_flag: %x drm_operation_flag: %x ",
                    response_info->operation_status_info.operation_status,
                    response_info->operation_status_info.ca_operation_flag,
                    response_info->operation_status_info.drm_operation_flag));

    /*In case  of DRM PVR there is no point checking for ca_operation_flag if DRM is not authorizing MW to perform recording.
    So it is better to call stop decoding rather than processing for clear mode permission.*/
    if(IsDrmAuthorized(pservice,response_info))
    {
#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
        if((pmt_resp->ca_operation_flag == VG_SESSION_CA_OPERATION_STATUS_UPDATED) || (pmt_resp->ca_operation_flag == VG_SESSION_OPERATION_STATUS_OK))
#else
        if((response_info->operation_status_info.ca_operation_flag == VG_SESSION_CA_OPERATION_STATUS_UPDATED) || (response_info->operation_status_info.ca_operation_flag == VG_SESSION_OPERATION_STATUS_OK))
#endif
        {
            clear_mode_viewing_allowed = CLEAR_MODE_VIEWING_ALLOWED;
        }
#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
        else if ((pmt_resp->ca_operation_flag & VG_SESSION_CA_OPERATION_STATUS_FAILURE))
#else
        else if ((response_info->operation_status_info.ca_operation_flag & VG_SESSION_CA_OPERATION_STATUS_FAILURE))
#endif
        {
            clear_mode_viewing_allowed = CLEAR_MODE_VIEWING_NOT_ALLOWED;
        }

        ProcessClearModePermission(pmt_resp,pservice);

    }
    else
    {
        for (indx =0 ; indx <pmt_resp->num_streams ; indx++)
        {
           	CORE_CaStopDecoding(pmt_resp->xconnection, pmt_resp->streams[indx].es_pid);
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : ProcessCACondition
 *  Description      :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void ProcessCACondition(PMT_RESPONSE *pmt_resp, VG_SESSION_RESPONSE_INFO *response_info, SERVICE *pservice)
{
    switch(pmt_resp->ca_condition_flag)
    {
        case VG_SESSION_CA_SOURCE_CLEAR_FLAG:
            HandleClearModeViewing(pmt_resp,response_info, pservice);
        break;

        case VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG:
            HandlePseudoClearStatus(pservice);
        break;

        default:
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : ProcessCAScrambleStatus
 *  Description      :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void ProcessCAScrambleStatus(PMT_RESPONSE *pmt_resp, VG_SESSION_RESPONSE_INFO *response_info, SERVICE *pservice)
{
    USHORT es_pid = 0;
    USHORT indx = 0;

    for (indx =0 ; indx <pmt_resp->num_streams ; indx++)
    {
        es_pid = pmt_resp->streams[indx].es_pid;

#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCAScrambleStatus",
               "CA Operation Status :  %s  ES_PID: 0x%x",
               (pmt_resp->ca_operation_flag == VG_SESSION_CA_OPERATION_STATUS_UPDATED)?"SUCCESS":"FAILURE",
               es_pid));
#else
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessCAScrambleStatus",
               "CA Operation Status :  %s  ES_PID: 0x%x",
               (response_info->operation_status_info.ca_operation_flag == VG_SESSION_CA_OPERATION_STATUS_UPDATED)?"SUCCESS":"FAILURE",
               es_pid));
#endif

#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
        if (((VG_SESSION_CA_OPERATION_STATUS_UPDATED == pmt_resp->ca_operation_flag) || (pmt_resp->ca_operation_flag == VG_SESSION_OPERATION_STATUS_OK))
            && (IsDrmAuthorized(pservice,response_info)))
#else
        if (((VG_SESSION_CA_OPERATION_STATUS_UPDATED == response_info->operation_status_info.ca_operation_flag) || (response_info->operation_status_info.ca_operation_flag == VG_SESSION_OPERATION_STATUS_OK))
            && (IsDrmAuthorized(pservice,response_info)))
#endif
        {
            if(TRUE == IsPidRequestedForAuthorisation(es_pid, pservice))
            {
                CORE_CaStartDecoding((TAG)pmt_resp->xconnection, es_pid);
            }
            HandleOperationStatusUpdateForSubscription();
        }
        else
        {
            CORE_CaStopDecoding((TAG)pmt_resp->xconnection, es_pid);
        }
    }
}

/*******************************************************************************
*
*  Function Name : IsDrmAuthorized
*  Description      :
*
*  Parameters :SERVICE *, VG_SESSION_RESPONSE_INFO *
*  Changes    :
*  Returns    :
*
******************************************************************************/
static BOOLEAN IsDrmAuthorized(SERVICE *pservice,VG_SESSION_RESPONSE_INFO *response_info )
{
    BOOLEAN status = TRUE;
#ifdef ENABLE_PVR_WITH_DRM
    VG_SESSION *p_vg_session = NULL;

    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(pservice->connection);
    if(p_vg_session != NULL)
    {
        if ((p_vg_session->sessionType == SESSION_TYPE_DRM_RECORD) &&
            (VG_SESSION_DRM_OPERATION_STATUS_UPDATED != response_info->operation_status_info.drm_operation_flag))
        {
            status = FALSE;
        }
    }
#endif
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsDrmAuthorizedForRecording", "status=%d", status));
    return status;
}

#ifdef ENABLE_PVR_WITH_DRM

/*******************************************************************************
 *
 *  Function Name :IsCAPlayback
 *  Description   : Check if the plaback type is of DRM or CA type
 *
 *  Parameters    : connection
 *  Changes       :
 *  Returns       : TRUE - If "CA" playback
 *                      FALSE - if "DRM" playback
 ******************************************************************************/
static BOOLEAN IsCAPlayback(TAG connection)
{
    BOOLEAN status = FALSE;
    VG_SESSION *p_vg_session = NULL;
    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(connection);
    if(p_vg_session != NULL)
    {
        if ((p_vg_session->sessionType == SESSION_TYPE_PLAYBACK ))
        {
            status = TRUE;
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsCAPlayback", "status=%d", status));
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : HandleCAAuthorizationStatus
 *  Description      :
 *
 *  Parameters :
 *  Changes    :
 *  Returns    :
 *
 ******************************************************************************/
static void HandleCAAuthorizationStatus (VG_SESSION_RESPONSE_INFO *response_info, PMT_RESPONSE *pmt_resp, SERVICE *pservice)
{

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleCAAuthorizationStatus",
                    "service_ca_condition_flag %d, group_ca_condition_flag: %d num_streams: %d xconn: %d ",
                     pservice->ca_condition_flag,pmt_resp->ca_condition_flag, pmt_resp->num_streams, pmt_resp->xconnection));

#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleCAAuthorizationStatus",
                    "service_operation_status: %x service_ca_operation_flag: %x group_ca_operation_flag: %x drm_operation_flag: %x ",
                    response_info->operation_status_info.operation_status,
                    response_info->operation_status_info.ca_operation_flag,
                    pmt_resp->ca_operation_flag,
                    response_info->operation_status_info.drm_operation_flag));
#else
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleCAAuthorizationStatus",
                    "operation_status: %x ca_operation_flag: %x drm_operation_flag: %x ",
                    response_info->operation_status_info.operation_status,
                    response_info->operation_status_info.ca_operation_flag,
                    response_info->operation_status_info.drm_operation_flag));
#endif

    /*Process only SCRAMBLED streams*/
    if ((VG_SESSION_CA_SOURCE_CLEAR_FLAG != pmt_resp->ca_condition_flag) &&
        (VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG != pmt_resp->ca_condition_flag))
    {
        ProcessCAScrambleStatus(pmt_resp, response_info, pservice);
    }
    else
    {
        /*process PSEUDO CLEAR and CLEAR stream here*/
        ProcessCACondition(pmt_resp, response_info, pservice);
    }

}

/*******************************************************************************
 *
 *  Function Name : VGSS_ProcessStreamOperationStatus
 *  Description      :
 *
 *  Parameters      :
 *  Changes          :
 *  Returns           :
 *
 ******************************************************************************/
void VGSS_ProcessStreamOperationStatus (VG_SESSION_RESPONSE_INFO *response_info, PMT_RESPONSE *pmt_resp, USHORT pmt_resp_indx)
{
    SERVICE *pservice = NULL;
    UBYTE err;
    UBYTE indx = 0;
#ifdef ENABLE_FP_MONITORING	
    PL_CA_PMT_RESPONSE_STATUS ca_pmt_response_status = {0};	
#endif

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessStreamOperationStatus", "ENTRY"));

    OSSemPend(ca_sem, VERIFIER_TASK_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        pservice = GetService ((TAG)pmt_resp->xconnection);
        if (NULL != pservice)
        {

                /*Note : There is no CA Blob for clear\pseudo clear service, Hence casm will not be able
                to extract the parental rating, From casm  min parental rating to Core */
#ifdef ENABLE_MW_PARENTAL_HANDLING
                if((pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_CLEAR_FLAG) ||
                  (pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG))
                {
                    VGSS_PostMinParentalRating(pmt_resp->xconnection);
                }
#endif

                for(indx=0 ; indx < pmt_resp_indx ; indx++)
                {
#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
                    /* If the CA_OPERATION_STATUS is  present as part of the GROUP descriptor means its different compared to the service level operation status, in this case we have
                                    to go with CA_OPERATION_STATUS otherwise we have to go with the OPERATION STATUS present in the service level */
                    if(FALSE == pmt_resp[indx].ca_operation_status_presence)
                    {
                       pmt_resp[indx].ca_operation_flag = response_info->operation_status_info.ca_operation_flag;
                    }
#endif
                    HandleCAAuthorizationStatus (response_info, &pmt_resp[indx], pservice);
#ifdef ENABLE_FP_MONITORING	
               ca_pmt_response_status.reserved = 0;
               CORE_PostApplicationEvent(EV_CA_PMT_RESPONSE_STATUS,&ca_pmt_response_status,sizeof(PL_CA_PMT_RESPONSE_STATUS));
#endif
                }

        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ProcessStreamOperationStatus",
                   "Failed to Get service information"));
        }
        OSSemPost(ca_sem);
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "VGSS_ProcessStreamOperationStatus", "EXIT"));
}

#ifdef ENABLE_MW_PARENTAL_HANDLING
static void VGSS_PostMinParentalRating(ULONG xconnection)
{
    VG_SESSION *vg_session = NULL;
    UBYTE min_parental_rating = 1;
    STATUS status = NOT_OK;

    vg_session = VGSS_CASession_GetSessionObjectByXconnection (xconnection);
    if (vg_session != NULL)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PostMinParentalRating",
                                "xconnection %d,  vg_session->session_type [%d]",
                                xconnection ,
                                vg_session->sessionType));

        /* Currently added to handle CA and DRM record , It could be extended
          further session type
        */
        if ((vg_session->sessionType == SESSION_TYPE_CA_LIVE)||
            (vg_session->sessionType == SESSION_TYPE_PLAYBACK)||
            (vg_session->sessionType == SESSION_TYPE_DRM_RECORD) ||
            (vg_session->sessionType == SESSION_TYPE_LIVE_EXPORT))

        {
            status = CORE_SetParentalRating(vg_session->xconnection, min_parental_rating);
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PostMinParentalRating",
                                "status %d, max_parental_rating %d",
                                status , min_parental_rating));
        }
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : IsPidRequestedForAuthorisation
 *  Description      :Check if pid is sent to VGV for authorisation
 *
 *  Parameters :es_pid, pservice
 *  Changes    :
 *  Returns    :BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN IsPidRequestedForAuthorisation(USHORT es_pid, SERVICE *pservice)
{
    COMPONENT *pcomponent = NULL;
    BOOLEAN authorised = FALSE;

    pcomponent = pservice->components;

    while(pcomponent != NULL)
    {
        if(es_pid == pcomponent->es_pid)
        {
            if((pcomponent->stream_action == VG_SESSION_STREAM_ACTION_ADD) ||
            (pcomponent->stream_action == VG_SESSION_STREAM_ACTION_UPDATE))
            {
                authorised = TRUE;
                break;
            }
        }
        pcomponent = pcomponent->next;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,  "IsPidRequestedForAuthorisation",
                                                "authorised=%s", (authorised==TRUE)? "TRUE": "FALSE"));
    return authorised;
}

/*******************************************************************************
 *
 *  Function Name : HandleOperationStatusUpdateForSubscription
 *  Description      :
 *
 *  Parameters :none
 *  Changes    :
 *  Returns    :void
 *
 ******************************************************************************/
static void  HandleOperationStatusUpdateForSubscription (void)
{
#ifdef MONITOR_SUBSCRIPTION_STATUS
    if(NOT_OK == GetSubscriptionStatus())
    {
        SubmonHandleControlWordChanged();
    }
#endif /*MONITOR_SUBSCRIPTION_STATUS */
}

/*******************************************************************************
 *
 *  Function Name :CA_DisableService
 *  Description   : Disables the service
 *
 *  Parameters    :connection
 *  Changes       :
 *  Returns       :int
 *
 ******************************************************************************/
int CA_DisableService(TAG connection)
{
    UBYTE err;
#ifdef DISPLAY_CLEAR_MODE_OSD
    VG_SESSION *p_vg_session = NULL;
#endif

    /* XTV case - disable the CAT as xconnection about to be destroyed */
    /*
        OSQPostPayload(CASM_EV_QUEUE, CA_EV_DISABLE_CAT, &connection, sizeof(connection));
    */
    OSSemPend(ca_sem, 0 /* wait indefinately */, &err);

    DisableService(connection);

#ifdef DISPLAY_CLEAR_MODE_OSD
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DisableService", "Calling ProcessClearModeOsd"));
    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(connection);
    if(p_vg_session != NULL)
    {
        if ((p_vg_session->sessionType == SESSION_TYPE_OTT_DRM_LIVE) ||
                (p_vg_session->sessionType == SESSION_TYPE_OTT_CLEAR_LIVE) ||
                (p_vg_session->sessionType == SESSION_TYPE_CA_LIVE) ||
                (p_vg_session->sessionType == SESSION_TYPE_PLAYBACK) ||
                (p_vg_session->sessionType == SESSION_TYPE_DRM_PLAYBACK) ||
                (p_vg_session->sessionType == SESSION_TYPE_VOD))
         {
              ProcessClearModeOsd(connection, CLEAR_OSD_AREA);
         }
    }
#endif

    CaResetECMSet();
    OSSemPost(ca_sem);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name :CA_ForceDisableAndEnableCAT
 *  Description   :For solving the EMM Reception Problem after IP to satellite Mode
 *
 *  Parameters    :none
 *  Changes       :
 *  Returns       :void
 *
 ******************************************************************************/
void CA_ForceDisableAndEnableCAT(void)
{
    GCA_STATUS status = OK;
    TAG connection = NULL;

    status = OSQPostPayload(CASM_EV_QUEUE, CA_EV_FORCE_DISABLE_CAT, NULL, 0);
    if( status == OK)
    {
        status = OSQPostPayload(CASM_EV_QUEUE, CA_EV_ENABLE_CAT, &connection, sizeof(connection));
    }
}

/*******************************************************************************
 *
 *  Function Name :DisableFECMTable
 *  Description   :disable the FECM table
 *
 *  Parameters    :pservice
 *  Changes       :
 *  Returns       :void
 *
 ******************************************************************************/
static void DisableFECMTable (SERVICE *pservice)
{
    UBYTE fecm_index;

    fecm_index = FindFecmIndexWithConnection(pservice->connection);
    if(fecm_index != INVALID_INDEX)
    {
        CaTableKillFecmTimer(fecm_index);
        CaTableDisableFecm(fecm_index);
    }
}

/*******************************************************************************
 *
 *  Function Name :StopCAMDescrambler
 *  Description   : Stops the CAM descrambler
 *
 *  Parameters    :pservice
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void StopCAMDescrambler (SERVICE *pservice)
{
            /* Disable purchasing PPV (only for live) */
#ifdef CI_SUPPORT
    NDS_STATUS ret_status = NOT_OK;;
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
    ret_status = ret_status; /*To avoid pC lint warning*/
#endif /*CI_SUPPORT*/

            /* disable all ICAM filters */
}

/*******************************************************************************
 *
 *  Function Name : InvalidateBissSessionWordAndStopDescrambler
 *  Description   : Invalidate previous biss session and stop the descrambler
 *
 *  Parameters    :pservice
 *  Changes       :
 *  Returns       :void
 *
 ******************************************************************************/
#ifdef BISS_SUPPORT
void InvalidateBissSessionWordAndStopDescrambler (SERVICE *pservice)
{
    BOOLEAN session_state = FALSE;
    NDS_STATUS status =  OK;
    UBYTE invalid_biss_word[MAX_BISS_KEY_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    COMPONENT *pcomponent, *pnext_component;

    if (pservice->connection != (TAG)STARTUP_XCONNECTION)
    {
         GetBISSSessionStatus(&session_state); /*Added for BISS */

        /*Reset the BISS Session status to FALSE*/
        if((session_state == TRUE) && (pservice->x_operation == STREAM_OP_PLAY_LIVE)||
                 (pservice->x_operation == STREAM_OP_PLAY_BACK)|| (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
        {
            SetBISSSessionStatus(FALSE);

            for (pcomponent = pservice->components; pcomponent; pcomponent = pnext_component)
            {
                /* Set the Invalid Biss Session word befor tuning away from BISS service */
                status = setBissSessionWord((NDS_ULONG)pservice->connection, pcomponent->es_pid,invalid_biss_word);

                /* Stop the Descrambler */
                status = stopBissDescrambler((NDS_ULONG)pservice->connection, pcomponent->es_pid);

               pnext_component = pcomponent->next;

               DELETE(pcomponent);
            }

        }

        if(is_biss_service == TRUE)
        {
            is_biss_service = FALSE;
        }
    }
    status = status; /*To avoid pclint warning*/
}
#endif /*BISS_SUPPORT*/

/*******************************************************************************
 *
 *  Function Name :DisableService
 *  Description   : disable service
 *
 *  Parameters    : connection
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void DisableService(TAG connection)
{
    SERVICE *pservice, **ppservice;
    COMPONENT *pcomponent = NULL;
    COMPONENT *pnext_component = NULL;
    CA_PL_SERVICE_DISABLED payload;

#ifdef ENABLE_PVR_WITH_DRM
    BOOLEAN plbStatus =FALSE;
#endif

    for (
        ppservice = &services, pservice = services;
        pservice;
        ppservice = &pservice->next, pservice = pservice->next
    )
    {
        if ( ( pservice->connection == connection) &&
             ( (pservice->connection) != (TAG)STARTUP_XCONNECTION ) )
        {
#ifdef ENABLE_PVR_WITH_DRM
        if((pservice->x_operation == STREAM_OP_PLAY_BACK))
        {
            plbStatus = IsCAPlayback(connection);
        }
#endif
            if((pservice->x_operation != STREAM_OP_STREAM_FROM_VERTICAL_DEVICE)
#ifdef ENABLE_PVR_WITH_DRM
            && ((pservice->x_operation != STREAM_OP_PLAY_BACK) || plbStatus)
#endif
            )
        {
                /* kill PMT monitoring */
                CORE_DisableSISubTable(pservice->pmt_handle);

                /* Disable purchasing PPV (only for live) */
                if ((pservice->x_operation == STREAM_OP_PLAY_LIVE)
                    || (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
                    || (pservice->x_operation == STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE)
#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
                    || (pservice->x_operation == STREAM_OP_RECORD)
#endif
                    )
                {
                    payload.connection = connection;
                    OSQPostPayload(CASM_EV_QUEUE, CA_EV_SERVICE_DISABLED, &payload, sizeof(payload));
                }

                StopCAMDescrambler (pservice);

                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "DisableService", "send pmt request"));

                   ConstructAndSendPMTRequest (pservice);

                DisableFECMTable (pservice);

        }
            /* remove every component object from linked list */
#ifdef BISS_SUPPORT
            InvalidateBissSessionWordAndStopDescrambler (pservice);
#else
            for (
                pcomponent = pservice->components;
                pcomponent;
                pnext_component = pcomponent->next, DELETE(pcomponent), pcomponent = pnext_component
            );

#endif /*BISS_SUPPORT*/


            /* remove service object from linked list */
            *ppservice = pservice->next;
            DELETE(pservice);
            break; /* escape from for loop */
        }
    }

    pcomponent = pcomponent; /*To avoid PC lint warnings*/
    pnext_component = pnext_component; /*To avoid PC lint warnings*/

#if CORE <  4 /*Core 3.1 does not support xconnections. So this cannot be used for Core 3.1*/
    /* We need to re-enable the CAT in other xconnection (live or record) */
    for (pservice = services; pservice; pservice = pservice->next)
    {
        if (
            (pservice->x_operation == STREAM_OP_PLAY_LIVE) ||
            (pservice->x_operation == STREAM_OP_RECORD)    ||
            (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
        )
        {
            /* Enable CAT (if not enabled already) */
            OSQPostPayload(CASM_EV_QUEUE, CA_EV_ENABLE_CAT, &pservice->connection, sizeof(connection));
            break;
        }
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

}

/*******************************************************************************
 *
 *  Function Name : GetService
 *  Description   : mark the component pids like added, removed, updated
 *
 *  Parameters    :connection
 *  Changes       :
 *  Returns       :SERVICE*
 *
 ******************************************************************************/
static SERVICE *GetService(TAG connection)
{
    SERVICE *pservice = NULL;

    for (pservice = services; pservice; pservice = pservice->next)
    {
        if (pservice->connection == connection)
        {
            break;
        }
    }
    return pservice;
}

/*******************************************************************************
 *
 *  Function Name : EbleServicenableService
 *  Description   : mark the component pids like added, removed, updated
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :int
 *
 ******************************************************************************/
static int EnableService(TAG connection, TAG shared_xconnection, CA_STREAM_OPERATION x_operation,
    const SERVICE_REF *service_ref, USHORT elementary_pids[])
{
    int i, j, elementary_pids_flags = 0, descrambler_flags = 0;
    COMPONENT *pcomponent;
    SUB_TABLE_ID sub_table_id = {0};
    UBYTE err;
    SERVICE *pservice = NULL;
    CA_PL_SERVICE_ENABLED pl_service_enabled;
    BOOLEAN new_service_enabled = FALSE;
    STATUS ret_status = NOT_OK;
    VG_SESSION *p_vg_session = NULL;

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
            pservice->num_ca_condition_identifiers = 0;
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
            if ((pservice->x_operation == STREAM_OP_PLAY_LIVE)
                || (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE)
                || (pservice->x_operation == STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE)
#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
                || (pservice->x_operation == STREAM_OP_RECORD)
#endif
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

#if CORE < 4 /*Core 3.1 does not support xconnections. So this cannot be used for Core 3.1*/


            /* Enable CAT (if not enabled already). Only in live or recording */
            if ((pservice->x_operation == STREAM_OP_PLAY_LIVE) ||
                (pservice->x_operation == STREAM_OP_RECORD)    ||
                (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
            {
                OSQPostPayload(CASM_EV_QUEUE, CA_EV_ENABLE_CAT, &connection, sizeof(connection));
            }
#endif
        }
    }

    /* Only proceed if pservice struct exists */
    if (pservice)
    {
        p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(pservice->connection);

    	/* resetting ca_condition_flag to default value irrespective of service update or not */
    	pservice->ca_condition_flag = VG_SESSION_CA_SOURCE_CLEAR_FLAG;

        if (pservice->components) /* update of PID list */
        {
            for (
                i = 0, pcomponent = pservice->components;
                pcomponent; /* non-null TEST CONDITION */
                i++, pcomponent = pcomponent->next
            )
            {
                /* elementary_pids is checked for NOT_PRESENT instead of 0*/

                /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format */

                for (j = 0; elementary_pids[j] != NOT_PRESENT; j++)
                {
                    if (pcomponent->es_pid == elementary_pids[j])
                    {
                        /* PID list is getting updated before PMT request is sent with stream action VG_SESSION_STREAM_ACTION_ADD to verifier.
                           So, set stream action to VG_SESSION_STREAM_ACTION_ADD in order to add components to verifier. Else PMT request will fail */
                        if((p_vg_session != NULL) && p_vg_session->pmt_request_done)
                        {
                            pcomponent->stream_action = VG_SESSION_STREAM_ACTION_UPDATE;
                        }
                        else
                        {
                            pcomponent->stream_action = VG_SESSION_STREAM_ACTION_ADD;
                        }

                        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableService",
                                            "Updated component PID: 0x%x...",
                                            pcomponent->es_pid));


                        /* a match has been found */
                        SET_FLAG(elementary_pids_flags, j);
                        SET_FLAG(descrambler_flags, i);
                        /* do not break; continue with rest of pid array in case of repeat entries */
                    }
                }
            }

            for ( i = 0, pcomponent = pservice->components;
                pcomponent; /* non-null TEST CONDITION */
                i++, pcomponent = pcomponent->next )
            {
                if (!FLAG_SET(descrambler_flags, i)) /* no match found */
                {

                     /* corresponding ECM filtering need to be removed*/
                     pcomponent->stream_action = VG_SESSION_STREAM_ACTION_REMOVE;

                     CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableService",
                                            "Remove component PID: 0x%x...",
                                            pcomponent->es_pid));
                }
            }
        }

        /* We might be having number of components as '0' for whatever reasons
            one example being a call to APIStopVideoDecoding()
            We need to process PMT  anyway to re-check all the component pids. */
        if(new_service_enabled == FALSE)
        {
            ProcessPMTSubTable((HANDLE)((uintptr_t)pservice->pmt_handle & ~SUB_TABLE_NEW_VERSION)); /* reset NEW VERSION flag */
        }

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
                    pcomponent->stream_action = VG_SESSION_STREAM_ACTION_ADD;

                    CASM_DBG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "EnableService",
                                            "Selected component PID: 0x%x...",
                                            pcomponent->es_pid));


                }
            }
        }

#if defined(CIVOL_WATER_MARKING_DYNAMIC_USED)
    if ((STREAM_OP_PLAY_LIVE == pservice->x_operation) || (STREAM_OP_PLAY_BACK == pservice->x_operation))
    {
        ret_status = WaterMark_API_CivolDynamicUpdate(WM_DYNAMIC_DEFAULT_INDEX);
        if (ret_status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"EnableService",
                    " WaterMark_API_CivolDynamicupdate() is failed status %d", ret_status));
        }
    }
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */

        OSSemPost(ca_sem);
        return OK;
    }


    OSSemPost(ca_sem);
    return NOT_OK;
}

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

#ifdef ENABLE_PVR_WITH_DRM
int CA_EnableServicePlayDRMContent(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableServiceDrmContent(
                                        connection,
                                        shared_xconnection,
                                        STREAM_OP_PLAY_BACK,
                                        service_ref,
                                        elementary_pids);

}

int CA_EnableServiceDRMContentStreaming(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableServiceDrmContent(
                                        connection,
                                        shared_xconnection,
                                        STREAM_OP_CONTENT_STREAMING,
                                        service_ref,
                                        elementary_pids);

}

int CA_EnableServiceDRMTranscoding(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
    return EnableServiceDrmContent(
                                        connection,
                                        shared_xconnection,
                                        STREAM_OP_TRANSCODE,
                                        service_ref,
                                        elementary_pids);
}
#endif

int CA_EnableStreamFromVerticalDevice(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[])
{
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

    return EnableServiceDrmContent(
                                        connection,
                                        shared_xconnection,
                                        STREAM_OP_STREAM_FROM_VERTICAL_DEVICE,
                                        service_ref,
                                        elementary_pids);

#else
    return OK;
#endif
}

#if (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_PVR_WITH_DRM)

void StartDRMContent(CA_PL_ENABLE_STREAM_DRM_CONTENT *payload)
{
    SERVICE *pservice = NULL;
    UBYTE err;
    COMPONENT *pcomponent;
    VG_SESSION_DRM_LICENSE_ID_INFO license_info = {0};

        /*Check if the session contains drm license identofoer*/
    if(OK == (VGSS_CASession_GetLicenseIdentifierByXconnection(
                                (ULONG)payload->connection, &license_info))
       && (license_info.tag != NULL))
    {
        OSSemPend(ca_sem, 0, &err);

        if (err == OS_NO_ERR)
        {
            /* find the xconnection whose PMT has arrived */
            for (pservice = services; pservice; pservice = pservice->next)
            {
                if(pservice->connection == payload->connection)
                {
                    break;
                }
            }
        }

        if(pservice)
        {
            for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
            {
                CASM_DBG((
                    CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "StartDRMContent",
                    "Start decoding PID[%x]",
                    pcomponent->es_pid));

                CORE_CaStartDecoding(pservice->connection, pcomponent->es_pid);
            }
        }
        else
        {
            CASM_DBG((
                CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "StartDRMContent",
                "Not abnle to locate service for xconn[%x]",
                payload->connection));
        }
        OSSemPost(ca_sem);
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionEnableServiceDRMContent
 *  Description   : mark the component pids like added, removed, updated
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :int
 *
 ******************************************************************************/
void ActionEnableServiceDRMContent(void *payload)
{

    CA_PL_ENABLE_STREAM_DRM_CONTENT* pl_service_enabled
                                                    = (CA_PL_ENABLE_STREAM_DRM_CONTENT*)payload;

    StartDRMContent(pl_service_enabled);
}

/*******************************************************************************
 *
 *  Function Name : EnableServiceDrmContent
 *  Description   : mark the component pids like added, removed, updated
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :int
 *
 ******************************************************************************/
static int EnableServiceDrmContent(
                                            TAG connection,
                                            TAG shared_xconnection,
                                            CA_STREAM_OPERATION x_operation,
                                            const SERVICE_REF *service_ref,
                                            USHORT elementary_pids[])
{
    int j;
    COMPONENT *pcomponent = NULL;
    COMPONENT *pnext_component = NULL;
    UBYTE err;
    SERVICE *pservice = NULL;
    CA_PL_ENABLE_STREAM_DRM_CONTENT pl_service_enabled;

    OSSemPend(ca_sem, 0, &err);

    CASM_DBG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "EnableServiceDrmContent",
                          "stream type = %d xconn = %d",x_operation,connection));


    pservice = GetService(connection);

    if(NULL != pservice)
    {
        if (pservice->x_operation != x_operation)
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
            pservice->num_ca_condition_identifiers = 0;
            pservice->pmt_handle = NULL;

            /* add to start of list */
            pservice->next = services;
            services = pservice;

        }
        else
        {
            CASM_DBG((
                CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "EnableServiceDrmContent",
                "Not able to find new service slot; CRITICAL"));

            /* release semaphore before exit*/
            OSSemPost(ca_sem);
            return NOT_OK;
        }
    }

    if (pservice)
    {
    	/* resetting ca_condition_flag to default value irrespective of service update or not */
    	pservice->ca_condition_flag = VG_SESSION_CA_SOURCE_CLEAR_FLAG;

        /* First Delete All the existing Components, not needed in case the content is DRM protected
         * DRM case we dont send any component/PMT information to VGV, this information is just to
         * inform core about authorisation.
         */
        for (
            pcomponent = pservice->components;
            pcomponent;
            pnext_component = pcomponent->next, DELETE(pcomponent), pcomponent = pnext_component
        );

        pservice->components = NULL;

        /* Add the new components */
        /* elementary_pids is checked for NOT_PRESENT instead of 0*/
        for (j = 0; elementary_pids[j] != NOT_PRESENT; j++)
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

                CASM_DBG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "EnableServiceDrmContent",
                                        "Selected component PID: 0x%x...",
                                        pcomponent->es_pid));


            }
        }

        /*Elementary pids are copied from service monitor; now post an event to start decosding*/
        pl_service_enabled.connection = connection;

        OSQPostPayload(CASM_EV_QUEUE, CASM_EV_ENABLE_SERVICE_DRM_CONTENT,
                            &pl_service_enabled, sizeof(pl_service_enabled));

        OSSemPost(ca_sem);
        return OK;

    }

    OSSemPost(ca_sem);
    return NOT_OK;
}

#endif /* (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_PVR_WITH_DRM)*/

#ifdef ENABLE_DRM_ABR
int DRM_EnableServiceOTT(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
      USHORT elementary_pids[])
{
   int i;

   for (i = 0; elementary_pids[i]!= NOT_PRESENT; i++)
   {
      CORE_CaStartDecoding(connection, elementary_pids[i]);
   }
   return OK;
}
#endif /* ENABLE_DRM_ABR */

static void ProcessPMTSubTable(HANDLE pmt_handle)
{
    /*CQ1937865 - DR_LEO_#24 OSD 5 displayed on PB showcase promos*/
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
        case STREAM_ATSC_AC3_PLUS:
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

/*******************************************************************************
 *
 *  Function Name  : RemoveCompEntryForUnAvailableEsPids
 *  Description       :
 *
 *  Parameters       :
 *  Changes           :
 *  Returns             :
 *
 ******************************************************************************/
static void RemoveCompEntryForUnAvailableEsPids(SERVICE *pservice)
{
   COMPONENT *pcomponent = NULL;
   COMPONENT **ppcomponent = NULL;

   ppcomponent = &pservice->components;

   CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE," RemoveCompEntryForUnAvailableEsPids","Entry"));
   while (*ppcomponent != NULL)
   {
      pcomponent = *ppcomponent;

      if (pcomponent->stream_action == VG_SESSION_STREAM_ACTION_REMOVE)
      {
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
   return;
}

/*******************************************************************************
 *
 *  Function Name  : ConstructPMTRequestDescriptorList
 *  Description       :
 *
 *  Parameters       :
 *  Changes           :
 *  Returns             :
 *
 ******************************************************************************/
static ULONG ConstructPMTRequestDescriptorList(SERVICE *pservice,
                                    UBYTE *requestDescpBuffer,
                                    ULONG request_identifier)
{
   ULONG descLen = 0;

   CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ConstructPMTRequestDescriptorList",
                     "request_identifier: %d service_id: %d original_network_id: %d ",
                     request_identifier, pservice->dvb_reference.service_id, pservice->dvb_reference.network_id));

   descLen = VGSS_ConstructRequestIdentifierDescpriptor (&requestDescpBuffer[descLen],
                                                                                     request_identifier);

   descLen += VGSS_ConstructServiceInfoDescp (&(pservice->dvb_reference), &requestDescpBuffer[descLen]);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "ConstructPMTRequestDescriptorList",
                          "descp_len : %d",
                          descLen));
   return descLen;
}

/*******************************************************************************
 *
 *  Function Name :ConstructPMTStreamDescriptorList
 *  Description   :  Forms the group desriptor for each stream
 *
 *  Parameters    : pservice - pointer to service information
 *                          group_descp[IN] - group descp that holds the stream information for all
 *                                                         selected stream
 *                          group_descp_len[IN]- length of the group desco
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static ULONG ConstructPMTStreamDescriptorList (SERVICE *pservice,
                                                                                UBYTE *group_descp)
{
   COMPONENT *pcomponent = NULL;
   ULONG desc_len = 0;

   for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
   {
       pcomponent->stream_action = VG_SESSION_STREAM_ACTION_REMOVE;

       /* based on stream action , CA pid needs to updated or added for authorization for each component*/
       group_descp[desc_len++] = VG_SESSION_GROUP_DESC_TAG;

       group_descp[desc_len++] = MAX_STREAM_DESC_LEN;

       desc_len += VGSS_ConstructStreamDescp (pcomponent->stream_action,
                                                                 pcomponent->stream_type,
                                                                 pcomponent->es_pid,
                                                                 &group_descp[desc_len]);
   }
   return desc_len;
}

/*******************************************************************************
 *
 *  Function Name :ConstructAndSendPMTRequest
 *  Description       :
 *
 *  Parameters       :
 *  Changes           :
 *  Returns             :
 *
 ******************************************************************************/
static void ConstructAndSendPMTRequest (SERVICE *pservice)
{
    VG_SESSION *vg_session = NULL;
    HANDLE requestTag = NULL;
    HANDLE streamListTag = NULL;
    PMT_REQUEST_DATA pmt_request = {0};

    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ConstructAndSendPMTRequest", "Entry"));
    do
    {
        vg_session = VGSS_CASession_GetSessionObjectByXconnection ((ULONG)pservice->connection);
        if (vg_session == NULL)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ConstructAndSendPMTRequest",
                                "VG session doesn't exits anymore for connection : 0x%x",
                                pservice->connection));
            break;
        }

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
        if (VGSS_CASession_GetNumberOfSharingSessions(vg_session->session_grp_id) > 1)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ConstructAndSendPMTRequest",
                                "skipping due to sharing sessions %u",
                                VGSS_CASession_GetNumberOfSharingSessions(vg_session->session_grp_id)));
            break;
        }
#endif
        requestTag = CORE_MAlloc (MAX_PMT_REQ_DESCP_LEN);
        if (requestTag == NULL)
        {
            break;
        }

        pmt_request.requestDescpBuffer = CORE_MLock (requestTag);
        if (pmt_request.requestDescpBuffer == NULL)
        {
            break;
        }

        streamListTag = CORE_MAlloc (MAX_PMT_STREAM_REQ_DESCP_LEN);
        if (streamListTag == NULL)
        {
            break;
        }

        pmt_request.streamListDescpBuffer = CORE_MLock (streamListTag);
        if (pmt_request.streamListDescpBuffer == NULL)
        {
            break;
        }

        memset (pmt_request.requestDescpBuffer, 0, MAX_PMT_REQ_DESCP_LEN);
        memset (pmt_request.streamListDescpBuffer, 0, MAX_PMT_STREAM_REQ_DESCP_LEN);

        vg_session->pmt_request_id = VGSS_GenerateRequestIdentifierForPMTRequest ();

        pmt_request.requestBufferLen = ConstructPMTRequestDescriptorList (pservice,
                                                                         pmt_request.requestDescpBuffer,
                                                                         vg_session->pmt_request_id);

        pmt_request.streamListBufferLen = ConstructPMTStreamDescriptorList (pservice,
                                                                                 pmt_request.streamListDescpBuffer);

        (void)VGSS_SendPMTRequest(vg_session, &pmt_request);

        CORE_MUnlock (requestTag);
        CORE_MUnlock (streamListTag);

    }while (0);

    if (requestTag != NULL)
    {
        CORE_MFree (requestTag);
    }

    if (streamListTag != NULL)
    {
        CORE_MFree(streamListTag);
    }
}

/*******************************************************************************
 *
 *  Function Name :ActionParsePMT
 *  Description       :
 *
 *  Parameters       :
 *  Changes           :
 *  Returns             :
 *
 ******************************************************************************/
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
 *  Function Name   : VGSS_UpdateCAConditionStatus
 *  Description        :
 *
 *  Parameter         :
 *  Returns             :
 *
 ******************************************************************************/
void VGSS_UpdateCAConditionStatus (ULONG xconnection,PMT_RESPONSE *pmt_resp)
{
   SERVICE *pservice = NULL;
   COMPONENT *pcomponent = NULL;
   USHORT indx = 0;
   UBYTE err  = 0;

   OSSemPend(ca_sem, VERIFIER_TASK_TIMEOUT, &err);
   pservice = GetService ((TAG)xconnection);

  if (pservice)
  {
     for (indx = 0; indx < pmt_resp->num_streams; indx++)
     {
         for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
         {
             if ((pcomponent->es_pid == pmt_resp->streams[indx].es_pid) && (pcomponent->stream_type == pmt_resp->streams[indx].streamtype))
             {
                if((pmt_resp->ca_condition_flag != VG_SESSION_CA_SOURCE_CLEAR_FLAG) &&
                   (pmt_resp->ca_condition_flag != VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG))
                {
                   pcomponent->stream_status = SCRAMBLED;
                }
                else
                {
                   pcomponent->stream_status = CLEAR;
                }

                break;
             }
          }
      }

      /* condition to override from clear\pseudo-clear to scrambled */
      if(((pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_CLEAR_FLAG) ||
           (pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG)) &&
         ((pmt_resp->ca_condition_flag != VG_SESSION_CA_SOURCE_CLEAR_FLAG) &&
          (pmt_resp->ca_condition_flag != VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG)))
      {
         pservice->ca_condition_flag = pmt_resp->ca_condition_flag;
      } /* condition to override from clear to pseudo clear */
      else if((pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_CLEAR_FLAG) &&
          (pmt_resp->ca_condition_flag != VG_SESSION_CA_SOURCE_CLEAR_FLAG))
      {
         pservice->ca_condition_flag = pmt_resp->ca_condition_flag;
      }

      CASM_DBG ((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                            "VGSS_UpdateCAConditionStatus",
                            "xconnection: %d, ca_condition_flag : %d ",
                            xconnection,
                            pservice->ca_condition_flag));
   }
   else
   {
      CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_UpdateCAConditionStatus",
            "Failed to Get service information"));
   }

   OSSemPost (ca_sem);

}

/******************************************************************************
 *
 *  Function Name   : VGSS_UpdateNumberOfCAConditionIdentifier
 *  Description        :
 *
 *  Parameter         :
 *  Returns             :
 *
 ******************************************************************************/
void VGSS_UpdateNumberOfCAConditionIdentifier (ULONG xconnection,
                                                                                    UBYTE num_ca_cond_identifier)
{
   SERVICE *pservice = NULL;
   UBYTE err  = 0;

   OSSemPend(ca_sem, VERIFIER_TASK_TIMEOUT, &err);
   pservice = GetService ((TAG)xconnection);

   if (pservice)
   {
      pservice->num_ca_condition_identifiers = num_ca_cond_identifier;
     CASM_DBG ((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VGSS_UpdateNumberOfCAConditionIdentifier",
                            "xconnection: %d, num_ca_cond_identifier : %d ",
                            xconnection,
                            num_ca_cond_identifier));
   }
   OSSemPost (ca_sem);
}

/******************************************************************************
 *
 *  Function Name   : GetNumCAConditionIdentifiers
 *  Description        :
 *
 *  Parameter         :
 *  Returns             :
 *
 ******************************************************************************/
UBYTE  GetNumCAConditionIdentifiers(TAG xconn)
{
    SERVICE *pservice;
    int num_ca_cond_identifiers = 0;
    UBYTE err;

    OSSemPend(ca_sem, 0, &err);

    for (pservice = services; pservice; pservice = pservice->next)
    {
        if ((pservice->x_operation == STREAM_OP_PLAY_LIVE) ||
            (pservice->x_operation == STREAM_OP_PLAY_BACK) ||
            (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
        {
         if(xconn == pservice->connection)
         {
            num_ca_cond_identifiers = pservice->num_ca_condition_identifiers;
            break;
         }

        }
    }

    OSSemPost(ca_sem);

    CASM_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "GetNumCAConditionIdentifiers",
                            "xconnection: %d, num_ca_cond_identifier : %d ",
                            xconn, num_ca_cond_identifiers));
    return num_ca_cond_identifiers;
}

#if 0 /*For Pseudo clear implementation below function is required*/
/******************************************************************************
 *
 *  Function Name   : CheckServiceIsBISSService
 *  Description        :
 *
 *  Parameter         :
 *  Returns             :
 *
 ******************************************************************************/
static BOOLEAN CheckServiceIsBISSService (CA_DESCRIPTOR *default_CA_descriptor, SERVICE *pservice)
{
#ifdef BISS_SUPPORT
   if((default_CA_descriptor != NULL) &&
          (GET_USHORT(default_CA_descriptor->CA_system_ID) == BISS_CA_SYSTEM_ID))
   {
      default_CA_descriptor = NULL ;

      if((pservice->x_operation == OP_PLAY_LIVE)||
         (pservice->x_operation == OP_PLAY_BACK)||
         (pservice->x_operation == OP_RECORD)||
         (pservice->x_operation == OP_OTT_PLAY_LIVE))
      {
         NotifyAPPBISSService(&(pservice->dvb_reference),pservice->connection);

         if(pservice->x_operation == OP_PLAY_BACK)
         {
            (void)CORE_SetEncryptionMode((ULONG) pservice->connection);
         }

         is_biss_service = TRUE;

         return TRUE;
      }
   }
   else
   {
      is_biss_service = FALSE;
   }
#endif /*BISS_SUPPORT*/
   return FALSE;
}
#endif
/******************************************************************************
 *
 *  Function Name   : GetStreamTypeForStreamPid
 *  Description        :
 *
 *  Parameter         :
 *  Returns             :
 *
 ******************************************************************************/
void GetStreamTypeForStreamPid (PMT_RESPONSE *pmt_response)
{
   SERVICE *pservice = NULL;
   COMPONENT *pcomponent = NULL;
   USHORT indx = 0;

   CASM_DBG ((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetStreamTypeForStreamPid", "xconn=%d", pmt_response->xconnection));
   if ((pservice = GetService ((TAG)pmt_response->xconnection)) != NULL)
   {
      for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
      {
         for (indx = 0; indx < pmt_response->num_streams; indx++)
         {
            if (pmt_response->streams[indx].es_pid == pcomponent->es_pid)
            {
               pmt_response->streams[indx].streamtype = pcomponent->stream_type;
               CASM_DBG ((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetStreamTypeForStreamPid", "es_pid=%d streamtype=%d",
                                    pmt_response->streams[indx].es_pid, pmt_response->streams[indx].streamtype));
               break;
            }
         }
      }
   }
   else
   {
        CASM_DBG ((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetStreamTypeForStreamPid", "GetService returns NULL"));
   }
}

/******************************************************************************
 *
 *  Function Name   : ResetNumCaConditionIdentifiers
 *  Description        :
 *
 *  Parameter         :
 *  Returns             :
 *
 ******************************************************************************/
static void ResetNumCaConditionIdentifiers (SERVICE *pservice)
{
   /* zero scrambled ES count if new version of PMT */
   if ((uintptr_t)pservice->pmt_handle & SUB_TABLE_NEW_VERSION)
   {
      pservice->num_ca_condition_identifiers = 0;
   }
}

#if 0 /*For Pseudo clear implementation below function is required*/
/******************************************************************************
 *
 *  Function Name   : CheckForCAMCASystem
 *  Description        :
 *
 *  Parameter         :
 *  Returns             :
 *
 ******************************************************************************/
static BOOLEAN CheckForCAMCASystem (CA_DESCRIPTOR *CA_descriptor,
                                    BOOLEAN *other_CA_system_found)
{
    BOOLEAN ca_system_found = FALSE;
#ifdef CI_SUPPORT
    USHORT ca_system_id = 0;

    if (CA_descriptor != NULL)
    {
        ca_system_id = GET_USHORT(CA_descriptor->CA_system_ID);
        if (TRUE == CheckCamCaId (ca_system_id))
        {
            ca_system_found = TRUE;
        }
        else
        {
            *other_CA_system_found = TRUE;
        }
    }
#endif
    return ca_system_found;
}
#endif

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
    CA_DESCRIPTOR *default_CA_descriptor;
    CA_DESCRIPTOR *CA_descriptor;
    CA_DESCRIPTOR *passage_descriptor;
    COMPONENT *pcomponent;
    const PROGRAM_MAP_SECTION_HEADER *pmt_header;
    const DVB_ES_INFO *ES_info_header = {0};
    const UBYTE *ES_info;
    UBYTE * program_map_section ;
    UBYTE *    end_of_section;
    USHORT elementary_PID;
    USHORT program_info_length;
    USHORT ES_info_length = 0;
    USHORT component_index = 0;
    BOOLEAN outer_loop_scrambled_other = FALSE;
    BOOLEAN scrambled_other = FALSE;
    UBYTE *pdescriptor = NULL;
    UBYTE *end_of_descriptor = NULL;
    DESCRIPTOR_HEADER *p_descriptor_header;
    HANDLE requestTag = NULL;
    HANDLE streamListTag = NULL;
    ULONG requestBufferLen = 0;
    ULONG streamBufferLen = 0;
    ULONG request_identifier = 0;
    ULONG ca_descp_len  = 0;
    UBYTE length_index = 0;
    VG_SESSION *vg_session  = NULL;
    PMT_REQUEST_DATA pmt_request = {0};

    CASM_DBG ((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ParsePMT", "Entry"));

    do
    {
        if (pservice == NULL)
        {
            break;
        }
        if (!(((uintptr_t)pservice->pmt_handle & SUB_TABLE_AVAILABLE)))
        {
            break;
        }
        if((vg_session = VGSS_CASession_GetSessionObjectByXconnection ((ULONG)pservice->connection)) == NULL)
        {
            break;
        }

        /*Allocate memory for pmt request descriptor*/
        requestTag = CORE_MAlloc (MAX_PMT_REQ_DESCP_LEN);
        if (requestTag != NULL)
        {
            pmt_request.requestDescpBuffer = (UBYTE *) CORE_MLock (requestTag);
        }

        /*Allocate memory for stream list descriptor*/
        streamListTag = CORE_MAlloc (MAX_PMT_STREAM_REQ_DESCP_LEN);
        if (streamListTag != NULL)
        {
            pmt_request.streamListDescpBuffer = (UBYTE *) CORE_MLock (streamListTag);
        }

        if (pmt_request.requestDescpBuffer == NULL || pmt_request.streamListDescpBuffer == NULL)
        {
            CASM_DBG ((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ParsePMT", "Failed to allocate the memory"));
            break;
        }

        /*Reset allocated memory*/
        memset (pmt_request.requestDescpBuffer, 0, MAX_PMT_REQ_DESCP_LEN);
        memset (pmt_request.streamListDescpBuffer, 0, MAX_PMT_STREAM_REQ_DESCP_LEN);

        /*Reset number of ca condition identifiers*/
        ResetNumCaConditionIdentifiers (pservice);

        if ((program_map_section = CORE_LockSISubTable(pservice->pmt_handle)) != NULL)
        {
            pmt_header = (PROGRAM_MAP_SECTION_HEADER *)(void*)program_map_section;

            program_info_length = TRIM_USHORT(pmt_header->program_info_length, BITS_IN_PROGRAM_INFO_LENGTH);

            request_identifier = VGSS_GenerateRequestIdentifierForPMTRequest ();
            requestBufferLen += VGSS_ConstructRequestIdentifierDescpriptor (pmt_request.requestDescpBuffer,request_identifier);
            requestBufferLen += VGSS_ConstructServiceInfoDescp (&(pservice->dvb_reference),
                                                        &(pmt_request.requestDescpBuffer[requestBufferLen]));

            pdescriptor = (UBYTE*)pmt_header->outer_descriptors;
            end_of_descriptor = (UBYTE*)(pmt_header->outer_descriptors + program_info_length);

            while (pdescriptor < end_of_descriptor)
            {
                p_descriptor_header = (DESCRIPTOR_HEADER *)pdescriptor;

                if (p_descriptor_header->tag != DT_CA)
                {
                    pdescriptor += p_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;
                    continue;
                }

                default_CA_descriptor = (CA_DESCRIPTOR*)pdescriptor;

                if (default_CA_descriptor != NULL)
                {
                    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", "Found PMT outer loop CA descriptor..store it..."));

                    requestBufferLen += VGSS_ConstructMPEGCADescriptor (default_CA_descriptor,
                                                                      &(pmt_request.requestDescpBuffer[requestBufferLen]),
                                                                      (MAX_PMT_REQ_DESCP_LEN - requestBufferLen));
                }
                else
                {
                    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT",
                               "PMT outer loop CA descriptor is not Present ..check for inner loop CA descp"));
                }
                pdescriptor += p_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;

            }

            pmt_request.requestBufferLen = requestBufferLen;

            NotifyAPPForPMTUpdate (pservice);

            for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
            {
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
                    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT", "Elementary PID : %d", elementary_PID));

                    ca_descp_len = 0;

                    pmt_request.streamListDescpBuffer[streamBufferLen++] = VG_SESSION_GROUP_DESC_TAG;

                    /* remember the index so that actual length of group desc can be updated once the CA descriptor is found..*/
                    length_index = streamBufferLen;

                    pmt_request.streamListDescpBuffer[streamBufferLen++] = MAX_STREAM_DESC_LEN;

                    pcomponent->stream_type = GetCAStreamType(ES_info_header);

                    streamBufferLen += VGSS_ConstructStreamDescp (pcomponent->stream_action,
                                                                                       pcomponent->stream_type,
                                                                                       pcomponent->es_pid,
                                                                                       &(pmt_request.streamListDescpBuffer[streamBufferLen]));
#ifdef NSK2_NEXUS
                    /* As of now add Pid channel descriptor only for Video and Audio*/
                    if((CA_STREAM_TYPE_VIDEO_MASK == pcomponent->stream_type) || (CA_STREAM_TYPE_AUDIO_MASK == pcomponent->stream_type))
                    {
                        streamBufferLen += VGSS_ConstructPidChannelDescpriptor ((ULONG)pservice->connection,
                                                                                                   ES_info_header->stream_type,
                                                                                                   pcomponent->es_pid,
                                                                                                   &(pmt_request.streamListDescpBuffer[streamBufferLen]));
                        pmt_request.streamListDescpBuffer[length_index] += MAX_STREAM_DESC_LEN;
                    }
#endif
                    /*
                    * Prior to entry to FindCaDescriptor(), scrambled_other reset to
                    * result of previous search for CA descriptors in Program Map
                    * section's outer descriptor loop.
                    */
                    scrambled_other = outer_loop_scrambled_other;

                    pdescriptor =(UBYTE*) ES_info_header->descriptors;
                    end_of_descriptor = (UBYTE*) (ES_info_header->descriptors + ES_info_length);

                    while (pdescriptor < end_of_descriptor)
                    {
                        p_descriptor_header = (DESCRIPTOR_HEADER *)pdescriptor;

                        if (p_descriptor_header->tag != DT_CA)
                        {
                            pdescriptor += p_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;
                            continue;
                        }

                        CA_descriptor = (CA_DESCRIPTOR*)pdescriptor;

                        if (CA_descriptor  != NULL)
                        {
                            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParsePMT",
                              "Found PMT Inner loop CA descriptor..store it..."));

                            ca_descp_len = VGSS_ConstructMPEGCADescriptor (CA_descriptor,
                                                   &(pmt_request.streamListDescpBuffer[streamBufferLen]),
                                                   (MAX_PMT_STREAM_REQ_DESCP_LEN - streamBufferLen));

                            pmt_request.streamListDescpBuffer[length_index] += ca_descp_len;
                            streamBufferLen += ca_descp_len;

/* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
/* PURPOSE: To configure ECM and EMM PID when descrambler in SWTSP PLAY CHAIN */
#if defined(FEATURE_DAI_SDK_SWTSP) || defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
                            {
                                USHORT ca_pid = TRIM_USHORT(CA_descriptor->CA_PID, BITS_IN_CA_PID);

                                /* Set most specific PMT table CA descriptor ECM pid corresponding of ES component to core/shim */
                                if (CA_STREAM_TYPE_VIDEO_MASK == pcomponent->stream_type)
                                {
                                    CORE_CaSwtspConfigureCAPid (pcomponent->parent_service->connection,
                                                            ca_pid,
                                                            SWTSP_CA_PID_TYPE_VIDEO_ECM);
                                }
                                else if (CA_STREAM_TYPE_AUDIO_MASK == pcomponent->stream_type)
                                {
                                    CORE_CaSwtspConfigureCAPid (pcomponent->parent_service->connection,
                                                            ca_pid,
                                                            SWTSP_CA_PID_TYPE_AUDIO_ECM);
                                }

# if defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
/* CAUTION: In vg_mpeg_dvb.c projects, code not yet added to configure EMM in
 *          SWTSP chain so we error the build. If any project needs it, we need
 *          to add relevant code in NewCATDescriptor() and remove this error */
#error "IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN not yet supported in vg_mpeg_dvb.c !!"
#endif

                            }
#endif
/* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
                        }

                        pdescriptor += p_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;

                    }

                    scrambled_other = outer_loop_scrambled_other;

                    CA_descriptor   = FindOtherNDSCaDescriptor(ES_info_header->descriptors,
                                                               ES_info_length,&scrambled_other);

                    /*
                    * We've found the loop of the PMT that deals with this PID.
                    * We need to check if there is a Passage descriptor in the loop.
                    */
                    if ((passage_descriptor = FindPassageDescriptor(ES_info_header->descriptors,
                                                                                              ES_info_length)) != NULL)
                    {
                        /* Found a Passage descriptor. */
                        pcomponent->passage_pid = TRIM_USHORT(passage_descriptor->CA_PID, BITS_IN_PID);
                        CASM_DBG ((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                 "ParsePMT", "Found PassPid 0x%04X\n",
                                 pcomponent->passage_pid));
                    }
                    break;

                    }
                    else if (pcomponent->stream_action == VG_SESSION_STREAM_ACTION_REMOVE)
                    {
                        /* ULive01927855 - [CASM] STB crashes with no A/V on doing audio change for 2 or more services */
                        pmt_request.streamListDescpBuffer[streamBufferLen++] = VG_SESSION_GROUP_DESC_TAG;
                        pmt_request.streamListDescpBuffer[streamBufferLen++] = MAX_STREAM_DESC_LEN;

                        streamBufferLen += VGSS_ConstructStreamDescp(pcomponent->stream_action,
                                                                pcomponent->stream_type,
                                                                pcomponent->es_pid,
                                                                &(pmt_request.streamListDescpBuffer[streamBufferLen]));
                        break;
                    }

                    ES_info = ES_info_header->descriptors + ES_info_length;
                }
                pmt_request.streamListBufferLen = streamBufferLen;

            }

            /*Send PMT request to VG-Session*/
            vg_session->pmt_request_id =  request_identifier;

            MGW_MILESTONE_CASM_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 18", "Calling VGSS_SendPMTRequest xconnection %d", (ULONG)pservice->connection));

            (void)VGSS_SendPMTRequest(vg_session, &pmt_request);

            /* UNLOCK PMT SUB-TABLE */
            CORE_UnlockSISubTable(pservice->pmt_handle);
            RemoveCompEntryForUnAvailableEsPids(pservice);
        }

    }while(0);

    /*Free the memory*/
    if (requestTag)
    {
        CORE_MFree (requestTag);
    }

    if(streamListTag)
    {
        CORE_MFree (streamListTag);
    }

    CASM_DBG ((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ParsePMT", "Exit"));
}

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
static void ProcessClearModePermission(PMT_RESPONSE *pmt_resp,SERVICE *pservice)
{
    BOOLEAN viewing_allowed = FALSE;
    BOOLEAN subscription_present = TRUE;
    USHORT indx = 0;

    /*temp_clear_mode_viewing_allowed variable will be set temporarily to ignore clearbit value for FTA content to view */
    if((clear_mode_viewing_allowed) || (temp_clear_mode_viewing_allowed) || (pservice->ca_condition_flag != VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG && pservice->ca_condition_flag != VG_SESSION_CA_SOURCE_CLEAR_FLAG))
    {
#ifdef MONITOR_SUBSCRIPTION_STATUS
        /* CQ 773123 */
        if(GetSubscriptionStatus() != OK)
        {
            subscription_present = FALSE;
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
        for (indx = 0 ; indx < pmt_resp->num_streams ; indx++)
        {
            if((subscription_present == TRUE) || (TRUE == IsWhitelistedService(pservice)))
            {
                CORE_CaStartDecoding(pmt_resp->xconnection, pmt_resp->streams[indx].es_pid);
                viewing_allowed = TRUE;
            }
            else
            {
                CORE_CaStopDecoding(pmt_resp->xconnection, pmt_resp->streams[indx].es_pid);
            }
        }
    }
    else
    {
        for (indx = 0 ; indx < pmt_resp->num_streams ; indx++)
        {
            if(TRUE == IsViewingPermitted(pmt_resp->xconnection, pservice, &pmt_resp->streams[indx]))
            {
                CORE_CaStartDecoding(pmt_resp->xconnection, pmt_resp->streams[indx].es_pid);
                /* In case of enhanced interactive service we will allow only dsmcc component if ALLOW_CLEAR_DSMCC
                is defined. Still we need to post OSD8 as AV is bllocked. Same for teletext also*/
                if(FALSE == IsClearModeOSDRequiredForEnhancedServices(pservice,&pmt_resp->streams[indx]))
                {
                    viewing_allowed = TRUE;
                }
            }
            else
            {
                CORE_CaStopDecoding(pmt_resp->xconnection, pmt_resp->streams[indx].es_pid);
            }
        }
    }
#ifdef DISPLAY_CLEAR_MODE_OSD
    if((pservice->x_operation != STREAM_OP_RECORD) &&
        (pservice->x_operation != STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE))
    {
        if(viewing_allowed)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessClearModePermission", "VIEWING_PERMITTED"));
            ProcessClearModeOsd(pservice->connection,VIEWING_PERMITTED);
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessClearModePermission", "VIEWING_PROHIBITED"));
            ProcessClearModeOsd(pservice->connection,VIEWING_PROHIBITED);
        }
    }
#endif
}

/******************************************************************************
 *
 *  Function Name: GetCASystemId
 *  Description     :
 *  Parameter       :
 *  Changes         :none
 *  Returns          :none
 *
 ******************************************************************************/
USHORT GetCASystemId(void)
{
    return CA_system.id;
}

/******************************************************************************
 *
 *  Function Name: SetCASystemId
 *  Description     :
 *  Parameter       :
 *
 *  Changes         :none
 *  Returns          :none
 *
 ******************************************************************************/
void SetCASystemId(USHORT ca_system_id)
{
    CA_system.id = ca_system_id;

	/* ULive01947020 - NVRAM reset is not happening thru NVRAM reset card*/
    if (NDS_SPECIAL_CASID_ONES == ca_system_id)
    {
          /* clears NVRAM to specified value */
          NCIEraseNdsNvram(ONES);
    }
}

/******************************************************************************
 *
 *  Function Name: ActionForceDisableCAT
 *  Description     :
 *  Parameter       :
 *
 *  Changes         :none
 *  Returns          :none
 *
 ******************************************************************************/
/*For the  EMM Reception Problem after IP to satellite Mode*/
void ActionForceDisableCAT(void *payload)
{
    payload = payload;
}

/******************************************************************************
 *
 *  Function Name: CA_ProcessCATTable
 *  Description     :
 *  Parameter       :
 *
 *  Changes         :none
 *  Returns          :none
 *
 ******************************************************************************/
void CA_ProcessCATTable(HANDLE handle)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ProcessCATable", "Post Event CA_EV_CAT_STATUS to CASM task"));

    /* CALLED IN CORE (DBMAN) TASK */
    OSQPostPayload(CASM_EV_QUEUE, CA_EV_CAT_STATUS, &handle, sizeof(handle));
}

/******************************************************************************
 *
 *  Function Name: ActionCATStatus
 *  Parameter       :
 *
 *  Changes         :none
 *  Returns          :none
 *
 ******************************************************************************/
void ActionCATStatus(void *payload)
{
    HANDLE handle = *(HANDLE *)payload;
    ULONG xconnection = 0;

    xconnection = CORE_GetXconnectionBySubTableHandle (handle);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCATStatus",
                       "xconnection: %d", xconnection));

    NewCATDescriptor(handle, xconnection);

}

/******************************************************************************
 *
 *  Function Name: NewCATDescriptor
 *  Parameter       :
 *
 *  Changes         :none
 *  Returns          :none
 *
 ******************************************************************************/
static void NewCATDescriptor(HANDLE cat_handle, ULONG xconnection)
{
   CONDITIONAL_ACCESS_HEADER *ca_header;
   CA_DESCRIPTOR *CA_descriptor = NULL;
   USHORT section_length, descriptors_length;
   UBYTE *conditional_access_section;
   UBYTE *cat_request_descp = NULL;
   ULONG cat_request_length = 0;
   UBYTE *p_descriptor = NULL;
   BOOLEAN ca_descp_found = FALSE;
   DESCRIPTOR_HEADER *p_descriptor_header;
   const UBYTE *end_of_descriptor = NULL;
   ULONG descp_len = 0;
   HANDLE cat_request_tag = NULL;
   /* first lock CA table */

   cat_request_tag = CORE_MAlloc (MAX_CAT_REQUEST_DESCP_LEN);

   if (cat_request_tag != NULL)
   {
      cat_request_descp = CORE_MLock (cat_request_tag);
   }

   if(((conditional_access_section = CORE_LockSISubTable(cat_handle)) != NULL) &&
           (cat_request_descp != NULL))
   {
      CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewCATDescriptor",
                             "conditional_access_section Not NULL"));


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

         p_descriptor = ca_header->descriptors;
         end_of_descriptor = ca_header->descriptors+descriptors_length;

         while (p_descriptor < end_of_descriptor)
         {
            p_descriptor_header = (DESCRIPTOR_HEADER *)p_descriptor;

            if (p_descriptor_header->tag == DT_CA)
            {
               CA_descriptor =(CA_DESCRIPTOR*)p_descriptor;

               ca_descp_found = TRUE;

               descp_len = VGSS_ConstructMPEGCADescriptor ( CA_descriptor,
                                                           &cat_request_descp[cat_request_length],
                                                         (MAX_CAT_REQUEST_DESCP_LEN -descp_len));

               /* ULive01926376 - Coding error in Constructing MPEGCA Descriptor */
               cat_request_length += descp_len;
            }
            /* advance pointer to next descriptor in descriptor loop */
            p_descriptor += p_descriptor_header->length + SIZEOF_DESCRIPTOR_HEADER;
         }

         conditional_access_section = CORE_NextSISubTableSection(cat_handle);
      }
      /* release CA table */
      CORE_UnlockSISubTable(cat_handle);
   }

   CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewCATDescriptor", "cat_req_len : %d",
                  cat_request_length));

   if (ca_descp_found)
   {
      (void)VGSS_SendCATRequest (xconnection, cat_request_descp, cat_request_length);
   }

   if (cat_request_tag != NULL)
   {
      CORE_MFree (cat_request_tag);
   }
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
    SERVICE *pservice = NULL;
	COMPONENT *pcomponent = NULL;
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
                   if ((pservice->ca_condition_flag != VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG) &&
                          (pservice->ca_condition_flag != VG_SESSION_CA_SOURCE_CLEAR_FLAG))
                   {
                       for (pcomponent = pservice->components; pcomponent; pcomponent = pcomponent->next)
                       {
                           if(pcomponent->stream_status == SCRAMBLED)
                           {
                              *scrambledStreams |= pcomponent->stream_type;
                           }
                       }
                    }
                    else
                    {
                       VG_SESSION *vg_session  = NULL;

                       vg_session = VGSS_CASession_GetSessionObjectByXconnection((ULONG)connection);

                       if (vg_session != NULL)
                       {
                           if ((vg_session->sessionType == SESSION_TYPE_DRM_PLAYBACK)&&(vg_session->drm_protected == TRUE))
                           {
                              *scrambledStreams |= TRUE;
                           }
                       }
                    }

                    CASM_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "isCurrentServiceScrambled", "scrambledStreams 0x%X",*scrambledStreams));
                    break;
                 }
             }
       }

    }

    if (pservice == NULL)
    {
       CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "isCurrentServiceScrambled",
           "Failed to Get service information"));
       status = GCA_NOT_AVAILABLE;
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
    return (STREAM_OP_PLAY_LIVE);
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

    if ((ca_system_id >= NDS_CA_SYSTEM_ID_LOW) && (ca_system_id <= NDS_CA_SYSTEM_ID_HIGH))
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
 *  Parameters    : pservice - pointing to service
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void NotifyAPPForPMTUpdate(SERVICE *pservice)
{
    PL_CA_NEW_PMT_UPDATE app_payload;
    SERVICE_REF *service_ref = &pservice->dvb_reference;

    /* PMT notification is only for xconnection using
    * the decoder i.e., being viewed, this xconnection
    * is needed.
    */
    if( ( pservice->x_operation == STREAM_OP_PLAY_LIVE )||
    ( pservice->x_operation == STREAM_OP_PLAY_BACK )||
    (pservice->x_operation == STREAM_OP_OTT_PLAY_LIVE))
    {

        app_payload.xconnection   = pservice->connection;

        app_payload.event_ref.service_id            = service_ref->service_id;
        app_payload.event_ref.transport_stream_id   = service_ref->xponder_id;
        app_payload.event_ref.original_network_id   = service_ref->network_id;
        app_payload.event_ref.event_id              = 0;

        /*Send the event to App to indicate arrival of new PMT. */
        CaOsEventSendToApp(EV_CA_NEW_PMT_UPDATE, &app_payload, sizeof(PL_CA_NEW_PMT_UPDATE));
    }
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
#endif /* #ifdef CI_SUPPORT */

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
    /*ON SC insertion, With VG-Session support ON, MW do not have to send the PMT authorisation
    request to VGV, VGV itself notifies about the streams authorisation status to MW*/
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
    ULONG temp_var = (ULONG)SM_TDT_RECEIVED|(ULONG)SM_PPV_CONFIG_RECEIVED;

    service_bitmap_info.number_of_service_bitmap_blocks = number_of_service_bitmap_blocks;
    service_bitmap_info.service_bitmap_block_record_length = service_bitmap_block_record_length;

    f_subscription_mon_status|=(ULONG)SM_PPV_CONFIG_RECEIVED;

    if((f_subscription_mon_status&temp_var) == temp_var)
    {
        ReadSlotandSetAlarm();
    }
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

    USHORT slot_id = 0;
    GCA_STATUS status =  GCA_NOT_AVAILABLE;
    UBYTE uni_buffer[256];

    *service_subscription_status  = CA_INVALID_SUBSCRIPTION;

    /*
     * As of now, the bitmap length is 32 bytes.One byte can represent 0-7 service.
     * So, 1 slot can accomdate subscription information for 256 (0-255)ca service.
     * So divide ca_service_id by 256 to get slot id corresponds to it.
     */

    slot_id = ca_service_id / (ULONG)256;

    status = GetSubscriptionStatusFromSlot(
                        slot_id, uni_buffer, service_subscription_status, ca_service_id);

   return status;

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
static BOOLEAN IsViewingPermitted(ULONG xconnection, SERVICE * pservice, STREAM_INFO *stream)
{
    BOOLEAN ret_value = FALSE;
    VG_SESSION *p_vg_session = NULL;

    /*In case of DRM Recording do not allow any recording to happen if DRM is not authrize.
    But for CA recording if it is DSMCC or teletext allow viewing.
    In future, if case arise for allowing clear recording even if DRM not aurhotize, we need to revisit the code */

    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(xconnection);
    if(p_vg_session != NULL)
    {
        if(
           ((p_vg_session->sessionType == SESSION_TYPE_RECORD)
           /* Check if it is a third party encrypted service */
           /* In that case it is up to the CAM to take the control of the stream and MMI */
#ifdef CI_SUPPORT
#ifndef BLOCK_CI_SERVICES_IF_CLEARMODE_BIT_NOT_SET
           || (IsCamCaPresent() == TRUE)
#endif
#endif /*CI_SUPPORT*/
#ifdef ALLOW_CLEAR_DSMCC
          || (stream->streamtype == CA_STREAM_TYPE_DSMCC_MASK)
#endif
#ifdef ALLOW_CLEAR_TELETEXT
          || (stream->streamtype == CA_STREAM_TYPE_TELETXT_MASK)
#endif /* If Teletext is FTA, allow to display */
#ifdef ALLOW_CLEAR_SUBTITLE
          || (stream->streamtype == CA_STREAM_TYPE_TELETXT_MASK)
#endif /* If Subtitle is FTA, allow to display */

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
    }
    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "IsViewingPermitted()",
              "Exiting ret_val = %s ",ret_value==TRUE?"TRUE":"FALSE"));

    return ret_value;
}

#if (defined (ALLOW_CLEAR_DSMCC) || defined (ALLOW_CLEAR_TELETEXT) || defined (ALLOW_CLEAR_SUBTITLE))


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
 *                             Same for ALLOW_CLEAR_TELETEXT and ALLOW_CLEAR_SUBTITLE also
 *  Parameters        : pservice,stream
 *  Changes            :
 *  Returns             : TRUE if required else FALSE
 *
 ******************************************************************************/
static BOOLEAN IsClearModeOSDRequiredForEnhancedServices(SERVICE *pservice,STREAM_INFO *stream)
{

    BOOLEAN ret_value = FALSE;

#ifdef ALLOW_CLEAR_DSMCC
		  if ((stream->streamtype == CA_STREAM_TYPE_DSMCC_MASK) &&
            (GetNumOfComponents(pservice) > 1) &&
            ((pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_CLEAR_FLAG) ||
		 	(pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG)) &&
            (FALSE == CaGetControlClearModePermission()))
            {
            /* CQ958176 - Check if FTA is required to be viewed. */
                ret_value = TRUE;
			}
#endif
#ifdef ALLOW_CLEAR_TELETEXT
		 if((stream->streamtype == CA_STREAM_TYPE_TELETXT_MASK) &&
            (GetNumOfComponents(pservice) > 1) &&
            ((pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_CLEAR_FLAG) ||
		 	(pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG)) &&
            (FALSE == CaGetControlClearModePermission()))
            {
            /* CQ958176 - Check if FTA is required to be viewed. */
                ret_value = TRUE;
			}
#endif/* If Teletext is FTA, allow to display */
#ifdef ALLOW_CLEAR_SUBTITLE
         if ((stream->streamtype == CA_STREAM_TYPE_SUBTITLES_MASK) &&
           (GetNumOfComponents(pservice) > 1) &&
           ((pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_CLEAR_FLAG) ||
           (pservice->ca_condition_flag == VG_SESSION_CA_SOURCE_PSEUDO_CLEAR_FLAG)) &&
           (FALSE == CaGetControlClearModePermission()))
           {
           /* CQ958176 - Check if FTA is required to be viewed. */
                ret_value = TRUE;
           }
#endif/* If Subtitle is FTA, allow to display */

    CASM_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "IsClearModeOSDRequiredForEnhancedServices()",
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
        CASM_DBG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "ReadSlotandSetAlarm",
                  "Alarm already set with tag 0x%x ",(int)f_alarm_cb_handle));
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

