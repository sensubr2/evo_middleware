/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  UMR
*  File Name           :  umr_avt_cds.c
*  Author              :  Madhusudhan Nagaraju
*  Originated          :
*
*  Description         :  This file handles the CDS related information handling
*                         required by AVT for actions such as GetMediaInfo and GetMediaInfo_Ext
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */

/* General includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"
#include "tv_core.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "api_upnp.h"
#include "locator.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_xml_private.h"
#include "memman.h"
#include "memman_api.h"

/* Intermodule includes */
#include "coredbg.h"
#include "descutils.h"
#include "upnp_mgr.h"
#include "ssm_upnp.h"

/* Intramodule includes */
#include "umr.h"
#include "umr_avt.h"
#include "umr_xml_util.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#define MAX_STR_FORMATTED_UBYTE (4u)
#define MAX_STR_FORMATTED_USHORT (6u)
#define MAX_STR_FORMATTED_ULONG (11u)

#define D(x)   ((const DOMString)(x))

#define VIDEO_ITEM                  (DOMString)"object.item.videoItem"
#define VIDEO_BROADCAST_ITEM        (DOMString)"object.item.videoItem.videoBroadcast"
#define AUDIO_BROADCAST_ITEM        (DOMString)"object.item.audioItem.audioBroadcast"
#define PROGRAM_ID_TYPE             "SI_PROGRAMID"
#define CHANNEL_ID_TYPE_SI          "SI"
#define CHANNEL_ID_TYPE_IP          "IP"
#define CHNNEL_ID_TYPE_LEN          (4)


static BOOLEAN IsServiceTypeAudio(UBYTE serv_type);
static void AddEventTitleToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                SYSTEMUTIL_XML_Node_t node);
static void AddClassToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                          UMR_AVT_SYSTEM_STATE *curr_state,
                          SYSTEMUTIL_XML_Node_t node);
static void AddChannelNameToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                 SYSTEMUTIL_XML_Node_t node);
static void AddEventDescToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                               SYSTEMUTIL_XML_Node_t node);
static void AddServiceGenreToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                  SYSTEMUTIL_XML_Node_t node);
static void AddResourceNodeToResp(UMR_AVT_SYSTEM_STATE *curr_state,
                                  SYSTEMUTIL_XML_Node_t node);

DOMString UMR_AVT_Generate_CDS_XML_Fragment(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                            UMR_AVT_SYSTEM_STATE *curr_state,
                                            BOOL add_pdl_info);
/* CQ 1469727 */
STATUS UMR_AVT_ParseCurrentTrackMetadata(SYSTEMUTIL_XML_Node_t action_request,
                                         UMR_AVT_SYSTEM_STATE *uri_params);

/* external uri */
/*******************************************************************************
 *
 *  Function Name : IsServiceTypeAudio
 *  Description   : Checks whether the audio type passed is a audio service or not
 *
 *  Parameters    : serv_type - service type value
 *  Returns       : TRUE - If serv_type is a audio type
 *                  FALSE - If serv_type is not a audio type
 *
 ******************************************************************************/
static BOOLEAN IsServiceTypeAudio(UBYTE serv_type)
{
    BOOLEAN audio_service = FALSE;
    if((serv_type == SRVC_TYPE_DIGITAL_RADIO)||
       (serv_type == SRVC_TYPE_FM_RADIO))
    {
        audio_service = TRUE;
    }
    return audio_service;
}

/*******************************************************************************
 *
 *  Function Name : AddEventTitleToResp
 *  Description   : Adds the dc:title property to the response node
 *
 *  Parameters    : media_info_props [IN] - structure having the Event name property
 *                  node [OUT] - node to which the event name property will be appended
 *  Returns       : None
 *
 ******************************************************************************/
static void AddEventTitleToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                SYSTEMUTIL_XML_Node_t node)
{
    UMR_XML_UTIL_AppendChildElementAndTextNode(
                        node,
                        D("dc:title"),
                        D(media_info_props->event_name));
}

/*******************************************************************************
 *
 *  Function Name : AddClassToResp
 *  Description   : Adds the upnp:class property to the response node
 *
 *  Parameters    : media_info_props [IN] - structure having the service type property
 *                  curr_state[IN] - Current AVT state from which the transport type is queried
 *                  node [OUT] - node to which the class property will be appended
 *  Returns       : None
 *
 ******************************************************************************/
static void AddClassToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                          UMR_AVT_SYSTEM_STATE *curr_state,
                          SYSTEMUTIL_XML_Node_t node)
{
    DOMString class_str = NULL;

    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == curr_state->transport_type)||
        (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK == curr_state->transport_type) ||
        (UMR_AVT_TRANSPORT_TYPE_RB == curr_state->transport_type))
    {
        class_str = VIDEO_ITEM;
    }
    else if(UMR_AVT_TRANSPORT_TYPE_LIVE == curr_state->transport_type)
    {
        if(IsServiceTypeAudio(media_info_props->service_type) == TRUE)
        {
            class_str = AUDIO_BROADCAST_ITEM;
        }
        else
        {
            class_str = VIDEO_BROADCAST_ITEM;
        }
    }
    else
    {
        /* DO NOTHING */
    }


    UMR_XML_UTIL_AppendChildElementAndTextNode(
                        node,
                        D("upnp:class"),
                        class_str);
}

/*******************************************************************************
 *
 *  Function Name : AddChannelNameToResp
 *  Description   : Adds the upnp:channelName property to the response node
 *
 *  Parameters    : media_info_props [IN] - structure having the channel name property
 *                  node [OUT] - node to which the channel name property will be appended
 *  Returns       : None
 *
 ******************************************************************************/

static void AddChannelNameToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                 SYSTEMUTIL_XML_Node_t node)
{
    UMR_XML_UTIL_AppendChildElementAndTextNode(
                        node,
                        D("upnp:channelName"),
                        D(media_info_props->channel_name));
}

/*******************************************************************************
 *
 *  Function Name : AddEventDescToResp
 *  Description   : Adds the dc:description property to the response node
 *
 *  Parameters    : media_info_props [IN] - structure having the event description property
 *                  node [OUT] - node to which the event description property will be appended
 *  Returns       : None
 *
 ******************************************************************************/

static void AddEventDescToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                               SYSTEMUTIL_XML_Node_t node)
{
    UMR_XML_UTIL_AppendChildElementAndTextNode(
                        node,
                        D("dc:description"),
                        D(media_info_props->event_desc));
}

/*******************************************************************************
 *
 *  Function Name : AddServiceGenreToResp
 *  Description   : Adds the vx:X_genre property to the response node
 *
 *  Parameters    : media_info_props [IN] - structure having the genre property
 *                  node [OUT] - node to which the genre property will be appended
 *  Returns       : None
 *
 ******************************************************************************/

static void AddServiceGenreToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                  SYSTEMUTIL_XML_Node_t node)
{
    UBYTE indx = 0;
    UBYTE temp[MAX_STR_FORMATTED_UBYTE] = {0};

    for(; indx<media_info_props->service_genre_info.actual_num_genre; indx++)
    {
        sprintf((char *)temp, "%lu", media_info_props->service_genre_info.service_genre[indx]);
        UMR_XML_UTIL_AppendChildElementAndTextNode(
                            node,
                            D("vx:X_genre"),
                            D(temp));
    }
}


/*******************************************************************************
 *
 *  Function Name : AddProgramIDToResp
 *  Description   : Adds the upnp:programID property to the response node
 *
 *  Parameters    : curr_state [IN] - Current state of AVT used to query the uri
 *                  media_info [IN] - Information to create the value of upnp:programid
 *                  node [OUT] - node to which the res property will be appended
 *  Returns       : None
 *
 ******************************************************************************/

static void AddProgramIDToResp(UMR_AVT_SYSTEM_STATE *curr_state,UMR_AVT_MEDIA_INFO_PROPS *media_info,
                                  SYSTEMUTIL_XML_Node_t node)
{
    char *program_id = NULL;
    UMR_AVT_SERVICE_REF service = {0};
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t progid_element = NULL;

    /*Adding only for LIVE as for RB playback event id is not fetched. Will be added when required*/
    if(UMR_AVT_TRANSPORT_TYPE_LIVE == curr_state->transport_type)
    {
        program_id = (char*)UMR_MEM_POOL_AllocateMemory( UMR_AVT_MAX_PROGRAM_ID_LEN);
        if(NULL != program_id)
        {
            memset((void *)program_id, '\0', UMR_AVT_MAX_PROGRAM_ID_LEN);

            service = curr_state->transport.live.service;

            snprintf((char *)program_id,UMR_AVT_MAX_PROGRAM_ID_LEN,"%hu,%hu,%hu,%hu",
                                 service.original_network_id,service.transport_stream_id,
                                 service.service_id,media_info->event_id);

            /*Append program id*/
            status = UMR_XML_UTIL_AppendNewChildElement(node,D("upnp:programID"),&progid_element);
            if(status == SYSTEM_STATUS_OK)
            {
                /*Set type attribute*/
                status = UMR_XML_UTIL_SetAttribute(progid_element,D("type"),D(PROGRAM_ID_TYPE));
                if(status == SYSTEM_STATUS_OK)
                {
                    /*Set program id value*/
                    UMR_XML_UTIL_AppendNewTextNode(progid_element,D(program_id));
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AddProgramIDToResp",
                                                                  "Setting type attribute failed !!!"));
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AddProgramIDToResp",
                                                              "Appending upnp:programID node failed !!!"));
            }
            UMR_MEM_POOL_FreeMemory((void*)program_id);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AddProgramIDToResp",
                                                          "Memory Allocation failed !!!"));
        }
    }
}

/**************************************************************************************
 *
 *  Function Name : AddPDLAssetIDToResp
 *  Description   : Adds the vx:X_assetID property to the response node for a
 *                  PDL asset.
 *
 *  Parameters    : media_info_props [IN] - Information to create the value of upnp:programid
 *                  node [OUT] - node to which the res property will be appended
 *  Returns       : None
 *
 ***************************************************************************************/

static void AddPDLAssetIDToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                  SYSTEMUTIL_XML_Node_t node)
{
    UBYTE temp[MAX_STR_FORMATTED_ULONG] = {0};

    sprintf((char *)temp, "%lu", media_info_props->pdl_asset_id);
    UMR_XML_UTIL_AppendChildElementAndTextNode(
                    node,
                    D("vx:X_assetID"),
                    D(temp));

}

/**************************************************************************************
 *
 *  Function Name : AddPDLCatalogIDToResp
 *  Description   : Adds the vx:X_catalogID property to the response node for a
 *                  PDL asset.
 *
 *  Parameters    : media_info_props [IN] - Information to create the value of upnp:programid
 *                  node [OUT] - node to which the res property will be appended
 *  Returns       : None
 *
 ***************************************************************************************/

static void AddPDLCatalogIDToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                  SYSTEMUTIL_XML_Node_t node)
{
    UBYTE temp[MAX_STR_FORMATTED_USHORT] = {0};

    sprintf((char *)temp, "%d", media_info_props->pdl_catalog_id);
    UMR_XML_UTIL_AppendChildElementAndTextNode(
                    node,
                    D("vx:X_catalogID"),
                    D(temp));
}

/**************************************************************************************
 *
 *  Function Name : AddPDLGroupIDToResp
 *  Description   : Adds the vx:X_groupID property to the response node for a
 *                  PDL asset.
 *
 *  Parameters    : media_info_props [IN] - Information to create the value of upnp:programid
 *                  node [OUT] - node to which the res property will be appended
 *  Returns       : None
 *
 ***************************************************************************************/

static void AddPDLGroupIDToResp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                  SYSTEMUTIL_XML_Node_t node)
{
    UBYTE temp[MAX_STR_FORMATTED_ULONG] = {0};

    sprintf((char *)temp, "%lu", media_info_props->pdl_group_id);
    UMR_XML_UTIL_AppendChildElementAndTextNode(
                    node,
                    D("vx:X_groupID"),
                    D(temp));
}

/*******************************************************************************
 *
 *  Function Name : AddResourceNodeToResp
 *  Description   : Adds the res property to the response node
 *
 *  Parameters    : curr_state [IN] - Current state of AVT used to query the uri
 *                  node [OUT] - node to which the res property will be appended
 *  Returns       : None
 *
 ******************************************************************************/

static void AddResourceNodeToResp(UMR_AVT_SYSTEM_STATE *curr_state,
                                  SYSTEMUTIL_XML_Node_t node)
{
    char *uri = NULL;

    /* CQ 1469727 */
    uri = (char*)UMR_MEM_POOL_AllocateMemory( UMR_AVT_MAX_EXTERNAL_URL_LEN);
    if(NULL != uri)
    {
        memset((void *)uri, '\0', UMR_AVT_MAX_EXTERNAL_URL_LEN);

        AVT_GenerateURIFromSystemState(curr_state, uri);

        UMR_XML_UTIL_AppendChildElementAndTextNode(
                            node,
                            D("res"),
                            D(uri));

        UMR_MEM_POOL_FreeMemory((void*)uri);
    }
}


static void GetChannelIdType(UBYTE *ch_id, UBYTE delivery_type)
{
    switch(delivery_type)
    {
        case SERVICE_DELIVERY_TYPE_IP:
            strcpy((char *)ch_id,CHANNEL_ID_TYPE_IP);
            break;
        case SERVICE_DELIVERY_TYPE_SAT:
            strcpy((char *)ch_id,CHANNEL_ID_TYPE_SI);
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : AddChannelIDToResp
 *  Description   : Adds the upnp:channelID property to the response node
 *
 *  Parameters    : curr_state [IN] - Current state of AVT used to query the uri
 *                  node [OUT] - node to which the channel id property will be appended
 *  Returns       : None
 *
 ******************************************************************************/

static void AddChannelIDToResp(UMR_AVT_SYSTEM_STATE *curr_state, SYSTEMUTIL_XML_Node_t node)
{
    char *channel_id = NULL;
    UMR_AVT_SERVICE_REF service = {0};
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t progid_element = NULL;
    UBYTE ch_id[CHNNEL_ID_TYPE_LEN] = {0};

    if(UMR_AVT_TRANSPORT_TYPE_LIVE == curr_state->transport_type)
    {
        channel_id = (char*)UMR_MEM_POOL_AllocateMemory( UMR_AVT_MAX_PROGRAM_ID_LEN);
        if(NULL != channel_id)
        {
            memset((void *)channel_id, '\0', UMR_AVT_MAX_PROGRAM_ID_LEN);

            service = curr_state->transport.live.service;

            snprintf((char *)channel_id,UMR_AVT_MAX_PROGRAM_ID_LEN,"%hu,%hu,%hu",
                                 service.original_network_id,service.transport_stream_id,
                                 service.service_id);

            /*Append channel id*/
            status = UMR_XML_UTIL_AppendNewChildElement(node,D("upnp:channelID"),&progid_element);
            if(status == SYSTEM_STATUS_OK)
            {
               GetChannelIdType((UBYTE*)&ch_id, curr_state->delivery_type);
                /*Set type attribute*/
                status = UMR_XML_UTIL_SetAttribute(progid_element,D("type"),D(ch_id));
                if(status == SYSTEM_STATUS_OK)
                {
                    /*Set channel id value*/
                    UMR_XML_UTIL_AppendNewTextNode(progid_element,D(channel_id));
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AddChannelIDToResp",
                                                                  "Setting type attribute failed !!!"));
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AddChannelIDToResp",
                                                              "Appending upnp:channelID node failed !!!"));
            }
            UMR_MEM_POOL_FreeMemory((void*)channel_id);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AddChannelIDToResp",
                                                          "Memory Allocation failed !!!"));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : AddEventFlagsToResp
 *  Description   : Adds the vx:X_flags property to the response node
 *
 *  Parameters    : curr_state [IN] - Current state of AVT used to query the transport type
 *                  media_info_props [IN] - Information to create the value of attributes of vx:X_flags
 *                  node [OUT] - node to which the channel id property will be appended
 *  Returns       : None
 *
 ******************************************************************************/

static void AddEventFlagsToResp(UMR_AVT_SYSTEM_STATE *curr_state,UMR_AVT_MEDIA_INFO_PROPS *media_info, SYSTEMUTIL_XML_Node_t node)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t x_flag_element = NULL;

    if(UMR_AVT_TRANSPORT_TYPE_LIVE == curr_state->transport_type)
    {
        /*Append vx:X_flags*/
        status = UMR_XML_UTIL_AppendNewChildElement(node,D("vx:X_flags"),&x_flag_element);
        if(status == SYSTEM_STATUS_OK)
        {
            /*Set 'dolbyDigital' type attribute*/
            status = UMR_XML_UTIL_SetAttribute(x_flag_element,D("dolbyDigital"),
                                        (media_info->event_flags & UMR_AVT_EVENT_X_FLAG_AUDIO_DD)?"1":"0");

            /*Set 'dolbyDigitalPlus' type attribute*/
            status = UMR_XML_UTIL_SetAttribute(x_flag_element,D("dolbyDigitalPlus"),
                                        (media_info->event_flags & UMR_AVT_EVENT_X_FLAG_AUDIO_DD_PLUS)?"1":"0");

            /*Set 'isDolbySelected' type attribute*/
            status = UMR_XML_UTIL_SetAttribute(x_flag_element,D("isDolbySelected"),
                                        ((media_info->event_flags & UMR_AVT_EVENT_X_FLAG_AUDIO_DD) ||
                                         (media_info->event_flags & UMR_AVT_EVENT_X_FLAG_AUDIO_DD_PLUS))?"1":"0");

            /*Set 'aspectRatio4By3' type attribute*/
            status = UMR_XML_UTIL_SetAttribute(x_flag_element,D("aspectRatio4By3"),
                                        (media_info->event_flags & UMR_AVT_EVENT_X_FLAG_ASPECT_RATIO_4BY3)?"1":"0");

            /*Set 'aspectRatio16By9' type attribute*/
            status = UMR_XML_UTIL_SetAttribute(x_flag_element,D("aspectRatio16By9"),
                                        (media_info->event_flags & UMR_AVT_EVENT_X_FLAG_ASPECT_RATIO_16BY9)?"1":"0");

            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddEventFlagsToResp",
                        "event_flags[%X]", media_info->event_flags));
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AddEventFlagsToResp",
                                                          "Appending vx:X_flags node failed !!!"));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_Generate_CDS_XML_Fragment
 *  Description   : Generates the CDS XML fragment to be added in to the GetMediaInfo Response
 *
 *  Parameters    : media_info_props [IN] - structure having the service type property
 *                  curr_state[IN] - Current AVT state from which the transport type is queried
 *                  add_pdl_info[IN] - indicates whether PDL information is to be included in
 *                                      XML response
 *  Returns       : DOMString - Pointer to the XML fragment string
 *
 ******************************************************************************/

DOMString UMR_AVT_Generate_CDS_XML_Fragment(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                            UMR_AVT_SYSTEM_STATE *curr_state,
                                            BOOL add_pdl_info)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DOMString cds_fragment = NULL;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;

    do
    {
        status = UMR_XML_UTIL_Create_Document(&doc);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "UMR_AVT_Generate_CDS_XML_Fragment",
                     "UMR_XML_UTIL_CreateDocument call failed !!!"));
            break;
        }

        status = UMR_XML_UTIL_Create_DIDL_Element(doc, &new_element_node);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "UMR_AVT_Generate_CDS_XML_Fragment",
                     "UMR_XML_UTIL_Create_DIDL_Element call failed !!!"));
            break;
        }

        AddEventTitleToResp(media_info_props, (SYSTEMUTIL_XML_Node_t)new_element_node);
        AddClassToResp(media_info_props, curr_state, (SYSTEMUTIL_XML_Node_t)new_element_node);
        AddChannelNameToResp(media_info_props, (SYSTEMUTIL_XML_Node_t)new_element_node);
        AddEventDescToResp(media_info_props, (SYSTEMUTIL_XML_Node_t)new_element_node);
        AddServiceGenreToResp(media_info_props, (SYSTEMUTIL_XML_Node_t)new_element_node);
        AddResourceNodeToResp(curr_state, (SYSTEMUTIL_XML_Node_t)new_element_node);
        AddProgramIDToResp(curr_state,media_info_props,(SYSTEMUTIL_XML_Node_t)new_element_node);
        if (add_pdl_info)
        {
            AddPDLAssetIDToResp(media_info_props,(SYSTEMUTIL_XML_Node_t)new_element_node);
            AddPDLCatalogIDToResp(media_info_props,(SYSTEMUTIL_XML_Node_t)new_element_node);
            AddPDLGroupIDToResp(media_info_props,(SYSTEMUTIL_XML_Node_t)new_element_node);
        }
        AddChannelIDToResp(curr_state, (SYSTEMUTIL_XML_Node_t) new_element_node);
        AddEventFlagsToResp(curr_state,media_info_props,(SYSTEMUTIL_XML_Node_t) new_element_node);

        cds_fragment = UMR_XML_UTIL_DocumentToString(doc);

    }while(0);

    if(doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(doc);
    }

    return cds_fragment;
}

/*******************************************************************************
 *  CQ 1469727
 *  Function Name : UMR_AVT_ParseCurrentTrackMetadata
 *  Description   : Parses the request and retreives the CurrentURIMetaData value
 *
 *  Parameters    : action_request [IN] - Request XML document
 *                  uri_params[IN/OUT] - The pointer to CurrentURIMetaData shall be stored in this structure
 *  Returns       : OK - If successful
 *                  NOT_OK - Failure
 ******************************************************************************/

STATUS UMR_AVT_ParseCurrentTrackMetadata(SYSTEMUTIL_XML_Node_t action_request,
                                         UMR_AVT_SYSTEM_STATE *uri_params)
{
    const DOMString temp = NULL;
    STATUS status = NOT_OK;

    temp = UMR_XML_UTIL_Str_GetChildNodeValue((SYSTEMUTIL_XML_Node_t)action_request,
                                               (const DOMString)"CurrentURIMetaData");

    if(NULL != temp)
    {
        uri_params->current_track_metadata = (DOMString)temp;
        status = OK;
    }
    return status;
}

