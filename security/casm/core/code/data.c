/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without whose
*  prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE X
*  Task/Module Name    :  CA Interface
*  File Name           :  ca_data.c
*  Author              :  Bernard Wozny
*  Originated          :  January 2000
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    02.01.96 - v1.0        Initial version.
*
*  $Revision:   1.7  $$Author:   rameshbabup  $$Date:   Feb 26 2007 19:35:06  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apicaprv.h"

/* Intermodule includes */
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#include "casm_ev.h"
#include "nvmcore.h"
#include "coretask.h"
#include "_n3t008.h"

#ifdef ENABLE_XADS_SUPPORT
#include "dpe_api.h"
#endif /* ENABLE_XADS_SUPPORT */

/* Intramodule includes */
#include "gca_int.h"
#ifdef CI_SUPPORT
#include "ci_ca.h"
#include "cinvram.h"
#endif /*CI_SUPPORT*/
#include "caoshndl.h"


#ifdef AMS_30_SUPPORTED

#include "ams.h"

#else /* !AMS_30_SUPPORTED */

#if CORE >= 40
#define XCHAR char
typedef unsigned char XUCHAR;
typedef unsigned short XUSHORT;
typedef unsigned long XULONG;
#endif

#include "amsdefs.h"
#include "amsapi.h"

#endif /* AMS_30_SUPPORTED */

#ifdef ENABLE_PPM_SUPPORT
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "apippm.h"
#endif

static NDS_STATUS DataToIrd(int length, NDS_BYTE *data);
static int SendNCPEvent(UBYTE length, UBYTE *data);

extern void InitialiseAntiTaping(void);
extern NDS_STATUS X_DataToIrd(int length, NDS_BYTE *data);


extern OS_EVENT *CASM_EV_QUEUE;

#ifdef CI_SUPPORT
#define CIM_OFF              (0)
#define CIM_ON               (1)
#endif /*CI_SUPPORT*/

/******************************************************************************
 *
 *  Function Name : X_DataToIrd
 *  Description   : This function will send data recieved over air to the IRD
 *
 *  Parameters    : int length
 *                : NDS_BYTE *data
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_DataToIrd(int length, NDS_BYTE *data)
{
    return((NDS_STATUS)DataToIrd(length, data));
}

/*******************************************************************************
 *
 *  Function Name : DataToIrd
 *  Description   : This is a generic function called by the verifier to direct
 *                : data into the IRD. This should only be data that the verifier
 *                : doesn't not need to know about, ie Macrovision.
 *                : It is just used to pass data onto the core.
 *
 *  Parameters    : length - the length of the data stream
 *                : *data    - a pointer to the data stream
 *                :
 *                : The data stream comprises the following format:
 *                :
 *                : Bytes        Description
 *                : =========================
 *                : 0            Action Type
 *                : 1 to         Data
 *                :
 *                : Action Type is defined as:
 *                :
 *                : 0x00        Reserved
 *                : 0x01        Macrovision V6.0 and V6.1 (Data Length 14 bytes)
 *                : 0x02        Macrovision    V7.0 (Data Length 19 bytes 18+1)
 *                : 0x03        as yet undefined
 *                : 0x06        Baby Bear NCP (Network Control Protocol) message (Data Length <=63 bytes)
 *                : 0x10        iVG - AMS EMM data
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static NDS_STATUS DataToIrd(int length, NDS_BYTE *data)
{
    NDS_STATUS status = NOT_OK;
    void *buffer = NULL;
    DATA_TO_IRD_PAYLOAD data_payload;

#ifdef AMS_30_SUPPORTED
    AMS_STATUS ams_status;
    long amsValue = 0;
#endif /* AMS_30_SUPPORTED */

    switch(data[0])
    {
        case MACROVISION_DATA_V6:  /* Macrovision V6.0 and V6.1 */
            CORE_ConfigureMacrovisionV6((UBYTE)length, (UBYTE*)data);
            status = OK;
            break;

        case MACROVISION_DATA_V7:  /* Macrovision V7.0 and V7.1 */
            CORE_ConfigureMacrovisionV7((UBYTE)length, (UBYTE*)data);
            status = OK;
            break;

        case NCP_MESSAGE:
            status = SendNCPEvent((UBYTE)length, (UBYTE*)data);
            break;

#ifndef AMS_30_SUPPORTED
        case AMS_MESSAGE:
        {
            EMM_T ams_stb;
            AMS_STATUS ams_status;

            ams_stb.message_length = length;
            ams_stb.msg = data;
            ams_status = AMS_Event(VERIFIER, EMM_MODE, sizeof(ams_stb), &ams_stb);
            if (ams_status == AMS_SUCCEEDED)
            {
                status = OK;
            }
        }
            break;
#endif /* !AMS_30_SUPPORTED */

#ifdef CI_SUPPORT
        case CIM_CONTROL: /* common interface enabling or disabling */
            if (data[1] == CIM_ON)
            {
                /* First store in NVRAM the new status */
                StoreCamEnablingStatus(TRUE);
                status=EnableCam(TRUE);
            }
            else
            {
                StoreCamEnablingStatus(FALSE);
                status=EnableCam(FALSE);
            }
            break;
#endif /*CI_SUPPORT*/

#ifdef AMS_30_SUPPORTED
        case AMS_CALLBACK_MESSAGE:
            ams_status = AMS_ImmediateCallback(amsValue);
            if (ams_status == AMS_SUCCEEDED)
            {
                status = OK;
            }
            break;
#endif /* AMS_30_SUPPORTED */

       /*Add other action types to be handled by Core also over here */
        case NAME_RESOLUTION:
            /* Store payload in heap and post to CASM queue. */
            /* Free heap in CASM task after event handling */
#ifdef CA_DEBUG
            CaInfo("Rxed action type %d buffer length %d", data [0], length);
#endif
            data_payload.length = length;
            data_payload.buffer_handle = CORE_MAlloc (length);

            if (NULL == data_payload.buffer_handle)
            {
#ifdef CA_DEBUG
                CaInfo("Memory allocation failed!!!");
#endif
                break;
            }

            buffer = CORE_MLock (data_payload.buffer_handle);

            if (NULL == buffer)
            {
#ifdef CA_DEBUG
                CaInfo("Lock of %x failed!!!", data_payload.buffer_handle);
#endif
                CORE_MFree (data_payload.buffer_handle);
                break;
            }

            memcpy (buffer, data, length);

            CORE_MUnlock (data_payload.buffer_handle);

            if (OSQPostPayload (CASM_EV_QUEUE, CA_EV_DATA_TO_IRD,
                            &data_payload, sizeof(data_payload)) == OS_NO_ERR)
            {
                status = OK;
            }
            else
            {
                /* Enable to post the event, so free the allocated memory */
                CORE_MFree (data_payload.buffer_handle);
            }
            break;

#ifdef ENABLE_XADS_SUPPORT
        case TARGETTED_ADVTERTISING_PROFILE:
            {
                 DPE_GetNewEmm(length, data);
            }
            break;
#endif /* ENABLE_XADS_SUPPORT */

        default:
#ifdef CA_DEBUG
            CaInfo("Sending RAW EMM data to application. First five data bytes: 0x%02X%02X%02X%02X%02X, Length: %lu",
                    *((UBYTE*)&data[0]), *((UBYTE*)&data[1]), *((UBYTE*)&data[2]),
                    *((UBYTE*)&data[3]), *((UBYTE*)&data[4]), length);
#endif
            /* Unless max payload size is reduced to 64 again, we should not have any issues */
            if (length > OS_MAX_PAYLOAD_SIZE)
            {
#ifdef CA_DEBUG
                CaInfo("Warning!!! Payload length exceeds uCos's capabilities (Max Payload Size: %lu)!!!",
                                OS_MAX_PAYLOAD_SIZE);
#endif
                break;
            }

/* If HANDLE_REBOOT_REQUEST_EMM_IN_MW is defined then box will reboot after predefined # of seconds
(which can be configured in client.cfg) once Forced reset EMM is received.*/
#ifdef HANDLE_REBOOT_REQUEST_EMM_IN_MW
            if(data[0] == CA_DATA2IRD_ACTION_TYPE_TARGET_RESET_REQUEST)
            {
                CORE_HandleRebootEMM();
            }
#endif /* HANDLE_RESET_REQUEST_EMM_IN_MW */

            status = CaOsEventSendToApp((ULONG)EV_CA_RAW_DATA_TO_IRD, (void*)data, length);
            
            /*If feature PPM is enable than few of planner action related EMM 
            are handled in PPM */
#ifdef ENABLE_PPM_SUPPORT
            /*Post the remote booking and target xpush actions to PPM task */
            if ((data[0] == CA_DATA2IRD_ACTION_TYPE_REMOTE_BOOKING) || 
                (data[0] == CA_DATA2IRD_ACTION_TYPE_TARGET_XPUSH))
            {
                if (PPM_API_STATUS_OK !=
                    PPM_API_PostExtEvent(EV_CA_RAW_DATA_TO_IRD, (void*)data, length))
                {
#ifdef CA_DEBUG
                  CaInfo("Warning!!! EV_CA_RAW_DATA_TO_IRD actionType[%d] failed to post in PPM task!!!",
                            data[0]);
#endif
                }
            }
#endif
            break;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SendNCPEvent
 *  Description   : Send the EV_NCP_MESSAGE event to the application
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
/* hack */
/* how are we going to do this NCP message crap then ?? */
extern OS_EVENT *APP_EV_QUEUE;
#define EV_NCP_MESSAGE              0x00060701UL

static int SendNCPEvent(UBYTE length, UBYTE *data)
{
    static PL_NCP_MESSAGE payload;

    int status = OK;

    memset(&payload.ncp_data[0],
           0,
           sizeof(PL_NCP_MESSAGE));

    memcpy(&payload.ncp_data[0],
           (data + sizeof(UBYTE)),
           (length - 1));

    if(OSQEasyPost(&payload,
                   sizeof(payload),
                   APP_EV_QUEUE,
                   OSGetTaskID(),
                   0x01,
                   EV_NCP_MESSAGE) != OS_NO_ERR)
    {
        status = NOT_OK;
    }

    return(status);
}

