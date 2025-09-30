/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*                        aka - NDS Broadcast
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Generic CA Interface
*  Task/Module Name    :  Verifier Interface
*  File Name           :  ver_i_nl.c
*  Author              :  Chris Power
*  Originated          :
*
*  Description         :  Dummy Interface to Verifier
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <time.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"

/* Intramodule includes */
#include "appqueue.h"
#include "_n3t008.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#include "ca_core.h"
#include "pmtclass.h"
#include "gca_int.h"
#include "n3t009.h"
#include "n3t309.h"
#include "n3t008.h"
#include "can3app.h"
#include "casm_ev.h"
#include "hdiboot.h"
#include "cft122.h"
#include "caoshndl.h"
#include "cautil.h"

/* this is a temp file, supress the
   unused parameter warning in lint */
/*lint -e715*/

#define VERIFIER_EVENT_OFFSET   (0x8000)
/*CQ1299961: This is changed to 8 to support application id upto 255.
             This is used to mask the component id field in Download EMM.
			 Although component_id field is a ULONG field, currntly only 1 byte is used*/
#define VERSION_ID_SIZE_IN_BITS 8

/* defines for Generic STB Control Messages as defined in CF-T122 */
#define CONTROL_ACTION_OFFSET (0)

static enum {DISABLED, ENABLED} process_ca_status_events = ENABLED;

#define MAX_CA_APP_EVENT_LISTENERS  5

static CA_NOTIFY_APP_EVENT_FUNC ca_app_evt_listeners [MAX_CA_APP_EVENT_LISTENERS] = {0};

static KEEP_ALIVE_TEST_DATA f_keep_alive_test_data;
OS_EVENT *keep_alive_test_sem = NULL;

void GenerateKeepAliveTestDataDescriptor(UBYTE* buff, ULONG buff_length, ULONG *bytes_copied);

void ProcessKeepAliveRequest(void* payload);
void ProcessKeepAliveResponse(void* payload);

#ifdef VG_SESSION_SUPPORT
/******************************************************************************
 *
 *  Function Name : XFourBytesToUlong
 *  Description   :
 *
 *  Parameters    : unsigned char
 *
 *  Changes       :
 *  Returns       : unsigned long
 *
 ******************************************************************************/
static unsigned long XFourBytesToUlong (unsigned char *bts)
{
   return(((unsigned long)bts[0]<<24) + ((unsigned long)bts[1]<<16) + ((unsigned long)bts[2]<<8) + ((unsigned long)bts[3]));
}
#endif /*VG_SESSION_SUPPORT*/

/******************************************************************************
 *
 *  Function Name : X_GetHandleProperties
 *  Description   : This function will retrieve handle properties from the IRD
 *
 *  Parameters    : int request
 *                : NDS_ULONG data_handle
 *                : NDS_ULONG *flags
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_GetHandleProperties(int request,
                                 NDS_ULONG data_handle,
                                 NDS_ULONG *flags)
{
  return(NOT_OK);
}


/******************************************************************************
 *
 *  Function Name : DisableCaStatusEvents
 *  Description   : This function disables CASM processing of
 *                  CA_EV_CA_EVENT_STATUS  events by assigning DISABLED to
 *                  process_ca_status_events
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DisableCaStatusEvents(void)
{
    process_ca_status_events = DISABLED;
}


/******************************************************************************
 *
 *  Function Name : EnableCaStatusEvents
 *  Description   : This function enables CASM processing of
 *                  CA_EV_CA_EVENT_STATUS events by assigning ENABLED to
 *                  process_ca_status_events and requests verifier to refresh
 *                  purchase state by prompting it to send all current
 *                  CA_EV_CA_EVENT_STATUS events.
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void EnableCaStatusEvents(void)
{
    int num_events;
    APP_ID_DESCRIPTOR app_id =
    {
        APP_ID_DESCRIPTOR_TAG,
        8, /* descriptor length */
        {0, 0, 0, 0}, /* application id */
        {0, 0, 0, 0}  /* provider id */
    };

    process_ca_status_events = ENABLED;
    CaApi_EnumerateCaEventStatus((unsigned char *)&app_id, &num_events);
}


/******************************************************************************
 *
 *  Function Name : CA_SetNotifyApplicationEvent
 *  Description   : Function to register a function for getting the Verifier events.
 *
 *  Parameters    : caN3NotifyEvent: callback function.
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT_FUNC callback_func)
{
    int i;
    for (i = 0; i < MAX_CA_APP_EVENT_LISTENERS; i++)
    {
        if (NULL == ca_app_evt_listeners [i])
        {
            ca_app_evt_listeners [i] = callback_func;
            break;
        }
    }

    if (MAX_CA_APP_EVENT_LISTENERS == i)
    {
#ifdef CA_DEBUG
        CaInfo("Listeners exceeded max count supported!!!");
#endif
    }

    return;
}


/******************************************************************************
 *
 *  Function Name : X_SendApplicationEvent
 *  Description   : This function will send an event to the application task.
 *
 *  Parameters    : X_APP_ID application
 *                : NDS_ULONG event_id
 *                : NDS_BYTE payload_length
 *                : NDS_BYTE *payload
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_SendApplicationEvent(X_APP_ID application,
                                  NDS_ULONG event_id,
                                  NDS_BYTE payload_length,
                                  NDS_BYTE *payload)
{
    int i;
    NDS_STATUS status = NOT_OK;
    CASM_PL_VF_SEND_CASM_EVENT pld;
    PL_CA_CHANGE_IN_CARD_DATA data_payload;

    for (i = 0; i < MAX_CA_APP_EVENT_LISTENERS; i++)
    {
        if (NULL == ca_app_evt_listeners [i])
            break;

        (ca_app_evt_listeners [i]) (event_id, payload);
    }

    pld.event_id = event_id - VERIFIER_EVENT_OFFSET;

#ifdef CA_DEBUG
    CaInfo("X_SendApplicationEvent: %x ",pld.event_id);
#endif

    switch(pld.event_id)
    {
        /* iVG CA Status events (from the N3T309 interface) must be posted directly
           to the application using the relevant CASM event ID */
        case IVG_EV_CA_STATUS:
            status = CORE_PostApplicationEvent(EV_CA_IVG_STATUS, payload, (int)payload_length);
            break;

        case CA_EV_CHANGE_IN_CARD_DATA:
        {
            memcpy(&data_payload.payload_handle, payload, payload_length);
            if(GCA_OK == CaApi_GetCaEventPayloadLength(event_id, data_payload.payload_handle, (int *)&data_payload.size))
            {
                status = CORE_PostApplicationEvent(EV_CA_EVENT_CHANGE_IN_CARD_DATA, &data_payload, sizeof(PL_CA_CHANGE_IN_CARD_DATA));
            }
            else
            {
#ifdef CA_DEBUG
                CaInfo("CaApi_GetCaEventPayloadLength FAILED. Not posting an event to Application");
#endif
            }
        }
        break;

        case CA_EV_CA_EVENT_STATUS:
            if (process_ca_status_events == DISABLED)
            {
                status = OK;
                break;
            }
            /* else drop through into default case */

        /* N3T009 events should always be processed by the CASM */
        default:
            /*Get the payload handle (first 4 bytes)*/
            memcpy(&pld.payload_handle,
                   payload,
                   payload_length);

            status = SendCasmEvent(CASM_EV_VF_SEND_CASM_EVENT,
                                   &pld,
                                   sizeof(CASM_PL_VF_SEND_CASM_EVENT));
            break;
    }
    return status;
}

#ifdef VG_SESSION_SUPPORT
/******************************************************************************
 *
 *  Function Name : DX_SendApplicationEvent
 *  Description   : This function will send an event to the application task.
 *
 *  Parameters    : NDS_BYTE * application_identifier
 *                : int application_identifier_length
 *                : NDS_ULONG event_id
 *                : NDS_BYTE payload_length
 *                : NDS_BYTE *payload
 *
 *  Changes      :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS DX_SendApplicationEvent (NDS_BYTE* application_identifier,
                                    int application_identifier_length,
                                    NDS_ULONG event_id,
                                    NDS_BYTE payload_length,
                                    NDS_BYTE *payload)
{
   int i;
   NDS_STATUS stat;
   X_APP_ID app;

   i = 0;

   memset(&app, 0xFF, sizeof(app));
   while (i < application_identifier_length)
   {
      switch(application_identifier[i])
      {
      case APP_ID_008_DESCRIPTOR_TAG:
         app.application_id = XFourBytesToUlong(&application_identifier[i + 2]);
         app.provider_id = XFourBytesToUlong(&application_identifier[i + 6]);
         break;
      default:
         break;
      }
      i += application_identifier[i+1] + 2;
   }

#ifdef CA_DEBUG
   CaInfo("DX_SendApplicationEvent: %x",event_id);
#endif

   stat = X_SendApplicationEvent(app, event_id, payload_length, payload);
   return(stat);
}
#endif /*VG_SESSION_SUPPORT*/

/******************************************************************************
 *
 *  Function Name : GetSmsCallbackData
 *  Description   : This function obtains additional data for the callback.
 *                : This data will be transferred to the ACC/SMS
 *
 *  Parameters    : NDS_BYTE *data
 *                : int *data_length
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS GetSmsCallbackData(NDS_BYTE *data, int *data_length)
{
  NDS_STATUS status = OK;

  *data_length = 0;

  return(status);
}


/******************************************************************************
 *
 *  Function Name : X_InstructSwDownload
 *  Description   : This funciton will instruct the IRD to star a download
 *                : process.
 *
 *  Parameters    : X_SW_DOWNLOAD_EMM *start_download
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_InstructSwDownload(X_SW_DOWNLOAD_EMM *start_download)
{
    DOWNLOAD download;
    /*
     * background member of download union used here
     * could have been foreground since their composition is identical
     * the only fields of any relevance to foreground however are software_version
     * and USER_ACCEPTANCE_BIT.
     */
    download.background.software_version = (ULONG)start_download->new_sw_version;

    /*CQ1299961: PACE BL is implemented on the concept of application id. All changes realted to application id
                 is to make NDS MRS work with PACE BLs

     start_download->component_id.sw_component_id is considered as application id for GET 7230 PACE BL*/

    download.background.download_flags = start_download->component_id.sw_component_id & MASK(VERSION_ID_SIZE_IN_BITS);
    download.background.download_flags |= (ULONG)start_download->user_acceptance << USER_ACCEPTANCE_BIT;
    download.background.download_flags |= (ULONG)start_download->high_priority << HIGH_PRIORITY_BIT;
    download.background.download_flags |= (ULONG)start_download->switch_condition << SWITCH_COMPLETION_BIT; /* 3 bits */
    download.background.download_flags |= (ULONG)(start_download->download_type << DOWNLOAD_TYPE_BIT);
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    download.background.receiver_id.manufacturer_id = start_download->receiver_identifier.receiver_type.manufacturer_id;
    download.background.receiver_id.model_id = start_download->receiver_identifier.receiver_type.model_type;
    download.background.receiver_id.hardware_id = start_download->receiver_identifier.receiver_type.hardware_type;
#endif
    /* Casm shall ignore Software Download via EMMs received in IP Unicast mode */
    if(CaGetDeploymetMode() != CA_DEPLOYMENT_MODE_UNICAST)
    {
        CORE_DownloadSoftware(&download);
    }
    return OK;
}


/******************************************************************************
 *
 *  Function Name : X_SwitchSwCode
 *  Description   : This function indicates the swiutchover to new code. The
 *                : function is used only when the host device has two flash
 *                : memory banks, and download has been done in the background.
 *
 *  Parameters    : X_SW_SWITCH_EMM *switch_param
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_SwitchSwCode(X_SW_SWITCH_EMM *switch_param)
{
    return(CORE_SwitchSoftware((ULONG)switch_param->new_sw_version));
}


/******************************************************************************
 *
 *  Function Name : X_ProcessSoftwareDownloadAction
 *  Description   : This function is no longer used ??????? talk to paul.
 *
 *  Parameters    : X_DOWNLOAD_ACTION *action
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_ProcessSoftwareDownloadAction(X_DOWNLOAD_ACTION *action)
{
  NDS_STATUS status = OK;

  return(status);
}


/******************************************************************************
 *
 *  Function Name : ProcessCodeDownloadControl
 *  Description   : Parses a code download control message which is used to
 *                : initiate software download.
 *
 *  Parameters    : unsigned char *data - pointer to message
 *
 *  Changes       : Nothing
 *  Returns       : 0
 *
 ******************************************************************************/
static int ProcessCodeDownloadControl(const unsigned char *data)
{
    X_SW_DOWNLOAD_EMM start_download = {{{0}}};
    int     action_status = NOT_OK;
    BOOLEAN code_download_desc_valid = FALSE;
    BOOLEAN code_version_desc_valid  = FALSE;
    USHORT  msg_index = T122_FILT_TYPE_OFFSET_IN_STB_CTRL;
    USHORT  code_version=0;
    /*CQ:863468*/
    UBYTE   code_download_commence_mode = 0xFF;
    UBYTE   end_of_desc_loop_index;
    UBYTE   desc_tag;
    UBYTE   desc_len;


    /* control message consists of filter control and then code download
     * information sections. Check for this.
     */
    if (data[msg_index++] == T122_FILTER_CONTROL_TYPE)
    {
        /* we're not interested in the filter control descriptors so skip
         * them. The next byte contains the descriptor length.
         */
        msg_index += data[msg_index];

        /* we're at the last byte of the filter control descriptors so add 1
         * to get to the code download information control type.
         */
        msg_index++;

        /* should now be at code download information control type */
        if (data[msg_index++] == T122_CODE_DOWNLOAD_CONTROL_TYPE)
        {
            /* next byte contains total length of descriptor loop */
            /* calculate end of descriptor loop */
            end_of_desc_loop_index = msg_index + data[msg_index];
            msg_index++;

            /* now process descriptors */
            while(msg_index < end_of_desc_loop_index)
            {
                /* get tag and length */
                desc_tag = data[msg_index++];
                desc_len = data[msg_index++];

                switch(desc_tag)
                {
                    case T122_CODE_DL_COMMENCE_MODE_TAG:
                        code_download_commence_mode = data[msg_index];

                        /* we only support immediate and user acceptance modes */
                        if ((code_download_commence_mode == T122_IMMEDIATE_DL) ||
                            (code_download_commence_mode == T122_USER_ACCEPTANCE_DL))
                        {
                            code_download_desc_valid = TRUE;
                        }
                        break;

                    case T122_GENERIC_STB_CODE_VERSION_TAG:
                        code_version = ((USHORT)data[msg_index]) << 8;
                        code_version += data[msg_index+1];
                        code_version_desc_valid = TRUE;
                        break;

                    default:
                        break;
                }

                /* point to start of next descriptor */
                msg_index += desc_len;
            }

            /* did we find commence mode and code version descriptors? */
            if ((code_download_desc_valid == TRUE) && (code_version_desc_valid == TRUE))
            {
                /* we did so start the download. We'll use the existing X_InstructSwDownload()
                 * interface to do this.
                 */
                start_download.new_sw_version = code_version;

                /* we only support immediate and user acceptance modes */
                if (code_download_commence_mode == T122_IMMEDIATE_DL)
                {
                    start_download.user_acceptance = IMMEDIATE_DL;
                }
                else if (code_download_commence_mode == T122_USER_ACCEPTANCE_DL)
                {
                    start_download.user_acceptance = USER_ACCEPTANCE_DL;
                }

                X_InstructSwDownload(&start_download);

                action_status = OK;
            }

        } /* end if code download information control type */

    } /* end if filter control type */

    return action_status;
}


/******************************************************************************
 *
 *  Function Name : STBControlMsgHandler
 *  Description   : This function is registered with the Verifier via a call
 *                : to X_RegisterSTBControlMessageClient(). It is called when
 *                : an EMM is received to control the STB e.g. to trigger
 *                : software download.
 *
 *  Parameters    : unsigned char *data - pointer to message
 *                : int data_length     - length of message
 *                : int flags           - additional info about message
 *
 *  Changes       : Nothing
 *  Returns       : OK (0) or NOT_OK (1)
 *
 ******************************************************************************/

int STBControlMessageHandler(unsigned char *data, int data_length, int flags)
{
    int action_status = NOT_OK;

    /* check there is data and that it was delivered with a valid signature */
    if ((data != NULL)     &&
        (data_length > 0) &&
        ((flags & STB_CONTROL_VALID_SIGNATURE_MASK) != 0))
    {
        /* examine control action */
        switch(data[CONTROL_ACTION_OFFSET])
        {
            case T122_CODE_DOWNLOAD_CONTROL_ACTION:
                action_status = ProcessCodeDownloadControl(data);
                break;

            default:
                break;
        }

    }

    return action_status;
}

/******************************************************************************
 *
 *  Function Name : KeepAliveSemPend
 *  Description   : pends on keep_alive_test_sem semaphore.
 *                  If it is not created, it will be created
 *
 *  Parameters    : None
 *
 *  Changes       : Nothing
 *  Returns       : OK (0) or NOT_OK (non 0)
 *
 ******************************************************************************/
static GCA_STATUS KeepAliveSemPend(void)
{
    UBYTE err = OS_NO_ERR;
    if(keep_alive_test_sem == NULL)
    {
        keep_alive_test_sem = OSSemCreate(1);
    }
#ifdef CA_DEBUG
    CaInfo("KeepAliveSemPend Semaphore Created!!\n");
#endif

    OSSemPend(keep_alive_test_sem, 0, &err);

    if(OS_NO_ERR != err)
    {
#ifdef CA_DEBUG
        CaInfo("keep_alive_test_sem OSSemPend Failed!!\n");
#endif
    }

    return (GCA_STATUS)err;
}

/******************************************************************************
 *
 *  Function Name : KeepAliveSemPost
 *  Description   : Posts keep_alive_test_sem semaphore.
 *
 *  Parameters    : None
 *
 *  Changes       : Nothing
 *  Returns       : OK (0) or NOT_OK (non 0)
 *
 ******************************************************************************/
static GCA_STATUS KeepAliveSemPost(void)
{
    GCA_STATUS ret_status = OK;
#ifdef CA_DEBUG
    CaInfo("KeepAliveSemPost Posting Sem\n");
#endif

    ret_status = OSSemPost(keep_alive_test_sem);
    if(OK != ret_status)
    {
#ifdef CA_DEBUG
        CaInfo("keep_alive_test_sem OSSemPost Failed !!\n");
#endif
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ProcessKeepAliveRequest
 *  Description   : This function is posts EV_CA_KEEP_ALIVE_REQUEST to APP task
 *
 *  Parameters    : void* payload : payload data
 *
 *  Changes       : Nothing
 *  Returns       : None
 *
 ******************************************************************************/
void ProcessKeepAliveRequest(void* payload)
{
    CASM_PL_KEEP_ALIVE_TEST_REQUEST *pld = (CASM_PL_KEEP_ALIVE_TEST_REQUEST*)payload;
    PL_CA_KEEP_ALIVE_REQUEST app_pld;

    KeepAliveSemPend();
    f_keep_alive_test_data.request_id = pld->test_data.request_id;
    f_keep_alive_test_data.test_result_bitmap = 0;
    KeepAliveSemPost();

    app_pld.request_id = f_keep_alive_test_data.request_id;
    CaOsEventSendToAppEx(EV_CA_KEEP_ALIVE_REQUEST, &app_pld, sizeof(PL_CA_KEEP_ALIVE_REQUEST), APPQUEUE_PRIORITY_HIGH);
}

/******************************************************************************
 *
 *  Function Name : ProcessKeepAliveResponse
 *  Description   : This function handles keep alive response by updating request id
 *
 *  Parameters    : void* payload : payload data
 *
 *  Changes       : Nothing
 *  Returns       : None
 *
 ******************************************************************************/
void ProcessKeepAliveResponse(void* payload)
{
    CASM_PL_KEEP_ALIVE_TEST_RESPONSE *pld = (CASM_PL_KEEP_ALIVE_TEST_RESPONSE*)payload;

    KeepAliveSemPend();
    if(pld->request_id == f_keep_alive_test_data.request_id)
    {
        f_keep_alive_test_data.test_result_bitmap = T008_PROP_KEEP_ALIVE_TEST_EPG_PROCESS_MASK;
    }
    else
    {
#ifdef CA_DEBUG
        CaInfo("ProcessKeepAliveResponse Request ID Mismatch !!\n");
#endif
    }
    KeepAliveSemPost();
}

/******************************************************************************
 *
 *  Function Name : GenerateKeepAliveTestDataDescriptor
 *  Description   : This function generates keep alive test data descriptor
 *
 *  Parameters    : [OUT] UBYTE* buff         : descriptor buffer
 *                  [IN]  ULONG buff_length   : size of descriptor buffer
 *                  [OUT] ULONG *bytes_copied : bytes copied into descriptor buffer
 *
 *  Changes       : Nothing
 *  Returns       : None
 *
 ******************************************************************************/
void GenerateKeepAliveTestDataDescriptor(UBYTE* buff, ULONG buff_length, ULONG *bytes_copied)
{
    ULONG bytes_processed   = 0;
    buff[bytes_processed++] = T008_PROP_VER_PROP_VER_KEEP_ALIVE_TEST_DATA_TAG;
    buff[bytes_processed++] = 8;

#ifdef CA_DEBUG
    CaInfo("GenerateKeepAliveTestDataDescriptor Entry\n");
#endif

    KeepAliveSemPend();
    PutValueIntoBigEndien(&buff[bytes_processed], sizeof(ULONG), f_keep_alive_test_data.request_id);
    bytes_processed += 4;
    PutValueIntoBigEndien(&buff[bytes_processed], sizeof(ULONG), f_keep_alive_test_data.test_result_bitmap);
    bytes_processed += 4;
    KeepAliveSemPost();

    *bytes_copied = bytes_processed;

#ifdef CA_DEBUG
    CaInfo("GenerateKeepAliveTestDataDescriptor Exit\n");
#endif
}

/******************************************************************************
 *
 *  Function Name : APICaKeepAliveResponse
 *  Description   : This function posts CASM_EV_KEEP_ALIVE_TEST_RESPONSE to CASM task
 *
 *  Parameters    : ULONG request_id : request id
 *
 *  Changes       : Nothing
 *  Returns       : OK (0) or NOT_OK (non 0)
 *
 ******************************************************************************/
GCA_STATUS APICaKeepAliveResponse(ULONG request_id)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PL_KEEP_ALIVE_TEST_RESPONSE payload;

    payload.request_id = request_id;
    status = CaOsEventSendToCasm(CASM_EV_KEEP_ALIVE_TEST_RESPONSE, &payload, sizeof(CASM_PL_KEEP_ALIVE_TEST_RESPONSE));
#ifdef CA_DEBUG
    CaInfo("APICaKeepAliveResponse request_id response from App\n");
#endif
    return status;
}


