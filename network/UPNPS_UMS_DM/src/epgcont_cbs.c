/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : EPG Container
*  File Name         : epgcont_cbs.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the definitions of the callbacks which will be called by UMS
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "apitype.h"
#include "api_upnp.h"
#include "cmi_cmm.h"
#include "ums_common.h"
#include "eitdb_norm.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"
#include "epgcont_cbs.h"
#include "ums_scp_tree_stack.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "epgcont_plugin.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "upnp_mgr.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

/*Externs defined in EPG container plugin*/
extern PARTITION_TAG f_epgcont_partition_tag;
extern EITDB_SESSION_HANDLE f_epgcont_session_handle;

#define EPG_ITEM_CLASS            "object.item.epgItem"
#define DVB_RATING_TYPE           "nds.com_internal"
#define RES_PROTOCOL_INFO         "internal:%s:*:*"
#define EVENT_ID_TYPE             "SI_PROGRAMID"
#define SERIES_ID_TYPE            "nds.com_SID" /* CQ 1265874 */
#define SERVICE_TYPE_DIGITAL      "DIGITAL"
#define SERVICE_TYPE_SI           "SI"

#define MAX_LEN_OF_IPV4_ADDRESS            16 /*XXX.XXX.XXX.XXX"*/
#define SERVICE_ID_INST_GET_SERVICE_NUMBER 0
#define SERVICE_ID_INST_GET_SERVICE_REF    1

/*static declarations*/
static STATUS ParseTreeAndCreateParambag(const struct UMS_SCP_Tree *tree,EITDB_PARAMBAG *search_parambag,ULONG num_of_parambag_req);

static STATUS CreateParamBag(EITDB_PARAMBAG * param_bag, ULONG entry_index, ULONG max_index,struct UMS_SCP_Node *pNode);

static ULONG GetNumberofParamBags(const struct UMS_SCP_Tree *tree);

static STATUS GetIfConstantString(EITDB_EVENT_PROPERTY client_prop_id,uint32_t instance,UBYTE *pStr,uint32_t buff_length);

static SYSTEM_STATUS CopySearchResultToList(uint32_t start_index,uint32_t req_num_items,uint32_t total_num_items,
                                            uint32_t *actual_num_items,CDS_EPG_LIST_HANDLE *event_list_handle);

/*To store the located event ref from "EPGContainer_GetLocatedObject".
  This will be used to fetch item locator through "EPGContainer_GetItemLocator"*/
#ifdef ENABLE_EMD_SUPPORT
static unsigned long long located_row_id;

#define SIZE_OF_LIST_ITEM     sizeof(unsigned long long)
#else
static DVB_EVENT_REF located_event;

#define SIZE_OF_LIST_ITEM     sizeof(DVB_EVENT_REF)
#endif

/*Defination of callbacks for fetching item properties*/
/*******************************************************************************
 *  Function Name : EPGContainer_GetNumOfPropertyInst
 *  Description   : Returns the number of instances present for the given property
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  object => The handle of the object for which the property detail is enquired
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  *num_prop_inst => Number of instances for the given property is returned
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetNumOfPropertyInst(void *client_prop_id,UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t *num_prop_inst)
{
    EPGCONT_FUNC_ENTRY();

    /*Only the service id property has two instances, rest all has only one*/
    if(*(EITDB_EVENT_PROPERTY *)client_prop_id == E_EVENT_PROP_SERVICE_ID)
        *num_prop_inst = 2u;
    else
        *num_prop_inst = 1u;

    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);

    return UMS_CDS_CB_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : GetIfConstantString
 *  Description   : Checks if the enquired property value is a constant string.
 *                  In case of constant string, appropriate value is returned else
 *                  NOT_OK is returned
 *                  *****Please Note*******
 *                  The formats of these string values are defined in UPNP spec.
 *
 *  Parameters    : client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  *pStr => The buffer where the property value needs to be returned
 *                  buff_length => Length of the buffer 'pStr' provided
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS GetIfConstantString(EITDB_EVENT_PROPERTY client_prop_id,uint32_t instance,UBYTE *pStr,uint32_t buff_length)
{
    STATUS status = OK;

    EPGCONT_FUNC_ENTRY();

    switch(client_prop_id)
    {
        /*String for upnp:class*/
        case E_EVENT_PROP_UPNP_CLASS:
        {
            snprintf((char *)pStr,buff_length,EPG_ITEM_CLASS);
            break;
        }
        /*String for res@protocolInfo*/
        case E_EVENT_PROP_EVENT_RES_PROTOCOL_INFO:
        {
            char iface_str_IpAddress[MAX_LEN_OF_IPV4_ADDRESS] = "";
            status = UPNP_MGR_GetIPv4AddressAsString(iface_str_IpAddress); /* CQ 1274944 */
            if(status == OK)
            {
                snprintf((char *)pStr,buff_length,RES_PROTOCOL_INFO,iface_str_IpAddress);
            }
            break;
        }
        /*String for upnp:programId@type*/
        case E_EVENT_PROP_EVENT_ID_TYPE:
        {
            snprintf((char *)pStr,buff_length,EVENT_ID_TYPE);
            break;
        }
        /*String for upnp:channelId@type. This property has two instances.
          First instance is of type "DIGITAL", Second type is "SI"
          These types are indicated in UPNP SRS spec*/
        case E_EVENT_PROP_SERVICE_ID_TYPE:
        {
            if(instance == SERVICE_ID_INST_GET_SERVICE_REF)
            {
                snprintf((char *)pStr,buff_length,SERVICE_TYPE_SI);
            }
            else if(instance == SERVICE_ID_INST_GET_SERVICE_NUMBER)
            {
                snprintf((char *)pStr,buff_length,SERVICE_TYPE_DIGITAL);
            }
            else
            {
                status = NOT_OK;
            }
            break;
        }
        /*String for upnp:seriesId@type*/
        case E_EVENT_PROP_SERIES_ID_TYPE:
        {
            snprintf((char *)pStr,buff_length,SERIES_ID_TYPE);
            break;
        }
        /*String for upnp:rating@type*/
        case E_EVENT_PROP_EVENT_RATING_TYPE:
        {
            snprintf((char *)pStr,buff_length,DVB_RATING_TYPE);
            break;
        }
        /*Default case handles all the properties whose value is not a constant string*/
        default:
        {
            status = NOT_OK;
            break;
        }
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetPropertyString
 *  Description   : Called to fetch the value of every property whose value is of type string
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetPropertyString(void *client_prop_id,uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    EITDB_SESSION_HANDLE session_handle = 0;
    STATUS status;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        status = GetIfConstantString(*(EITDB_EVENT_PROPERTY *)client_prop_id,instance,prop_value_buffer,buffer_length);

        if(status != OK)
        {
            /*If the property value is not a constant string, the value will be fetched by EITDB*/
            status = EITDB_GetPropString(session_handle,instance,(void *)object,
                                         *(EITDB_EVENT_PROPERTY *)client_prop_id,buffer_length,prop_value_buffer);
        }

        sys_status = (status == OK)?UMS_CDS_CB_STATUS_OK:UMS_CDS_CB_STATUS_FAILED;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetResValue
 *  Description   : Called to fetch the value of property 'res'. Format is
 *                  "dvb://X.X.X;X~YYYYMMDDTHHMMSSZ--PTHHMMSS"
 *                          ||          ||    ||         ||
 *                          VV          ||    VV         VV
 *                 NwId.TsId.SerId;EvId || Start Time  Duration
 *                                      VV
 *                                   Start Date
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetResValue(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,
                                       void *priv,uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    EITDB_SESSION_HANDLE session_handle = 0;
    EITDB_COMMON_DATA eitdb_data;
    STATUS status;
    NDS_TIME event_start_time;
    USHORT year;
    UBYTE month,day,hour,min,sec;
    LONG duration_in_sec;
    UBYTE duration_hour,duration_min,duration_sec;
    uint32_t res_length;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        /*To fetch all the property data which is required to create res value*/
        /*Fetch the event reference*/
        status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_EVENT_ID,&eitdb_data);
        if(status == OK)
        {
            res_length = snprintf((char *)prop_value_buffer,buffer_length,"dvb://%X.%X.%X;%X",
                                                                  eitdb_data.data.event_ref->original_network_id,
                                                                  eitdb_data.data.event_ref->transport_stream_id,
                                                                  eitdb_data.data.event_ref->service_id,
                                                                  eitdb_data.data.event_ref->event_id);
            if(res_length >= buffer_length)
            {
                buffer_length = 0;
            }
            else
            {
                buffer_length -= res_length;
                prop_value_buffer += res_length;
            }

            if(buffer_length > 1)/*This indicates buffer has more space to fill in data*/
            {
                /*Fetch the start time*/
                status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_EVENT_START_TIME,&eitdb_data);
                if(status == OK)
                {
                    memcpy(&event_start_time,eitdb_data.data.time,sizeof(NDS_TIME));

                    EITDB_ConvertMJDtoYMD(event_start_time.mjd,&year,&month,&day);

                    EITDB_ConvertSecsToHMS(event_start_time.mutc,&hour,&min,&sec);

                    res_length = snprintf((char *)prop_value_buffer,buffer_length,"~%hu%02hhu%02hhuT%02hhu%02hhu%02hhuZ",year,month,day,hour,min,sec);

                    if(res_length >= buffer_length)
                    {
                        buffer_length = 0;
                    }
                    else
                    {
                        buffer_length -= res_length;
                        prop_value_buffer += res_length;
                    }

                    if(buffer_length > 1)
                    {
                        /*Fetch the end time to calculate the event duration*/
                        status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_EVENT_END_TIME,&eitdb_data);
                        if(status == OK)
                        {
                            EITDB_CalculateNDSTimeDiff(eitdb_data.data.time,&event_start_time,&duration_in_sec);
                            duration_in_sec = (duration_in_sec > 0)?duration_in_sec:0;
                            EITDB_ConvertSecsToHMS((ULONG)duration_in_sec,&duration_hour,&duration_min,&duration_sec);

                            snprintf((char *)prop_value_buffer,buffer_length,"--PT%02hhuH%02hhuM%02hhuS",duration_hour,duration_min,duration_sec);
                        }
                    }
                }
            }
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetResDuration
 *  Description   : Called to fetch the value of property 'res@duration'.
 *                  Format is according to UPNP spec.
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetResDuration(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                          uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    LONG duration_in_sec;
    UBYTE duration_hour,duration_min,duration_sec;
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    EITDB_SESSION_HANDLE session_handle = 0;
    EITDB_COMMON_DATA eitdb_data;
    STATUS status;
    NDS_TIME event_start_time;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        /*Fetch the start time*/
        status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_EVENT_START_TIME,&eitdb_data);
        if(status == OK)
        {
            memcpy(&event_start_time,eitdb_data.data.time,sizeof(NDS_TIME));

            /*Fetch the end time to calculate the duration*/
            status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_EVENT_END_TIME,&eitdb_data);
            if(status == OK)
            {
                EITDB_CalculateNDSTimeDiff(eitdb_data.data.time,&event_start_time,&duration_in_sec);
                duration_in_sec = (duration_in_sec > 0)?duration_in_sec:0;
                EITDB_ConvertSecsToHMS((ULONG)duration_in_sec,&duration_hour,&duration_min,&duration_sec);

                snprintf((char *)prop_value_buffer,buffer_length,"%02hhu:%02hhu:%02hhu",duration_hour,duration_min,duration_sec);

                sys_status = UMS_CDS_CB_STATUS_OK;
            }
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetEventID
 *  Description   : Called to fetch the value of property 'upnp:programID'.
 *                  "Program" in UPNP term is synonymous to "Event" in DVB.
 *                  Format is according to UPNP spec.
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetEventID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                      uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    EITDB_COMMON_DATA eitdb_data;
    EITDB_SESSION_HANDLE session_handle = 0;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        /*Fetch the event reference for the given event*/
        status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_EVENT_ID,&eitdb_data);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hu,%hu,%hu,%hu",
                      eitdb_data.data.event_ref->original_network_id,
                      eitdb_data.data.event_ref->transport_stream_id,
                      eitdb_data.data.event_ref->service_id,
                      eitdb_data.data.event_ref->event_id);

            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetSeriesID
 *  Description   : Called to fetch the value of property 'upnp:seriesID'
 *                  Format is according to UPNP spec.
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetSeriesID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                       uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    EITDB_SESSION_HANDLE session_handle = 0;
    USHORT series_id;
    EPGCONT_FUNC_ENTRY();

    /* CQ 1265874 : Series ID type will be of type nds.com_SID and will contain
       only the Series Id as a UINT value */
    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        /*Get the Series ID*/
        status = EITDB_GetPropShort(session_handle,instance,(void *)object,
                                    E_EVENT_PROP_SERIES_ID,&series_id);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hu",
                      series_id);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetServiceID
 *  Description   : Called to fetch the value of property 'upnp:channelID'
 *                  "Channel" in UPNP term is synonymous to "Service" in DVB.
 *                  Format is according to UPNP spec.This property is multivalued
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetServiceID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                        uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    EITDB_COMMON_DATA eitdb_data;
    EITDB_SESSION_HANDLE session_handle = 0;
    USHORT service_number;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        /*Get the value for type "DIGITAL"*/
        if(instance == SERVICE_ID_INST_GET_SERVICE_NUMBER)
        {
            status = EITDB_GetPropShort(session_handle,instance,(void *)object,E_EVENT_PROP_SERVICE_ID,&service_number);
            if(status == OK)
            {
                snprintf((char *)prop_value_buffer,buffer_length,"%hu,0",service_number);
                sys_status = UMS_CDS_CB_STATUS_OK;
            }
        }
        else if(instance == SERVICE_ID_INST_GET_SERVICE_REF) /*Get the value for type "SI"*/
        {
            status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_SERVICE_ID,&eitdb_data);
            if(status == OK)
            {
                snprintf((char *)prop_value_buffer,buffer_length,"%hu,%hu,%hu",
                          eitdb_data.data.event_ref->original_network_id,
                          eitdb_data.data.event_ref->transport_stream_id,
                          eitdb_data.data.event_ref->service_id);

                sys_status = UMS_CDS_CB_STATUS_OK;
            }
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetPropertyByte
 *  Description   : Called to fetch the value of every property whose value is of type byte
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetPropertyByte(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                           uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;;
    STATUS status;
    EITDB_SESSION_HANDLE session_handle = 0;
    UBYTE value;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        status = EITDB_GetPropByte(session_handle,instance,(void *)object,*(EITDB_EVENT_PROPERTY *)client_prop_id,&value);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hhu",value);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetPropertyShort
 *  Description   : Called to fetch the value of every property whose value is of type short
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetPropertyShort(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                            uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;;
    STATUS status;
    EITDB_SESSION_HANDLE session_handle = 0;
    USHORT value;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        status = EITDB_GetPropShort(session_handle,instance,(void *)object,*(EITDB_EVENT_PROPERTY *)client_prop_id,&value);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hu",value);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetPropertyInteger
 *  Description   : Called to fetch the value of every property whose value is of type integer
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetPropertyInteger(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                              uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;;
    STATUS status;
    EITDB_SESSION_HANDLE session_handle = 0;
    ULONG value;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        status = EITDB_GetPropLong(session_handle,instance,(void *)object,*(EITDB_EVENT_PROPERTY *)client_prop_id,&value);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%lu",value);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetTime
 *  Description   : Called to fetch the value of every property whose value is of type ISO 8601 time format
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetTime(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                   uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;;
    STATUS status;
    EITDB_SESSION_HANDLE session_handle = 0;
    EITDB_COMMON_DATA eitdb_data;
    USHORT year;
    UBYTE month,day,hour,min,sec;
    EPGCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1))
    {
        status = EITDB_GetPropData(session_handle,instance,(void *)object,*(EITDB_EVENT_PROPERTY *)client_prop_id,&eitdb_data);
        if(status == OK)
        {
            EITDB_ConvertMJDtoYMD(eitdb_data.data.time->mjd,&year,&month,&day);

            EITDB_ConvertSecsToHMS(eitdb_data.data.time->mutc,&hour,&min,&sec);

            snprintf((char *)prop_value_buffer,buffer_length,"%hu-%02hhu-%02hhuT%02hhu:%02hhu:%02hhuZ",year,month,day,hour,min,sec);

            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_ContGetNumOfPropertyInst
 *  Description   : Returns the number of instances present for the given property for EPG container
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  object => The handle of the object for which the property detail is enquired
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  *num_prop_inst => Number of instances for the given property is returned
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_ContGetNumOfPropertyInst(void *client_prop_id,
                UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t *num_prop_inst)
{
    if(NULL != num_prop_inst)
    {
        /* Both the container properties dc:title and upnp:class have only one instance
           hence set the num of property instances to 1 */
        *num_prop_inst = 1;
        return UMS_CDS_CB_STATUS_OK;
    }
    return UMS_CDS_CB_STATUS_INVALID_PARAM;
}

/*******************************************************************************
 *  Function Name : EPGContainer_ReadContProp
 *  Description   : Called to fetch the value of EPG container properties
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  instance => The instance of the property
 *                  object => The object handle for which the property value is enquired
 *                  *prop_value_buffer => The buffer where the property value needs to be returned
 *                  buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/

SYSTEM_STATUS EPGContainer_ReadContProp(void *client_prop_id,
                                        uint32_t instance,
                                        UMS_CDS_OBJECT_HANDLE object,
                                        void *priv,
                                        uint8_t *prop_value_buffer,
                                        uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    CLIENT_CONT_PROP_DETAILS *prop_table_entry = NULL;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer) && (buffer_length > 0))
    {
        sys_status = UMS_CDS_CB_STATUS_OK;

        prop_table_entry = (CLIENT_CONT_PROP_DETAILS *)client_prop_id;

        switch(prop_table_entry->global_table_prop_id)
        {
            case PROP_INDEX_TITLE:
            {
                snprintf((char *)prop_value_buffer,buffer_length,EPG_CONT_NAME);
            }
            break;

            case PROP_INDEX_CLASS:
            {
                snprintf((char *)prop_value_buffer,buffer_length,EPG_CONT_CLASS);
            }
            break;

            default:
            sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break;
        }
    }

    return sys_status;
}

/*Defination of callbacks for Actions on Containers*/
/*******************************************************************************
 *  Function Name : EPGContainer_BrowseStart
 *  Description   : To notify the underlying database about starting of browse action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EPGContainer_BrowseStart(void *priv)
{
    EPGCONT_FUNC_ENTRY();
    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : EPGContainer_SearchStart
 *  Description   : To notify the underlying database about starting of search action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EPGContainer_SearchStart(void *priv)
{
    EPGCONT_FUNC_ENTRY();
    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : EPGContainer_BrowseEnd
 *  Description   : To notify the underlying database about end of browse action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EPGContainer_BrowseEnd(void *priv)
{
    EPGCONT_FUNC_ENTRY();
    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : EPGContainer_SearchEnd
 *  Description   : To notify the underlying database about end of search action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EPGContainer_SearchEnd(void *priv)
{
    EPGCONT_FUNC_ENTRY();
    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : EPGContainer_IsDbAvailable
 *  Description   : Returns if the underlying database is available for query
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                           item properties
 *                  *db_is_available => database is available or not
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_IsDbAvailable(void *priv,bool *db_is_available)
{
    EPGCONT_FUNC_ENTRY();
    *db_is_available = true;
    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
    return UMS_CDS_CB_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : EPGContainer_SortCriteriaToSortOrder
 *  Description   : Convert a sort criteria to a sort order. The sort order will
 *                  be used in EPGContainer_GetList for sorting
 *
 *  Parameters    : *sort_criteria => The sort criteria to convert
 *                  *priv => The private data which is passed to UMS while registering
 *                           item properties
 *                  object_filter => Object filter handle returned previously
 *                  *sort_order => The sort handle returned to caller
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 *                  UMS_CDS_CB_STATUS_INVALID_SORT => Unsupported sort criteria
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_SortCriteriaToSortOrder(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                   void *priv,UMS_CDS_FILTER_HANDLE object_filter,
                                                   UMS_CDS_SORT_ORDER *sort_order)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    uint32_t sort_criteria_idx = 0;
    BOOLEAN sort_criteria_valid = FALSE;
    CDS_EPG_SORT_ORDER *epg_sort_order = NULL;
    EITDB_SORT_CRITERIA_LIST *eitdb_sort_order = NULL;
    EITDB_EVENT_PROPERTY *client_property_id = NULL;

    EPGCONT_FUNC_ENTRY();

    if((sort_criteria == NULL)||(sort_order == NULL))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        /*Number of sort criterias provided should be within limits of EITDB to handle*/
        if((sort_criteria->num_criterion != 0)&&(sort_criteria->num_criterion <= EITDB_MAX_SORT_CRITERIA))
        {
            status = EPGContainer_GetFreeSortOrder(&epg_sort_order);
            if(status == OK)
            {
                status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&epg_sort_order->sort_order_tag,
                                                        NO_DISCARD,sizeof(EITDB_SORT_CRITERIA_LIST));
                if(status == OK)
                {
                    status = CMIMemoryLockInPartition(f_epgcont_partition_tag,epg_sort_order->sort_order_tag,(void **)&eitdb_sort_order);

                    if(status == OK)
                    {
                        /*Assign the number of sort criteria to sort order*/
                        eitdb_sort_order->num_sort_criterion = sort_criteria->num_criterion;

                        /*Copy the sort criterias into EITDB sort order by checking if the property is sortable or not.
                          If a wrong sort criteria is given the sort criteria will be invalid*/
                        for(sort_criteria_idx = 0;sort_criteria_idx < sort_criteria->num_criterion;sort_criteria_idx ++)
                        {
                            /* CQ 1482892 */
                            if(UMS_CDS_UmsPropToItemProp((uint32_t)EPGContainer_GetItemType(),
                                sort_criteria->criterion[sort_criteria_idx].ums_prop_id,
                                (void **)&client_property_id) == UMS_CDS_STATUS_OK)
                            {

                                sort_criteria_valid = IsSortableProperty(*client_property_id);

                                if(sort_criteria_valid == TRUE)
                                {
                                    eitdb_sort_order->criteria[sort_criteria_idx].field_type = *client_property_id;
                                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Client property id: %d",
                                                                                                *client_property_id));

                                    if(sort_criteria->criterion[sort_criteria_idx].ascending == true)
                                    {
                                        eitdb_sort_order->criteria[sort_criteria_idx].order_type = EITDB_SORT_ORDER_ASCENDING;
                                    }
                                    else
                                    {
                                        eitdb_sort_order->criteria[sort_criteria_idx].order_type = EITDB_SORT_ORDER_DESCENDING;
                                    }
                                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Client property order: %d",
                                                                    eitdb_sort_order->criteria[sort_criteria_idx].order_type));
                                }
                                else
                                {
                                    /*Sort criteria is invalid... Break from here*/
                                    break;
                                }
                            }
                            else
                            {
                                break;
                            }
                        }

                        CMIMemoryUnlockInPartition(f_epgcont_partition_tag,epg_sort_order->sort_order_tag);

                        if(sort_criteria_valid == TRUE)
                        {
                            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sort criteria is valid"));
                            /*Pass the sort order handle to UMS*/
                            *sort_order = (UMS_CDS_SORT_ORDER)epg_sort_order;
                            sys_status = UMS_CDS_CB_STATUS_OK;
                        }
                        else
                        {
                            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid sort criteria"));
                            EPGContainer_FreeSortOrder((UMS_CDS_SORT_ORDER)epg_sort_order,priv);
                            sys_status = UMS_CDS_CB_STATUS_INVALID_SORT;
                        }
                    }
                    else
                    {
                        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to lock memory for sort order"));
                        EPGContainer_FreeSortOrder((UMS_CDS_SORT_ORDER)epg_sort_order,priv);
                    }
                }
                else
                {
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to allocate memory for sort order"));
                    epg_sort_order->sort_order_tag = NULL;
                }
            }
            else
            {
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to get a free sort order"));
            }
        }
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_FreeSortOrder
 *  Description   : Frees an earlier acquired sort order
 *
 *  Parameters    : sort_order => The sort order to free
 *                  *priv => The private data which is passed to UMS while registering
 *                           item properties
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_FreeSortOrder(UMS_CDS_SORT_ORDER sort_order,void *priv)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    CDS_EPG_SORT_ORDER *epg_sort_order = (CDS_EPG_SORT_ORDER *)sort_order;
    EPGCONT_FUNC_ENTRY();

    if(epg_sort_order != NULL)
    {
        /*Release the memory allocated to store the sort order*/
        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&epg_sort_order->sort_order_tag);
        /*Making the tag null. This will make the sort order reusable*/
        epg_sort_order->sort_order_tag = NULL;
    }
    else
    {
       sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : CopySearchResultToList
 *  Description   : Called from EPGContainer_GetList to copy the search results into the final list
 *
 *  Parameters    : start_index => The index of the item in the total number of events from where the
 *                                 result should be returned
 *                  req_num_items => Number of events required as part of the results
 *                  total_num_items => Total number of events found for the given search query
 *                  *actual_num_items => Actual number of events returned for the given search query
 *                  *list => List handle referring to the list of events found for the given search query
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 ******************************************************************************/
static SYSTEM_STATUS CopySearchResultToList(uint32_t start_index,uint32_t req_num_items,
                                            uint32_t total_num_items,uint32_t *actual_num_items,
                                            CDS_EPG_LIST_HANDLE *event_list_handle)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
#ifdef ENABLE_EMD_SUPPORT
    unsigned long long *list_data;
#else
    DVB_EVENT_REF *list_data;
#endif

    EPGCONT_FUNC_ENTRY();

    /*Recalculating the required number of items based on the number of results*/
    if((total_num_items - start_index) < req_num_items)
    {
        req_num_items = total_num_items - start_index;
    }

    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"No of events in the result list: %u",req_num_items));

    /*Allocating the memory for storing the result list*/
    status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&event_list_handle->list_handle_tag,
                                         NO_DISCARD,SIZE_OF_LIST_ITEM*req_num_items);
    if(status == OK)
    {
        status = CMIMemoryLockInPartition(f_epgcont_partition_tag,event_list_handle->list_handle_tag,(void **)&list_data);

        if(status == OK)
        {
            /*Copy the results from EITDB to the list which is passed to UMS*/
            status = EITDB_GetResultEvents(f_epgcont_session_handle,start_index,(ULONG *)&req_num_items,(void *)list_data);
            CMIMemoryUnlockInPartition(f_epgcont_partition_tag,event_list_handle->list_handle_tag);

            if(status == OK)
            {
                *actual_num_items = req_num_items;
                sys_status = UMS_CDS_CB_STATUS_OK;
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Event list created"));
            }
            else
            {
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Error in creating event list"));
                EPGContainer_FreeList((UMS_CDS_LIST_HANDLE)event_list_handle,NULL);
            }
        }
        else
        {
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to lock memory"));
            EPGContainer_FreeList((UMS_CDS_LIST_HANDLE)event_list_handle,NULL);
        }
    }
    else
    {
        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to allocate memory"));
        event_list_handle->list_handle_tag = NULL;
    }

    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetList
 *  Description   : Searches EITDB and creates an event list based on the search and sort parameter
 *                  passed on to it according to the start index provided to it
 *
 *  Parameters    :  get_list_params => pointer to request parameters for the list
 *                  *total_num_items => Total number of events found for the given search query
 *                  *actual_num_items => Actual number of events returned for the given search query
 *                  *list => List handle referring to the list of events found for the given search query
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 *                  UMS_CDS_NULL_LIST_HANDLE => If the start index is more than the total number of results found
 *                  UMS_CDS_CB_STATUS_NO_OBJECTS => If the total number of events found is zero
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetList(const struct UMS_CDS_GetListParams *get_list_params,
                                   uint32_t *total_num_objs,
                                   uint32_t *actual_num_objs,
                                   UMS_CDS_LIST_HANDLE *list)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status = NOT_OK;
    EITDB_SEARCH_PARAM search_param;

    /*Memory tags*/
    CDS_EPG_SEARCH_FILTER *search_filter = NULL;
    CDS_EPG_SORT_ORDER *sort_order_param = NULL;
    CDS_EPG_LIST_HANDLE *event_list_handle = NULL;

    /*Memory pointers to EITDB search and sort strutures*/
    EITDB_PARAMBAG *search_parambag = NULL;
    EITDB_SORT_CRITERIA_LIST *sort_criteria = NULL;
    BOOLEAN default_filter = FALSE;

    EPGCONT_FUNC_ENTRY();

    /*Verify the params*/
    if((get_list_params == NULL)||(total_num_objs == NULL)||
       (actual_num_objs == NULL)||(list == NULL) ||
       (get_list_params->filter == UMS_CDS_NULL_FILTER_HANDLE))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid parameters passed to EPGContainer_GetList"));
    }
    else if(get_list_params->list_object_type == UMS_CDS_OT_CONTAINER)
    {
        /* CQ 1482892 */
        sys_status = UMS_CDS_CB_STATUS_OK;
        *actual_num_objs = 0;
        *total_num_objs = 0;
        *list = UMS_CDS_NULL_LIST_HANDLE;
    }
    else
    {
        search_filter = (CDS_EPG_SEARCH_FILTER *)get_list_params->filter;
        sort_order_param = (CDS_EPG_SORT_ORDER *)get_list_params->sort_order;

        /*Get a free list handle before performing the search*/
        status = EPGContainer_GetFreeListHandle(&event_list_handle);
        if(status == OK)
        {
            /*Get the search criteria*/
            status = CMIMemoryLockInPartition(f_epgcont_partition_tag,search_filter->sch_param_bag_tag,(void **)&search_parambag);

            /*Get the sort criteria. if the sort order is UMS_CDS_NULL_SORT_ORDER, it indicates that the search criteria is not
              provided and the default sort crtiria is considered*/
            if(get_list_params->sort_order != UMS_CDS_NULL_SORT_ORDER)
            {
                status |= CMIMemoryLockInPartition(f_epgcont_partition_tag,sort_order_param->sort_order_tag,(void **)&sort_criteria);
            }
        }

        if(status == OK)
        {
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search and Sort Params for search are valid"));

            /*Filling search paramters*/
            search_param.num_of_params = search_filter->num_of_params;
            search_param.pParam_bag = search_parambag;

            /*Check if the search filter given is default filter or not. Default filter is used for "Browse" request.
              Using a default filter will return all the events for the given services*/
            EPGContainer_IsDefaultSearchCriteria(search_filter,&default_filter);

            /*Perform the search by using the search filter. The result will be sorted according to the sort criteria*/
            status = EITDB_StartSearch(f_epgcont_session_handle,default_filter,
                                      &search_param,sort_criteria,
                                      (EITDB_CLIENT_USER_DATA)get_list_params->cont_priv,
                                      get_list_params->start_index,
                                      (ULONG)get_list_params->req_num_objs,
                                      (ULONG *)total_num_objs,TRUE);

            /*As the search is over, independent of search status, unlock the search and sort handles*/
            CMIMemoryUnlockInPartition(f_epgcont_partition_tag,
                                      search_filter->sch_param_bag_tag);

            if(get_list_params->sort_order != UMS_CDS_NULL_SORT_ORDER)
            {
                CMIMemoryUnlockInPartition(f_epgcont_partition_tag,sort_order_param->sort_order_tag);
            }

            if(status == OK)
            {
                /*Result List will be populated only if total_num_items found are greater than 0 and start_index is
                  less than total_num_items found*/
                if((*total_num_objs > 0)&&(get_list_params->start_index < *total_num_objs))
                {
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search completed succesfully"));
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Total number of events returned: %d",*total_num_objs));
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start index: %d",get_list_params->start_index));

                    /*Copy the search results from EITDB to the list to be passed to UMS*/
                    sys_status = CopySearchResultToList(get_list_params->start_index,
                                        get_list_params->req_num_objs,
                                        *total_num_objs,
                                        actual_num_objs,
                                        event_list_handle);
                    if(sys_status == UMS_CDS_CB_STATUS_OK)
                    {
                        event_list_handle->num_of_items = (ULONG)*actual_num_objs;
                        *list = (UMS_CDS_LIST_HANDLE)event_list_handle;
                    }
                }
                else
                {
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"No search results found"));
                    *actual_num_objs = 0;
                    *list = UMS_CDS_NULL_LIST_HANDLE;
                    sys_status = UMS_CDS_CB_STATUS_OK;
                }

                /*Free the service list and event list used for performing the search*/
                EITDB_FreeSessionTags((EITDB_SESSION_DATA *)f_epgcont_session_handle);
            }
            else
            {
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search failed"));
            }
        }
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_FreeList
 *  Description   : Frees the list referred by the list handle
 *
 *  Parameters    : list_handle => The handle of the list holding the objects
 *                  *priv => The private data which is passed to UMS while registering item properties
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_FreeList(UMS_CDS_LIST_HANDLE list_handle,void *priv)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_OK;
    CDS_EPG_LIST_HANDLE *event_list_handle = (CDS_EPG_LIST_HANDLE *)list_handle;
    EPGCONT_FUNC_ENTRY();

    if(event_list_handle != NULL)
    {
        /*To unlock the list first if it is locked before releasing the memory*/
        if(event_list_handle->list_lock_status == CMM_LOCKED)
        {
            CMIMemoryUnlockInPartition(f_epgcont_partition_tag,event_list_handle->list_handle_tag);
            event_list_handle->list_lock_status = CMM_UNLOCKED;
        }
        /*Release the memory of the list*/
        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&event_list_handle->list_handle_tag);
        /*Making the list handle tag as NULL, so that it can be reused*/
        event_list_handle->list_handle_tag = NULL;
        event_list_handle->num_of_items = 0;
    }
    else
    {
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetListObject
 *  Description   : Fetch the details of the object from the list provided
 *
 *  Parameters    : list_handle => The handle of the list holding the objects
 *                  object_index => The index of the object in the list which needs to be fetched
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  *object => Pointer to hold the handle of the fetched object
 *                  *object_type => Pointer to the object type corresponding to the object_index
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetListObject(UMS_CDS_LIST_HANDLE list_handle,uint32_t object_index,
                                         void *priv,UMS_CDS_OBJECT_HANDLE *object,
                                         uint32_t *object_type)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    CDS_EPG_LIST_HANDLE *event_list_handle = (CDS_EPG_LIST_HANDLE *)list_handle;
#ifdef ENABLE_EMD_SUPPORT
    unsigned long long *list_data;
#else
    DVB_EVENT_REF *list_data;
#endif
    EITDB_SESSION_HANDLE session_handle = 0;

    EPGCONT_FUNC_ENTRY();

    if((event_list_handle != NULL) && (object != NULL) && (object_type != NULL))
    {
        /*Check if the object index passed is within the list*/
        if(object_index < event_list_handle->num_of_items)
        {
            /*Once an object is accessed from this list, the list always needs to be locked as the object handle is passed
              to UMS for use. If this list is unlocked the object handle may not be valid anymore. The list will be unlocked
              while freeing the list*/
            status = CMIMemoryLockInPartition(f_epgcont_partition_tag,event_list_handle->list_handle_tag,(void **)&list_data);
            if(status == OK)
            {
                /*This is done to indicate that the list is locked. This will be checked while freeing the list.
                  If the list is locked, it needs to be unlocked before freeing the memory.
                  This check is not done in "CMIMemoryReleaseInPartion"*/
                event_list_handle->list_lock_status = CMM_LOCKED;
                /*Fetch the object deatils from EITDB*/
                status = EITDB_StartRetriveResultForEvent(session_handle, (list_data + object_index));
                if(status == OK)
                {
                    /*Assign the object handle*/
                    *object = (UMS_CDS_OBJECT_HANDLE)(list_data + object_index);
                    *object_type = EPGContainer_GetItemType();
                    sys_status = UMS_CDS_CB_STATUS_OK;
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Successfully fetched the properties of the object"));
                }
                else
                {
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to fetch the properties of the object"));
                }
            }
            else
            {
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Error in locking the list data"));
            }
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_FreeObject
 *  Description   : Frees the object referred by the object handle
 *
 *  Parameters    : object => The handle of the object which needs to be freed
 *                  *priv => The private data which is passed to UMS while registering item properties
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_FreeObject(UMS_CDS_OBJECT_HANDLE object,void *priv)
{
    EPGCONT_FUNC_ENTRY();
    /*Freeing of object is not required as the objects are not created*/
    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
    return UMS_CDS_CB_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetItemRefId
 *  Description   : Returns if the object is modifiable or not
 *
 *  Parameters    : object => The handle of the object for which the ref id is required
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  buffer_length => The length of the buffer provided to return the ref id
 *                  *refCdsId_buffer => The buffer provided to return the ref id
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetItemRefId(UMS_CDS_OBJECT_HANDLE object,void *priv,
                                        uint32_t buffer_length,uint8_t *refCdsId_buffer)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    EPGCONT_FUNC_ENTRY();
    if(refCdsId_buffer != NULL)
    {
    /*This is always going to be a null string as there are no events referred from other container*/
        *refCdsId_buffer = 0;
        status = UMS_CDS_CB_STATUS_OK;
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetItemRestricted
 *  Description   : Returns if the object is modifiable or not
 *
 *  Parameters    : object => The handle of the object for which the restriction status is required
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  *restricted => status of restriction returned to caller
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetItemRestricted(UMS_CDS_OBJECT_HANDLE object,void *priv,bool *restricted)
{
    EPGCONT_FUNC_ENTRY();
    /*This is always true as none of the event properties can be modifed from companion device*/
    *restricted = (bool)TRUE;
    EPGCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
    return UMS_CDS_CB_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetItemLocator
 *  Description   : Returns the item locator for the object handle passed
 *                  Item Locator Format: <NwId.TsId.ServId.EventId>
 *
 *  Parameters    : object => The handle of the object for which the item locator is required
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  buffer_length => The length of the buffer provided for returning the item locator
 *                  *locator_buffer => The buffer provided for returning the item locator
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Inavlid param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetItemLocator(UMS_CDS_OBJECT_HANDLE object,void *priv,
                                          uint32_t buffer_length,uint8_t *locator_buffer)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_FAILED;
    DVB_EVENT_REF *event_ref = NULL;

    EPGCONT_FUNC_ENTRY();
    if((object == 0)||(buffer_length <= 1)||(locator_buffer == NULL))
    {
        status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Error!! Invalid parameter passed"));
    }
    else
    {
#ifdef ENABLE_EMD_SUPPORT
        EITDB_SESSION_HANDLE session_handle = 0;
        uint32_t instance = 0;
        EITDB_COMMON_DATA pData;

        status = EITDB_GetPropData(session_handle,instance,(void *)object,E_EVENT_PROP_EVENT_ID,&pData);
        if(status != OK)
        {
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EITDB_GetPropData failed"));
            return UMS_CDS_CB_STATUS_FAILED;
        }
        else
        {
            event_ref = pData.data.event_ref;
        }
#else
        event_ref = (DVB_EVENT_REF *)object;
#endif
        /*Create the object locator*/
        snprintf((char *)locator_buffer,buffer_length, "%hu.%hu.%hu.%hu",
                event_ref->original_network_id, event_ref->transport_stream_id,
                event_ref->service_id, event_ref->event_id);

        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGContainer_GetItemLocator: %s",locator_buffer));

        status = UMS_CDS_CB_STATUS_OK;
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : EPGContainer_GetLocatedObject
 *  Description   : Returns the object handle indicated by locator which is obtained
 *                  from EPGContainer_GetItemLocator
 *
 *  Parameters    : item_type => Item type registered for EPG container using UMS_CDS_RegisterItemType()
 *                  locator => The locator handle for the object
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  *object => The object handle which is returned to the caller
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Parameter
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetLocatedObject(uint32_t item_type, const UMS_String locator,
                                            void *priv,UMS_CDS_OBJECT_HANDLE *object)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    void *located_data = NULL;

    EPGCONT_FUNC_ENTRY();

    if((object == NULL)||(locator == NULL))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
#ifdef ENABLE_EMD_SUPPORT
        located_row_id = 0LLU;
        sscanf((char *)locator, "%llu", &located_row_id);
        located_data = &located_row_id;
#else
        memset(&located_event,0,sizeof(DVB_EVENT_REF));

        /*Create the object reference from the object locator*/
        sscanf((char *)locator,"%hu.%hu.%hu.%hu",&located_event.original_network_id,
                                                 &located_event.transport_stream_id,
                                                 &located_event.service_id,
                                                 &located_event.event_id);
        located_data = &located_event;
#endif
        /*Fetch all the properties of the object. This is required as UMS will request for the properties of this
          object after this function call*/
        status = EITDB_StartRetriveResultForEvent(0, located_data);
        if(status == OK)
        {
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Object handle returned for the located object"));
            *object = (UMS_CDS_OBJECT_HANDLE)located_data;
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            /*Object whose handle is passed is not found */
            sys_status = UMS_CDS_CB_NO_SUCH_OBJECT;
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Object handle not found for the located object"));
        }
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetDefaultObjectFilter
 *  Description   : Returns a default search filter. The default filter is used only during
 *                  browsing the EPG container, i.e. to get all the events of EPG container
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering item properties
 *                  *object_filter => The object filter which is passed to the caller which contains the
 *                                    default search criteria
 *
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => For success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Parameter
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_GetDefaultObjectFilter(void *priv,UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    EITDB_PARAMBAG *service_list_parambag;
    ULONG num_of_services = 0;
    CDS_EPG_SEARCH_FILTER *default_search_filter;
    EITDB_NUM_OF_SERVICES num_serv_breakup = {0};

    EPGCONT_FUNC_ENTRY();

    if(object_filter == NULL)
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        /*Fetch the number of services added to EITDB service list*/
        num_of_services = GetNumberOfEITDBServicesAdded(&num_serv_breakup);
        if(num_of_services > 0)
        {
            /*Fetch a free search filter for use*/
            status = EPGContainer_GetFreeDefaultSearchFilter(&default_search_filter);
            if(status == OK)
            {
                default_search_filter->num_of_params = num_of_services;
                status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&default_search_filter->sch_param_bag_tag,
                                                         NO_DISCARD,sizeof(EITDB_PARAMBAG)*num_of_services);
                if(status == OK)
                {
                    status = CMIMemoryLockInPartition(f_epgcont_partition_tag,default_search_filter->sch_param_bag_tag,(void **)&service_list_parambag);
                    if(status == OK)
                    {
                        memset(service_list_parambag,0x0,sizeof(EITDB_PARAMBAG)*num_of_services);
                        /*Creating the search criteria for fetching all the events of all the services*/
                        FillEITDBServiceListParams(service_list_parambag,&num_serv_breakup);
                        CMIMemoryUnlockInPartition(f_epgcont_partition_tag,default_search_filter->sch_param_bag_tag);
                        /*Passing the object filter to UMS*/
                        *object_filter = (UMS_CDS_FILTER_HANDLE)default_search_filter;
                        sys_status = UMS_CDS_CB_STATUS_OK;
                        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Default search filter created Handle: %X",*object_filter));
                    }
                    else
                    {
                        EPGContainer_FreeObjectFilter((UMS_CDS_FILTER_HANDLE)default_search_filter,priv);
                        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Default search filter creation failed. Memory not locked"));
                    }
                }
                else
                {
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Default search filter creation failed. Memory Request Failed"));
                    default_search_filter->sch_param_bag_tag = NULL;
                }
            }
            else
            {
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Default search filter creation failed. No free search filters"));
            }
        }
        else
        {
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Default search filter creation failed. Number of services is zero"));
        }
    }
    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : CreateParamBag
 *  Description   : Adds the given node to the list of parambag
 *
 *  Parameters    : *param_bag => The list of parambags created from the search criteria
 *                  entry_index => Index in the parambag list where the node passed should be
 *                                 added to the list
 *                  max_index => Max number of parambags required for the given search criteria
 *                  *pNode => The node which needs to be added to the parambag list
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS CreateParamBag(EITDB_PARAMBAG *param_bag, ULONG entry_index, ULONG max_index,struct UMS_SCP_Node *pNode)
{
    STATUS status = OK;
    ULONG basic_param_data_len = 0;
    EITDB_EVENT_PROPERTY *prop_id = NULL;

    EPGCONT_FUNC_ENTRY();
    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"parambag: %X, entry index = %d, max index: %d, pNode = %X",
                                                                param_bag,entry_index,max_index,pNode));

    if(entry_index < max_index)
    {
        switch(pNode->opType)
        {
            /*Adding binary node*/
            case UMS_SCP_BINARY:
            {
                param_bag[entry_index].prop_id = E_EVENT_PROP_INVALID_PROP;
                if(pNode->operation.binaryOp.cds_op == UMS_SCP_OP_AND)
                {
                    param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_AND;
                }
                else
                {
                    param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_OR;
                }
                break;
            }
            /*Adding unary node*/
            case UMS_SCP_UNARY:
            {
                param_bag[entry_index].prop_id = E_EVENT_PROP_INVALID_PROP;
                param_bag[entry_index].operator = (EITDB_OPERATOR)pNode->operation.unaryOp.cds_op;
                break;
            }
            /*Adding basic node*/
            case UMS_SCP_BASIC:
            {
                UMS_CDS_UmsPropToItemProp(EPGContainer_GetItemType(),
                                          pNode->operation.relOp.ums_prop_id,
                                          (void **)&prop_id);

                if(NULL != prop_id)
                {
                    param_bag[entry_index].prop_id = *prop_id;

                    switch(pNode->operation.relOp.cds_op)
                    {
                        case UMS_SCP_OP_EQ:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_EQUALS_TO;
                            break;
                        }
                        case UMS_SCP_OP_NEQ:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_NOT_EQUAL_TO;
                            break;
                        }
                        case UMS_SCP_OP_LT:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_LESS_THAN;
                            break;
                        }
                        case UMS_SCP_OP_GT:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_GREATER_THAN;
                            break;
                        }
                        case UMS_SCP_OP_LTE:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_LESS_THAN_OR_EQUALS_TO;
                            break;
                        }
                        case UMS_SCP_OP_GTE:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO;
                            break;
                        }
                        case UMS_SCP_OP_CONTAINS:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_CONTAINS;
                            break;
                        }
                        case UMS_SCP_OP_NCONTAINS:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_DOES_NOT_CONTAIN;
                            break;
                        }
                        case UMS_SCP_OP_EXISTS:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_EXISTS;
                            break;
                        }
                        case UMS_SCP_OP_DERIVED_FROM:
                        {
                            param_bag[entry_index].operator = EITDB_PARAMETER_OPERATOR_DERIVED_FROM;
                            break;
                        }
                        default:
                        {
                            status = NOT_OK;
                            break;
                        }
                    }
                    switch(param_bag[entry_index].prop_id)
                    {
                        /*As of now only this property carries integer value*/
                        case E_EVENT_PROP_SERVICE_NUMBER:
                        {
                            param_bag[entry_index].data.int_value = atoi(pNode->operation.relOp.value);
                            break;
                        }
                        /*As of now all other properties are string properties so will be served by the the default case*/
                        default:
                        {
                            /*CQ01288145 - Allocating memory for the search params. Previously node pointers were
                                           used, becuase of which the search params were getting corrupted. This
                                           was resulting in search failures*/
                            status = NOT_OK;
                            basic_param_data_len = strlen(pNode->operation.relOp.value);
                            param_bag[entry_index].data.string_data = UPNP_MGR_MemoryAllocate(basic_param_data_len + 1); /*+1 for NULL char*/
                            if(param_bag[entry_index].data.string_data)
                            {
                                strcpy((char *)param_bag[entry_index].data.string_data,pNode->operation.relOp.value);
                                status = OK;
                            }
                            break;
                        }
                    }
                    break;
                }
                else
                {
                    EPGCONT_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                "EPGCONT: UMS_CDS_UmsPropToItemProp failed for UMS prop id %u",
                                pNode->operation.relOp.ums_prop_id));
                    break;
                }
            }
            default:
            {
                status = NOT_OK;
                break;
            }
        }
    }
    else
    {
        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: parambag entry index is more than total parmabags"));
        status = NOT_OK;
    }

    EPGCONT_FUNC_EXIT(status);

    return status;
}

/*In the functions 'GetNumberofParamBags' and 'ParseTreeAndCreateParambag' to parse through
  the search tree, a stack mechanism is used, where during parsing of the tree the nodes of
  the tree can be pushed and popped from the stack. This helps to parse through the tree
  in a very easy way.

  Binary Node: and/or
  Unary Node: ()
  Basic Node: Property<operator>value pair, For eg. upnp:ServiceId="NetworkId,TsId,ServId"

  The algorithm followed is:
  1. Take the root node
  2. If the root node is binary node mark the left node as visited else jump to step 6
  3. Take the left node and parse through each of the leaf nodes
  4. Now take the right node and mark it as visited
  5. Take the right node and parse through each of the leaf nodes
  6. If the root node is basic/unary node parse through the leaf node(s)

  This also takes care of redundant paranthesis.*/

/*******************************************************************************
 *  Function Name : GetNumberofParamBags
 *  Description   : Calculates the number of parambags required to store the
 *                  params of the search tree
 *
 *  Parameters    : *tree => The search tree which needs to parsed
 *
 *  Changes       :
 *  Returns       : Number of paramabags required
 ******************************************************************************/
static ULONG GetNumberofParamBags(const struct UMS_SCP_Tree *tree)
{
    ULONG num_of_parambags_req = 0;
    struct UMS_SCP_Node * p_node;
    UMS_SCP_TsHandle stack_handle = UMS_SCP_TsCreate();

    EPGCONT_FUNC_ENTRY();

    p_node = tree->pNode;

    UMS_SCP_TsPush(stack_handle,p_node);

    while(UMS_SCP_TsIsEmpty(stack_handle) == false)
    {
        p_node = UMS_SCP_TsPeek(stack_handle);

        if(p_node->opType == UMS_SCP_BINARY)
        {
            if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
            {
                num_of_parambags_req ++;
                UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH,true);
                UMS_SCP_TsPush(stack_handle,p_node->operation.binaryOp.lNode);
            }
            else if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_RIGHT_BRANCH) == false)
            {
                UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_RIGHT_BRANCH,true);
                UMS_SCP_TsPush(stack_handle,p_node->operation.binaryOp.rNode);
            }
            else
            {
                UMS_SCP_TsPop(stack_handle);
                if(UMS_SCP_TsIsEmpty(stack_handle) == false)
                {
                    p_node = UMS_SCP_TsPeek(stack_handle);
                    while(p_node->opType == UMS_SCP_UNARY)
                    {
                        UMS_SCP_TsPop(stack_handle);
                        if(UMS_SCP_TsIsEmpty(stack_handle) == false)
                        {
                            p_node = UMS_SCP_TsPeek(stack_handle);
                        }
                        else
                        {
                            break;
                        }
                    }
                }
            }
        }
        else if(p_node->opType == UMS_SCP_UNARY)
        {
            /*To remove redundant paranthesis*/
            if(num_of_parambags_req != 0)
            {
                num_of_parambags_req += 2;
            }
            UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
            p_node = UMS_SCP_TsPeek(stack_handle);
            while(p_node->opType == UMS_SCP_UNARY)
            {
                UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
                p_node = UMS_SCP_TsPeek(stack_handle);
            }
        }
        else
        {
            num_of_parambags_req++;
            p_node = UMS_SCP_TsPop(stack_handle);
            if(UMS_SCP_TsIsEmpty(stack_handle) == false)
            {
                p_node = UMS_SCP_TsPeek(stack_handle);
                while(p_node->opType == UMS_SCP_UNARY)
                {
                    p_node = UMS_SCP_TsPop(stack_handle);
                    if(UMS_SCP_TsIsEmpty(stack_handle) == false)
                    {
                        p_node = UMS_SCP_TsPeek(stack_handle);
                    }
                    else
                    {
                        break;
                    }
                }
            }
        }
    }

    UMS_SCP_TsDelete(stack_handle);

    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Parambags required: %lu",num_of_parambags_req));
    EPGCONT_FUNC_EXIT(OK);

    return num_of_parambags_req;
}


/*******************************************************************************
 *  Function Name : ParseTreeAndCreateParambag
 *  Description   : Creates the list of parambags by parsing the search tree
 *
 *  Parameters    : *tree => The search tree which needs to parsed
 *                  *search_parambag => parambag array holder which will hold the list of parambags
 *                  num_of_parambag_req => num of parambags to fill from the search tree
 *  Changes       :
 *  Returns       : OK => Succes
 *                  NOT_OK => Failure
 ******************************************************************************/
static STATUS ParseTreeAndCreateParambag(const struct UMS_SCP_Tree *tree,EITDB_PARAMBAG *search_parambag,
                                         ULONG num_of_parambag_req)
{
    STATUS status = NOT_OK;
    struct UMS_SCP_Node *p_node;
    ULONG parambag_idx = 0;
    UBYTE open_paranthesis = 0;
    BOOLEAN empty_stack = TRUE;
    UMS_SCP_TsHandle stack_handle = 0;

    EPGCONT_FUNC_ENTRY();

    stack_handle = UMS_SCP_TsCreate();
    if(stack_handle != 0)
    {
        p_node = tree->pNode;
        UMS_SCP_TsPush(stack_handle,p_node);
        status = OK;
    }

    while((UMS_SCP_TsIsEmpty(stack_handle) == false) && (status == OK))
    {
        p_node = UMS_SCP_TsPeek(stack_handle);

        if(p_node->opType == UMS_SCP_BINARY)
        {
            if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
            {
                UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH,true);
                UMS_SCP_TsPush(stack_handle,p_node->operation.binaryOp.lNode);
                /*This will be used to denote that the stack contains a valid parameter,
                  not an orphan paranthesis*/
                empty_stack = FALSE;
            }
            else if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_RIGHT_BRANCH) == false)
            {
                status = CreateParamBag(search_parambag,parambag_idx++,num_of_parambag_req,p_node);
                if(status == OK)
                {
                    UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_RIGHT_BRANCH,true);
                    UMS_SCP_TsPush(stack_handle,p_node->operation.binaryOp.rNode);
                }
            }
            else
            {
                UMS_SCP_TsPop(stack_handle);
                if(UMS_SCP_TsIsEmpty(stack_handle) == false)
                {
                    p_node = UMS_SCP_TsPeek(stack_handle);
                    while((p_node->opType == UMS_SCP_UNARY)&&(open_paranthesis > 0)&&(status == OK))
                    {
                        p_node->operation.unaryOp.cds_op = (int)EITDB_PARAMETER_CLOSE_PARANTHESIS;
                        status = CreateParamBag(search_parambag,parambag_idx++,num_of_parambag_req,p_node);
                        if(status == OK)
                        {
                            open_paranthesis--;
                            UMS_SCP_TsPop(stack_handle);
                            if(UMS_SCP_TsIsEmpty(stack_handle) == false)
                                p_node = UMS_SCP_TsPeek(stack_handle);
                            else
                                break;
                        }
                    }
                }
            }
        }
        else if(p_node->opType == UMS_SCP_UNARY)
        {
            if((parambag_idx != 0)||(empty_stack == FALSE))
            {
                p_node->operation.unaryOp.cds_op = (int)EITDB_PARAMETER_OPEN_PARANTHESIS;
                status = CreateParamBag(search_parambag,parambag_idx++,num_of_parambag_req,p_node);
                if(status == OK)
                {
                    open_paranthesis++;
                }
            }
            else
            {
                UMS_SCP_TsPop(stack_handle);
            }

            if(status == OK)
            {
                UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
                p_node = UMS_SCP_TsPeek(stack_handle);
                while(p_node->opType == UMS_SCP_UNARY)
                {
                    p_node = UMS_SCP_TsPop(stack_handle);
                    UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
                    p_node = UMS_SCP_TsPeek(stack_handle);
                }
            }
        }
        else
        {
            status = CreateParamBag(search_parambag,parambag_idx++,num_of_parambag_req,p_node);
            if(status == OK)
            {
                UMS_SCP_TsPop(stack_handle);
                if(UMS_SCP_TsIsEmpty(stack_handle) == false)
                {
                    p_node = UMS_SCP_TsPeek(stack_handle);
                    while((p_node->opType == UMS_SCP_UNARY)&&(status == OK))
                    {
                        /*To check if the paranthesis enclosing this param is opened or not.
                          If it is not, then the search query is invalid... So break out*/
                        if((search_parambag[parambag_idx - 2].operator == EITDB_PARAMETER_OPEN_PARANTHESIS)&&(open_paranthesis > 0))
                        {
                            p_node->operation.unaryOp.cds_op = (int)EITDB_PARAMETER_CLOSE_PARANTHESIS;
                            status = CreateParamBag(search_parambag,parambag_idx++,num_of_parambag_req,p_node);
                            if(status == OK)
                            {
                                open_paranthesis--;
                                UMS_SCP_TsPop(stack_handle);
                                if(UMS_SCP_TsIsEmpty(stack_handle) == false)
                                    p_node = UMS_SCP_TsPeek(stack_handle);
                                else
                                    break;
                            }
                        }
                        else
                        {
                            status = NOT_OK;
                        }
                    }
                }
            }
        }
    }

    if(stack_handle != 0)
    {
        UMS_SCP_TsDelete(stack_handle);
    }

    if((status == OK)&&(open_paranthesis > 0))
    {
        status = NOT_OK;
    }

    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_CdsGetObjectFilter
 *  Description   : Creates a search filter based on the search criteria provided as parameter.
 *
 *  Parameters    : search_criteria => String containing the search criteria
 *                  priv => The priv data which is registered for item during item registration
 *                  *object_filter => The filter handle which is passed back to the caller
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Succes
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM  => Invalid Param
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_SEARCH => Search query entered is invalid
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_CdsGetObjectFilter(const UMS_String search_criteria,
                                              void *priv,
                                              UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    EITDB_SEARCH_PARAM search_param;
    CDS_EPG_SEARCH_FILTER *search_filter;
    EITDB_PARAMBAG *search_parambag = NULL;
    BOOLEAN isValid = FALSE;
    ULONG size_req_for_parambags = 0;
    ULONG req_num_of_parambags = 0;
    struct UMS_SCP_Tree *tree = NULL;

    EPGCONT_FUNC_ENTRY();

    if((search_criteria == NULL)||(object_filter == NULL))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        status = EPGContainer_GetFreeSearchFilter(&search_filter);

        if(status == OK)
        {
            /* CQ 1482892 */
            /* Create the parse tree for the search criteria */
            sys_status = UMS_SCP_Parse((const char *)search_criteria, &tree);

            if(sys_status == UMS_SCP_STATUS_OK)
            {
                /*Get the number of parambags required to store the search params by parsing the search tree*/
                req_num_of_parambags = GetNumberofParamBags(tree);
                if(req_num_of_parambags > 0)
                {
                    size_req_for_parambags = sizeof(EITDB_PARAMBAG) * req_num_of_parambags;
                    status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&search_filter->sch_param_bag_tag,
                                                         NO_DISCARD,size_req_for_parambags);

                    if(status == OK)
                    {
                        status = CMIMemoryLockInPartition(f_epgcont_partition_tag,search_filter->sch_param_bag_tag,
                                                          (void **)&search_parambag);

                        if((status == OK)&&(search_parambag != NULL))
                        {
                            memset(search_parambag,0x0,size_req_for_parambags);
                            search_filter->num_of_params = req_num_of_parambags;
                            status = ParseTreeAndCreateParambag(tree,search_parambag,req_num_of_parambags);
                            if(status == OK)
                            {
                                search_param.num_of_params = req_num_of_parambags;
                                search_param.pParam_bag = search_parambag;
                                /*Validate the search parameters*/
                                EITDB_ValidateSearch(f_epgcont_session_handle,&search_param,&isValid);
                                CMIMemoryUnlockInPartition(f_epgcont_partition_tag,search_filter->sch_param_bag_tag);
                                if(isValid == TRUE)
                                {
                                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Parambag created is valid"));
                                    /*Pass the object filter to UMS*/
                                    *object_filter = (UMS_CDS_FILTER_HANDLE)search_filter;
                                    sys_status = UMS_CDS_CB_STATUS_OK;
                                }
                                else
                                {
                                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Parambags are invalid"));
                                    EPGContainer_FreeObjectFilter((UMS_CDS_FILTER_HANDLE)search_filter,priv);
                                    /*Search criteria is invalid*/
                                    sys_status = UMS_CDS_CB_STATUS_INVALID_SEARCH;
                                }
                            }
                            else
                            {
                                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Failed in parsing the search tree"));
                                CMIMemoryUnlockInPartition(f_epgcont_partition_tag,search_filter->sch_param_bag_tag);
                                EPGContainer_FreeObjectFilter((UMS_CDS_FILTER_HANDLE)search_filter,priv);
                            }
                        }
                        else
                        {
                            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Failed to lock memory allocated for parambag creation"));
                            EPGContainer_FreeObjectFilter((UMS_CDS_FILTER_HANDLE)search_filter,priv);
                        }
                    }
                    else
                    {
                        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Failed in allocate memory for parambag creation"));
                        search_filter->sch_param_bag_tag = NULL;
                    }
                }
                else
                {
                    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: No params found in the search criteria"));
                    search_filter->sch_param_bag_tag = NULL;
                }
            }
            else
            {
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Failed to create the parse tree "));
                search_filter->sch_param_bag_tag = NULL;
                /*CQ1909688: Return UMS_CDS_CB_STATUS_INVALID_SEARCH to UMS in case the search criteria
                is not supported so that upnp error code 708 will be correctly returned to CD.*/
                sys_status = UMS_CDS_CB_STATUS_INVALID_SEARCH;
            }
        }
        else
        {
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Failed in acquire a search filter"));
        }
    }

    if(NULL != tree)
    {
        /* Free the parse tree if it was created successfully */
        UMS_SCP_FreeParseTree(tree);
    }

    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_FreeObjectFilter
 *  Description   : Free a search filter previously acquired before through EPGContainer_CdsGetObjectFilter or
 *                  EPGContainer_GetDefaultObjectFilter
 *
 *  Parameters    : object_filter => The handle to the object filter which needs to be freed
 *                  priv => The priv data which is registered for item during item registration
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success,
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM  => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS EPGContainer_FreeObjectFilter(UMS_CDS_FILTER_HANDLE object_filter,void *priv)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_OK;
    ULONG num_of_params = 0;
    EITDB_PARAMBAG *search_parambag = NULL;
    CDS_EPG_SEARCH_FILTER *search_filter = (CDS_EPG_SEARCH_FILTER *)object_filter;

    EPGCONT_FUNC_ENTRY();

    if(search_filter != NULL)
    {
     	/*CQ01288145 - Freeing up memory for the search params.*/
        if(search_filter->num_of_params > 0)
        {
            CMIMemoryLockInPartition(f_epgcont_partition_tag,search_filter->sch_param_bag_tag,(void **)&search_parambag);
            for(num_of_params = 0;num_of_params < search_filter->num_of_params;num_of_params++,search_parambag++)
            {
                if(search_parambag->prop_id != E_EVENT_PROP_SERVICE_NUMBER)
                {
                    if(search_parambag->data.string_data != NULL)
                    {
                        UPNP_MGR_MemoryFree(search_parambag->data.string_data);
                    }
                }
            }
            CMIMemoryUnlockInPartition(f_epgcont_partition_tag,search_filter->sch_param_bag_tag);
        }
        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&search_filter->sch_param_bag_tag);
        search_filter->sch_param_bag_tag = NULL;
        search_filter->num_of_params = 0;
    }
    else
    {
        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPGCONT: Null filter handle"));
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    EPGCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

