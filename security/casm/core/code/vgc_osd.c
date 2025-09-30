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
*  Project Name        :    SkyMexico
*  Task/Module Name    :    casm/core
*  File Name           :    vg_osd.c
*  Author              :    Suman
*  Originated          :
*
*  Description         :    This file contains the ca osd implementation, compliant 
*                            with VGC apis
*
*******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"

/* API includes */
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "sac_support.h"
#include "vgc_drm.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "casm_ev.h"
#include "vgc_api.h"
#include "vgc_osd.h"
#include "vg_cadrm_api.h"
#include "vg_session.h"

#include "system_common.h"
#include "systemstring.h"

static uint32_t f_Vgc_OsdInfo_handle = 0;

static VGC_API_STATUS OsdInfoNotificationCallbackFromVGC(VGC_API_Handle obj_handle);

extern GCA_STATUS CaOsStoreAndSendVgcOsdMsgToApp(PL_CA_OSD_MSG *payload);
/*******************************************************************************
 *
 *  Function Name : OsdInfoNotificationCallbackFromVGC
 *  Description   : callback registered with VGC to receive osd Info
 *
 *  Parameters    : obj_handle - OsdInfo Object handle.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static VGC_API_STATUS OsdInfoNotificationCallbackFromVGC(VGC_API_Handle obj_handle)
{
    VGC_API_STATUS status = VGC_API_STATUS_OK;
    CA_PL_OSD_INFO_FROM_VGC casm_vgc_osd_info_payload = {0};

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "osdInfoNotificationCallbackFromVGC",
                "VGCOSD: callback from VGC obj_handle %d", obj_handle));

    casm_vgc_osd_info_payload.vgc_osd_info_object_handle = (uint32_t)obj_handle;

    if (OK != SendCasmEvent( CASM_EV_OSD_INFO_FROM_VGC,
                             (void*) &casm_vgc_osd_info_payload,
                             sizeof(CA_PL_OSD_INFO_FROM_VGC)))
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "osdInfoNotificationCallbackFromVGC",
                "VGCOSD: SendCasmEvent failed !!!"));
        status = VGC_API_STATUS_FAIL;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGCOsdInfoInit
 *  Description   : Initialize OsdInfo object using VGC APIs
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void VGCOsdInfoInit()
{
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;

    do{
        if(VGC_API_STATUS_OK != (status = VGC_API_OsdInfo_CreateObject((VGC_API_Handle *)&f_Vgc_OsdInfo_handle)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfoInit",
                            "VGCOSD: VGC_API_OsdInfo_CreateObject failed %d", status));
            break;
        }
        if(VGC_API_STATUS_OK != (status = VGC_API_OsdInfo_SetClientNotify((VGC_API_Handle)f_Vgc_OsdInfo_handle,OsdInfoNotificationCallbackFromVGC)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfoInit",
                            "VGCOSD: VGC_API_OsdInfo_SetClientNotify failed %d", status));
            if(VGC_API_STATUS_OK != (status = VGC_API_OsdInfo_DestroyObject((VGC_API_Handle)f_Vgc_OsdInfo_handle)))
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfoInit",
                            "VGCOSD: VGC_API_OsdInfo_DestroyObject failed %d", status));
            }
            f_Vgc_OsdInfo_handle = 0;
            break;
        }
    }while(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : VGCOsdInfo_HandleMessage
 *  Description   : Handling Osd Info message received from Verifier
 *
 *  Parameters    : void *payload
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void VGCOsdInfo_HandleMessage(void *payload)
{
    CA_PL_OSD_INFO_FROM_VGC *casm_vgc_osd_info_payload = (CA_PL_OSD_INFO_FROM_VGC*)payload;
    uint32_t msg_number = 0xFF;
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    GCA_STATUS gc_status = NOT_OK;
    SYSTEMSTRING_Encoding encoding = SYSTEMSTRING_ENCODING_UNDEF;
    uint32_t string_len = 0;
    SYSTEMSTRING_Handle osd_string_handle;
    void *text_msg_mem_tag;
    UBYTE *msg_store;
    uint32_t copied_len = 0;
    PL_CA_OSD_MSG osd_payload;
    VGC_API_Handle osdInfo_handle = (VGC_API_Handle)casm_vgc_osd_info_payload->vgc_osd_info_object_handle;

    do{
        if(VGC_API_STATUS_OK != (status = VGC_API_OsdInfo_GetMessageNumber(osdInfo_handle,&msg_number)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                            "VGCOSD: VGC_API_OsdInfo_DestroyObject failed %d", status));
            break;
        }
        if(msg_number == VGC_API_EXCEPTION_MESSAGE_PRESENT)
        {
            if(VGC_API_STATUS_OK != (status = VGC_API_OsdInfo_GetMessage(osdInfo_handle,&osd_string_handle)))
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                            "VGCOSD: VGC_API_OsdInfo_GetMessage failed %d", status));
                break;
            }
            if(SYSTEMSTRING_STATUS_OK != (sys_status = SYSTEMSTRING_GetEncoding(osd_string_handle,&encoding)))
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                        "VGCOSD: SYSTEMSTRING_GetEncoding failed %d", sys_status));
                break;
            }
            if(SYSTEMSTRING_STATUS_OK != (sys_status = SYSTEMSTRING_GetByteLength(osd_string_handle,
                                      encoding, (uint32_t *)&string_len)))
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                        "VGCOSD: SYSTEMSTRING_GetEncoding failed %d", sys_status));
                break;
            }
            if((text_msg_mem_tag = CORE_MAlloc(string_len)) != NULL)
            {
                if((msg_store = CORE_MLock(text_msg_mem_tag)) != NULL)
                {
                    if(SYSTEMSTRING_STATUS_OK != (sys_status = SYSTEMSTRING_GetBytes(osd_string_handle,
                                        encoding, string_len, (uint32_t *)&copied_len, msg_store)))
                    {
                        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                            "VGCOSD: SYSTEMSTRING_GetBytes failed %d", sys_status));
                        break;
                    }
                    osd_payload.extra_info = msg_store;
                    osd_payload.msg_handle = (ULONG)osd_string_handle;
                    osd_payload.msg_number = msg_number;
                    osd_payload.msg_text_length = string_len;
                    if(GCA_OK != (gc_status = CaOsStoreAndSendVgcOsdMsgToApp(&osd_payload)))
                    {
                        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                                  "VGCOSD: CaOsStoreAndSendVgcOsdMsgToApp failed %d", gc_status));
                    }
                    CORE_MUnlock(text_msg_mem_tag);
                    CORE_MFree(text_msg_mem_tag);
                }
                else
                {
                    CORE_MFree(text_msg_mem_tag);
                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                        "Memory allocation failed for msg_store "));
                    break;
                }
            }
        }
        else if((msg_number == VGC_API_EXCEPTION_CLEAR_OSD_MESSAGE) ||
            (msg_number >= VGC_API_EXCEPTION_FIRST_PRESTORED_OSD_MESSAGE && msg_number <= VGC_API_EXCEPTION_LAST_PRESTORED_OSD_MESSAGE))
        {
            osd_payload.extra_info = NULL;
            osd_payload.msg_handle = 0;
            osd_payload.msg_number = msg_number;
            osd_payload.msg_text_length = 0;
            if(GCA_OK != (gc_status = CaOsStoreAndSendVgcOsdMsgToApp(&osd_payload)))
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGCOsdInfo_HandleMessage",
                          "VGCOSD: CaOsStoreAndSendVgcOsdMsgToApp failed %d", gc_status));
            }
        }
    }while(0);
}

