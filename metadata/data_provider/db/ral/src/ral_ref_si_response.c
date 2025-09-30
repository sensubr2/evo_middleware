/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : RAL
*  File Name        : ral_ref_si_request.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#ifdef IP_REF_SI_CLIENT
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include "system_common.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coretask.h"
#include "coredbg.h"
#include "rtc.h"
#include "mhcmwif.h"
#include "ca_core.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coreid.h"
#include "svmevent.h"
#include "mem_obj.h"
#include "vws_mem.h"
#include "dp_common.h"
#include "dp_mem.h"
#include "netutils.h"
#include "locator.h"
#include "service_common.h"

#include "db_client_api.h"
#include "event_internal.h"

#include "dp_api.h"
#include "service_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"

#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <systemalarm.h>
#include <systemutil_thread.h>
#include <systemstring.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>

/* Intramodule includes */
#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ref_client_http_comm.h"
#include "ref_client_registration.h"
#include "ral.h"

/***************************/
/*  Macro defines  */
/***************************/
#define MIN(a,b) (a)<(b)?(a):(b)

/***************************/
/*  Static function declarations  */
/***************************/
static void ProcessServiceList(RAL_REF_RESPONSE_PL *current_response, RAL_SESSION *ral_session);
static void RalUpdateSIDataBase(RAL_REF_RESPONSE_PL *current_response, RAL_SESSION *ral_session);
static USHORT UpdateServiceListDB(RAL_REF_RESPONSE_PL *current_response, RAL_SESSION *ral_session);
static STATUS FillResponseServiceList(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info);
static STATUS CheckBufferSize(uint32_t input_length,uint32_t max_length);
static STATUS SI_RESPONSE_REFServiceName(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info);
static STATUS SI_RESPONSE_REFServiceID(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info);
static STATUS SI_REPONSE_REFLogicalChannelNum(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info);
static STATUS SI_REPONSE_REFServiceMedia(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info);
static STATUS SI_RESPONSE_Media_type(char *db_media_object, REF_API_Media_t *resp_media_object, uint32_t *media_obj_length);
static STATUS SI_RESPONSE_Media_url(char *db_media_object, REF_API_Media_t *resp_media_object, uint32_t *media_obj_length);
static STATUS SI_RESPONSE_Media_mimetype(char *db_media_object, REF_API_Media_t *resp_media_object, uint32_t *media_obj_length);
static STATUS SI_RESPONSE_Media_height(char *db_media_object, REF_API_Media_t *resp_media_object, uint32_t *media_obj_length);
static STATUS SI_RESPONSE_Media_width(char *db_media_object, REF_API_Media_t *resp_media_object, uint32_t *media_obj_length);

/***************************/
/*  Global variable declarations  */
/***************************/
extern BOOLEAN bRalServiceListAcquiredOnBootup;

typedef STATUS (*SI_RESPONSE_Handlers)(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info);

static SI_RESPONSE_Handlers f_ref_si_response[] = {
                                                    SI_RESPONSE_REFServiceID,
                                                    SI_RESPONSE_REFServiceName,
                                                    SI_REPONSE_REFLogicalChannelNum,
                                                    SI_REPONSE_REFServiceMedia,
                                                    NULL
                                                    };

typedef STATUS (*SI_MEDIA_Handlers)(char *db_media_object, REF_API_Media_t *resp_media_object, uint32_t *media_obj_length);

static SI_MEDIA_Handlers f_ref_service_object_media[] = {
                                SI_RESPONSE_Media_type,
                                SI_RESPONSE_Media_url,
                                SI_RESPONSE_Media_mimetype,
                                SI_RESPONSE_Media_height,
                                SI_RESPONSE_Media_width,
                                NULL
                                };


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_REFServiceName
 *  Description   : Retrieves Service Name
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_REFServiceName(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info)
{
    SYSTEMSTRING_Handle     service_name = service_obj->name;
    STATUS                  return_status = NOT_OK;
    ULONG                   service_name_len = 0;

    service_name_len = (GetSystemStringByteLength(service_name) + 1);

    /* This memory will be freed only during service list update */
    return_status = Ral_SystemStringGetBytes(
                        service_name,
                        (UBYTE*)service_info->service_name,
                        service_name_len,
                        (ULONG *)&service_name_len);
    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_REFServiceName",
            "ref_service_name_length %u ref_service_name %s",
            service_name_len, service_info->service_name));

    Ral_SystemStringDestroy(service_name);

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_REFServiceName",
        "Status = [%d]",return_status));

    return return_status;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_REFServiceID
 *  Description   : Retrieves REF Service ID
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_REFServiceID(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info)
{
    STATUS return_status = NOT_OK;
    SYSTEMSTRING_Handle service_id = service_obj->id;

    service_info->service_id_length = (GetSystemStringByteLength(service_id) + 1);
    if(NULL != (service_info->service_id = DP_Malloc(service_info->service_id_length)))
    {
        /* This memory will be freed only during service list update */
        return_status = Ral_SystemStringGetBytes(
                            service_id,
                            (UBYTE*)service_info->service_id,
                            service_info->service_id_length,
                            (ULONG *)&service_info->service_id_length);
        /*The memory needs to be  freed if the call fails and this needs
        to be taken care if another  parameter is added as mandatory
        paramaeter if called after ref_Service_id*/
        if (return_status != OK)
        {
            (void)DP_Free(service_info->service_id);
            service_info->service_id = NULL;
        }
        else
        {
            RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_REFServiceID",
                "ref_service_id_length %u ref_service_id %s",
                service_info->service_id_length, service_info->service_id));
        }
    }
    Ral_SystemStringDestroy(service_id);

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_REFServiceID",
        "Status = [%d]",return_status));
    return return_status;
}


/******************************************************************************
 *
 *  Function Name : SI_REPONSE_REFLogicalChannelNum
 *  Description   : Retrieves Logical Channel Number
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REPONSE_REFLogicalChannelNum(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info)
{
    service_info->pseudo_ch = service_obj->logicalChannelNumber;
    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SI_REPONSE_REFLogicalChannelNum",
                "pseudo_chan_no %u",
                service_info->pseudo_ch));

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_REPONSE_REFServiceMedia
 *  Description   : Retrieves media object from JSON response
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REPONSE_REFServiceMedia(REF_API_Service_t *service_obj, DBS_REF_SERVICE_INFO *service_info)
{
    STATUS return_status = OK;
    SI_MEDIA_Handlers *         si_media_handlers;
    uint32_t                    loop_index = 0;;
    uint8_t                     num_media_obj = service_obj->mediaList.num_of_media;
    bool                        isSeparatorNeeded = FALSE;

    if(NULL != (service_info->media_obj = DP_Malloc(TEMP_BUFFER_SIZE_2K)))
    {
        for (loop_index = 0; loop_index < num_media_obj; loop_index++)
        {
             if ((return_status == OK) && (CheckBufferSize(service_info->media_obj_length, TEMP_BUFFER_SIZE_2K) == OK))
             {
                 if (loop_index)
                 {
                     service_info->media_obj_length +=
                         snprintf((service_info->media_obj + service_info->media_obj_length),
                         (TEMP_BUFFER_SIZE_2K - service_info->media_obj_length ), ",");
                 }
                 else
                 {
                     service_info->media_obj_length +=
                         snprintf((service_info->media_obj + service_info->media_obj_length),
                         (TEMP_BUFFER_SIZE_2K - service_info->media_obj_length ),"[");
                 }

                 if (CheckBufferSize(service_info->media_obj_length, TEMP_BUFFER_SIZE_2K) == OK)
                 {
                     si_media_handlers = f_ref_service_object_media;
                     while (return_status == OK && *si_media_handlers != NULL)
                     {
                         if (isSeparatorNeeded)
                         {
                             service_info->media_obj_length +=
                                 snprintf((service_info->media_obj + service_info->media_obj_length),
                                 (TEMP_BUFFER_SIZE_2K - service_info->media_obj_length ), ",");
                         }
                         else
                         {
                             isSeparatorNeeded = TRUE;
                             service_info->media_obj_length +=
                                 snprintf((service_info->media_obj + service_info->media_obj_length),
                                 (TEMP_BUFFER_SIZE_2K - service_info->media_obj_length ),"{");
                         }

                         return_status = (*si_media_handlers++)((service_info->media_obj + service_info->media_obj_length), &service_obj->mediaList.media[loop_index], &service_info->media_obj_length);
                     }

                     service_info->media_obj_length +=
                         snprintf((service_info->media_obj + service_info->media_obj_length),
                         (TEMP_BUFFER_SIZE_2K - service_info->media_obj_length ),"}");

                     isSeparatorNeeded = FALSE;
                 }
                 else
                 {
                     break;
                 }
             }
             else
             {
                service_info->media_obj = '\0';
                break;
             }
        }

        /*+2 check for media_obj_length is to ensure space is enough to add one character and null terminator */
        if ((return_status == OK) && (0 < service_info->media_obj_length) && (CheckBufferSize(service_info->media_obj_length+2, TEMP_BUFFER_SIZE_2K) == OK))
        {
            service_info->media_obj_length +=
            snprintf((service_info->media_obj + service_info->media_obj_length),
            (TEMP_BUFFER_SIZE_2K - service_info->media_obj_length ),"]");

            RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_REPONSE_REFServiceMedia",
                "media_obj_length %u media_obj %s",
                service_info->media_obj_length, service_info->media_obj));
        }
        else
        {
            service_info->media_obj_length = 0;
            if (NULL != service_info->media_obj)
            {
                DP_Free(service_info->media_obj);
                service_info->media_obj = NULL;
            }
        }
    }

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_REPONSE_REFServiceMedia",
        "Status = [%d]",return_status));
    return return_status;
}

/******************************************************************************
 *
 *  Function Name : Process_ServiceList_Response
 *  Description   : Retrieves Service list  count and triggers further processing
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS SI_RESPONSE_Process_ServiceList(
                RAL_REF_RESPONSE_PL *  current_response,
                RAL_SESSION *               ral_session)
{

    RAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "SI_RESPONSE_Process_ServiceList",
                "Number of services acquired = %d",current_response->response_tag.service_list_response.numServices));

    if(current_response != NULL && current_response->response_tag.service_list_response.numServices > 0)
    {
        ProcessServiceList(current_response, ral_session);
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Media_type
 *  Description   : Function retrieves the media type
 *                      in the service media object.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Media_type(char *db_media_object,
                                              REF_API_Media_t *resp_media_object,
                                              uint32_t *media_obj_length)
{
    STATUS          return_status = OK;

    *media_obj_length +=
        snprintf(db_media_object, (TEMP_BUFFER_SIZE_2K - *media_obj_length),
                     "\"type\": \"%s\"", getMediaTypeString((REF_API_Media_Type_t)resp_media_object->mediaType));

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_type", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
*
*  Function Name : SI_RESPONSE_Media_url
*  Description   : Function retrieves the URL from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS SI_RESPONSE_Media_url(char *db_media_object,
                                             REF_API_Media_t *resp_media_object,
                                             uint32_t *media_obj_length)
{
    char                    *urlStr = NULL;
    uint32_t                 urlLen = 0U;
    SYSTEMSTRING_Handle     urlHdl = resp_media_object->mediaUrl;
    STATUS                  return_status = NOT_OK;

    urlLen = (GetSystemStringByteLength(urlHdl) + 1);
    if(NULL != (urlStr = DP_Malloc(urlLen)))
    {
        return_status = Ral_SystemStringGetBytes(
                            urlHdl,
                            (UBYTE*)urlStr,
                            urlLen,
                            (ULONG *)&urlLen);
        if (OK == return_status)
        {
            RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_url",
                "url_length %u url %s", urlLen, urlStr));

            *media_obj_length +=
                snprintf(db_media_object, (TEMP_BUFFER_SIZE_2K - *media_obj_length),
                             "\"uri\": \"%s\"", urlStr);
        }
    }

    Ral_SystemStringDestroy(urlHdl);

    if (urlStr != NULL)
    {
        (void)DP_Free(urlStr);
        urlStr = NULL;
    }

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_url",
        "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
*
*  Function Name : SI_RESPONSE_Media_mimetype
*  Description   : Function retrieves the mimeType from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS SI_RESPONSE_Media_mimetype(char *db_media_object,
                                              REF_API_Media_t *resp_media_object,
                                              uint32_t *media_obj_length)
{
    char                   *mimeTypeStr = NULL;
    uint32_t                mimeTypeLen = 0U;
    SYSTEMSTRING_Handle     mimeTypeHdl = resp_media_object->mimeType;
    STATUS                  return_status = NOT_OK;

    mimeTypeLen = (GetSystemStringByteLength(mimeTypeHdl) + 1);
    if(NULL != (mimeTypeStr = DP_Malloc(mimeTypeLen)))
    {
        return_status = Ral_SystemStringGetBytes(
                            mimeTypeHdl,
                            (UBYTE*)mimeTypeStr,
                            mimeTypeLen,
                            (ULONG *)&mimeTypeLen);
        if (OK == return_status)
        {
            RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_mimetype",
                "mimetype_length %u mimetype %s", mimeTypeLen, mimeTypeStr));

            *media_obj_length +=
                snprintf(db_media_object, (TEMP_BUFFER_SIZE_2K - *media_obj_length),
                             "\"mimeType\": \"%s\"", mimeTypeStr);
        }
    }

    Ral_SystemStringDestroy(mimeTypeHdl);

    if (return_status != OK)
    {
        (void)DP_Free(mimeTypeStr);
        mimeTypeStr = NULL;
    }

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_mimetype",
        "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Media_height
 *  Description   : Retrieves media channel logo height
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Media_height(char *db_media_object,
                                              REF_API_Media_t *resp_media_object,
                                              uint32_t *media_obj_length)
{
    STATUS          return_status = OK;

    *media_obj_length +=
        snprintf(db_media_object, (TEMP_BUFFER_SIZE_2K - *media_obj_length),
                     "\"height\": %d", resp_media_object->height);

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_height", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Media_width
 *  Description   : Retrieves media channel logo width
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Media_width(char *db_media_object,
                                              REF_API_Media_t *resp_media_object,
                                              uint32_t *media_obj_length)
{
    STATUS          return_status = OK;

    *media_obj_length +=
        snprintf(db_media_object, (TEMP_BUFFER_SIZE_2K - *media_obj_length),
                     "\"width\": %d", resp_media_object->width);

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_width", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : ProcessServiceList
 *  Description   : Retrieves Service list  for all the services and stores
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static void ProcessServiceList(
                RAL_REF_RESPONSE_PL *  current_response,
                RAL_SESSION *               ral_session)
{
    RalUpdateSIDataBase(current_response, ral_session);
    DBS_DB_CommitTransaction(TRUE);

    if(ral_session->ral_info_request.req_type == IP_SERVICE_LIST_REQ)
    {
         /* Update the global variable */
        bRalServiceListAcquiredOnBootup = TRUE;

        SetRalPresentServIndex(0,ral_session);

        Free_ServiceListResponse(&current_response->response_tag.service_list_response);
    }
}

/******************************************************************************
 *
 *  Function Name : RalUpdateSIDataBase
 *  Description   : Retrieve the service list and Updates the STB service db file
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void RalUpdateSIDataBase(
                    RAL_REF_RESPONSE_PL *  current_response,
                    RAL_SESSION *               ral_session)
{
    USHORT present_serv_index = 0;

    present_serv_index = UpdateServiceListDB(current_response, ral_session);
    /*Returns the index where the next entry has to be stored*/

    /*Sets the present index from where we have to start filling the next service object*/
    SetRalPresentServIndex(present_serv_index, ral_session);

}

/******************************************************************************
 *
 *  Function Name : UpdateServiceListDB
 *  Description   : Retrieve the service list and Updates the STB service db file
 *
 *  Returns       : service index to update next for service list fetch
 *
 ******************************************************************************/
static USHORT UpdateServiceListDB(
                    RAL_REF_RESPONSE_PL *  current_response,
                    RAL_SESSION *               ral_session)
{
    USHORT service_index = 0;
    USHORT i = 0;
    DBS_REF_SERVICE_INFO service_info = {{0}, 0};
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    STATUS status = OK;

    DBS_DECLARE_FUNCTION("UpdateServiceListDB");
    DBS_LOG_FN_ENTRY();

    service_index = GetRalPresentServIndex(ral_session);
    for (i = 0; i < current_response->response_tag.service_list_response.numServices; i++)
    {
        memset(&service_info, 0x00, sizeof(DBS_REF_SERVICE_INFO));

        if(IP_SERVICE_LIST_REQ == ral_session->ral_info_request.req_type)
        {
            status = FillResponseServiceList(&current_response->response_tag.service_list_response.services[service_index], &service_info);
            if (status == OK)
            {
                /* Set system flags */
                service_info.system_flags |= BIT_SERVICE_NEW;
                service_info.system_flags |= BIT_SERVICE_IN_IP;
                service_info.delivery_type = SERVICE_DELIVERY_TYPE_IP_EX;

                system_status = DBS_DB_InsertREFServInfo(&service_info);
                RAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "UpdateServiceListDB",
                        "DBS_DB_InsertREFServInfo: status[0x%X] Service_ID[%s] Service_Name[%s] LCN[%d] Delivery_type [%d]",
                    system_status, service_info.service_id,
                    service_info.service_name,
                    service_info.pseudo_ch,
                    service_info.delivery_type));

                if (DP_API_STATUS_INVALID_PARAMETER == system_status)
                {
                    RAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "UpdateServiceListDB","DBS_DB_InsertREFServInfo failed with INVALID parameters", system_status));
                }
                else if (!SYSTEM_STATUS_IS_OK(system_status))
                {
                    RAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "UpdateServiceListDB","DBS_DB_InsertREFServInfo failed with 0x%08X", system_status));
                }
                else
                {
                    if(NULL != service_info.service_id)
                    {
                        (void)DP_Free(service_info.service_id);
                        service_info.service_id = NULL;
                    }

                    if(NULL != service_info.media_obj)
                    {
                        (void)DP_Free(service_info.media_obj);
                        service_info.media_obj = NULL;
                    }
                }
            }
            else
            {
                RAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "UpdateServiceListDB",
                        "FillResponseServiceList failed with status 0x%08x", status));

            }
        }

        service_index++;
    }

    return service_index;
}


/******************************************************************************
*
*  Function Name : FillResponseServiceList
*  Description   : copies the response object service list information.
*
*  Returns       : void
*
******************************************************************************/
static STATUS FillResponseServiceList(REF_API_Service_t *service_obj,
                                           DBS_REF_SERVICE_INFO *service_info)
{
    STATUS status = OK;
    SI_RESPONSE_Handlers* siResponseChain = f_ref_si_response;

    /*Populate service list for every service */
    while((OK == status)&&(*siResponseChain != NULL))
    {
        status = (*siResponseChain++)(service_obj, service_info);
    }

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"FillResponseServiceList", "Status = [%d]",status));
    return status;
}

/******************************************************************************
 *
 *  Function Name : CheckBufferSize
 *  Description   : checks the buffer size to avoid overflow
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CheckBufferSize(uint32_t input_length,uint32_t max_length)
{
    STATUS          return_status = NOT_OK;

    if (input_length < (max_length - 1))
    {
        return_status = OK;
    }
    else
    {
        RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckBufferSize",
            "!!! service object is TOO BIG !!!, Can't support objects bigger than %d bytes",
            TEMP_BUFFER_SIZE_2K));
    }

    return return_status;
}

/******************************************************************************
*
*  Function Name : GetRalPresentServIndex
*  Description   : Gets Present Acquired Service Index
*
*  Returns       : index USHORT
*
******************************************************************************/
USHORT GetRalPresentServIndex(RAL_SESSION *ral_session)
{
    return ral_session->ral_info_request.ral_get_service_list_req.last_acq_serv_index;
}

/******************************************************************************
*
*  Function Name : SetRalPresentServIndex
*  Description   : Sets Present Acquired Service Index
*
*  Returns       : void
*
******************************************************************************/
void SetRalPresentServIndex(USHORT serv_index, RAL_SESSION *ral_session)
{
    ral_session->ral_info_request.ral_get_service_list_req.last_acq_serv_index = serv_index;
}

/******************************************************************************
 *
 *  Function Name : DestroyServiceLocator
 *  Description   : Destroys the service locator
 *
 *  Returns       : void
 *
 ******************************************************************************/
void DestroyServiceLocator(RAL_SESSION *ral_session)
{
    SYSTEMSTRING_Handle sys_string_handle = NULL;

    if(NULL != ral_session)
    {
        sys_string_handle = ral_session->ral_info_request.ral_get_service_list_req.str_locator;

        if(NULL != sys_string_handle)
        {
            Ral_SystemStringDestroy(sys_string_handle);
            ral_session->ral_info_request.ral_get_service_list_req.str_locator = NULL;
        }
    }
}

#endif /* IP_REF_SI_CLIENT */

