/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : System
*  File Name           : corehdi.c
*  Author              : Jon Taylor
*  Originated          :
*
*  Description         : Provides an interface between HDI and CORE
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.38  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:57:26  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#include "hdicore.h"
#include "hdidrive.h"
#ifdef CDI
#include "hdishim_pvr.h"
#ifdef ENABLE_KAROKE_ZERO_TOLERANCE_FIX
#include "hdishim_av.h"
#endif /* ENABLE_KAROKE_ZERO_TOLERANCE_FIX */
#include "shim_ip.h"
#include "hdishim_common.h"
#ifdef ENABLE_VOICE_RECOGNITION
#include "hdishim_genericrw.h"
#endif
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "apiusrio.h"
#ifdef ENABLE_VOICE_RECOGNITION
#include "api_voice_recog.h"
#endif

/* Intramodule includes */
#include "coretask.h"
#include "corehdi.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "in_modem.h"
#include "coredbg.h"
#include "ipevent.h"

#ifdef HDTV
/* Intramodule includes */
#include "ed_edid.h"
#include "hdtv.h"       /* Requires apihdtv.h */
#include "svmevent.h"
#endif

#ifdef TEMPERATURE_CONTROL
#include "svmdiags.h"
#endif

#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#include "eitscfl.h"
#endif
#include "keyhandling.h"
#ifdef DEBUG_OVER_IP_USED
#include "keylog.h"
#endif /* DEBUG_OVER_IP_USED */

#ifdef ENABLE_VOICE_RECOGNITION
#include "voicerecogtask.h"
#include "voicerf4ceevent.h"
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef FEATURE_CMAF_2_0
/*send the key event to graphics*/
#include "apigfxkeyevent.h"
#endif

#ifdef ENABLE_VC_SUPPORT
#include "vcapi.h"
#include "vctask.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

static enum st_status self_test_status = ST_DISABLED;

#ifdef HDTV
/* E-EDID buffer memory - Circular Buffer */
#define MAX_EEDID_BUFFERS 5
static UBYTE f_eedid_buffer[MAX_EEDID_BUFFERS][EEDID_BLOCK_SIZE];
static UBYTE f_eedid_buffer_index = 0;
#endif

#ifdef ENABLE_RF_RCU_SUPPORT
static STATUS COREMapValidationResult(HDI_RF4CE_DEVICE_PAIRING_STATUS hdi_pairing_status, RF_DEVICE_PAIRING_STATUS* pairing_status);
#endif

extern STATUS CreateCallerIDPayload(PL_CALLER_ID_DETAILS *api_pl_ptr,
                             HDI_PL_CALLER_ID_DETAILS *hdi_pl_ptr);

extern void HandleSectionAcquired(OSMsg *msg,OS_EVENT **qevent, UBYTE *qdest_id, ULONG *qmsg_ev, BOOLEAN *is_handled, BOOLEAN *is_required, STATUS *post_status );

#ifdef EITSC_FAST_LOAD_DEBUG
extern STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service, USHORT *ch_no, TABLE_TYPE table);
#endif
extern OS_EVENT *Modem_Control_Queue;
extern DISEQC_SWITCH_MODE GetDiSEqCSwitchMode(void);

extern void FreeSectionBuffer(TAG section);

#ifdef ENABLE_EVENT_PROFILING

#define NUMBER_OF_MODULES_TO_CHECK (5)

void CheckAnyEventIsTakingMoreTime (void)
{
    EVENT_PROFILING *list_of_modules[ NUMBER_OF_MODULES_TO_CHECK ] =
        {
            &db_event_profile,
            &svc_event_profile,
            &plb_event_profile,
            &rec_event_profile,
            &casm_event_profile
        };
    char *module_names[NUMBER_OF_MODULES_TO_CHECK] = { "DBM", "SVM", "PLB", "REC", "CASM" };
    BOOLEAN print_event_profile = FALSE;
    UBYTE loop;
    ULONG time_in;


    for (loop = 0; loop < NUMBER_OF_MODULES_TO_CHECK; loop++)
    {

        if(list_of_modules[loop] != NULL)
        {
            time_in = list_of_modules[loop]->event_list[list_of_modules[loop]->event_index].time_in;

            if(time_in != 0 &&
            list_of_modules[loop]->event_list[list_of_modules[loop]->event_index].time_processed == 0 &&
            (OSTimeGet() - time_in) > MAX_EVENT_PROCESSING_TIME )
            {
                print_event_profile =TRUE;

                CoreDebug( "EVENT_PROFILE - at[%u] CheckAnyEventIsTakingMoreTime %s Task is taking more time to process event 0x%X id %d time taken %d",
                                            OSTimeGet(),
                                            module_names[loop],
                                            list_of_modules[loop]->event_list[list_of_modules[loop]->event_index].event,
                                            list_of_modules[loop]->event_index,
                                            (OSTimeGet() - list_of_modules[loop]->event_list[list_of_modules[loop]->event_index].time_in));
            }
        }
    }

    if(print_event_profile)
    {
#if 0
        COREPrintEventProfiling();
#endif /* 0 */
    }
}

static void PrintEventProfilingInfo(EVENT_PROFILING *event_profiling)
{
    int i = 0;

    if (event_profiling->max_event == 0)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintEventProfilingInfo","%s: Event profiling is disabled for %s (Update coredbg.h to enable the event profiling)",
                    event_profiling->task_name,
                    event_profiling->task_name));
    }
    else
    {

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintEventProfilingInfo","%s: Circular buffer current index: %d, maximum index value: %d",
                        event_profiling->task_name,
                        event_profiling->event_index,
                        event_profiling->max_event));

        i = event_profiling->event_index + 1;
        if (i == event_profiling->max_event)
            i = 0;

        while(1)
        {
            if ((event_profiling->event_list[i].event != 0)&&((event_profiling->event_list[i].time_processed - event_profiling->event_list[i].time_in) != 0))
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintEventProfilingInfo","%s: EVENTS[%d]: 0x%X at %d out %d Diff: %d",
                event_profiling->task_name,
                i,
                event_profiling->event_list[i].event,
                event_profiling->event_list[i].time_in,
                event_profiling->event_list[i].time_processed,
                (event_profiling->event_list[i].time_processed - event_profiling->event_list[i].time_in)));
            }

            if (i == event_profiling->event_index)
                break;

            i++;
            if (i == event_profiling->max_event)
                i = 0;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : COREPrintEventProfiling
 *  Description   : Prints the event profile for various core task.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void COREPrintEventProfiling()
{
    PrintEventProfilingInfo(&db_event_profile);    /* dbmanger.c */
    PrintEventProfilingInfo(&mf_event_profile);    /* smem.c     */
    PrintEventProfilingInfo(&svc_event_profile);   /* svmtask.c  */
    PrintEventProfilingInfo(&plb_event_profile);   /* plbtask.c  */
    PrintEventProfilingInfo(&rec_event_profile);   /* rectask.c  */
    PrintEventProfilingInfo(&lsd_event_profile);   /* low_spd.c  */
    PrintEventProfilingInfo(&dld_event_profile);   /* ndldtask.c */
#ifdef ENABLE_SUBT_SUPPORT
    PrintEventProfilingInfo(&sub_event_profile);   /* subtask.c  */
    PrintEventProfilingInfo(&sdf_event_profile);   /* sdftask.c  */
#endif /* ENABLE_SUBT_SUPPORT */
    PrintEventProfilingInfo(&pes_event_profile);   /* stpes.c    */
    PrintEventProfilingInfo(&casm_event_profile);  /* casmtask.c */
    PrintEventProfilingInfo(&app_event_profile);   /* engine.c   */
}
#endif /* ENABLE_EVENT_PROFILING */


/*******************************************************************************
 *
 *  Function Name : ActivateSelfTest
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

HDI_STATUS COREActivateProductionTest (void)
{
    self_test_status = ST_ENABLED;
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : GetSelfTestStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

enum st_status GetSelfTestStatus(void)
{
    return (self_test_status);
}

#ifdef ENABLE_RF_RCU_SUPPORT
/*******************************************************************************
 *
 *  Function Name : COREMapValidationResult
 *  Description   : Maps the HDI pairing status to CORE pairing status
 *  Parameters    : hdi_pairing_status - HDI pairing status , pairing_status - mapped pairing status
 *  Returns       : OK,NOT_OK
 *
 ******************************************************************************/
static STATUS COREMapValidationResult(HDI_RF4CE_DEVICE_PAIRING_STATUS hdi_pairing_status, RF_DEVICE_PAIRING_STATUS* pairing_status)
{
    STATUS ret_val = OK;

    switch((ULONG)hdi_pairing_status)
    {
        case HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_SUCCESS;
        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_TIMEOUT:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_TIMEOUT;

        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_FAILURE:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_FAILURE;

        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_COLLISION:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_COLLISION;

        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_ABORT:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_ABORT;

        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_FULL_ABORT:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_FULL_ABORT;
        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_PENDING:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_PENDING;
        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_DUPLICATE_PAIR_FOUND:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_DUPLICATE_DEVICE_FOUND;
        }
        break;

        case HDI_RF4CE_DEVICE_PAIRING_STATUS_MULTIPLE_DEVICE_FOUND:
        {
            *pairing_status = RF_DEVICE_PAIRING_STATUS_MULTIPLE_DEVICE_FOUND;
        }
        break;

        default:
        {
            ret_val = NOT_OK;
        }
        break;
    }
    return ret_val;
}
#endif /* ENABLE_RF_RCU_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : OSQPostToCore
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
  STATUS status = OK;
  OSMsg *msg;
  UBYTE err;
  static BOOLEAN modem_power_on = TRUE;
  HDI_PL_SECTION_ACQUIRED_XT *pld;
  BOOLEAN acm_dev_attach = FALSE;
  BOOLEAN is_handled = TRUE;
  BOOLEAN is_required = FALSE;
  OS_EVENT *qmsg_event;
  UBYTE qdest_id;
  ULONG qmsg_ev;
#ifdef FEATURE_CMAF_2_0
  GfxKeyEventInfo keyInfo = {event, payload, payload_size,0UL};
#endif

#ifdef ENABLE_RF_RCU_SUPPORT
  HDI_PL_RF4CE_DEVICE_PAIRING_INFO *hdi_pl_rf_device_pairing_info = NULL;
  PL_RF_DEVICE_PAIRING_INFO *api_pl_rf_device_pairing_info = NULL;
  HDI_PL_RF4CE_DEVICE_PAIRING_STATUS *hdi_pl_rf_device_pairing_status = NULL;
  HDI_PL_RF4CE_DEVICE_UNPAIRING_STATUS *hdi_pl_rf_device_unpairing_status = NULL;
  PL_RF_DEVICE_PAIRING_STATUS *api_pl_rf_device_pairing_status = NULL;
  PL_RF_DEVICE_UNPAIRING_STATUS *api_pl_rf_device_unpairing_status = NULL;
  HDI_PL_RF4CE_DEVICE_BATTERY_INFO *hdi_pl_rf_device_battery_info = NULL;
  PL_RF_DEVICE_BATTERY_INFO *api_pl_rf_device_battery_info = NULL;
  HDI_PL_RF4CE_RESET_STATUS *hdi_pl_rf_reset_status = NULL;
  PL_RF_RESET_STATUS *api_pl_rf_reset_status = NULL;
#endif /* ENABLE_RF_RCU_SUPPORT */
#ifdef FEATURE_EMS_TEST_FRAME_WORK
  EMS_SRV_MSG             ems_msg={0};
#endif

/*For Android Droid build, redirects all events to droid to handle test cases*/
#ifdef ENABLE_ANDROID_DROID_SETUP
    if (DROID_EV_QUEUE)
    {
    	PostMessageToDroidTestSuite(event, payload, payload_size);
    	return OK;
    }
#endif //ENABLE_ANDROID_DROID_SETUP

  if(IskeyEvent(event) == TRUE)
  {
    if (FALSE == IsIRKeyDisabled(event))
    {
       /*
        In case of CMAF, the keys have to be posted to graphics component to be handled.
        For debuggins purpose involving Auto key posting, we post the Key to Keyhandling
        & handle it there.
        */
        #if defined (FEATURE_CMAF_2_0) && !defined (ENABLE_AUTOMATIC_KEY_POSTING) && defined(ENABLE_DV3_OPENGL_MULTI_PROC_MODE)
             keyInfo.key_origin = KEY_ORIGIN_SHIM;
             status = APIGFXKeyEvent_NofityEvent(&keyInfo);
#ifdef ENABLE_VC_SUPPORT
             VC_HandleKeyEventWrapper(payload);
#endif
        #else
             status = KH_HandleKey(event, payload, payload_size, KEY_ORIGIN_SHIM);
        #endif
    }
    else
    {
        /* Dont process the keys. Just block it */
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "OSQPostToCore", "IR Key Blocked!!!"));
    }

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning() && (((PL_KEY_HCI* )payload)->key_state == KEY_DOWN))
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_KEY_POST;
        ems_msg.info.key_info.key_event = ((PL_KEY_HCI* )payload)->key_event;
        ems_msg.info.key_info.input_source = ((PL_KEY_HCI* )payload)->input_source;
        EMS_SRV_SendMessage(&ems_msg);
    }
#endif
  }
  else
  {
    /* CQ394039-GET and DBS projects faced an issue of many components not able
       to get the message buffer sometimes for posting events as OSGetMsgBuffer
       is used commonly across all components and most of the message buffers are
       used for driver events. OSGetDriverMsgBuffer will be used for getting
       message buffer from pool allocated for driver. This is used currently for
       CDI projects and will be extended in future for HDI projects if all Kernels
       of HDI projects either support or stub OSGetDriverMsgBuffer functionality.
       */
#ifdef CDI
    msg = OSGetDriverMsgBuffer(payload_size, &err);
#else
    msg = OSGetMsgBuffer(payload_size, &err);
#endif

    if (err == OS_NO_ERR)
    {
      memcpy(msg->msg_pl, payload, payload_size);

      if (self_test_status == ST_ENABLED)
      {
        /* Re-direct to selftest task */
        status = OSQPost(STT_EV_QUEUE, msg, OSGetTaskID(), STT_TASK, event);
        /* check for non-posting at end for efficiency */
      }
      else
      {
        /* Direct to real task */
        switch (event)
        {
#ifdef ENABLE_KAROKE_ZERO_TOLERANCE_FIX
        /* CQ 1929970 - To handle Karaoke sync issue need to notfiy signal loss to XTV without any delay */
        case HDI_EV_SAT_FRONT_END_NO_SIGNAL:
                  status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_SAT_FRONT_END_NO_SIGNAL);
              break;
#endif /* ENABLE_KAROKE_ZERO_TOLERANCE_FIX */
        /* RF front end */
        case HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT:
#ifdef ENABLE_SATCR_SUPPORT
              if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())|| (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
              {
                  status = OSQPost(SATCR_EV_QUEUE, msg, OSGetTaskID(), SATCR_TASK, HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT);
              }
              else
#endif /*ENABLE_SATCR_SUPPORT */
              {
                  status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT);
              }
              break;
        case HDI_EV_SAT_FRONT_END_LOCKED_XT:
#ifdef ENABLE_SATCR_SUPPORT
              if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())|| (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
              {
                  status = OSQPost(SATCR_EV_QUEUE, msg, OSGetTaskID(), SATCR_TASK, HDI_EV_SAT_FRONT_END_LOCKED_XT);
              }
              else
#endif /* ENABLE_SATCR_SUPPORT */
              {
                  status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_SAT_FRONT_END_LOCKED_XT);
              }
              break;
#ifdef ENABLE_DCSS_REPROGRAMMING
        case HDI_EV_SAT_FRONT_END_SMATV_CARRIER_STATUS:
            status = OSQPost(DCSS_EV_QUEUE, msg, OSGetTaskID(), DCSS_REPROGRAM_TASK, HDI_EV_SAT_FRONT_END_SMATV_CARRIER_STATUS);
            break;
#endif
        case HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT);
              break;
        case HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT);
              break;

        /* DTTV front end */
        case HDI_EV_DTTV_FRONT_END_NOT_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_DTTV_FRONT_END_NOT_LOCKED_XT);
              break;
        case HDI_EV_DTTV_FRONT_END_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_DTTV_FRONT_END_LOCKED_XT);
              break;

        /* cable front end */
        case HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT);
              break;
        case HDI_EV_CABLE_FRONT_END_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_CABLE_FRONT_END_LOCKED_XT);
              break;

        /* analogue cable front end */
        case HDI_EV_ANALOGUE_FE_NOT_LOCKED:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_ANALOGUE_FE_NOT_LOCKED);
              break;
        case HDI_EV_ANALOGUE_FE_LOCKED:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_ANALOGUE_FE_LOCKED);
              break;
/* GET - IP  CQ1134276, these events are according to HDI4 IP Frontend support specification */
#ifdef CDI
        case HDI_EV_IP_FRONT_END_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_IP_FRONT_END_LOCKED_XT);
              break;
        case HDI_EV_IP_FRONT_END_NOT_LOCKED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_IP_FRONT_END_NOT_LOCKED_XT);
              break;
#endif /* CDI */
/* GET - IP  CQ1134276 */

        /* demultiplexer */

        case HDI_EV_PES_PACKET_COMPLETE_XT:
            status = OSQPost(PES_EV_QUEUE, msg, OSGetTaskID(), PES_TASK, HDI_EV_PES_PACKET_COMPLETE_XT);
            break;
        case HDI_EV_PES_PACKET_CORRUPT_XT:
            status = OSQPost(PES_EV_QUEUE, msg, OSGetTaskID(), PES_TASK, HDI_EV_PES_PACKET_CORRUPT_XT);
            break;

#ifdef ENABLE_TTML_SUBTITLES
        case HDISHIM_EV_CLEAR_TTML_DEVICE:
            status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, SVM_EV_CLEAR_TTML_DEVICE);
            break;
#endif

     /* mpeg section reception */

        case HDI_EV_SECTION_ACQUIRED_XT:

        /* This status is used to run thru' all the validation functions.
         * As long as status = ILLEGAL_PARAMETER, it means no one has consumed
         * this section. */
        status = ILLEGAL_PARAMETER;

        HandleSectionAcquired(msg, &qmsg_event, &qdest_id, &qmsg_ev, &is_handled, &is_required, &status);

        if ((TRUE == is_handled) && (TRUE == is_required))
        {
            status = OSQPost(qmsg_event, msg, OSGetTaskID(), qdest_id, qmsg_ev);
            if(status != OS_NO_ERR)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "OSQPostToCore", "SUSPICIOUS!!!Posting Section failed with %u", status));
            }
        }
        else if(FALSE == is_handled)
        {
            status = OSQPost(DBM_EV_QUEUE, msg, OSGetTaskID(), DBM_TASK, HDI_EV_SECTION_ACQUIRED_XT);
            if(status != OS_NO_ERR)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "OSQPostToCore", "SUSPICIOUS!!!Posting Section failed with %u", status));
            }

        }

        if (status != OS_NO_ERR)
        {
            pld = (HDI_PL_SECTION_ACQUIRED_XT *)msg->msg_pl;
            /* The sections not posted to DBM should be freed. This is done by posting event to
            Memory free task; thus, avoiding the Driver task (high priority task) from
            handling the freeing of the sections. Forcing Driver task to free the huge number
            of unwanted sections would be a blocking call. */
            FreeSectionBuffer(pld->section_buffer_id);

            /* The msg buffer needs to be freed here itself,since status will be set to OS_NO_ERR in this block so that
            ERR status should not be sent to Drivers. */
            OSFreeMsgBuffer(msg);
            status = OS_NO_ERR;
        }
        break;

        case HDI_EV_SECTION_CORRUPTED_XT:
              status = OSQPost(DBM_EV_QUEUE, msg, OSGetTaskID(), DBM_TASK, HDI_EV_SECTION_CORRUPTED_XT);
              break;
        case HDI_EV_NO_SECTION_BUFFER_XT:
              status = OSQPost(DBM_EV_QUEUE, msg, OSGetTaskID(), DBM_TASK, HDI_EV_NO_SECTION_BUFFER_XT);
              break;
        case HDI_EV_SECTION_VERSION_UNCHANGED_XT:
              status = OSQPost(DBM_EV_QUEUE, msg, OSGetTaskID(), DBM_TASK, HDI_EV_SECTION_VERSION_UNCHANGED_XT);
              break;

        /* video */
#ifdef HDTV
        case HDI_EV_HDMI_DVI_HOTPLUG_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_HDMI_DVI_HOTPLUG_XT);
              break;
        case HDI_EV_HDCP_STATUS_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_HDCP_STATUS_XT);
              break;
        case HDI_EV_COPY_PROTECTION_STATUS_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_COPY_PROTECTION_STATUS_XT);
              break;
#endif
        case HDI_EV_VIDEO_STATUS_CHANGED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_VIDEO_STATUS_CHANGED_XT);
              break;

        /* files: recording and playback */
        case HDI_EV_FILE_ERROR_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_FILE_ERROR_XT);
              break;

          case HDISHIM_EV_ERROR_XT:
               status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDISHIM_EV_ERROR_XT);
              break;

#ifdef TEMPERATURE_CONTROL
        /* diagnostic alarm - only for XTV boxes for now */
        case HDI_EV_DIAGNOSTIC_ALARM:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_DIAGNOSTIC_ALARM);
              break;
#endif

#if defined(GFXTASK_USED) && !defined(GRAPHICS_DV3_USED)
        /* MPEG Still I-Frame */

        case HDI_EV_STILL_I_FRAME_DECODED_XT:
              status = OSQPost(GFX_EV_QUEUE, msg, OSGetTaskID(), GFX_TASK, HDI_EV_STILL_I_FRAME_DECODED_XT);
              break;
        case HDI_EV_VIDEO_I_FRAME_DECODED_XT:
              status = OSQPost(GFX_EV_QUEUE, msg, OSGetTaskID(), GFX_TASK, HDI_EV_VIDEO_I_FRAME_DECODED_XT);
              break;
        case HDI_EV_FRAME_LOAD_COMPLETE_XT:
              status = OSQPost(GFX_EV_QUEUE, msg, OSGetTaskID(), GFX_TASK, HDI_EV_FRAME_LOAD_COMPLETE_XT);
              break;


        /* OSD Area Fading */

        case HDI_EV_OSD_FADE_COMPLETE:
              status = OSQPost(GFX_EV_QUEUE, msg, OSGetTaskID(), GFX_TASK, HDI_EV_OSD_FADE_COMPLETE);
              break;
#endif

#ifdef GRAPHICS_DV3_USED
       case HDI_EV_STILL_I_FRAME_DECODED_XT:
            status = OSQPost(OSD_EV_QUEUE, msg, OSGetTaskID(), OSD_REFRESH_TASK, HDI_EV_STILL_I_FRAME_DECODED_XT);
              break;
        case HDI_EV_VIDEO_I_FRAME_DECODED_XT:
            status = OSQPost(OSD_EV_QUEUE, msg, OSGetTaskID(), OSD_REFRESH_TASK, HDI_EV_VIDEO_I_FRAME_DECODED_XT);
              break;
        case HDI_EV_FRAME_LOAD_COMPLETE_XT:
            status = OSQPost(OSD_EV_QUEUE, msg, OSGetTaskID(), OSD_REFRESH_TASK, HDI_EV_FRAME_LOAD_COMPLETE_XT);
              break;
        case HDI_EV_OSD_FLIP:
              status = OSQPost(OSD_EV_QUEUE, msg, OSGetTaskID(), OSD_REFRESH_TASK, HDI_EV_OSD_FLIP);
              break;
      case HDI_EV_OSD_FADE_COMPLETE:
              status = OSQPost(OSD_EV_QUEUE, msg, OSGetTaskID(), OSD_REFRESH_TASK, HDI_EV_OSD_FADE_COMPLETE);
              break;
#endif
        /* audio */

        case HDI_EV_AUDIO_STATUS_CHANGED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_AUDIO_STATUS_CHANGED_XT);
              break;
        case HDI_EV_AUDIO_FILE_COMPLETED_XT:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_AUDIO_FILE_COMPLETED_XT);
              break;

        /* modem */

        case HDI_EV_MODEM_DIAL_STATUS:
            status = OSQPost(MDM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_MODEM_DIAL_STATUS);
            break;
        case HDI_EV_MODEM_TX_COMPLETE:
            if (Modem_Control_Queue == NULL)
            {
                status = OS_COULD_NOT_POST;
            }
            else
            {
                status = OSQPost(Modem_Control_Queue, msg, OSGetTaskID(), SVM_TASK, HDI_EV_MODEM_TX_COMPLETE);
            }
            break;
        case CORE_EV_RX_DATA_AVAILABLE:
            if (Modem_Control_Queue == NULL)
            {
                status = OS_COULD_NOT_POST;
            }
            else
            {
                status = OSQPost(Modem_Control_Queue, msg, OSGetTaskID(), SVM_TASK, CORE_EV_RX_DATA_AVAILABLE);
            }
            break;
        case HDI_EV_MODEM_CONNECTION_LOST:
            if (Modem_Control_Queue == NULL)
            {
                status = OS_COULD_NOT_POST;
            }
            else
            {
                status = OSQPost(Modem_Control_Queue, msg, OSGetTaskID(), SVM_TASK, HDI_EV_MODEM_CONNECTION_LOST);
            }
            break;
        case HDI_EV_MODEM_RESET_COMPLETE:
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
            acm_dev_attach = PnPNetworkDevice_IsUsbDongleSelected();
#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/
            if ((modem_power_on == TRUE) && (FALSE == acm_dev_attach))
            {
                /* InitialiseModem(payload); brake func call path with EV bpw */
                status = OSQPost(LSD_EV_QUEUE, msg, OSGetTaskID(), LSD_TASK, LSD_EV_INIT_MODEM);
                modem_power_on = FALSE;
            }
            else
            {
                status = OSQPost(MDM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_MODEM_RESET_COMPLETE);
            }
            break;

#ifdef ENABLE_CALLER_ID_SUPPORT

        case HDI_EV_CALLER_ID_DETAILS:
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OSQPostToCore", "HDI_EV_CALLER_ID_DETAILS Recieved"));
            /* create the payload structure for sending to the app via the EV_CALLER_ID_DETAILS event */
            if (CreateCallerIDPayload( (PL_CALLER_ID_DETAILS *)msg->msg_pl,
                                       (HDI_PL_CALLER_ID_DETAILS *)payload) == OK)
            {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OSQPostToCore", "EV_CALLER_ID_DETAILS Posted"));
                status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_CALLER_ID_DETAILS);
            }
            else
            {
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OSQPostToCore", "EV_CALLER_ID_DETAILS could not be Posted"));
                status = OS_COULD_NOT_POST;
            }
            break;

        case HDI_EV_MODEM_LINE_STATUS_CHANGE:
           {
                /* the payload definition for the API is identical to that for the HDI */
                /* (see apimodem.h & hdievent.h) - hence we could send the msg directly */
                /* however, for maintainability copy the fields across */

                HDI_PL_MODEM_LINE_STATUS_CHANGE *hdi_modem_line_status_change;
                PL_MODEM_LINE_STATUS_CHANGE *api_pl_modem_line_status_change;

                hdi_modem_line_status_change = (HDI_PL_MODEM_LINE_STATUS_CHANGE *)payload;
                api_pl_modem_line_status_change = (PL_MODEM_LINE_STATUS_CHANGE *)msg->msg_pl;

                api_pl_modem_line_status_change->line_status = hdi_modem_line_status_change->line_status;
                api_pl_modem_line_status_change->session_tag = hdi_modem_line_status_change->session_tag;
                     CALLER_ID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OSQPostToCore", "HDI_EV_MODEM_LINE_STATUS_CHANGE Session:0x%x Line Status:%d",api_pl_modem_line_status_change->session_tag,api_pl_modem_line_status_change->line_status));

                status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_MODEM_LINE_STATUS_CHANGE);
                break;
            }
        /* RS232 Port */
#endif /* ENABLE_CALLER_ID_SUPPORT */

          case HDI_EV_RS232_TX_COMPLETE:
              status = OSQPost(LSD_EV_QUEUE, msg, OSGetTaskID(), LSD_TASK, HDI_EV_RS232_TX_COMPLETE);
              break;

#ifndef HDI2
        /* SCART PIN8 Events */
        case HDI_EV_VCR_SCART_PIN_8_ACTIVE:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_VCR_SCART_PIN_8_ACTIVE);
              break;
        case HDI_EV_VCR_SCART_PIN_8_INACTIVE:
              status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_VCR_SCART_PIN_8_INACTIVE);
              break;
#endif /*HDI2*/

#ifdef IP_STACK_USED
        /* cable modem */
        case HDI_EV_CM_CONNECTION_ESTABLISHED:
              status = OSQPost(IP_EV_QUEUE, msg, OSGetTaskID(), IP_TASK, HDI_EV_CM_CONNECTION_ESTABLISHED);
              break;
        case HDI_EV_CM_DATA_SENT:
              status = OSQPost(IP_EV_QUEUE, msg, OSGetTaskID(), IP_TASK, HDI_EV_CM_DATA_SENT);
              break;
        case HDI_EV_CM_PACKET_RECEIVED:
              status = OSQPost(IP_EV_QUEUE, msg, OSGetTaskID(), IP_TASK, HDI_EV_CM_PACKET_RECEIVED);
              break;
        case HDI_EV_ETHERNET_STATUS:
              status = OSQPost(IP_EV_QUEUE, msg, OSGetTaskID(), IP_TASK, HDI_EV_ETHERNET_STATUS);
              break;
#endif /* IP_STACK_USED */

#if (defined(ENABLE_BDL_SUPPORT) && defined(CDI))
        case HDISHIM_EV_REMUX_RESET:
              status = OSQPost(REC_EV_QUEUE, msg, OSGetTaskID(), REC_TASK, HDISHIM_EV_REMUX_RESET);
              break;
#endif

#ifdef ENABLE_RF_RCU_SUPPORT
        case HDI_EV_RF4CE_DEVICE_INITIATE_PAIRING_EVENT:
                status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_RF_DEVICE_INITIATE_PAIRING);
                break;

        case HDI_EV_RF4CE_DEVICE_PAIRING_KEY_EVENT:
                hdi_pl_rf_device_pairing_info = (HDI_PL_RF4CE_DEVICE_PAIRING_INFO *)payload;
                api_pl_rf_device_pairing_info = (PL_RF_DEVICE_PAIRING_INFO *)msg->msg_pl;

                memset(api_pl_rf_device_pairing_info->pairing_keys,'\0', MAX_RF_DEVICE_PAIRING_KEY_LEN);
                memcpy(api_pl_rf_device_pairing_info->pairing_keys, hdi_pl_rf_device_pairing_info->pairing_keys,MAX_RF_DEVICE_PAIRING_KEY_LEN - 1);
                api_pl_rf_device_pairing_info->device_handle = hdi_pl_rf_device_pairing_info->device_handle;
                status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_RF_DEVICE_PAIRING_KEY_INFO);
                break;

        case HDI_EV_RF4CE_DEVICE_PAIRING_STATUS_EVENT:
                hdi_pl_rf_device_pairing_status = (HDI_PL_RF4CE_DEVICE_PAIRING_STATUS *)payload;
                api_pl_rf_device_pairing_status = (PL_RF_DEVICE_PAIRING_STATUS *)msg->msg_pl;

                status = COREMapValidationResult(hdi_pl_rf_device_pairing_status->pairing_status, &api_pl_rf_device_pairing_status->pairing_status);
                api_pl_rf_device_pairing_status->device_handle = hdi_pl_rf_device_pairing_status->device_handle;

                status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_RF_DEVICE_PAIRING_STATUS);
                break;

        case HDISHIM_EV_RF4CE_DEVICE_UNPAIRING_STATUS_EVENT:
                hdi_pl_rf_device_unpairing_status = (HDI_PL_RF4CE_DEVICE_UNPAIRING_STATUS *)payload;
                api_pl_rf_device_unpairing_status = (PL_RF_DEVICE_UNPAIRING_STATUS *)msg->msg_pl;

                if (HDI_RF4CE_DEVICE_UNPAIRING_STATUS_SUCCESS ==
                        hdi_pl_rf_device_unpairing_status->unpairing_status)
                {
                    api_pl_rf_device_unpairing_status->unpairing_status = RF_DEVICE_UNPAIRING_STATUS_SUCCESS;
                }
                api_pl_rf_device_unpairing_status->device_handle = hdi_pl_rf_device_unpairing_status->device_handle;

                status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_RF_DEVICE_UNPAIRING_STATUS);
                break;

        case HDI_EV_RF4CE_DEVICE_BATTERY_STATUS_EVENT:
                hdi_pl_rf_device_battery_info = (HDI_PL_RF4CE_DEVICE_BATTERY_INFO *)payload;
                api_pl_rf_device_battery_info = (PL_RF_DEVICE_BATTERY_INFO *)msg->msg_pl;

                api_pl_rf_device_battery_info->device_handle = hdi_pl_rf_device_battery_info->device_handle;
                api_pl_rf_device_battery_info->battery_level = hdi_pl_rf_device_battery_info->battery_level;
                status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_RF_DEVICE_BATTERY_STATUS);
                break;

        case HDISHIM_EV_RF4CE_DEVICE_RESET_STATUS_EVENT:
        {
            hdi_pl_rf_reset_status = (HDI_PL_RF4CE_RESET_STATUS *)payload;
            api_pl_rf_reset_status = (PL_RF_RESET_STATUS *)msg->msg_pl;

            if (HDI_RF4CE_STATUS_SUCCESS == hdi_pl_rf_reset_status->reset_status)
            {
                api_pl_rf_reset_status->reset_status = RF_RESET_SUCCESS;
            }
            else
            {
                api_pl_rf_reset_status->reset_status = RF_RESET_FAILED;
            }

            status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_RF_DEVICE_RESET_STATUS);
        }
        break;

#endif /* ENABLE_RF_RCU_SUPPORT*/
        case HDI_EV_LNB_OVERCURRENT_EVENT:
            status = OSQPost(APP_EV_QUEUE, msg, OSGetTaskID(), APP_TASK, EV_LNB_OVERCURRENT_STATUS);
            break;

#ifdef ENABLE_VOICE_RECOGNITION
        case HDISHIM_EV_RF4CE_GENERICRW_DEVICE_DATA:
            OSFreeMsgBuffer(msg); /* Free the msg buffer as it is not used here. */
            status = VoiceRecognitionSendSelfEventAsync(EV_RF4CE_GENERIC_RW_DATA, NULL, 0);
            break;
#endif /* ENABLE_VOICE_RECOGNITION*/

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To handle CLOCK_PRIMED and VIDEO_PARAM_UPDATE from SHIM */
#if defined(FEATURE_DAI_SDK) || defined(IRIS_LIVE)
        case HDI_EV_CLOCK_PRIMED_XT:
            status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_CLOCK_PRIMED_XT);
            break;

        case HDI_EV_VIDEO_PARAMS_UPDATES_XT:
            status = OSQPost(SVM_EV_QUEUE, msg, OSGetTaskID(), SVM_TASK, HDI_EV_VIDEO_PARAMS_UPDATES_XT);
            break;
#endif
        /* END_IRIS_LIVE */

          default:
              status = OS_COULD_NOT_POST;
              break;
        }
      }
      if (status != OS_NO_ERR) /* did not post message */
      {
        status = OS_COULD_NOT_POST;
        OSFreeMsgBuffer(msg);
      }
    }
    else /* could not get message buffer */
    {
      if (event == HDI_EV_SECTION_ACQUIRED_XT)
      {
          pld = (HDI_PL_SECTION_ACQUIRED_XT *)payload;
          FreeSectionBuffer(pld->section_buffer_id);
          status = OK;
      }
      else
      {
          status = OS_COULD_NOT_POST;
      }
    }
    if (status != OK)
    {
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OSQPostToCore", "SUSPICIOUS!!! Posting EV 0x%X failed with %u", event, status));
    }
  }
  return (status);
}



/* Stub for HDI2 QCTools mandated driver function */

/*******************************************************************************
 *
 *  Function Name : CORESetDecoderOutputXt
 *  Description   : Called on startup to inform Core of available ports
 *  Parameters    : decoder - decoder id, capability - capabilities of decoder
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
 HDI_STATUS CORESetDecoderOutputXt (DEVICE_NO decoder,
                                          DECODER_OUTPUT_CAPABILITY *capability)
{
#ifdef HDTV
    /* Store the outputs for the decoder */
    HDTVSetOutputsForDecoder(decoder, capability);
#endif

    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : CORERequestEEDIDBufferXt
 *  Description   : Called by HDI to request a buffer for E-EDID data blocks
 *  Parameters    : length - length of buffer, buffer - pointer to buffer data area
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
 HDI_STATUS CORERequestEEDIDBufferXt (USHORT length, void **buffer)
{
#ifdef HDTV

    /* Supply the next available buffer to the drivers */
    *buffer = &f_eedid_buffer[f_eedid_buffer_index][0];

    /* Increment the buffer index pointer */
    f_eedid_buffer_index++;

    /* Range check the index pointer */
    if (f_eedid_buffer_index >= MAX_EEDID_BUFFERS)
    {
        f_eedid_buffer_index = 0;
    }
#endif

    return (OK);
}

#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
/*******************************************************************************
 *
 *  Function Name : printSectionAcquisitionFileOutput
 *  Description   : Method to print the Section Acquisition Debug Traces
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void printSectionAcquisitionDebug()
{
    int i, j;
    for(i=0; i<sec_acq_index;i++)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSectionAcquisitionDebug","Section Count 0-3 \t%d\n ",sec_acq_time[i].sec_count_day_0_3));
        for(j=0;j<sec_acq_time[i].sec_count_day_0_3;j++)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSectionAcquisitionDebug","SEC_DBG \t%x\t%d\t%d\t%d\t%ld\t%d\t%d\n",sec_acq_time[i].sec_day_0_3[i][j].table_id, sec_acq_time[i].svcId,sec_acq_time[i].sec_day_0_3[i][j].section_acquired_time,sec_acq_time[i].sec_day_0_3[i][j].section_number,(sec_acq_time[i].sec_day_0_3[i][j].sec_size * 4),sec_acq_time[i].ts_id, sec_acq_time[i].network_id));
            OSTimeDly(5);
        }
    }
    for(i=0; i<sec_acq_index;i++)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSectionAcquisitionDebug","Section Count 4-7 \t%d\n ",sec_acq_time[i].sec_count_day_4_7));
        for(j=0;j<sec_acq_time[i].sec_count_day_4_7;j++)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSectionAcquisitionDebug","SEC_DBG \t%x\t%d\t%d\t%d\t%ld\t%d\t%d\n",sec_acq_time[i].sec_day_4_7[i][j].table_id, sec_acq_time[i].svcId,sec_acq_time[i].sec_day_4_7[i][j].section_acquired_time,sec_acq_time[i].sec_day_4_7[i][j].section_number,(sec_acq_time[i].sec_day_4_7[i][j].sec_size * 4),sec_acq_time[i].ts_id, sec_acq_time[i].network_id));
            OSTimeDly(5);
        }
    }
}
#endif
#ifdef EITSC_FAST_LOAD_DEBUG
/*******************************************************************************
 *
 *  Function Name : printSubTableCompleteDebug
 *  Description   : Method to print the Subtable Complete Debug Traces
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void printSubTableCompleteDebug(void)
{
    int i = 0;
    USHORT ch_no = 0;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSubTableCompleteDebug","EIT CMM Mem Usage \t%ld\n",GetCMMMemUsage()));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSubTableCompleteDebug","Service Count \t%d\n ",g_svc_count));
    if (g_svc_count > 0)
    {
        for(i=0;i<g_svc_count;i++)
        {
            if (svc_list_head[i].service_acq_status & SVC_LIST_STATE_ENABLED)
            {
                APIServiceRefToPseudoCh(&svc_list_head[i].svc_ref, &ch_no, BAT); /* EITSC_OPEN_FILTER_MONITORING AB Comment : Is BAT OK for all the projects? */
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSubTableCompleteDebug","Chn No\t%d Svc Id %d\n ", ch_no,
                    svc_list_head[i].svc_ref.service_id));
                OSTimeDly(5);
            }
        }
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSubTableCompleteDebug","Subtable Acquisition Timings %d\n",svc_list_index));
       if (svc_list_index > 0)
       {
        for(i=0; i<svc_list_index; i++)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSubTableCompleteDebug","Completed SubTable SID:%-4u v %-3u, TID:0x%-2x TSID:%d version:%d  SecNum:%-3u/%-3u at %ld SegmentCount %d\n",
            svc_comp_list[i].svcId, svc_comp_list[i].verNum, svc_comp_list[i].table_id, svc_comp_list[i].ts_id, svc_comp_list[i].verNum,  svc_comp_list[i].secNum, svc_comp_list[i].lastSecNum, svc_comp_list[i].acquisition_time,svc_comp_list[i].segNum));
            OSTimeDly(5);
        }
       }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"printSubTableCompleteDebug","SvcCountTble[0] %d \t SvcCountTble[1] %d\n ",g_svc_count_tbl[0],g_svc_count_tbl[1]));
}
#endif
/*******************************************************************************
 *
 *  Function Name : COREReceivedEEDID
 *  Description   : Called by HDI to inform Core that E-EDID acquisition is finished
 *  Parameters    : length - length of buffer, buffer - pointer to buffer data area
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
HDI_STATUS COREReceivedEEDID (USHORT length, void *buffer)
{
    STATUS status = NOT_OK;
#ifdef HDTV
    SVM_PL_EEDID_BLOCK eedid_block;

    if (length != 0)
    {
        /* allocate memory block to contain EEDID block and send it to
         * Servmon for processing.
         */
        eedid_block.block = (UBYTE*)APIPseudoMalloc(length);

        if (eedid_block.block != NULL)
        {
            memcpy(eedid_block.block, buffer, length);

            eedid_block.block_length = length;

            if (OSQEasyPost(&eedid_block,
                            sizeof(eedid_block),
                            SVM_EV_QUEUE,
                            SVM_TASK,
                            SVM_TASK,
                            SVM_EV_HDTV_EEDID_BLOCK_RECEIVED) != OK)
            {
                /* could not post buffer so free memory */
                APIPseudoFree(eedid_block.block);
            }
        }
        status = OK;
    }

#endif

    return (status);
}

