/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Generic DRM Interface
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name           :    vg_common.c
*  Author              :    Raviraj Bhat
*  Originated          :
*
*  Description         :    This file contains the common routunes used by DRM and DSAM
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "caoshndl.h"
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "sac_support.h"
#include "vgc_drm.h"
#include "vgc_drm_status.h"
#include "vgc_dsam.h"

/* Intramodule includes */
#include "ca_core.h"
#include "gca_int.h"
#include "vg_common.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "vg_dsam.h"
#include "casm_ev.h"
#include "fprnt.h"
#include "vgc_api.h"
#include "vgc_fprnt.h"
#include "vg_cadrm_api.h"
#include "vg_session.h"
#include "vg_freelist.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"

typedef struct
{
    ULONG char_size;        /* 1 bit */
    ULONG text_colour;      /* 8 bits */
    ULONG rect_height;      /* 10 bits */
    ULONG rect_width;       /* 10 bits */
    ULONG rect_colour;      /* 8 bits */
    ULONG rect_x_offset;   /* 10 bits */
    ULONG rect_y_offset;    /* 10 bits */
    ULONG text_x_offset;    /* 10 bits */
    ULONG text_y_offset;    /* 10 bits */
    ULONG duration_in_secs; /* 10 bits */
    ULONG un_used;          /* 1 bit */

    SYSTEMSTRING_Handle ofp_string_handle;
}OFPInfoFromVGC;


/***********************Static variables *****************************/
static ULONG f_vgc_emm_overt_fp_obj_handle;
static ULONG f_displaying_ofp_source_session_handle = VG_SESSION_INVALID_SESSION_HANDLE;
static BOOLEAN f_active_finger_print_status = FALSE;
static UBYTE f_active_finger_print_type = OFP_SOURCE_NONE;
/* This is flag introduced to enable or disable overt FP graphics activity. By default it shall be TRUE */
static BOOLEAN f_enable_overt_fp = TRUE;


/***********************Static Function Declaration*****************************/
static VGC_API_STATUS OvertFingerPrintNotificationCallbackFromVGC(VGC_API_Handle obj_handle);
static STATUS PopulateOvertFPFromVGC(ULONG vgc_ofp_object_handle, OFPInfoFromVGC *ofp_info_from_vgc);
static STATUS ConvertOFPInfoFromVGCToFPparams(OFPInfoFromVGC *ofp_info_from_vgc, FP_PARAMS *fp_params);
static void DisplayOFP(ULONG ofp_source_session_handle, FP_PARAMS *fp_params, UBYTE ofp_source);
static void CancelOFP(void);
static BOOLEAN IsFingerPrintNeedTobeDisplayed(UBYTE incoming_ofp_source);
static void SetFingerPrintActiveInfo (ULONG displaying_ofp_source_session_handle, UBYTE fingerprint_type, BOOLEAN fp_active_status);
static void GetFingerPrintActiveInfo(ULONG *displaying_ofp_source_session_handle, UBYTE* fingerprint_type, BOOLEAN *fp_active_status);
static void PackValueIntoBuffer (UBYTE* buffer, USHORT* bits_filled_in_buffer, ULONG value, USHORT no_bits_to_copy);
static STATUS GetStringFromSystemString( SYSTEMSTRING_Handle string_handle,
                                         UBYTE *text,
                                         UBYTE *text_length);

#ifdef CIVOL_WATER_MARKING_DYNAMIC_USED
extern ULONG WaterMark_API_CivolDynamicUpdate(UBYTE wm_index);
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */

#if 0
static void PrintFPParamsData(FP_PARAMS *fp_params);
static void PrintcovertFpData(OFPInfoFromVGC *ofp_info_from_vgc);
#endif
/***********************Public Function *****************************************/

/*******************************************************************************
 *
 *  Function Name : VGCFPRNT_Init
 *  Description   : Init VGCFPRNT module.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void VGCFPRNT_Init(void)
{
    /* For EMM finger print there is no session so set it as invalid */
    VGCFPRNT_CreateOvetFingerPrint(OFP_SOURCE_EMM, SESSION_TYPE_UNDEFINED, VG_SESSION_INVALID_SESSION_HANDLE, &f_vgc_emm_overt_fp_obj_handle);
}

/*******************************************************************************
 *
 *  Function Name : VGCFPRNT_Term
 *  Description   : Terminate VGCFPRNT module.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void VGCFPRNT_Term(void)
{
    (void)VGCFPRNT_DestroyOvetFingerPrint(VG_SESSION_INVALID_SESSION_HANDLE, f_vgc_emm_overt_fp_obj_handle);
}

#if defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
/*******************************************************************************
 *
 *  Function Name : CA_OvertFingerPrintData
 *  Description   : Posts the Overt Finger Print From core to CASM.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CA_OvertFingerPrintData(ULONG xconnection, OVERT_FINGER_PRINT_INFO* ofp_info)
{
    CA_PL_OVERT_FP_FROM_CORE casm_overt_fp_payload_from_core = {0};

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_OvertFingerPrintData",
                "VGCOFP: Notification from CORE xconnection %d", xconnection));

    casm_overt_fp_payload_from_core.xconnection = xconnection;
    casm_overt_fp_payload_from_core.ofp_info = *ofp_info;

    if (OK != SendCasmEvent( CASM_EV_OVERT_FP_FROM_CORE,
                             (void*) &casm_overt_fp_payload_from_core,
                             sizeof(CA_PL_OVERT_FP_FROM_CORE)))
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "CA_OvertFingerPrintData",
                "VGCOFP: SendCasmEvent failed xconnection %d", xconnection));
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : VGCFPRNT_CreateOvetFingerPrint
 *  Description   : Create overfinger print object acording to input source type
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS VGCFPRNT_CreateOvetFingerPrint(UBYTE ofp_source, VG_SESSION_TYPE session_type, ULONG vg_session_handle, ULONG* vgc_overt_fp_obj_handle)
{
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;
    STATUS ret_status = NOT_OK;
    UBYTE binding_type;
    ULONG binding_value;

    do
    {
        /* Incase of OFP source ECM check for the session type and allow */
        if((ofp_source == OFP_SOURCE_ECM) &&
           (!((session_type == SESSION_TYPE_CA_LIVE)||
            (session_type == SESSION_TYPE_PLAYBACK)||
            (session_type == SESSION_TYPE_DRM_RECORD) ||
            (session_type == SESSION_TYPE_LIVE_EXPORT))))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_CreateOvetFingerPrint",
                            "VGCOFP: Not Creating Object, just return OK ofp_source %d session_type %d",
                            ofp_source,
                            session_type));
            /* other than the above session types, not to create ofp_object, just return OK */
            ret_status = OK;
            status = VGC_API_STATUS_OK;
            break;
        }

        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_CreateObject((VGC_API_Handle *)vgc_overt_fp_obj_handle)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_CreateOvetFingerPrint",
                            "VGCOFP: VGC_API_OvertFingerPrint_CreateObject failed %d", status));
            break;
        }

        if(ofp_source == OFP_SOURCE_ECM)
        {
            binding_type = VGC_API_OVERFINGERPRINT_BY_SESSION_HANDLE;
            binding_value = vg_session_handle;
        }
        else
        {
            binding_type = VGC_API_OVERFINGERPRINT_BY_TYPE;
            binding_value = VGC_API_OVERFINGERPRINT_COMMON_TYPE;
        }

        /* Currently VGC returns feature not supported for SetItem Interface. So commented */
        status = VGC_API_OvertFingerPrint_SetItem (*vgc_overt_fp_obj_handle, binding_type, binding_value);

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_CreateOvetFingerPrint",
                    "VGCOFP: VGC_API_OvertFingerPrint_SetItem *vgc_overt_fp_obj_handle %d binding_type %d binding_value %d status %d",
                    *vgc_overt_fp_obj_handle, binding_type, binding_value, status));

        if (status == VGC_API_STATUS_OK)
        {
            if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_SetClientNotify(*vgc_overt_fp_obj_handle,
                                                                                        OvertFingerPrintNotificationCallbackFromVGC)))
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_CreateOvetFingerPrint",
                    "VGCOFP: VGC_API_OvertFingerPrint_SetClientNotify failed status %d", status));

                break;
            }
            ret_status = OK;
        }
    }while (0);

     /*Destroy the fingerprint object if setitem and setclientNotify has failed*/
    if ((status != VGC_API_STATUS_OK ) && (*vgc_overt_fp_obj_handle != VGC_INVALID_OBJECT_HANDLE))
    {
        status= VGC_API_OvertFingerPrint_DestroyObject(*vgc_overt_fp_obj_handle);
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_CreateOvetFingerPrint",
            "VGCOFP: VGC_API_OvertFingerPrint_DestroyObject status %d", status));
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_CreateOvetFingerPrint",
        "VGCOFP: ofp_source %d session_type %d vg_session_handle %d *vgc_overt_fp_obj_handle %d ret_status %d",
        ofp_source, session_type, vg_session_handle, *vgc_overt_fp_obj_handle, ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGCFPRNT_DestroyOvetFingerPrint
 *  Description   : destroy overfinger print object
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

STATUS VGCFPRNT_DestroyOvetFingerPrint(ULONG vg_session_handle, ULONG vgc_overt_fp_obj_handle)
{
    VGC_API_STATUS vgc_api_status;
    STATUS status;

    /* Check is this the handle used for current FP display then cancel OFP display */
    if(vg_session_handle == f_displaying_ofp_source_session_handle)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_DestroyOvetFingerPrint",
            "VGCOFP: Cancelling the OFP, display OFP vg_session_handle %d is being destroyed",
            vg_session_handle));

        CancelOFP();
    }

    if(vgc_overt_fp_obj_handle != VGC_INVALID_OBJECT_HANDLE)
    {
        if (VGC_API_STATUS_OK == (vgc_api_status = VGC_API_OvertFingerPrint_DestroyObject(vgc_overt_fp_obj_handle)))
        {
            status = OK;
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_DestroyOvetFingerPrint",
                "VGCOFP: VGC_API_OvertFingerPrint_DestroyObject Failed vgc_overt_fp_obj_handle %d vgc_api_status %d",
                vgc_overt_fp_obj_handle,
                vgc_api_status));

            status = NOT_OK;
        }
    }
    else
    {
        status = OK;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCFPRNT_DestroyOvetFingerPrint",
        "VGCOFP: vgc_overt_fp_obj_handle %d status %d", vgc_overt_fp_obj_handle, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGCFPRNT_HandleOFPFromVGC
 *  Description   : this function does complete OFP handling when Finger fingerprint
 *                   notification arrives from VGC eg Live
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
#ifdef VG_SESSION_SUPPORT
void VGCFPRNT_HandleOFPFromVGC(void *payload)
{
    CA_PL_OVERT_FP_FROM_VGC *casm_vgc_overt_fp_payload = (CA_PL_OVERT_FP_FROM_VGC *)payload;
    UBYTE vgc_fp_is_active = FALSE;
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;
    UBYTE ofp_source;
    BOOLEAN check_for_display = FALSE;
    BOOLEAN send_fp_info_to_core = FALSE;
    BOOLEAN export_fp_info_to_ipc = FALSE; /*Used for sending Finger print to IPC*/
    BOOLEAN display_ofp = FALSE;
    FP_PARAMS fp_params = {0};
    VG_SESSION *vg_session;
    OFPInfoFromVGC ofp_info_from_vgc = {0};
    OVERT_FINGER_PRINT_INFO ofp_info_to_core = {{0}};
    ULONG xconnection = 0;
    ULONG ofp_source_session_handle = VG_SESSION_INVALID_SESSION_HANDLE;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGCFPRNT_HandleOFPFromVGC",
            " FingerPrint Type %s", (casm_vgc_overt_fp_payload->vgc_ofp_object_handle ==\
            f_vgc_emm_overt_fp_obj_handle) ? " EMM " : "ECM"));

    if(f_enable_overt_fp == TRUE)
    {
        if (casm_vgc_overt_fp_payload->vgc_ofp_object_handle == f_vgc_emm_overt_fp_obj_handle)
        {
            /* 1) Query the EMM FP Information
             * 2) Send FP to CORE so that it can send it connected devices.
             * 3) Check do we need display EMM OFP
             */

            ofp_source = OFP_SOURCE_EMM;
            check_for_display = TRUE;

            /* Currently set it to false, in future when we want to send OFP
             * to IPC, then we will handle IPC streaming use case
             */
            send_fp_info_to_core = FALSE;
#if defined(ENABLE_MEDIA_GATEWAY)
            export_fp_info_to_ipc = TRUE;
#endif
            /* For EMM set the source_session_handle as Invalid */
            ofp_source_session_handle = VG_SESSION_INVALID_SESSION_HANDLE;
        }
        else /* ECM Based FP */
        {
            /* 1) Get the Session info(xconn and session_type) using vgc_ofp_object_handle
             * 2) If session_type is live or playback display the FP,
             *    If session_type is recording or streaming to vertical client
             *    notify to core.
             */

            ofp_source = OFP_SOURCE_ECM;

            vg_session = VGSS_CASession_GetSessionByOfpObjHandle(casm_vgc_overt_fp_payload->vgc_ofp_object_handle);

            if(vg_session != NULL)
            {
                ofp_source_session_handle = vg_session->session_handle;

                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGCFPRNT_HandleOFPFromVGC",
                        "vg_session->sessionType=[%d]", vg_session->sessionType));

                switch (vg_session->sessionType)
                {
                    case SESSION_TYPE_CA_LIVE:
                    case SESSION_TYPE_PLAYBACK:
                    {
                        check_for_display = TRUE;
                    }
                    break;

                    case SESSION_TYPE_LIVE_EXPORT:
                    {
                        xconnection = vg_session->xconnection;
                        export_fp_info_to_ipc = TRUE;
                    }
                    break;

                    case SESSION_TYPE_DRM_RECORD:
                    {
                        /* Incase of DRM recording send FP info to CORE so that it will
                         * be added part of Recording Metadata (MDI).
                         */
                        send_fp_info_to_core = TRUE;
                        xconnection = vg_session->xconnection;
                    }
                    break;

                    default :
                        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGCFPRNT_HandleOFPFromVGC",
                        "VGCOFP: unhandled session type  %d", vg_session->sessionType));

                    break;
                }
            }
            else
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGCFPRNT_HandleOFPFromVGC",
                        "VGCOFP: No Session Found for the vgc_ofp_object_handle %d",
                        casm_vgc_overt_fp_payload->vgc_ofp_object_handle));

            }
            /* Extra code implemented and commented */
        }

        if(check_for_display == TRUE)
        {
            /* Check for priority and decide whether to display it or not */
            if (TRUE == IsFingerPrintNeedTobeDisplayed(ofp_source))
            {
                display_ofp = TRUE;
            }
        }

        if((display_ofp == TRUE) || (send_fp_info_to_core == TRUE) || (export_fp_info_to_ipc == TRUE))
        {
            status = VGC_API_OvertFingerPrint_IsActive(casm_vgc_overt_fp_payload->vgc_ofp_object_handle, &vgc_fp_is_active);

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGCFPRNT_HandleOFPFromVGC",
                    "VGCOFP: VGC Notifies to %s OFP",
                    (vgc_fp_is_active == TRUE) ? "Enable" : "Disable" ));

            if (status == VGC_API_STATUS_OK)
            {
                if (vgc_fp_is_active == TRUE)
                {
                    status = PopulateOvertFPFromVGC(casm_vgc_overt_fp_payload->vgc_ofp_object_handle , &ofp_info_from_vgc);
                    status = ConvertOFPInfoFromVGCToFPparams(&ofp_info_from_vgc , &fp_params);
                    status = SYSTEMSTRING_Destroy(ofp_info_from_vgc.ofp_string_handle);
                }

                if(display_ofp == TRUE)
                {
                    if (vgc_fp_is_active == TRUE)
                    {
                        DisplayOFP(ofp_source_session_handle, &fp_params, ofp_source);
                    }
                    else
                    {
                        CancelOFP();
                    }
                }
#if defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)

                else if(send_fp_info_to_core == TRUE)/* else is send_fp_info_to_core == TRUE */
                {
                    /* Send FP Info to core */
                    ofp_info_to_core.ofp_source = ofp_source;
                    ofp_info_to_core.ofp_active = vgc_fp_is_active;
                    /* Copy the data only if active is TRUE else all will go with 0 */
                    if (vgc_fp_is_active == TRUE)
                    {
                        memcpy (&ofp_info_to_core.region_data, &fp_params.region_data, FP_REGION_DATA_LENGTH);
                        ofp_info_to_core.text_length = fp_params.text_length;
                        memcpy (&ofp_info_to_core.text, &fp_params.text, MAX_TEXT_LENGTH);
                    }
                    CORE_OvertFingerPrintData(xconnection, &ofp_info_to_core);
                }

                if(export_fp_info_to_ipc == TRUE)
                {
                    ofp_info_to_core.ofp_source = ofp_source;
                    ofp_info_to_core.ofp_active = vgc_fp_is_active;
                    if (vgc_fp_is_active == TRUE)
                    {
                        memcpy_s(&ofp_info_to_core.region_data,FP_REGION_DATA_LENGTH, &fp_params.region_data, FP_REGION_DATA_LENGTH);
                        memcpy_s(&ofp_info_to_core.text,MAX_TEXT_LENGTH, &fp_params.text, MAX_TEXT_LENGTH);
                        ofp_info_to_core.text_length = fp_params.text_length;
                    }
                    CORE_NotifyCADRMFingerPrintInfo(xconnection, &ofp_info_to_core);
                }
#endif
            }
        }
    }
    else
    {
        status = VGC_API_STATUS_OK;
    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGCFPRNT_HandleOFPFromVGC",
            "VGCOFP: status  %d", status));
}

/*******************************************************************************
 *
 *  Function Name : VGCFPRNT_HandleOFPFromCore
 *  Description   : this function does complete OFP handling when Finger fingerprint
 *                   notification arrives from core example playback
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void VGCFPRNT_HandleOFPFromCore(void *payload)
{
    CA_PL_OVERT_FP_FROM_CORE *casm_ofp_pl_from_core = (CA_PL_OVERT_FP_FROM_CORE *)payload;
    FP_PARAMS fp_params = {{0}};
    VG_SESSION *vg_session;

    /* For Session type recorded content it will be ecm, For Session type
     * stream from vertical device it can be ECM or EMM, so core will
     * send the ofp_source. Not checking session, from core this will be
     * called only for display.
     */
    if(f_enable_overt_fp == TRUE)
    {
        vg_session = VGSS_CASession_GetSessionObjectByXconnection(casm_ofp_pl_from_core->xconnection);

        if(vg_session != NULL)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGCFPRNT_HandleOFPFromCore",
                    "VGCOFP: OFP From CORE Xconnection %d ofp_source %s %s",
                    casm_ofp_pl_from_core->xconnection,
                    (casm_ofp_pl_from_core->ofp_info.ofp_source == OFP_SOURCE_EMM) ? "EMM" :"ECM",
                    (casm_ofp_pl_from_core->ofp_info.ofp_active == TRUE) ? "Enable" : "Disable" ));

            if (TRUE == IsFingerPrintNeedTobeDisplayed(casm_ofp_pl_from_core->ofp_info.ofp_source))
            {
                if (casm_ofp_pl_from_core->ofp_info.ofp_active == TRUE)
                {
                    memcpy (&fp_params.region_data, &casm_ofp_pl_from_core->ofp_info.region_data, FP_REGION_DATA_LENGTH);
                    fp_params.text_length = casm_ofp_pl_from_core->ofp_info.text_length;
                    memcpy (fp_params.text, &casm_ofp_pl_from_core->ofp_info.text, MAX_TEXT_LENGTH);
                    DisplayOFP(vg_session->session_handle, &fp_params, casm_ofp_pl_from_core->ofp_info.ofp_source);
                }
                else
                {
                    CancelOFP();
                }
            }
        }
    }
}

/***********************************************************************
 *
 *
 *  Function Name : ActionEnableOvertFP
 *  Description   : This function is called by casm task to
 *                  suspend/resume the graphics activity for overtFP
 *
 *  Parameters    : IN : payload for FP Data
 *                : OUT : None
 *  Returns       : OK if success, NOT_OK if failure
 *
 ***********************************************************************/
int ActionEnableOvertFP(void *payload)
{
    STATUS status = OK;
    CA_PL_ENABLE_OVERT_FP *pld_overt_fp = (CA_PL_ENABLE_OVERT_FP *)payload;

    VGSS_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionEnableOvertFP", "ENTRY "));

    f_enable_overt_fp = pld_overt_fp->enable_overtfp;
    VGSS_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ActionEnableOvertFP", "f_enable_overt_fp = %d",f_enable_overt_fp));

    if(f_enable_overt_fp == FALSE)
    {
        /* Cancel any active FP */
        if(f_active_finger_print_status == TRUE)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionEnableOvertFP",
                      "Cancelling the exsisting OFP"));
            ActionCasm_FP_CancelFingerprint();
            SetFingerPrintActiveInfo (VG_SESSION_INVALID_SESSION_HANDLE, OFP_SOURCE_NONE, FALSE);
        }
        /* Cancel any exsisting timer of OFP */
        CancelFPTimer();
    }

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "ActionEnableOvertFP", "EXIT status %d ", status));
    return status;
}
#endif /* VG_SESSION_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : OvertFingerPrintNotificationCallbackFromVGC
 *  Description   : callback registered with VGC to receive overt FP
 *
 *  Parameters    : obj_handle - FP Object handle.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static VGC_API_STATUS OvertFingerPrintNotificationCallbackFromVGC(VGC_API_Handle obj_handle)
{
    VGC_API_STATUS status = VGC_API_STATUS_OK;
#ifdef VG_SESSION_SUPPORT
    CA_PL_OVERT_FP_FROM_VGC casm_vgc_overt_fp_payload = {0};

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OvertFingerPrintNotificationCallbackFromVGC",
                "VGCOFP: callback from VGC obj_handle %d", obj_handle));

    casm_vgc_overt_fp_payload.vgc_ofp_object_handle = (ULONG)obj_handle;

    if (OK != SendCasmEvent( CASM_EV_OVERT_FP_FROM_VGC,
                             (void*) &casm_vgc_overt_fp_payload,
                             sizeof(CA_PL_OVERT_FP_FROM_VGC)))
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "OvertFingerPrintNotificationCallbackFromVGC",
                "VGCOFP: SendCasmEvent failed !!!"));
        status = VGC_API_STATUS_FAIL;
    }
#endif /* VG_SESSION_SUPPORT */
    return status;
}


/*******************************************************************************
 *
 *  Function Name : DisplayOFP
 *  Description   : Display the Overt Finger Print
 *
 *  Parameters    : ofp_info_from_vgc - Overt Finger Print diaplay Information.
 *                : ofp_source - Overt Finger print from EMM or ECM.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

static void DisplayOFP(ULONG ofp_source_session_handle, FP_PARAMS *fp_params, UBYTE ofp_source)
{
    BOOLEAN fp_active_status;
    UBYTE   fingerprint_type;
    ULONG   ofp_session_handle;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayOFP",
              "VGCOFP: ofp_source %d", ofp_source));
    if(f_enable_overt_fp == TRUE)
    {
        GetFingerPrintActiveInfo(&ofp_session_handle, &fingerprint_type, &fp_active_status);

        if(fp_active_status == TRUE)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayOFP",
               "VGCOFP: OFP is Enabled, so Disabling the existing OFP"));

            ActionCasm_FP_CancelFingerprint();
            SetFingerPrintActiveInfo (VG_SESSION_INVALID_SESSION_HANDLE, OFP_SOURCE_NONE, FALSE);
        }

        ActionCasm_FP_OvertFingerprint(fp_params);
        SetFingerPrintActiveInfo (ofp_source_session_handle, ofp_source, TRUE);
    }
}

/*******************************************************************************
 *
 *  Function Name : CancelOFP
 *  Description   : Remove the cancel OFP from the screen.
 *
 *  Parameters    : obj_handle - FP Object handle.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

static void CancelOFP(void)
{
    if(f_enable_overt_fp == TRUE)
    {
        ActionCasm_FP_CancelFingerprint();
        SetFingerPrintActiveInfo (VG_SESSION_INVALID_SESSION_HANDLE, OFP_SOURCE_NONE, FALSE);
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CancelOFP",
        "VGCOFP: Finger Print Cancelled"));
    }
}


/*******************************************************************************
 *
 *  Function Name : PopulateOvertFPFromVGC
 *  Description   : This function populate the OFP data through VGC
 *
 *  Parameters    : obj_handle - FP Object handle.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS PopulateOvertFPFromVGC(ULONG vgc_ofp_object_handle , OFPInfoFromVGC *ofp_info_from_vgc)
{
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;
    STATUS ret_status = NOT_OK;

    do
    {
        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_GetTextColour (vgc_ofp_object_handle,
                                 (uint32_t *)&ofp_info_from_vgc->text_colour)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
                "VGCOFP: VGC_API_OvertFingerPrint_GetTextColour  failed !!! status %d", status));
            break;
        }

        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_GetTextSize (vgc_ofp_object_handle,
                                 (uint32_t *)&ofp_info_from_vgc->char_size)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
                "VGCOFP: VGC_API_OvertFingerPrint_GetTextSize  failed !!! status %d", status));
            break;
        }

        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_GetTextPosition (vgc_ofp_object_handle,
                                 (uint32_t *)&ofp_info_from_vgc->text_x_offset,
                                 (uint32_t *)&ofp_info_from_vgc->text_y_offset)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
                "VGCOFP: VGC_API_OvertFingerPrint_GetTextPosition  failed !!! status %d", status));
            break;
        }

        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_GetTextMessage (vgc_ofp_object_handle,
                                 &ofp_info_from_vgc->ofp_string_handle)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
                "VGCOFP: VGC_API_OvertFingerPrint_GetTextPosition  failed !!! status %d", status));
            break;
        }

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
            "VGCOFP: VGC_API_OvertFingerPrint_GetTextMessage !!! status %d ofp_info_from_vgc->ofp_string_handle %d",
            status, ofp_info_from_vgc->ofp_string_handle));

        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_GetRectangleColour (vgc_ofp_object_handle,
                                 (uint32_t *)&ofp_info_from_vgc->rect_colour)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
                "VGCOFP: VGC_API_OvertFingerPrint_GetRectangleColour  failed !!! status %d", status));
            break;
        }

        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_GetRectangleSize (vgc_ofp_object_handle,
                                 (uint32_t *)&ofp_info_from_vgc->rect_height,
                                 (uint32_t *)&ofp_info_from_vgc->rect_width)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
                "VGCOFP: VGC_API_OvertFingerPrint_GetRectangleSize  failed !!! status %d", status));
            break;
        }

        if (VGC_API_STATUS_OK != (status = VGC_API_OvertFingerPrint_GetRectanglePosition (vgc_ofp_object_handle,
                                 (uint32_t *)&ofp_info_from_vgc->rect_x_offset,
                                 (uint32_t *)&ofp_info_from_vgc->rect_y_offset)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PopulateOvertFPFromVGC",
                "VGCOFP: VGC_API_OvertFingerPrint_GetRectanglePosition  failed !!! status %d", status));
            break;
        }

        /* always set duration_in_secs = 0, duration will be handled by VGC.
         * once the duration is completed VGC will notify to CASM to remove the
         * OFP.
         */
        ofp_info_from_vgc->duration_in_secs = 0;
        ofp_info_from_vgc->un_used = 0;

        ret_status = OK;
    }while(0);

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : PackValueIntoBuffer
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

static void PackValueIntoBuffer (UBYTE* buffer, USHORT* bits_filled_in_buffer, ULONG value, USHORT no_bits_to_copy)
{
    USHORT byte_position;
    USHORT bit_position;
    USHORT number_bits_left_in_byte;
    USHORT bits_to_fill;
    USHORT bitmask = 0;
    ULONG temp_value;

    while (no_bits_to_copy > 0)
    {
        byte_position = *bits_filled_in_buffer / 8;
        bit_position = *bits_filled_in_buffer % 8;
        number_bits_left_in_byte = 8 - bit_position;

        if(no_bits_to_copy >= number_bits_left_in_byte)
        {
            bits_to_fill = number_bits_left_in_byte;
        }
        else
        {
            bits_to_fill = no_bits_to_copy;
        }

        /* prepare bitmask all set with 1 for bits_to_fill. example if bits_to_fill is 5 then
         * 1 << 5 = 32, 32 - 1 = 31, 31 is 00011111 */
        bitmask = ((1 << (bits_to_fill)) - 1);

        /* right shift all the needed bits to make it as lsb bits (to & with bitmask) */
        temp_value = value >> (no_bits_to_copy - bits_to_fill);
        /* & with bitmask to get the needed bits value */
        temp_value = (temp_value & bitmask);

        /* position the value present in the temp_value, then | with buffer[byte_position]
         * so that the bits are packed at the right area.
         */
        buffer[byte_position] = buffer[byte_position] | (UBYTE)(temp_value << (8 - (bit_position+bits_to_fill)));

        /* add bits_to_fill to bits_filled_in_buffer */
        *bits_filled_in_buffer = *bits_filled_in_buffer + bits_to_fill;
        no_bits_to_copy = no_bits_to_copy - bits_to_fill;

    }
}
/*******************************************************************************
 *
 *  Function Name : ConvertOFPInfoFromVGCToFPparams
 *  Description   :
 *
 *  Parameters    : none.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

static STATUS ConvertOFPInfoFromVGCToFPparams(OFPInfoFromVGC *ofp_info_from_vgc, FP_PARAMS *fp_params)
{
    USHORT bits_filled_in_buffer = 0;

    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->char_size, 1);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->text_colour, 8);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->rect_height, 10);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->rect_width, 10);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->rect_colour, 8);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->rect_x_offset, 10);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->rect_y_offset, 10);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->text_x_offset, 10);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->text_y_offset, 10);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->duration_in_secs, 10);
    PackValueIntoBuffer(&fp_params->region_data[0], &bits_filled_in_buffer, ofp_info_from_vgc->un_used, 1);

    fp_params->text_length = MAX_TEXT_LENGTH;

    if (STATUS_OK != GetStringFromSystemString (ofp_info_from_vgc->ofp_string_handle,
                                                         &fp_params->text,
                                                         &fp_params->text_length))
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConvertOFPInfoFromVGCToFPparams",
            "VGCOFP: system string from handle  failed !!! "));
    }
    return OK;

}

/*******************************************************************************
 *
 *  Function Name : SetFingerPrintActiveInfo
 *  Description   :
 *
 *  Parameters    : none.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void SetFingerPrintActiveInfo (ULONG displaying_ofp_source_session_handle, UBYTE fingerprint_type, BOOLEAN fp_active_status)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetFingerPrintActiveInfo",
        "VGCOFP: displaying_ofp_source_session_handle %d fingerprint_type %s fp_active_status %d",
        displaying_ofp_source_session_handle,
        (fingerprint_type == OFP_SOURCE_EMM) ? "EMM" : "ECM",
        fp_active_status));

    f_displaying_ofp_source_session_handle = displaying_ofp_source_session_handle;
    f_active_finger_print_type   = fingerprint_type;
    f_active_finger_print_status = fp_active_status;
}

/*******************************************************************************
 *
 *  Function Name : GetFingerPrintActiveInfo
 *  Description   : .
 *
 *  Parameters    : none.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

static void GetFingerPrintActiveInfo(ULONG *displaying_ofp_source_session_handle, UBYTE* fingerprint_type, BOOLEAN *fp_active_status)
{

    if(f_active_finger_print_status == TRUE)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFingerPrintActiveInfo",
            "VGCOFP: %s finger print is active displaying_ofp_source_session_handle %d",
            (f_active_finger_print_type == OFP_SOURCE_EMM) ? "EMM" :"ECM",
            displaying_ofp_source_session_handle));
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFingerPrintActiveInfo",
            "VGCOFP: finger print is not active"));
    }

    *fp_active_status = f_active_finger_print_status;
    *fingerprint_type = f_active_finger_print_type;
    *displaying_ofp_source_session_handle = f_displaying_ofp_source_session_handle;
}

/*******************************************************************************
 *
 *  Function Name : IsFingerPrintNeedTobeDisplayed
 *  Description   :
 *
 *  Parameters    : none.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static BOOLEAN IsFingerPrintNeedTobeDisplayed(UBYTE incoming_ofp_source)
{
    BOOLEAN need_to_be_processed = FALSE;
    BOOLEAN fp_active_status;
    UBYTE active_fingerprint_type;
    ULONG ofp_session_handle;

    /* NOTE : Currenly this function just check for source, not f_displaying_ofp_source_session_handle
     * thinking that either live or playback will be there, also not considering the PIP use case,
     * further implementation to be done to handle PIP use cases.
     */


    GetFingerPrintActiveInfo(&ofp_session_handle, &active_fingerprint_type, &fp_active_status);

   /* if Incoming fingerprint is based on EMM , if any ECM based
    * fingerprint is active then EMM based finger is ignored
    */
    if (incoming_ofp_source == OFP_SOURCE_EMM)
    {
        if ((FALSE == fp_active_status) || ((TRUE == fp_active_status) && (active_fingerprint_type == OFP_SOURCE_EMM)))
        {
            need_to_be_processed = TRUE;
        }
        else
        {
           VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsFingerPrintNeedTobeDisplayed",
                "VGCOFP: EMM based finger is ignored as ECM based is active on that service "));
        }
    }
    else if (incoming_ofp_source == OFP_SOURCE_ECM)
    {
        need_to_be_processed = TRUE;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsFingerPrintNeedTobeDisplayed",
        "VGCOFP: incoming_ofp_source => %s need_to_be_processed %s",
        (incoming_ofp_source == OFP_SOURCE_EMM) ? "EMM" :"ECM" ,
        need_to_be_processed ? "TRUE" : "FALSE"));

   return need_to_be_processed;
}


/*******************************************************************************
 *
 *  Function Name : GetStringFromSystemString
 *  Description   : Gets the string from System String.
 *
 *  Parameters    : obj_handle - FP Object handle.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS GetStringFromSystemString( SYSTEMSTRING_Handle string_handle,
                                         UBYTE *text,
                                         UBYTE *text_length)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMSTRING_Encoding encoding = SYSTEMSTRING_ENCODING_UNDEF;
    STATUS status = NOT_OK;
    ULONG string_len = 0;
    ULONG copied_len = 0;

    if ((string_handle == SYSTEMSTRING_NULL_HANDLE) || (text == NULL))
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetStringFromSystemString",
                "VGCOFP: Invalid params passed. string_handle %d text %d", string_handle, text));
    }
    else
    {
        sys_status = SYSTEMSTRING_GetEncoding(string_handle,
                                                &encoding);

        if (sys_status == SYSTEMSTRING_STATUS_OK)
        {
            sys_status = SYSTEMSTRING_GetByteLength(string_handle,
            encoding, (uint32_t *)&string_len);

            if ((sys_status == SYSTEMSTRING_STATUS_OK) &&
                (string_len > 0) && (string_len <= *text_length)) /* PRB - To be verified */
            {
                sys_status = SYSTEMSTRING_GetBytes(string_handle, encoding, string_len,
                                        (uint32_t *)&copied_len, text);

                *text_length = string_len;

                if (sys_status == SYSTEMSTRING_STATUS_OK)
                {
                    status = OK;
                }
                else
                {
                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetStringFromSystemString",
                            "VGCOFP: SYSTEMSTRING_GetBytes failed sys_status %d ", sys_status));
                }
            }
        }
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetStringFromSystemString",
              "VGCOFP: status %d sys_status %d string_len %d text %s ", status, sys_status, string_len, text));
    return status;
}


/* Commented the code if some one needs to debug they can enable the function and call */
#if 0
static void PrintFPParamsData(FP_PARAMS *fp_params)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintFPParamsData",
                "VGCOFP: text_length %d text %s",
                fp_params->text_length,
                fp_params->text));

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertOFPInfoFromVGCToFPparams",
                "VGCOFP: region_data %d %d %d %d %d %d %d %d %d %d %d",
                fp_params->region_data[0],
                fp_params->region_data[1],
                fp_params->region_data[2],
                fp_params->region_data[3],
                fp_params->region_data[4],
                fp_params->region_data[5],
                fp_params->region_data[6],
                fp_params->region_data[7],
                fp_params->region_data[8],
                fp_params->region_data[9],
                fp_params->region_data[10]));
}

static void PrintcovertFpData(OFPInfoFromVGC *ofp_info_from_vgc)
{
    printf("VGCOFP: PrintcovertFpData rect_x_offset %d ofp_info_from_vgc.rect_y_offset %d\n",
        ofp_info_from_vgc->rect_x_offset , ofp_info_from_vgc->rect_y_offset);

    printf("VGCOFP: PrintcovertFpData char_size %d\n", ofp_info_from_vgc->char_size);

    printf("VGCOFP: PrintcovertFpData ofp_info_from_vgc.rect_height  %d ofp_info_from_vgc.rect_width %d\n",
        ofp_info_from_vgc->rect_height, ofp_info_from_vgc->rect_width);
    printf("VGCOFP: PrintcovertFpData text_colour %d\n", ofp_info_from_vgc->text_colour);
    printf("VGCOFP: PrintcovertFpData rect_colour %d\n", ofp_info_from_vgc->rect_colour);

    printf("VGCOFP: PrintcovertFpData text_x_offset %d text_y_offset %d\n",
        ofp_info_from_vgc->text_x_offset, ofp_info_from_vgc->text_y_offset);
}
#endif

#if defined(CIVOL_WATER_MARKING_DYNAMIC_USED)
/*******************************************************************************
 *
 *  Function Name : VGSS_SetNGWatermarkingID
 *  Description   : set the Civolution watermarking Dynamic ID
 *
 *  Parameters    : xconnection - xconn
 *                  ng_watermark_id - index of watermark data
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
HDI_STATUS VGSS_SetNGWatermarkingID (TAG xconnection, UBYTE ng_watermark_id)
{
    STATUS status = NOT_OK;
    VG_SESSION *p_session_info = NULL;

    VGSS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "VGSS_SetNGWatermarkingID", "ng_watermark_id = %d", ng_watermark_id));

    if ( (ng_watermark_id >= WM_DYNAMIC_DEFAULT_INDEX) && (ng_watermark_id <= WM_DYNAMIC_MAX_INDEX) )
    {
        p_session_info = VGSS_CASession_GetSessionObjectByXconnection(xconnection);
        if (p_session_info != NULL)
        {
            if ((p_session_info->sessionType  == SESSION_TYPE_CA_LIVE) || (p_session_info->sessionType == SESSION_TYPE_PLAYBACK))
            {
                status = WaterMark_API_CivolDynamicUpdate(ng_watermark_id);
                if (status != OK)
                {
                    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"VGSS_SetNGWatermarkingID",
                            " WaterMark_API_CivolDynamicupdate() is failed watermark_id=%d,status %d", ng_watermark_id,status));
                }
            }
        }
    }

    VGSS_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "VGSS_SetNGWatermarkingID", "status = 0x%X", status));

    return (status);
}
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */


