/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  VG Session Support
*  File Name           :  svmdrm.c
*  Author              :  Ramesh Arsam
*  Originated          :  3-4-13
*
*  Description         :  Provides Utility functions to
*                             1. Check if a service/Asset if DRM Protected or not
*                             2. Opens a DRM session with VG Session
*                             3. Set the acquired DRM License ID with SHIM
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
******************************************************************************/

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_common.h"
#endif
#include "device.h"
/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "coredbg.h"
#include "private_data.h"
#include "cmi_cmm.h"
#include "apicagen.h"

#include "vgc_drm.h"
#include "ca_drm_license.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "nwf_prod.h"
#include "svmdrm.h"
#include "svmvgss.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "hnsm_common.h"
#include "svmhnsm.h"

#ifdef ENABLE_MEDIA_GATEWAY
#include "context.h"
#include "hnsm_srv_svm.h"
#include "httpserver_api.h"
#include "hnsm_internal.h"
#endif

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#if defined (ENABLE_MEDIA_GATEWAY_CLIENT)
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"

#include "ssm_upnp_client.h"
#include "systemalarm.h"

#include "hnsm_api.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_client.h"
#include "hnsm_clnt_bms.h"
#include "hnsm_clnt_session.h"
#include "ca_core.h"

#ifndef MAX_SVMHNSM_LICENSE_HOLDING_OBJECT
#define MAX_SVMHNSM_LICENSE_HOLDING_OBJECT 2
#endif

/*DRM license identifier information*/
typedef struct svmhnsm_license_data
{
    XCONNECTION xconnection;
    void* drm_sublicense_index; /*this is the memory tag being stored*/
    ULONG drm_sublicense_len;
    void* drm_blob;  /*this is the memory tag being stored*/
    ULONG drm_blob_len;
}SVMHNSM_LICENSE_DATA;

static SVMHNSM_LICENSE_DATA f_svmhnsm_license_data[MAX_SVMHNSM_LICENSE_HOLDING_OBJECT];

static void RemoveDuplicateSubtitleLang(UBYTE *total_num, PMT_COMPONENT_DATA* sub_data);

extern HDI_STATUS GetSupplementarySectionBuffer(USHORT section_size, UBYTE **section_data, TAG *section);
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/

#ifdef ENABLE_MEDIA_GATEWAY
extern STATUS SVMHNSM_HandleHorizontalStartRequest( HTTPSERVER_API_Connection_t http_connection,
                                              void* cookie);
extern STATUS SendCADRMFingerPrintInfoToClientVerticalDevice(SVM_PL_CADRM_FINGER_PRINT_INFO *fp_info);

#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

/*******************************************************************************
 *
 *  Function Name : SVM_SetParentalRating
 *  Description   : This function is an internal interface to HNSM to transfer PMT from HNSM module to
 *                       Service monitor module; This executes in caller's context;
 *  Parameters    : [IN] xconnection, CMI mem tag that contains PMT data
 *  Changes       : NONE
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVM_SetParentalRating(ULONG xconnection, HNSM_PR_STATUS parental_rating)
{
    SVM_PL_NEW_PR_DATA pr_data_pl;
    STATUS ret_status = ERROR;
    OS_STATUS os_status = OS_FAILURE;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetParentalRating",
                       "XCONN_DBG - at[%u] SVM_SetParentalRating, xconnection = %d, parental_rating.par_rat = %d", OSTimeGet(),xconnection, parental_rating.par_rat));

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 13", "SVM_SetParentalRating PMT From MGW for Xconnection %u", xconnection));

    memset(&pr_data_pl, 0x00, sizeof(SVM_PL_NEW_PR_DATA));
    pr_data_pl.xconnection = xconnection;
    pr_data_pl.pr_data = parental_rating.par_rat;

    /* post an event back to the SVM task telling it there is a new paretnal rating available */
    if(OS_NO_ERR != (os_status = OSQEasyPostDlyLoop(
                                            &pr_data_pl,
                                            sizeof(SVM_PL_NEW_PR_DATA),
                                            SVM_EV_QUEUE,
                                            OSGetTaskID(), SVM_TASK,
                                            SVM_EV_PR_DATA_FROM_MGW,
                                             1, 0)))
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_SetParentalRating",
                        "Message posting for PR failed for xconn[%x], stat[%x]", xconnection, os_status));
    }
    else
    {
        ret_status = OK;
    }


    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_SetPMTData
 *  Description   : This function is an internal interface to HNSM to transfer PMT from HNSM module to
 *                       Service monitor module; This executes in caller's context;
 *  Parameters    : [IN] xconnection, CMI mem tag that contains PMT data
 *  Changes       : NONE
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVM_SetPMTData(ULONG xconnection, MEMORY_TAG pmt_mem_tag)
{
    SVM_PL_NEW_PMT_DATA pmt_data_pl;
    STATUS ret_status = ERROR;
    OS_STATUS os_status = OS_FAILURE;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetPMTData",
                       "XCONN_DBG - at[%u] SVM_SetPMTData", OSTimeGet() ));

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 13", "SVM_SetPMTData PMT From MGW for Xconnection %u", xconnection));

    memset(&pmt_data_pl, 0x00, sizeof(SVM_PL_NEW_PMT_DATA));

    /*CMI memory shoudl eb already alloacted*/
    if(pmt_mem_tag != NULL)
    {
        pmt_data_pl.xconnection         = xconnection;
        pmt_data_pl.pmt_mem_tag         = pmt_mem_tag;

        /* post an event back to the SVM task telling it there is
           a new PMT available, NOTE: that the SVM task needs to
           unlock the current PMT to use the new PMT */
        if(OS_NO_ERR != (os_status = OSQEasyPostDlyLoop(
                                            &pmt_data_pl,
                                            sizeof(SVM_PL_NEW_PMT_DATA),
                                            SVM_EV_QUEUE,
                                            OSGetTaskID(), SVM_TASK,
                                            SVM_EV_PMT_DATA_FROM_MGW,
                                             1, 0)))
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_SetPMTData",
                           "Message posting for PMT failted for xconn[%x], stat[%x]", xconnection, os_status));
        }
        else
        {
            ret_status = OK;
        }
    }
    else
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_SetPMTData",
                       "PMT is rpovided as NULL; Take no actyion for xconn[%x]", xconnection));
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_CopyIntoCMMMemory
 *  Description   : This function is an internal interface to HNSM to copy the data into CMM memory
 *  Parameters    : [IN] data: buffer that contains the data
 *              data_size: size of data to be copied
 *  Changes       : NONE
 *  Returns       : mem_tag: Tag of CMM memory where the data is cipoed
 *
 ******************************************************************************/
STATUS SVM_CopyIntoCMMMemory(UBYTE* data, ULONG data_size, MEMORY_TAG* mem_tag)
{
    STATUS status = NOT_OK;
    UBYTE *p_dest_buffer = NULL;

    if((data == NULL) || (data_size == 0))
    {
        return NOT_OK;
    }

    /* request memory from CMM, since size of buffer required is only known at run-time */
    if ((status = CMIMemoryRequest(mem_tag, NO_DISCARD, data_size)) != OK)
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CopyIntoCMMMemory",
                       "CMIMemoryRequest failure for size[%x]", data_size));
    }
    else
    {
        if(CMIMemoryLock(*mem_tag, (void **)&p_dest_buffer) == OK)
        {
            /* copy the data from the provided buffer */
            memcpy(p_dest_buffer,
                   data,
                   data_size);

            /* unlock the memory, we donot need to use it */
            CMIMemoryUnlock(*mem_tag);

            status = OK;

        }
        else
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CopyIntoCMMMemory",
                           "CMIMemoryLock failure "));

            /* lock has failed, return ERROR */
            CMIMemoryRelease(mem_tag);
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_FreeCMMMemory
 *  Description   : This function is an internal interface to HNSM to free the memory where data
 *                was copied uising SVM_CopyIntoCMMMemory
 *  Parameters    : [IN] mem_tag: Tag of CMM memory which is to be freed
 *  Changes       : NONE
 *  Returns       : None
 ******************************************************************************/
void SVM_FreeCMMMemory(MEMORY_TAG* mem_tag)
{
    CMIMemoryRelease(mem_tag);
}
/*******************************************************************************
 *
 *  Function Name : SVM_SetEitPfData
 *  Description   : This function is an internal interface to HNSM to transfer Eit-pf from HNSM module to
 *                       Service monitor module; This executes in caller's context; Assumption here is CMI
 *               memory should eb allocated by caller; Same can bve achieved via interface
 *                      SVM_CopyIntoCmmMemory
 *  Parameters    : [IN] xconnection,
 *              eit_pf_section_zero: pointer to sec zero
 *              eit_pf_section_one:pointer to sec one
 *              eit_pf_section_zero_size: size of sec zero
 *              eit_pf_section_one_size: size of sec one
 *  Changes       : NONE
 *  Returns       : None
 ******************************************************************************/
STATUS SVM_SetEitPfData(ULONG xconnection,
                            void * eit_pf_section_zero,
                            void * eit_pf_section_one,
                            ULONG  eit_pf_section_zero_size,
                            ULONG  eit_pf_section_one_size)
{
    STATUS ret_status = ERROR;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetEitPfData",
                       "XCONN_DBG - at[%u] eit-pf transfer", OSTimeGet() ));

    /* check the Eit Pf Section pointer */
    if((eit_pf_section_zero != NULL) || (eit_pf_section_one != NULL))
    {

        do {
             /*Post EIT PF Section 0 to dbman as supplementry section*/
            if (EITPFFromVerticalDevice(xconnection,
                            eit_pf_section_zero,
                            eit_pf_section_zero_size) != OK)
            {
                STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "SVM_SetEitPfData",
                  "Failed to Post EIT PF Zero section for xconn %d ; CRITICAL",
                  xconnection));
                break;
            }


            /*Post EIT PF Section 1 to dbman as supplementry section*/
            if (EITPFFromVerticalDevice(xconnection,
                                        eit_pf_section_one,
                                        eit_pf_section_one_size) != OK)
            {
                STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "SVM_SetEitPfData",
                    "Failed to Post EIT PF one section for xconn %d ; CRITICAL",
                    xconnection));
                break;
            }

            ret_status = OK;
        }while(0);
    }
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : SVM_SetLicenseData
 *  Description   : This function is an internal interface to HNSM to transfer license from HNSM module to
 *                       Service monitor module; This executes in caller's context; Assumption here is CMI
 *               memory should eb allocated by caller; Same can bve achieved via interface
 *                      SVM_CopyIntoCmmMemory
 *  Parameters    : [IN] xconnection,
 *              license_id_tag: CMI mem tag that contains license sublicense index
 *              license_blob_tag: CMI mem tag that contains license blob
 *              license_id_size: size of license sublicense index
 *              license_blob_size: size of  license sublicense index
 *  Changes       : NONE
 *  Returns       : None
 ******************************************************************************/
STATUS SVM_SetLicenseData(ULONG xconnection,
                            MEMORY_TAG license_id_tag,
                            MEMORY_TAG license_blob_tag,
                            ULONG license_id_size,
                            ULONG license_blob_size)
{
    SVM_PL_LICENSE_DATA_FROM_MGW license_data_pl;
    STATUS ret_status = ERROR;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetLicenseData",
                       "XCONN_DBG - at[%u] license transfer", OSTimeGet() ));

    memset(&license_data_pl, 0x00, sizeof(SVM_PL_LICENSE_DATA_FROM_MGW));

    /* check the license_data pointer */
    if((license_id_tag != NULL) && (license_blob_tag != NULL))
    {
        license_data_pl.xconnection   = xconnection;
        license_data_pl.license_id_tag = license_id_tag;
        license_data_pl.license_id_len = license_id_size;
        license_data_pl.license_blob_tag = license_blob_tag;
        license_data_pl.license_blob_len = license_blob_size;

        /* post an event back to the SVM task telling it there is
           a new PMT available, NOTE: that the SVM task needs to
           unlock the current PMT to use the new PMT */
        if(OSQEasyPostDlyLoop(
            &license_data_pl,
            sizeof(SVM_PL_LICENSE_DATA_FROM_MGW),
            SVM_EV_QUEUE,
            OSGetTaskID(),
            SVM_TASK,
            SVM_EV_LICENSE_DATA_FROM_MGW,
             1, 0) != OK)
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_SetLicenseData",
                           "Message posting failed for license for xconn[%x]", xconnection));
        }
        else
        {
            ret_status = OK;
        }
    }
    else
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_SetLicenseData",
                       "License information is rpovided as NULL; Take no actyion for xconn[%x]", xconnection));
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_SetMGWFingerPrint
 *  Description   : This function is an internal interface to HNSM (specific to IPC) to transfer
 *                  MGW Finger print data from HNSM module to Service monitor module;
 *                  This executes in caller's context;
 *
 *  Parameters    : [IN] xconnection, Finger print data
 *  Changes       : NONE
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVM_SetMGWFingerPrint(ULONG xconnection, HNSM_CADRM_FINGER_PRINT *ca_drm_finger_print)
{
    SVM_PL_CADRM_FINGER_PRINT_INFO ca_drm_finger_print_pl;
    STATUS ret_status = ERROR;
    OS_STATUS os_status = OS_FAILURE;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetMGWFingerPrint",
                       "XCONN_DBG - at[%u]", OSTimeGet()));

    memset_s(&ca_drm_finger_print_pl, sizeof(SVM_PL_CADRM_FINGER_PRINT_INFO), 0x00, sizeof(SVM_PL_CADRM_FINGER_PRINT_INFO));

    ca_drm_finger_print_pl.xconnection         = xconnection;

    ca_drm_finger_print_pl.ofp_info.ofp_source = ca_drm_finger_print->ofp_source;
    ca_drm_finger_print_pl.ofp_info.ofp_active = ca_drm_finger_print->ofp_active;
    ca_drm_finger_print_pl.ofp_info.text_length = ca_drm_finger_print->text_length;

    memcpy_s(ca_drm_finger_print_pl.ofp_info.region_data,OFP_REGION_DATA_LENGTH,ca_drm_finger_print->region_data,OFP_REGION_DATA_LENGTH);
    memcpy_s(ca_drm_finger_print_pl.ofp_info.text,MAX_OFP_TEXT_LENGTH,ca_drm_finger_print->text,MAX_OFP_TEXT_LENGTH);

    /* post an event back to the SVM task telling it there is
       a new MGW Finger print available */
    if(OS_NO_ERR != (os_status = OSQEasyPostDlyLoop(
                                        &ca_drm_finger_print_pl,
                                        sizeof(SVM_PL_CADRM_FINGER_PRINT_INFO),
                                        SVM_EV_QUEUE,
                                        OSGetTaskID(), SVM_TASK,
                                        SVM_EV_CADRM_FINGER_PRINT_FROM_MGW,
                                         1, 0)))
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_SetMGWSignalStatus",
                       "Message posting for MGW Signal Status failded for xconn[%x], stat[%x]", xconnection, os_status));
    }
    else
    {
        ret_status = OK;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_SetMGWSignalStatus
 *  Description   : This function is an internal interface to HNSM to transfer MGW signal status from HNSM module to
 *                       Service monitor module; This executes in caller's context;
 *  Parameters    : [IN] xconnection, signal status value
 *  Changes       : NONE
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVM_SetMGWSignalStatus(ULONG xconnection, HNSM_MGW_STATUS signal_status)
{
    SVM_PL_SIGNAL_STATUS_FROM_MGW signal_status_pl;
    STATUS ret_status = ERROR;
    OS_STATUS os_status = OS_FAILURE;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetMGWSignalStatus",
                       "XCONN_DBG - at[%u] signal status 0x[%x]", OSTimeGet(), signal_status));

    memset(&signal_status_pl, 0x00, sizeof(SVM_PL_SIGNAL_STATUS_FROM_MGW));

    signal_status_pl.xconnection         = xconnection;
    signal_status_pl.signal_status  = (ULONG)signal_status;

    /* post an event back to the SVM task telling it there is
       a new MGW signal status available */
    if(OS_NO_ERR != (os_status = OSQEasyPostDlyLoop(
                                        &signal_status_pl,
                                        sizeof(SVM_PL_SIGNAL_STATUS_FROM_MGW),
                                        SVM_EV_QUEUE,
                                        OSGetTaskID(), SVM_TASK,
                                        SVM_EV_SIGNAL_STATUS_FROM_MGW,
                                         1, 0)))
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_SetMGWSignalStatus",
                       "Message posting for MGW Signal Status failded for xconn[%x], stat[%x]", xconnection, os_status));
    }
    else
    {
        ret_status = OK;
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : SVM_SetCADRMStatus
 *  Description   : This function is an internal interface to HNSM to transfer CA DRM Viewing Problems
 *  Parameters    : [IN] xconnection, ca_drm_status
 *  Changes       : NONE
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVM_SetCADRMStatus(ULONG xconnection, HNSM_CADRM_STATUS *ca_drm_status)
{
    PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS  viewing_status = {0};
    CORE_CONNECTION                         *pcc;
    SERVICE_REF                             service_ref={0};
    SVM_PL_STOP_VIDEO_DECODING              pld = {0};
    STATUS                                  status = OK;

    XCONN_LEVEL3_DBG((  CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetCADRMStatus",
                        "ca_viewing_problem 0x%x drm_viewing_problem 0x%x ca_card_error 0x%x",
                        ca_drm_status->ca_viewing_problem, ca_drm_status->drm_viewing_problem,
                        ca_drm_status->ca_card_error));
    XCGetLock();
    status = XCGetCoreConnection(xconnection, &pcc);
    XCFreeLock();

    if (status == OK)
    {
        if(pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
        {
                HNSM_GetServiceRefFromGatewayContentURI(pcc->src_cfg.type.ip_program.data.uri, &service_ref);
        }
    }

    viewing_status.xconnection = xconnection;
    viewing_status.ca_card_error = ca_drm_status->ca_card_error;
    viewing_status.ca_viewing_problem = ca_drm_status->ca_viewing_problem;
    viewing_status.drm_viewing_problem = ca_drm_status->drm_viewing_problem;

    viewing_status.dvb_ref.event_id = 0;
    viewing_status.dvb_ref.service_id = service_ref.service_id;
    viewing_status.dvb_ref.transport_stream_id = service_ref.transport_stream_id;
    viewing_status.dvb_ref.original_network_id = service_ref.original_network_id;

    /*Send the viewing status to casm to post to application*/
    CA_SetGatewayToClientCADRMViewingStatus(&viewing_status);

    /*In case of viewing problem disable AV decoding*/
    if( (ca_drm_status->ca_viewing_problem != 0) ||
        (ca_drm_status->drm_viewing_problem != CADRM_LICENSE_STATUS_FLAGS_READY))
    {
        pld.stop_mode = FZ_BLACK;
        pld.xconnection = xconnection;

        OSQEasyPost(&pld,sizeof(pld),
                    SVM_EV_QUEUE,OSGetTaskID(),
                    SVM_TASK,SVM_EV_REQUEST_AV_STOP_INTERNAL);
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_InitializeObject
 *  Description      : Initialises drm info object with default values
 *
 *  Parameters     : drm_license_info
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void SVMHNSM_InitializeLicenseDataObject()
{
    memset(f_svmhnsm_license_data, 0x00, sizeof(f_svmhnsm_license_data));

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "SVMHNSM_InitializeLicenseDataObject",
                                    "DONE; Max number of license holding objects available:0x[%x]",
                                    MAX_SVMHNSM_LICENSE_HOLDING_OBJECT));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_GetFreeObjectFromPool
 *  Description      : Pop a free object from the free list and initialize with default values
 *
 *  Parameters     : session_object, session_handle, callback
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
void SVMHNSM_DestroyLicenseDataSlot(ULONG xconnection)
{
    SVMHNSM_LICENSE_DATA *drm_license_data_ptr = NULL;
    UBYTE license_data_indx = 0;

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVMHNSM_DestroyLicenseDataSlot", "Entry"));

    /*Global data structure needs to be locked because this can be accessed simultaneously from CASM and service monitor task
    for live steaming feature flow*/
    XCGetLock();

    for(; license_data_indx < MAX_SVMHNSM_LICENSE_HOLDING_OBJECT; license_data_indx++)
    {
        /* Search for the object with matching handle */
        if(f_svmhnsm_license_data[license_data_indx].xconnection == xconnection)
        {
            drm_license_data_ptr = &f_svmhnsm_license_data[license_data_indx];
            break;
        }
    }

    if(NULL != drm_license_data_ptr)
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((
                            CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "SVMHNSM_DestroyLicenseDataSlot",
                            "SUCCESS; found slot at index[%d], going to destroy",
                            license_data_indx));


        /*Free up the information additionally stored for live streaming IPC client*/
        if (NULL != drm_license_data_ptr->drm_sublicense_index)
        {
            (void)CMIMemoryRelease(&drm_license_data_ptr->drm_sublicense_index);
            drm_license_data_ptr->drm_sublicense_index = NULL;
        }
        drm_license_data_ptr->drm_sublicense_len = 0;

        if (NULL != drm_license_data_ptr->drm_blob)
        {
            (void)CMIMemoryRelease(&drm_license_data_ptr->drm_blob);
            drm_license_data_ptr->drm_blob = NULL;
        }
        drm_license_data_ptr->drm_blob_len = 0;
        drm_license_data_ptr->xconnection = XCONNECTION_INVALID;

    }
    else
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((
                                CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "SVMHNSM_DestroyLicenseDataSlot",
                                "FAILED; no free slot available; CRITICAL;"));

    }

    XCFreeLock();
}


/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_GetFreeObjectFromPool
 *  Description      : Pop a free object from the free list and initialize with default values
 *
 *  Parameters     : session_object, session_handle, callback
 *  Changes         : none
 *  Returns          : VG_SESSION*
 *
 ******************************************************************************/
static SVMHNSM_LICENSE_DATA* SVMHNSM_GetNewLicenseDataSlot(void)
{
    SVMHNSM_LICENSE_DATA *drm_license_data_ptr = NULL;
    UBYTE license_data_indx = 0;

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVMHNSM_GetNewLicenseDataSlot", "Entry"));

    for(; license_data_indx < MAX_SVMHNSM_LICENSE_HOLDING_OBJECT; license_data_indx++)
    {
        /* Search for the object with matching handle */
        if(f_svmhnsm_license_data[license_data_indx].xconnection == XCONNECTION_INVALID)
        {
            drm_license_data_ptr = &f_svmhnsm_license_data[license_data_indx];
            break;
        }
    }

    if(NULL != drm_license_data_ptr)
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((
                            CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "SVMHNSM_GetNewLicenseDataSlot",
                            "SUCCESS; found slot at index[%d]",
                            license_data_indx));
    }
    else
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((
                                CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "SVMHNSM_GetNewLicenseDataSlot",
                                "FAILED; no free slot available; CRITICAL;"));

    }

    return drm_license_data_ptr;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_DRMInfo_GetObjectByXconnection
 *  Description      : Fetches the ca session object for matching xconnection
 *
 *  Parameters     : [IN]xconnection - to identify the session
 *  Changes         : none
 *  Returns          : DRM_LICENSE_IDENTIFIER_INFO*
 *
 ******************************************************************************/
static SVMHNSM_LICENSE_DATA * SVMHNSM_GetLicenseDataObjectByXconnection(
                                                                    ULONG xconnection)
{
    SVMHNSM_LICENSE_DATA *drm_license_data_ptr = NULL;
    UBYTE license_data_indx = 0;

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "SVMHNSM_GetLicenseDataObjectByXconnection", "xconnection=%d", xconnection));

    for(; license_data_indx < MAX_SVMHNSM_LICENSE_HOLDING_OBJECT; license_data_indx++)
    {
        /* Search for the object with matching handle */
        if(f_svmhnsm_license_data[license_data_indx].xconnection == xconnection)
        {
            drm_license_data_ptr = &f_svmhnsm_license_data[license_data_indx];
            break;
        }
    }

    if(NULL == drm_license_data_ptr)
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((
                            CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "SVMHNSM_GetLicenseDataObjectByXconnection",
                            "DRM License data for xconn[%d] not found",
                            xconnection));

    }
    else
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((
                                CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "SVMHNSM_GetLicenseDataObjectByXconnection",
                                "Success locating the drm license slot for xconn[%d]",
                                xconnection));
    }

    return drm_license_data_ptr;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_StoreDRMLicenseID
 *  Description   : Stores the DRM license ID for the given xconnection.
 *                  DRM License ID is stored only once even
 *                  if this function is called multiple times
 *  Parameters    : [IN] xconnection, license_identifier_tag
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex(
                                                            XCONNECTION xconnection,
                                                            void* license_sublicense_index,
                                                            ULONG license_sublicense_index_len,
                                                            void* license_blob,
                                                            ULONG license_blob_len)
{
    SVMHNSM_LICENSE_DATA *drm_license_info = NULL;
    STATUS status = NOT_OK;

#ifdef SVMHNSM_LICENSE_DEBUGGING
    UBYTE* body_ptr = NULL;
    UBYTE* sublicense_ptr = NULL;
    int i, j;
#endif

    /*Global data structure needs to be locked because this can be accessed simultaneously from CASM and service monitor task
    for live steaming feature flow*/
    XCGetLock();

    drm_license_info = SVMHNSM_GetLicenseDataObjectByXconnection(xconnection);

    if(drm_license_info == NULL)
    {
        drm_license_info = SVMHNSM_GetNewLicenseDataSlot();

        if(drm_license_info == NULL)
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex",
                             "License Slot Not Availablefor xconn %d",
                             xconnection));
        }
    }
    else
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex",
                          "Got License update for xconn %d",
                          xconnection));
    }

    if(drm_license_info != NULL)
    {
        drm_license_info->xconnection = xconnection;
        drm_license_info->drm_sublicense_index = license_sublicense_index;
        drm_license_info->drm_sublicense_len = license_sublicense_index_len;
        drm_license_info->drm_blob = license_blob;
        drm_license_info->drm_blob_len = license_blob_len;

        STREAM_FROM_VERTICAL_DEVICE_DBG((
                                CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex",
                                "license blob len 0x[%x], license sublicense index len 0x[%x]",
                                drm_license_info->drm_blob_len,
                                drm_license_info->drm_sublicense_len));

        /*below is only for debugging purposes*/
#ifdef SVMHNSM_LICENSE_DEBUGGING
        status = CMIMemoryLock(drm_license_info->drm_sublicense_index, (void **)&sublicense_ptr);
        if((status == OK) && (sublicense_ptr != NULL))
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((
                                    CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex",
                                    "Printing the suiblicense index being cached"));

            for(i = 0; i < drm_license_info->drm_sublicense_len; i++)
                printf("%x", sublicense_ptr[i]);

            printf("\n");

            (void)CMIMemoryUnlock(sublicense_ptr);
        }


        status = CMIMemoryLock(drm_license_info->drm_blob, (void **)&body_ptr);
        if((status == OK) && (body_ptr != NULL))
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((
                                    CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex",
                                    "Printing the  license body being cahced"));

            for(i = 0; i < drm_license_info->drm_blob_len; i++)
                printf("%x", body_ptr[i]);

            printf("\n");

            (void)CMIMemoryUnlock(body_ptr);
        }
#endif
        status = OK;
    }

    XCFreeLock();

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex",
                      "Exit status = %d",status));

    return status;
}

BOOLEAN SVMHNSM_IsLicenseAvailableFromGateway(XCONNECTION xconnection)
{
    BOOLEAN license_acq = FALSE;
    SVMHNSM_LICENSE_DATA* drm_license_info = NULL;

    drm_license_info = SVMHNSM_GetLicenseDataObjectByXconnection(xconnection);
    if(drm_license_info == NULL)
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "SVMHNSM_IsLicenseAvailableFromGateway",
                          "License Data not yet available for xconn %d",
                          xconnection));
    }
    else
    {
        if((drm_license_info->drm_blob != NULL) && (drm_license_info->drm_sublicense_index != NULL))
        {
            license_acq = TRUE;
        }
        else
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SVMHNSM_IsLicenseAvailableFromGateway",
                "Xconnection slot exists for xcon[%d] but there is no license data present", xconnection));
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVMHNSM_IsLicenseAvailableFromGateway",
        "license_acq=%s", license_acq? "TRUE": "FALSE"));

    return license_acq;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_StoreDRMLicenseID
 *  Description   : Stores the DRM license ID for the given xconnection.
 *                  DRM License ID is stored only once even
 *                  if this function is called multiple times
 *  Parameters    : [IN] xconnection, license_identifier_tag
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
USHORT SVMHNSM_GetStreamFromVerticalDeviceLicenseInfo(
                                                    ULONG xconnection,
                                                    CA_DRM_LICENSE_INFO *p_license_info)
{
    SVMHNSM_LICENSE_DATA* drm_license_info = NULL;
    STATUS status = OK;
#ifdef SVMHNSM_LICENSE_DEBUGGING
    int i, j;
#endif
    UBYTE* body_ptr;
    UBYTE* sublicense_ptr;

    /*Global data structure needs to be locked because this can be accessed simultaneously from CASM and service monitor task
    for live steaming feature flow*/
    XCGetLock();

    drm_license_info = SVMHNSM_GetLicenseDataObjectByXconnection(xconnection);
    if(drm_license_info == NULL)
    {
        STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "SVMHNSM_GetStreamFromVerticalDeviceLicenseInfo",
                          "License Information not present for xconn %d ; CRITICAL",
                          xconnection));

        status = NOT_OK;
    }
    else
    {
        if(p_license_info->license_body_length < drm_license_info->drm_blob_len)
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "SVMHNSM_GetStreamFromVerticalDeviceLicenseInfo",
                          "CRITICAL; License blob length[%x] exceeding MAX permitted [%x]",
                          drm_license_info->drm_blob_len,
                          p_license_info->license_body_length));

            status = NOT_OK;
        }

        if(p_license_info->sublicense_index_length < drm_license_info->drm_sublicense_len)
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((
                          CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "SVMHNSM_GetStreamFromVerticalDeviceLicenseInfo",
                          "CRITICAL; License sublicense index length[%x] exceeding MAX permitted [%x]",
                          drm_license_info->drm_sublicense_len,
                          p_license_info->sublicense_index_length));

            status = NOT_OK;
        }

        if(status == OK)
        {
            status = CMIMemoryLock(drm_license_info->drm_blob, (void **)&body_ptr);

            if((status == OK) && (body_ptr != NULL))
            {
                /*Copy license body*/
                memcpy(
                    p_license_info->p_license_body,
                    body_ptr,
                    drm_license_info->drm_blob_len);

                p_license_info->license_body_length = drm_license_info->drm_blob_len;

#ifdef SVMHNSM_LICENSE_DEBUGGING

                printf("Printing the final license going to be set to VGC DRM\n");

                for(i = 0; i < p_license_info->license_body_length; i++)
                    printf("%x", body_ptr[i]);

                printf("\n");
#endif
                (void)CMIMemoryUnlock(body_ptr);
            }

            status = CMIMemoryLock(drm_license_info->drm_sublicense_index, (void **)&sublicense_ptr);
            if((status == OK) && (sublicense_ptr != NULL))
            {
                /*Copy license sublicernse index*/
                memcpy(
                    p_license_info->p_sublicense_index,
                    sublicense_ptr,
                    drm_license_info->drm_sublicense_len);

                p_license_info->sublicense_index_length = drm_license_info->drm_sublicense_len;

#ifdef SVMHNSM_LICENSE_DEBUGGING

                printf("Printing the final suiblicense index going to be set to VGC DRM\n");

                for(i = 0; i < p_license_info->sublicense_index_length; i++)
                    printf("%x", sublicense_ptr[i]);

                printf("\n");
#endif
                (void)CMIMemoryUnlock(sublicense_ptr);
            }

            STREAM_FROM_VERTICAL_DEVICE_DBG((
                          CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "SVMHNSM_GetStreamFromVerticalDeviceLicenseInfo",
                          "license blob len 0x[%x], license sublicense index len 0x[%x]",
                          p_license_info->license_body_length,
                          p_license_info->sublicense_index_length));
        }
    }

    XCFreeLock();

    return status;
}

/*******************************************************************************
 *
  *  Function Name : ActionCADRMFingerPrintFromMGW
  *  Description   : This function specific to IPC. Call from SVM Context with OFP info got from Media Gateway.
  *
  *  Parameters    : payload
  *  Changes       :
  *  Returns       : none
  *
  ******************************************************************************/
 STATUS ActionCADRMFingerPrintFromMGW(void *payload)
{
    SVM_PL_CADRM_FINGER_PRINT_INFO *pl_ofp = (SVM_PL_CADRM_FINGER_PRINT_INFO *)payload;
    OVERT_FINGER_PRINT_INFO  ofp_info;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STATUS  status = OK;

    ofp_info = pl_ofp->ofp_info;
    xconnection = pl_ofp->xconnection;


    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "ActionCADRMFingerPrintFromMGW",
             "xconnection=[%d]",
             xconnection));

    CA_OvertFingerPrintData(xconnection, &ofp_info);
    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "ActionCADRMFingerPrintFromMGW",
                 "VGSESSION VALID send FP to display"));

    return status;
}


/*******************************************************************************
 *
  *  Function Name : SVMHNSM_NotifyVGSessionOpen
  *  Description   : This function specific to IPC. Notify HNSM client module to process any pending
  *                  events like Finger print
  *
  *  Parameters    : payload
  *  Changes       :
  *  Returns       : none
  *
  ******************************************************************************/
STATUS SVMHNSM_NotifyVGSessionOpen(XCONNECTION xconnection)
{
    HNSMC_SESSION_HANDLE hnsmc_session_handle = HNSM_SESSION_HANDLE_ILLEGAL;
    ULONG no_of_params = 1;
    HNSMC_PARAMETER hnsmc_params;
    STATUS  status = NOT_OK;
    HNSMC_Session *hnsmc_session = NULL;


    hnsmc_session = (HNSMC_Session *) HNSMC_GetSessionByXconnId((ULONG)xconnection);

    if(hnsmc_session != NULL)
    {
        hnsmc_params.hnsmc_param_type = HNSMC_PARAMETER_TYPE_VG_SESSION_OPENED;
        hnsmc_params.hnsmc_param_value.int_value = xconnection;
        hnsmc_session_handle = hnsmc_session->hnsmc_session_handle;

        /*Perform validation of input params*/
        if( HNSM_INT_STATUS_OK != HNSMC_PerformSetParamsValidation(no_of_params, &hnsmc_params))
        {
            status = NOT_OK;
        }
        /*Perform validation of input params*/
        else if( HNSM_INT_STATUS_OK != HNSMC_SessionSetParamRequest(hnsmc_session_handle, no_of_params, &hnsmc_params))
        {
            status = NOT_OK;
        }
        else
        {
           status = OK;
        }
    }

    return status;

}



/*******************************************************************************
 *
 *  Function Name : ActionSetDRMLicense
 *  Description   : This function takes care of holding the license informatiobn as received on xconnection.
 *                        It also opens up the VG session.
 *  Parameters    : [IN] payload conating xconnection: xconnindex for which license is received
 *              license_id_tag: CMI mem tag that contains license sublicense index
 *              license_blob_tag: CMI mem tag that contains license blob
 *              license_id_size: size of license sublicense index
 *              license_blob_size: size of  license sublicense index
 *  Changes       : VG session changes
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionStreamFromVerticalDeviceDRMLicenseData(void *payload)
{
    XCONNECTION xconnection = 0;
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    SVM_PL_LICENSE_DATA_FROM_MGW* license_data_pl = NULL;
    CA_DRM_LICENSE_INFO ca_drm_license_info;

    memset(&ca_drm_license_info, 0x00, sizeof(CA_DRM_LICENSE_INFO));

    license_data_pl = ((SVM_PL_LICENSE_DATA_FROM_MGW*)payload);

    /* Extract xconnection from payload */
    xconnection = license_data_pl->xconnection;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "ActionStreamFromVerticalDeviceDRMLicenseData",
        "CCA conn %d",
        xconnection));

    if(OK == SVMHNSM_StoreDRMLicenseBlobAndSublicenseIndex(
                                    xconnection,
                                    license_data_pl->license_id_tag,
                                    license_data_pl->license_id_len,
                                    license_data_pl->license_blob_tag,
                                    license_data_pl->license_blob_len))
    {
        /* If Session is alreay opened, then license update has come */
        if (VGSS_IsVGSessionOpened(xconnection) == TRUE)
        {
            VGSS_UpdateLicenseDataToVGDRM(xconnection);
        }
        else
        {
            /* Get CORE_CONNECTION structure */
            status = XCGetCoreConnection(xconnection, &pcc);

            if (status == OK)
            {
                (void)VGSS_OpenVGSession(pcc, FALSE);

                if(pcc->state == XC_WAITING_CA)
                {
                    UpdateCaSystem(xconnection);
                }
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : EITPFFromVerticalDevice
 *  Description   : This function takes care of allocation from Supplementary memory
                    and post incoming EIT PF section data to Dbman
 *  Parameters    : [IN] payload conating xconnection: xconnindex for which EIT PF is received
 *                  eit_pf_section: pointer that contains section data of Eit PF
 *                  eit_pf_section_size: Size of section of Eit PF data
 *  Returns       : STATUS
 ******************************************************************************/
 STATUS EITPFFromVerticalDevice( ULONG xconnection,
                                       void * eit_pf_section,
                                       ULONG  eit_pf_section_size)
{
    DBM_PL_ADD_SUPPLEMENTARY_SECTION pld = {0};
    UBYTE *section_data = NULL;
    STATUS status = NOT_OK;

    if ((eit_pf_section != NULL) && (eit_pf_section_size != 0))
    {
        status = GetSupplementarySectionBuffer((USHORT)eit_pf_section_size, &section_data,
                                      &pld.section);
        if (status == OK)
        {

            memcpy(section_data, eit_pf_section, eit_pf_section_size);
            pld.xconnection = xconnection;

            /* add section to EIT PF subtable - NOTE: post sync is not used as
             * this function may be called in the context of the DB Manager e.g.
             * when EIT SCH arrives
             */
             OSQEasyPost(&pld,
                        sizeof(pld),
                        DBM_EV_QUEUE,
                        OSGetTaskID(),
                        DBM_TASK,
                        DBM_EV_ADD_SUPPLEMENTARY_SECTION);
         }
    }

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "EITPFFromVerticalDevice", "return status =%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVMHNSM_GetXconnState
 *  Description   : This function returns conection state
 *  Parameters    : [IN] xconnection: xconnindex
 *
 *  Returns       : STATUS
 ******************************************************************************/
HNSM_XCONN_STATE SVMHNSM_GetXconnState(ULONG xconnection)
{
    CORE_CONNECTION *pcc = {0};
    HNSM_XCONN_STATE xconn_state = HNSM_XCONN_NOT_AVAILABLE;
    STATUS status=OK;
    XCGetLock();

    status=XCGetCoreConnection(xconnection, &pcc);
    if(status==OK){

    /*Map SVM xconn state to HNSM xconn state*/
        switch(pcc->state)
        {
            case XC_AVAILABLE:
                xconn_state = HNSM_XCONN_AVAILABLE;
            break;
            case XC_ALLOCATED:
                xconn_state = HNSM_XCONN_ALLOCATED;
            break;
            case XC_PENDING:
                xconn_state = HNSM_XCONN_PENDING;
            break;
            case XC_CONFIGURED:
                xconn_state = HNSM_XCONN_CONFIGURED;
            break;
            case XC_ESTABLISHED:
                xconn_state = HNSM_XCONN_ESTABLISHED;
            break;
            case XC_WAITING_CA:
                xconn_state = HNSM_XCONN_WAITING_CA;
            break;
            case XC_RUNNING:
                xconn_state = HNSM_XCONN_RUNNING;
            break;
            default:
            break;
        }
    }
    XCFreeLock();

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SVMHNSM_GetXconnState", "return xconn_state =%d", xconn_state));

    return xconn_state;
}

/*******************************************************************************
 *
 *  Function Name : SetXconnStateToHNSM
 *  Description      : This function will send the information of xconnection state to HSNM
 *
 *  Parameters      : XCONNECTION xconnection ,  HNSM_XCONN_STATE hnsm_xconn_state..[IN]
 *  Changes          :
 *  Returns            : void
 *
 ******************************************************************************/
void SetXconnStateToHNSM(XCONNECTION xconnection, HNSM_XCONN_STATE hnsm_xconn_state)
{
    HNSM_SVMSetXCONNState(xconnection, hnsm_xconn_state);
}

/*******************************************************************************
 *
 *  Function Name : RegisterForServiceListUpdate
 *  Description      : This function will register for the service list update information
 *
 *  Parameters      : device_UDN, Notify_callback
 *  Changes          :
 *  Returns            : STATUS
 *
 ******************************************************************************/
 STATUS RegisterForServiceListUpdate(const UBYTE* device_udn, FP_GATEWAY_STATUS_HANDLER_CB notify_cb)
{
    BMS_EVENT event;
    STATUS status;

    event.type = BMS_EVENT_TYPE_REGISTER_FOR_SERVICE_LIST_UPDATE;
    event.payload.reg_serv_list_update.device_udn =device_udn;
    event.payload.reg_serv_list_update.callback= (void*)notify_cb;

    status = BMS_RegisterForServiceListUpdate(&event);

    return status;
}
#endif

#ifdef ENABLE_MEDIA_GATEWAY

STATUS SVMHNSM_HandleHorizontalStartRequest( HTTPSERVER_API_Connection_t http_connection,
                                              void* cookie)
{
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;

    notification.event = HNSMS_SVM_EVENT_HORIZENTAL_DEVICE_START_REQ;
    notification.payload.horizental_device_req.http_connection = http_connection;
    notification.payload.horizental_device_req.cookie = cookie;

    status = HNSMS_SVMNotifications(&notification);
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "SVMHNSM_HandleHorizontalStartRequest",
                       "status %u",status));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : SendEITPFToClientVerticalDevice
 *  Description   : This function will send the eitpf data to HNSM Server so that it
 *                : can be transferred to IP Client.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SendEITPFToClientVerticalDevice( XCONNECTION xconnection,
                                        UBYTE *eitpf_section0,
                                        USHORT eitpf_section0_length,
                                        UBYTE *eitpf_section1,
                                        USHORT eitpf_section1_length)
{
    CONTEXT_ID context_id;
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;

    status = CONTEXT_GetContextIDByXconnection(xconnection, &context_id);

    if(status == OK)
    {
        notification.event = HNSMS_SVM_EVENT_EIT_PF_AQUIRED;
        notification.payload.eit_pf_update.context_id = context_id;

        notification.payload.eit_pf_update.eit_pf_section_zero = eitpf_section0;
        notification.payload.eit_pf_update.eit_pf_section_zero_size = eitpf_section0_length;
        notification.payload.eit_pf_update.eit_pf_section_one = eitpf_section1;
        notification.payload.eit_pf_update.eit_pf_section_one_size = eitpf_section1_length;

        STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendEITPFToClientVerticalDevice",
                                      "xconnection %d context id %d, eit_pf_section_zero 0x%X eit_pf_section_zero_size %d eit_pf_section_one 0x%X eit_pf_section_one_size %d",
                                      xconnection,
                                      context_id,
                                      notification.payload.eit_pf_update.eit_pf_section_zero,
                                      notification.payload.eit_pf_update.eit_pf_section_zero_size,
                                      notification.payload.eit_pf_update.eit_pf_section_one,
                                      notification.payload.eit_pf_update.eit_pf_section_one_size));

        status = HNSMS_SVMNotifications(&notification);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SendEITPFToClientVerticalDevice",
                            "CONTEXT_GetContextIDByXconnection failed",
                            xconnection));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendSignalStatusToClientVerticalDevice
 *  Description      : This function will send the signal status to HNSM Server so that it
 *                           can be transferred to IP Client.
 *
 *  Parameters      : XCONNECTION xconnection       IN
 *  Changes          :
 *  Returns            : STATUS
 *
 ******************************************************************************/

STATUS SendSignalStatusToClientVerticalDevice(XCONNECTION xconnection, HNSM_MGW_STATUS signal_status)
{
    CONTEXT_ID context_id;
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;

    if( OK == CONTEXT_GetContextIDByXconnection(xconnection, &context_id))
    {
        notification.event = HNSMS_SVM_EVENT_SIGNAL_STATUS;
        notification.payload.signal_status_update.context_id = context_id;
        notification.payload.signal_status_update.signal_status = signal_status;

        status = HNSMS_SVMNotifications(&notification);

    }
    STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SendSignalStatusToClientVerticalDevice",
                                    "xconnection %u signal_status %u status %u",
                                    xconnection,
                                    signal_status,
                                    status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : SendSystemStatusInfoUpdate
 *  Description      : This function will send the system status to HNSM server so that it
 *                           can be transferred to IP Client.
 *
 *  Parameters      : NONE
 *  Changes          :
 *  Returns            : STATUS
 *
 ******************************************************************************/

STATUS SendSystemStatusInfoUpdate(HNSM_SI_TABLE_ID_MASK table_mask)
{
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;

#ifdef ENABLE_UPNP_BMS_SERVICE

    notification.event = HNSMS_SVM_EVENT_SERVICE_LIST_UPDATE;
    notification.payload.serv_list_update.list_update_info.source = HNSM_SL_SOURCE_HOME_NETWORK; /*SOURCE_HOME_NETWORK*/
    notification.payload.serv_list_update.list_update_info.status = HNSM_SL_STATUS_SUCCESS; /*STATUS_SUCCESS*/
    notification.payload.serv_list_update.list_update_info.table_mask = table_mask;

    status = HNSMS_SVMNotifications(&notification);

    STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SendSystemStatusInfoUpdate",
                                    "status %u",status));

#endif /*ENABLE_UPNP_BMS_SERVICE*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendCADRMStatusToClientVerticalDevice
 *  Description      : This function will send the Ca and DRM  status to HNSM Server so that it
 *                           can be transferred to IP Client.
 *
 *  Parameters      : XCONNECTION xconnection       IN
 *  Changes          :
 *  Returns            : STATUS
 *
 ******************************************************************************/

STATUS SendCADRMStatusToClientVerticalDevice(XCONNECTION xconnection,
                                             ULONG ca_viewing_problem,
                                             ULONG drm_viewing_problem,
                                             ULONG ca_card_status)
{
    CONTEXT_ID context_id;
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;

    if(OK == CONTEXT_GetContextIDByXconnection(xconnection, &context_id))
    {
        notification.event = HNSMS_SVM_EVENT_CADRM_STATUS;
        notification.payload.cadrm_status_update.context_id = context_id;
        notification.payload.cadrm_status_update.ca_drm_status.ca_viewing_problem = ca_viewing_problem;
        notification.payload.cadrm_status_update.ca_drm_status.drm_viewing_problem = drm_viewing_problem;
        notification.payload.cadrm_status_update.ca_drm_status.ca_card_error = ca_card_status;

        status = HNSMS_SVMNotifications(&notification);
    }

    STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SendCADRMStatusToClientVerticalDevice",
                                    "xconnection %u ca_viewing_problem %u drm_viewing_problem %u "
                                    "ca_card_error %u status %u",
                                    xconnection,
                                    ca_viewing_problem,
                                    drm_viewing_problem,
                                    ca_card_status,
                                    status));
    return status;

}


/*******************************************************************************
 *
 *  Function Name : SendCADRMStatusToClientVerticalDevice
 *  Description      : This function will send the finger print to HNSM Server so that it
 *                           can be transferred to IP Client.
 *
 *  Parameters      : XCONNECTION xconnection       IN
 *  Changes          :
 *  Returns            : STATUS
 *
 ******************************************************************************/

STATUS SendCADRMFingerPrintInfoToClientVerticalDevice(SVM_PL_CADRM_FINGER_PRINT_INFO *fp_info)
{
    CONTEXT_ID context_id = 0;
    HNSMS_SVM_EVENT_NOTIFY notification={0};
    STATUS status = OK;

    notification.event = HNSMS_SVM_EVENT_CADRM_FINGER_PRINT;
    if(fp_info->ofp_info.ofp_source == OFP_SOURCE_ECM)
    {
     	status = CONTEXT_GetContextIDByXconnection(fp_info->xconnection, &context_id);
    }
    notification.payload.finger_print_info.context_id = context_id;
    notification.payload.finger_print_info.ofp_info.ofp_source = fp_info->ofp_info.ofp_source;
    notification.payload.finger_print_info.ofp_info.ofp_active = fp_info->ofp_info.ofp_active;
    notification.payload.finger_print_info.ofp_info.text_length = fp_info->ofp_info.text_length;

    memcpy_s(notification.payload.finger_print_info.ofp_info.region_data,OFP_REGION_DATA_LENGTH,fp_info->ofp_info.region_data,OFP_REGION_DATA_LENGTH);
    memcpy_s(notification.payload.finger_print_info.ofp_info.text,MAX_OFP_TEXT_LENGTH,fp_info->ofp_info.text,MAX_OFP_TEXT_LENGTH);

    STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SendCADRMFingerPrintInfoToClientVerticalDevice",
                                    "context_id=[%d] ofp_source=[%d] ofp_active=[%d] text_length=[%d]"
                                    " region_data0=[%d] text0=[%d]"
                                    ,notification.payload.finger_print_info.context_id,notification.payload.finger_print_info.ofp_info.ofp_source
                                    ,notification.payload.finger_print_info.ofp_info.ofp_active
                                    ,notification.payload.finger_print_info.ofp_info.text_length
                                    ,notification.payload.finger_print_info.ofp_info.region_data[0]
                                    ,notification.payload.finger_print_info.ofp_info.text[0]));
    if(status == OK)
    {
        status = HNSMS_SVMNotifications(&notification);
    }

    return status;

}


STATUS SVMHNSM_GetStreamingPreferredLang( XCONNECTION xconnection,
                                      LANG_PREF preference,
                                      ISO639 *langauge,
                                      UBYTE comp_type)
{
    STATUS status = NOT_OK;
    CONTEXT *pcontext = NULL;
    ISO639 streaming_lang[3] = {0};

    if (OK == CONTEXT_GetContextByXconnection(xconnection, &pcontext))
    {
         XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "SVMHNSM_GetStreamingPreferredLang",
                           "preference %d xconnection %d context %d comp_type %d",
                           preference,
                           xconnection,
                           pcontext->context_id,
                           comp_type));

         status = HNSMS_GetStreamingPreferredLang(pcontext->context_id, &streaming_lang[0], comp_type);
         if (status == OK)
        {
            switch(preference)
            {
             case PREF1_LANG:
                 memcpy(langauge, &(streaming_lang[0]), sizeof(ISO639));
                 break;

             case PREF2_LANG:
                memcpy(langauge, &(streaming_lang[1]), sizeof(ISO639));
                break;

             case PREF3_LANG:
                 memcpy(langauge, &(streaming_lang[2]), sizeof(ISO639));
                 break;

             case OVERRIDE_LANG:
             case DEFAULT_LANG:
             default:
                 status = NOT_OK;
                 break;
            }
        }
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SVMHNSM_GetStreamingPreferredLang",
                                    "After lang selection exit status [%d]"
                                    "lan =>[%c][%c][%c]",
                                     status, langauge->lang[0],
                                     langauge->lang[1],
                                     langauge->lang[2]));
    return status;
}

static void RemoveDuplicateSubtitleLang(UBYTE *total_num, PMT_COMPONENT_DATA* sub_data)
 {
     UBYTE idx = 0,j, k;

     for (idx = 0 ; idx < *total_num; idx++)
     {
         for (j = idx+1; j < *total_num; j++)
         {
             if (sub_data[idx].comp_data.sub_data.language == sub_data[j].comp_data.sub_data.language)
             {
                 for (k = j; k+1 < *total_num; k++)
                 {
                    sub_data[k].comp_data.sub_data.language = sub_data[k+1].comp_data.sub_data.language;
                    sub_data[k].comp_data.sub_data.sub_comp_type = sub_data[k+1].comp_data.sub_data.sub_comp_type;
                 }
                 --(*total_num);
                 sub_data[*total_num].comp_data.sub_data.language = 0;
                 sub_data[*total_num].comp_data.sub_data.sub_comp_type = SUBTITLE_NONE;
             }
         }
     }
 }


/*******************************************************************************
 *
 *  Function Name    : SendPMTLangToCD (Audio/SUbtitle)
 *  Description      : This function will send the audio and Subtitle lang
 *                      to HNSM Server so that it can be transferred to IP Client.
 *
 *  Parameters      : XCONNECTION xconnection       IN
 *  Changes          :
 *  Returns            : STATUS
 *
 ******************************************************************************/
 STATUS SendPMTLangToCD(XCONNECTION xconnection,
                            ULONG comp_type,
                            void *comp_info,
                            ISO639 current_lang_info,
                            UBYTE total_num)
 {
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;
    UBYTE idx = 0;
    USHORT count = 0;
    CONTEXT *pcontext = NULL;
    AUDIO_COMPONENT_IN_PMT *audio_info = NULL;
    PMT_COMPONENT_DATA *subtitle_data  = NULL;
    ISO639 language = {{0,0,0}};
    UBYTE num_of_lang_copied = 0;
    BOOLEAN is_streaming_lang = TRUE;   /* In case there are multiple instance of currently streaming lang we will not copy it
    because of strcmp below returning true for all the instances which isn't correct. Hence adding "is_streaming_lang" variable
    which skips copying only for one instance and remaining are copied */

    notification.event = HNSMS_SVM_EVENT_AUDIO_SUBTITLE_LANG_UPDATE;
    notification.payload.audio_subtitle_lang_update.xcon = xconnection;
    notification.payload.audio_subtitle_lang_update.component_type = comp_type;

    if (OK == CONTEXT_GetContextByXconnection(xconnection, &pcontext))
    {
        notification.payload.audio_subtitle_lang_update.context_id = pcontext->context_id;
    }

    /* first lang should be currently streaming language */
    strncpy((char *)&notification.payload.audio_subtitle_lang_update.langauge[count],
        (char *)current_lang_info.lang, sizeof(ISO639));
    count+=sizeof(ISO639);
    ++num_of_lang_copied;

    if (comp_type == CT_AUDIO)
    {
        audio_info = (AUDIO_COMPONENT_IN_PMT*)comp_info;
         /*Going through PMT Audio lang And Copy to array of payalod*/
        for (idx = 0 ; idx < total_num; idx++)
        {
            if((!strncmp(current_lang_info.lang,audio_info[idx].language.lang,HNSM_MAX_LANG_LEN)) && (is_streaming_lang == TRUE))
            {
                is_streaming_lang = FALSE;
                continue;/* skip if its currently streaming lang as its already added */
            }
            strncpy((char *)&notification.payload.audio_subtitle_lang_update.langauge[count],
                (char *)audio_info[idx].language.lang, sizeof(ISO639));
            count+=sizeof(ISO639);
            ++num_of_lang_copied;
        }
    }
    else if (comp_type == CT_SUBTITLES)
    {
        subtitle_data = (PMT_COMPONENT_DATA*)comp_info;
        /* Currently, we are not supporting same language with multiple pids as index based subtitle
                    selection is not implemented as of now */
        RemoveDuplicateSubtitleLang(&total_num, subtitle_data);

        /*Going through PMT Subtitle lang And Copy to array of payalod*/
        for (idx = 0 ; idx < total_num; idx++)
        {
            if (subtitle_data[idx].comp_data.sub_data.sub_comp_type == SUBTITLE_DVB)
            {
                 /* Convert to ISO639 */
                BinaryToIso639(subtitle_data[idx].comp_data.sub_data.language, &language);
                if((!strncmp(current_lang_info.lang,language.lang,HNSM_MAX_LANG_LEN)) && (is_streaming_lang == TRUE))
                {
                    is_streaming_lang = FALSE;
                    continue;/* skip if its currently streaming lang as its already added */
                }
                strncpy((char *)&notification.payload.audio_subtitle_lang_update.langauge[count],
                    (char *)language.lang, sizeof(ISO639));
                count+=sizeof(ISO639);
                ++num_of_lang_copied;
            }
        }
     }

    notification.payload.audio_subtitle_lang_update.num_of_lang = num_of_lang_copied;
    status = HNSMS_SVMNotifications(&notification);
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SendPMTAudiolangToCD",
                                    "After PMT Acquired status [%d]"
                                    " xconnection[%d] compt type [%d] num [%d]",
                                     status, xconnection,
                                     comp_type,
                                     num_of_lang_copied));
}


#endif

