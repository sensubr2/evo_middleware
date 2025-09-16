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
*  Project Name      :
*  Task/Module Name  : Content Utility
*  File Name         : content_util.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the declarations of the interfaces exposed
*                      by content utility.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "content_util.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"

typedef STATUS (*EncodeDataToBufferFunc)(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);

typedef struct
{
    CU_CONTENT_TYPE content_type;
    CU_CONTENT_SOURCE content_source;
    const UBYTE *content_identifier_prefix;
    EncodeDataToBufferFunc encode_func;
}CU_CONTENT_ID_MAP;

typedef STATUS (*DecodeDataFromBufferFunc)(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *buffer,void *content_data,ULONG buffer_length);

typedef struct
{
    CU_CONTENT_TYPE content_type;
    CU_CONTENT_SOURCE content_source;
    DecodeDataFromBufferFunc decode_func;
}CU_GET_CONTENT_DATA_MAP;

/*Identifier for integer data, used to differentiate between mulitple integer values in
  the same content identifier*/
typedef enum
{
    CU_INVALID_INT_ID,
    CU_SERIES_ID,
    CU_SIGNUP_ID,
    CU_MAX_INT_ID,
}CU_INT_DATA_ID;

/*Extra data used for adding integer values to content identifier*/
typedef struct
{
    void *extra_data;
    CU_INT_DATA_ID int_data_id;
}CU_EXTRA_DATA_INT;

/*Defines*/
#define CU_PREFIX_SEPERATOR_POS                 3
#define EVENT_REF_PARAMS                        4
#define SERVICE_REF_PARAMS                      3
#define CU_PREFIX_SEPERATOR                     ':'
#define CU_CONTENT_DATA_SEPERATOR               '~'
#define DVB_CONTENT_PREFIX                      "DVB://"
#define USTRING(X)                              (UBYTE *)X
#define NULL_PARAM(X)                           (X == NULL)
#define PVR_CONTENT_PREFIX                      USTRING("PVR://")
#define GROUP_CONTENT_PREFIX                    USTRING("groupid://")
#define SERIES_CONTENT_PREFIX                   USTRING("seriesid://")
#define SIGNUP_CONTENT_PREFIX                   USTRING("signupid://")
#define UPID_CONTENT_PREFIX                     USTRING("UPID://")
#define IF_CONTENT_DATA_SEPERATOR(buf)          (buf[0] == CU_CONTENT_DATA_SEPERATOR)
#define GET_NUM_CONTENT_MAPS(map_array)         (sizeof(map_array)/sizeof(CU_GET_CONTENT_DATA_MAP))
#define INVALID_TYPE(X)                         (!((X > CU_CONTENT_TYPE_INVALID)&&(X < CU_CONTENT_TYPE_MAX)))
#define INVALID_SOURCE(X)                       (!((X > CU_CONTENT_SOURCE_INVALID)&&(X < CU_CONTENT_SOURCE_MAX)))
#define VALIDATE_GET_CONTENT_TYPE(X)            (!((X > CU_GET_REF_TYPE_INVALID)&&(X < CU_GET_REF_TYPE_MAX)))

static STATUS AddServRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddCMDCServiceToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddEventRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddIntegerToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddStringToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddCMDCPVREventToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddMRDVRContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddContentRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddGroupContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS GetUDNFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetEventRefFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetServRefFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetIntDataFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetContentIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetObjectIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetContentInstIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);

/*Structure defines*/
/*This structure holds the map for content identifier prefix based on the source and type*/
static CU_CONTENT_ID_MAP f_content_id_map[] =
{
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_LOCAL,USTRING("LSL"),AddServRefToBuffer},
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_CMDC,USTRING("LSC"),AddCMDCServiceToBuffer},
    {CU_CONTENT_TYPE_LINEAR,CU_CONTENT_SOURCE_LOCAL,USTRING("LEL"),AddEventRefToBuffer},
    {CU_CONTENT_TYPE_LINEAR,CU_CONTENT_SOURCE_CMDC,USTRING("LEC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_LOCAL,USTRING("PEL"),AddIntegerToBuffer},
    {CU_CONTENT_TYPE_LINK,CU_CONTENT_SOURCE_CMDC,USTRING("LLC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_MRDVR,USTRING("PEM"),AddMRDVRContentToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_PPS,USTRING("PEP"),AddIntegerToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_CMDC,USTRING("PEC"),AddCMDCPVREventToBuffer},
    {CU_CONTENT_TYPE_VOD,CU_CONTENT_SOURCE_CMDC,USTRING("VAC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_DLNA,CU_CONTENT_SOURCE_HN,USTRING("DIM"),AddStringToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_CMDC,USTRING("GCC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_LOCAL,USTRING("GCL"),AddGroupContentToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_PPS,USTRING("GCP"),AddIntegerToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_MRDVR,USTRING("GCM"),AddMRDVRContentToBuffer}
};

/*Total number of content id maps*/
static UBYTE f_num_content_id_maps = sizeof(f_content_id_map)/sizeof(CU_CONTENT_ID_MAP);

/*Following are the maps for every type of content reference. It holds the combination of source,
  type and the correspoding decode funtion for fetching the content reference*/

/*Map for CU_GET_REF_TYPE_EVENT_REF*/
static CU_GET_CONTENT_DATA_MAP f_get_event_ref[] =
{
    {CU_CONTENT_TYPE_LINEAR,CU_CONTENT_SOURCE_INVALID,GetEventRefFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_SERVICE_REF*/
static CU_GET_CONTENT_DATA_MAP f_get_serv_ref[] =
{
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_INVALID,GetServRefFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_GROUP_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_group_id[] =
{
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_PPS,GetIntDataFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_PROGRAM_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_prog_id[] =
{
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_LOCAL,GetIntDataFromIdentifier},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_PPS,GetIntDataFromIdentifier}
};

/*Signup ID and series id, both will be there for Group content, so using the same mapping structure*/
/*Map for CU_GET_REF_TYPE_SIGNUP_ID*/
/*Map for CU_GET_REF_TYPE_SERIES_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_series_id[] =
{
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_LOCAL,GetIntDataFromIdentifier},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_MRDVR,GetIntDataFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_PVR_ITEM_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_pvr_item_id[] =
{
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_CMDC,GetIntDataFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_CONTENT_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_content_id[] =
{
    {CU_CONTENT_TYPE_INVALID,CU_CONTENT_SOURCE_CMDC,GetContentIDFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_CONTENT_INST_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_content_inst_id[] =
{
    {CU_CONTENT_TYPE_INVALID,CU_CONTENT_SOURCE_CMDC,GetContentInstIDFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_UPID*/
static CU_GET_CONTENT_DATA_MAP f_get_upid[] =
{
    {CU_CONTENT_TYPE_LINK,CU_CONTENT_SOURCE_CMDC,GetIntDataFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_UDN*/
static CU_GET_CONTENT_DATA_MAP f_get_udn[] =
{
    {CU_CONTENT_TYPE_INVALID,CU_CONTENT_SOURCE_MRDVR,GetUDNFromIdentifier},
    {CU_CONTENT_TYPE_DLNA,CU_CONTENT_SOURCE_HN,GetUDNFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_OBJECT_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_object_id[] =
{
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_MRDVR,GetObjectIDFromIdentifier},
    {CU_CONTENT_TYPE_DLNA,CU_CONTENT_SOURCE_HN,GetObjectIDFromIdentifier}
};

/*******************************************************************************
 *  Function Name : DecidePrefixForIntData
 *  Description   : Decides the prefix for an integer data
 *
 *  Parameters    : [in]extra_data_int => Extra data to decide the prefix for the
 *                                        integer
 *                  [in-out]prefix_str => Prefix to add for integer data
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void DecidePrefixForIntData(void *extra_data_int,UBYTE **prefix_str)
{
    CU_CONTENT_ID_MAP *content_id_map = (CU_CONTENT_ID_MAP *)((CU_EXTRA_DATA_INT *)extra_data_int)->extra_data;
    CU_INT_DATA_ID int_data_id = CU_INVALID_INT_ID;

    /*Decide the prefix for the integer data here*/
    if(content_id_map->content_type == CU_CONTENT_TYPE_PVR)
    {
        *prefix_str = PVR_CONTENT_PREFIX;
    }
    else if(content_id_map->content_type == CU_CONTENT_TYPE_GROUP)
    {
        if((content_id_map->content_source == CU_CONTENT_SOURCE_LOCAL)||
           (content_id_map->content_source == CU_CONTENT_SOURCE_MRDVR))
        {
            int_data_id = ((CU_EXTRA_DATA_INT *)extra_data_int)->int_data_id;
            if(int_data_id == CU_SERIES_ID)
            {
                *prefix_str = SERIES_CONTENT_PREFIX;
            }
            else if(int_data_id == CU_SIGNUP_ID)
            {
                *prefix_str = SIGNUP_CONTENT_PREFIX;
            }
        }
        else if(content_id_map->content_source == CU_CONTENT_SOURCE_PPS)
        {
            *prefix_str = GROUP_CONTENT_PREFIX;
        }
    }
    else if(content_id_map->content_type == CU_CONTENT_TYPE_LINK)
    {
        if(content_id_map->content_source == CU_CONTENT_SOURCE_CMDC)
        {
            *prefix_str = UPID_CONTENT_PREFIX;
        }
    }
}


/*******************************************************************************
 *  Function Name : AddPrefixForIntDataToBuffer
 *  Description   : Adds the prefix for an integer data to the content identifier
 *
 *  Parameters    : [in]extra_data => Additional Data to decide the integer prefix
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Integer prefix added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddPrefixForIntDataToBuffer(void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len)
{
    STATUS status = OK;
    ULONG buffer_len_req = 0;
    UBYTE *prefix_str = NULL;

    DecidePrefixForIntData(extra_data,&prefix_str);

    if(prefix_str != NULL)
    {
        buffer_len_req = snprintf((char *)*buffer,*rem_buffer_len,"%s",prefix_str);

        if(buffer_len_req < *rem_buffer_len)
        {
            (*rem_buffer_len) -= buffer_len_req;
            (*buffer) += buffer_len_req;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddPrefixForIntDataToBuffer",
                                                               "Prefix added: %s",prefix_str));
        }
        else
        {
            status = ERROR;
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : AddIntegerToBuffer
 *  Description   : Add an integer data to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Integer added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddIntegerToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;
    ULONG buffer_len_req = 0;

    if(extra_data != NULL)
    {
        status = AddPrefixForIntDataToBuffer(extra_data,buffer,rem_buf_len);
    }

    if((status == OK)||(extra_data == NULL))
    {
        buffer_len_req = snprintf((char *)*buffer,*rem_buf_len,"%lu",*(ULONG *)content_data);

        if(buffer_len_req < *rem_buf_len)
        {
            (*rem_buf_len) -= buffer_len_req;
            (*buffer) += buffer_len_req;
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddIntegerToBuffer",
                                                               "Integer Data Added"));
        }
        else
        {
            status = ERROR;
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : AddStringToBuffer
 *  Description   : Add a string data to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => String added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddStringToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;
    ULONG buffer_len_req = 0;

    buffer_len_req = snprintf((char *)*buffer,*rem_buf_len,"%s",(UBYTE *)content_data);

    if(buffer_len_req < *rem_buf_len)
    {
        (*rem_buf_len) -= buffer_len_req;
        (*buffer) += buffer_len_req;
        status = OK;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddStringToBuffer",
                                                           "String Data Added"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : AddEventRefToBuffer
 *  Description   : Add an event reference to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Event reference added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddEventRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;
    DVB_EVENT_REF *event_ref = NULL;
    ULONG buffer_len_req = 0;

    /*Typecast content_data to Event Ref*/
    event_ref = (DVB_EVENT_REF *)content_data;
    buffer_len_req = snprintf((char *)*buffer,*rem_buf_len,"%s%hu.%hu.%hu.%hu",
                                                           DVB_CONTENT_PREFIX,
                                                           event_ref->original_network_id,
                                                           event_ref->transport_stream_id,
                                                           event_ref->service_id,
                                                           event_ref->event_id);
    if(buffer_len_req < *rem_buf_len)
    {
        (*rem_buf_len) -= buffer_len_req;
        (*buffer) += buffer_len_req;
        status = OK;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddEventRefToBuffer",
                                                           "Event ref Added"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : AddServRefToBuffer
 *  Description   : Add a service reference to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Service reference added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddServRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;
    SERVICE_REF *serv_ref = NULL;
    ULONG buffer_len_req = 0;

    /*Typecast content_data to Event Ref*/
    serv_ref = (SERVICE_REF *)content_data;
    buffer_len_req = snprintf((char *)*buffer,*rem_buf_len,"%s%hu.%hu.%hu",
                                                           DVB_CONTENT_PREFIX,
                                                           serv_ref->original_network_id,
                                                           serv_ref->transport_stream_id,
                                                           serv_ref->service_id);
    if(buffer_len_req < *rem_buf_len)
    {
        (*rem_buf_len) -= buffer_len_req;
        (*buffer) += buffer_len_req;
        status = OK;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddServRefToBuffer",
                                                           "Service ref Added"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : AddSeperatorToBuffer
 *  Description   : Adds the content data seperator to the content identifier
 *
 *  Parameters    : [in-out]buffer => Buffer in which the seperator is put. This will be moved
 *                             to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len =>Remaining buffer length which can be filled. This is
 *                                        added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Seperator added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddSeperatorToBuffer(UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;

    if(*rem_buf_len > 1)
    {
        sprintf((char *)*buffer,"%c",CU_CONTENT_DATA_SEPERATOR);
        (*rem_buf_len)--;
        (*buffer)++;
        status = OK;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddSeperatorToBuffer",
                                                           "Seperator Added"));
    }
    return status;
}

/*******************************************************************************
 *  Function Name : AddCMDCServiceToBuffer
 *  Description   : Adds the content data for CMDC Service to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Content data added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddCMDCServiceToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = OK;
    CU_CMDC_SERVICE_REF *cmdc_serv_ref = (CU_CMDC_SERVICE_REF *)content_data;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddCMDCServiceToBuffer","Entry"));

    if(cmdc_serv_ref->service_identifier_string != NULL)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddCMDCServiceToBuffer",
                                                           "Adding service identifier to buffer"));
        status = AddStringToBuffer(cmdc_serv_ref->service_identifier_string,extra_data,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddCMDCServiceToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(cmdc_serv_ref->service_ref != NULL))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddCMDCServiceToBuffer",
                                                           "Adding service reference to buffer"));
        status = AddServRefToBuffer(cmdc_serv_ref->service_ref,extra_data,buffer,rem_buf_len);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddCMDCServiceToBuffer",
                                                       "Exit status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : AddGroupContentToBuffer
 *  Description   : Adds the group content data for Local Group conetent to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out] buffer => Buffer in which the content data to be put. This will be moved
 *                                     to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Content data added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddGroupContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = OK;
    CU_GROUP_CONTENT_REF *cmdc_group_content_ref = (CU_GROUP_CONTENT_REF *)content_data;
    CU_EXTRA_DATA_INT extra_data_int;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddGroupContentToBuffer","Entry"));

    extra_data_int.extra_data = extra_data;
    extra_data_int.int_data_id = CU_INVALID_INT_ID;

    if(cmdc_group_content_ref->series_id)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding series ID to buffer"));
        extra_data_int.int_data_id  = CU_SERIES_ID;
        status = AddIntegerToBuffer(cmdc_group_content_ref->series_id,&extra_data_int,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(cmdc_group_content_ref->signup_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding signup ID to buffer"));
        extra_data_int.int_data_id = CU_SIGNUP_ID;
        status = AddIntegerToBuffer(cmdc_group_content_ref->signup_id,&extra_data_int,buffer,rem_buf_len);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                       "Exit status: %X",status));

    return status;
}

/*******************************************************************************
 *  Function Name : AddCMDCPVREventToBuffer
 *  Description   : Adds the content data for CMDC PVR event to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out] buffer => Buffer in which the content data to be put. This will be moved
 *                                     to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Content data added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddCMDCPVREventToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = OK;
    CU_PVR_CONTENT_REF *cmdc_pvr_event_ref = (CU_PVR_CONTENT_REF *)content_data;
    CU_EXTRA_DATA_INT extra_data_int;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddCMDCPVREventToBuffer","Entry"));

    extra_data_int.extra_data = extra_data;
    extra_data_int.int_data_id = CU_INVALID_INT_ID;

    if(cmdc_pvr_event_ref->program_id != NULL)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddCMDCPVREventToBuffer",
                                                           "Adding program ID to buffer"));
        status = AddStringToBuffer(cmdc_pvr_event_ref->program_id,extra_data,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddCMDCPVREventToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(cmdc_pvr_event_ref->pvr_item_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddCMDCPVREventToBuffer",
                                                           "Adding PVR item ID to buffer"));
        status = AddIntegerToBuffer((void *)cmdc_pvr_event_ref->pvr_item_id,&extra_data_int,buffer,rem_buf_len);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddCMDCPVREventToBuffer",
                                                       "Exit status: %X",status));

    return status;
}

/*******************************************************************************
 *  Function Name : DecideOtherIdentifierEncoder
 *  Description   : Decided the encode function for other identifier
 *
 *  Parameters    : [in]extra_data => This holds the extra data to decide the encode function for
 *                                    other identifier.
 *                  [out]encode_func => Encode funtion to be used to add the other identifier to
 *                                      content identifier
 *  Changes       :
 *  Returns       : OK => Proper encode function is returned else ERROR is returned
 ******************************************************************************/
static STATUS DecideOtherIdentifierEncoder(void *extra_data,EncodeDataToBufferFunc *encode_func)
{
    STATUS status = ERROR;
    CU_CONTENT_ID_MAP *content_id_map = (CU_CONTENT_ID_MAP *)extra_data;

    if(content_id_map->content_source == CU_CONTENT_SOURCE_CMDC)
    {
        if(content_id_map->content_type == CU_CONTENT_TYPE_LINEAR)
        {
            *encode_func = AddEventRefToBuffer;
            status = OK;
        }
        else if(content_id_map->content_type == CU_CONTENT_TYPE_LINK)
        {
            *encode_func = AddIntegerToBuffer;
            status = OK;
        }
    }
    else if(content_id_map->content_source == CU_CONTENT_SOURCE_MRDVR)
    {
        if(content_id_map->content_type == CU_CONTENT_TYPE_PVR)
        {
            *encode_func = AddStringToBuffer;
            status = OK;
        }
        else if(content_id_map->content_type == CU_CONTENT_TYPE_GROUP)
        {
            *encode_func = AddIntegerToBuffer;
            status = OK;
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : AddContentRefToBuffer
 *  Description   : Adds the content id,content instance id and other identifier to the
 *                  content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out] buffer => Buffer in which the content data to be put. This will be moved
 *                                     to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Content data added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddContentRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = OK;
    CU_CONTENT_REFERENCE *cmdc_content_ref = (CU_CONTENT_REFERENCE *)content_data;
    EncodeDataToBufferFunc add_other_id_func = NULL;
    CU_EXTRA_DATA_INT extra_data_int;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddContentRefToBuffer","Entry"));

    extra_data_int.extra_data = extra_data;
    extra_data_int.int_data_id = CU_INVALID_INT_ID;

    if(cmdc_content_ref->content_id != NULL)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddContentRefToBuffer",
                                                           "Adding content ID to buffer"));
        status = AddStringToBuffer(cmdc_content_ref->content_id,extra_data,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddContentRefToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(cmdc_content_ref->content_instance_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddContentRefToBuffer",
                                                           "Adding content instance ID to buffer"));
        status = AddStringToBuffer(cmdc_content_ref->content_instance_id,extra_data,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddContentRefToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(cmdc_content_ref->other_identifier))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddContentRefToBuffer",
                                                           "Adding other identifier to buffer"));
        status = DecideOtherIdentifierEncoder(extra_data,&add_other_id_func);
        if(status == OK)
        {
            if(add_other_id_func == AddIntegerToBuffer)
            {
                extra_data = &extra_data_int;
            }
            status = add_other_id_func(cmdc_content_ref->other_identifier,extra_data,buffer,rem_buf_len);
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddContentRefToBuffer",
                                                       "Exit status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : AddMRDVRContentToBuffer
 *  Description   : Adds the UDN and group_content_id to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out] buffer => Buffer in which the content data to be put. This will be moved
 *                                     to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Content data added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddMRDVRContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = OK;
    CU_MRDVR_CONTENT_REF *mrdvr_content_ref = (CU_MRDVR_CONTENT_REF *)content_data;
    EncodeDataToBufferFunc add_group_content_id_func = NULL;
    CU_EXTRA_DATA_INT extra_data_int;
    CU_CONTENT_ID_MAP *content_id_map = (CU_CONTENT_ID_MAP *)extra_data;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddMRDVRContentToBuffer","Entry"));

    extra_data_int.extra_data = extra_data;
    extra_data_int.int_data_id = CU_INVALID_INT_ID;

    if(mrdvr_content_ref->udn)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddMRDVRContentToBuffer",
                                                           "Adding UDN to buffer"));
        status = AddStringToBuffer(mrdvr_content_ref->udn,extra_data,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddMRDVRContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(mrdvr_content_ref->group_content_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddMRDVRContentToBuffer",
                                                           "Adding object ID to buffer"));
        status = DecideOtherIdentifierEncoder(extra_data,&add_group_content_id_func);
        if(status == OK)
        {
            /*For Group MRDVR content group content if contains series ID*/
            if((content_id_map->content_type == CU_CONTENT_TYPE_GROUP)&&(add_group_content_id_func == AddIntegerToBuffer))
            {
                extra_data_int.int_data_id = CU_SERIES_ID;
                extra_data = &extra_data_int;
            }
            status = add_group_content_id_func(mrdvr_content_ref->group_content_id,extra_data,buffer,rem_buf_len);
        }
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddMRDVRContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK) && (mrdvr_content_ref->signup_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddMRDVRContentToBuffer",
                                                           "Adding signup id to buffer"));
        extra_data_int.int_data_id = CU_SIGNUP_ID;
        status = AddIntegerToBuffer(mrdvr_content_ref->signup_id,&extra_data_int,buffer,rem_buf_len);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddMRDVRContentToBuffer",
                                                       "Exit status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : FindContentIdMapBySourceType
 *  Description   : Finds the content id map by the content source and type
 *
 *  Parameters    : [in]source => Content source
 *                  [in]type => Content type
 *  Changes       :
 *  Returns       : NULL => Content id map is not found else proper map is returned
 ******************************************************************************/
static CU_CONTENT_ID_MAP *FindContentIdMapBySourceType(CU_CONTENT_SOURCE source,CU_CONTENT_TYPE type)
{
    CU_CONTENT_ID_MAP *map = NULL;
    UBYTE map_index = 0;
    CU_CONTENT_ID_MAP *cont_id_map = f_content_id_map;

    for(;map_index < f_num_content_id_maps; map_index++)
    {
       if((cont_id_map[map_index].content_source == source)&&
          (cont_id_map[map_index].content_type == type))
       {
            map = &cont_id_map[map_index];
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"FindContentIdMapBySourceType",
                                                               "Content id map found"));
            break;
       }
    }
    return map;
}


/*******************************************************************************
 *  Function Name : FindContentIdMapByPrefix
 *  Description   : Finds the content id map by the content identifier prefix
 *
 *  Parameters    : [in] content_id => Content identifier
 *  Changes       :
 *  Returns       : NULL => Content id map is not found else proper map is returned
 ******************************************************************************/
static CU_CONTENT_ID_MAP *FindContentIdMapByPrefix(UBYTE *content_id)
{
    CU_CONTENT_ID_MAP *map = NULL;
    UBYTE map_index = 0;
    CU_CONTENT_ID_MAP *cont_id_map = f_content_id_map;

    for(;map_index < f_num_content_id_maps; map_index++)
    {
       if((strstr((char *)content_id,(char *)(cont_id_map[map_index].content_identifier_prefix)) == (char *)content_id) &&
          (content_id[CU_PREFIX_SEPERATOR_POS] == CU_PREFIX_SEPERATOR))
       {
            map = &cont_id_map[map_index];
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"FindContentIdMapByPrefix",
                                                               "Content ID Map Found"));
            break;
       }
    }
    return map;
}

/*******************************************************************************
 *  Function Name : DecodeEventRefFromBuffer
 *  Description   : Decodes event reference from content identifier
 *
 *  Parameters    : [in] buffer => Content identifier
 *                  [out]event_ref => Event reference is passed in this
 *  Changes       :
 *  Returns       : OK => Event reference fetched successfully
 *                  ERROR => Failure
 ******************************************************************************/
static STATUS DecodeEventRefFromBuffer(UBYTE *buffer,DVB_EVENT_REF *event_ref)
{
    STATUS status = ERROR;
    UBYTE event_ref_params_read = 0;

    event_ref_params_read = sscanf((char *)buffer,DVB_CONTENT_PREFIX"%hu.%hu.%hu.%hu",
                                                            &event_ref->original_network_id,
                                                            &event_ref->transport_stream_id,
                                                            &event_ref->service_id,
                                                            &event_ref->event_id);
    if(event_ref_params_read == EVENT_REF_PARAMS)
    {
        status = OK;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeEventRefFromBuffer",
                                                           "Event Ref fetched: <%hu.%hu.%hu.%hu>",
                                                           event_ref->original_network_id,
                                                           event_ref->transport_stream_id,
                                                           event_ref->service_id,
                                                           event_ref->event_id));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : DecodeServiceRefFromBuffer
 *  Description   : Decodes service reference from content identifier
 *
 *  Parameters    : [in] buffer => Content identifier
 *                  [out]serv_ref => Service reference is passed in this
 *  Changes       :
 *  Returns       : OK => Service reference fetched successfully
 *                  ERROR => Failure
 ******************************************************************************/
static STATUS DecodeServiceRefFromBuffer(UBYTE *buffer,SERVICE_REF *serv_ref)
{
    STATUS status = ERROR;
    UBYTE serv_ref_params_read = 0;

    serv_ref_params_read = sscanf((char *)buffer,DVB_CONTENT_PREFIX"%hu.%hu.%hu",
                                                            &serv_ref->original_network_id,
                                                            &serv_ref->transport_stream_id,
                                                            &serv_ref->service_id);
    if(serv_ref_params_read == SERVICE_REF_PARAMS)
    {
        status = OK;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeServiceRefFromBuffer",
                                                           "Service Ref fetched: <%hu.%hu.%hu>",
                                                           serv_ref->original_network_id,
                                                           serv_ref->transport_stream_id,
                                                           serv_ref->service_id));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : DecodeIntDataFromBuffer
 *  Description   : Decodes any content reference of type integer from content identifier
 *
 *  Parameters    : [in] buffer => Content identifier
 *                  [in] data_prefix => Prefix for desired content reference
 *                  [out]data => Content reference
 *  Changes       :
 *  Returns       : OK => If content reference is fetched successfully
 *                  ERROR => Failure
 ******************************************************************************/
static STATUS DecodeIntDataFromBuffer(UBYTE *buffer,UBYTE *data_prefix,ULONG *data)
{
    STATUS status = ERROR;
    UBYTE num_data_read = 0;
    if(strstr((char *)buffer,(char *)data_prefix) == (char *)buffer)
    {
        buffer += strlen((char *)data_prefix);
        num_data_read = sscanf((char *)buffer,"%lu",data);
        if(num_data_read > 0)
        {
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeIntDataFromBuffer",
                                                               "Data read: %lu",*data));
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : SkipContentIdentifierPrefix
 *  Description   : Skips to a position after the content identifier prefix
 *
 *  Parameters    : [in] buffer => Content identifier
 *  Changes       :
 *  Returns       : NULL => If prefix is not found in content identifier else
 *                          pointer after the prefix is returned
 ******************************************************************************/
static UBYTE *SkipContentIdentifierPrefix(UBYTE *buffer)
{
    UBYTE *skipped_prefix_buffer = NULL;
    /*Search for the prefix seperator*/
    skipped_prefix_buffer = (UBYTE *)strchr((char *)buffer,CU_PREFIX_SEPERATOR);
    if(skipped_prefix_buffer != NULL)
    {
        /*Skip the prefix seperator*/
        skipped_prefix_buffer++;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SkipContentIdentifierPrefix",
                                                           "Content identifier prefix skipped"));
    }
    return skipped_prefix_buffer;
}

/*******************************************************************************
 *  Function Name : SkipContentSeperator
 *  Description   : Skips to a position after the content seperator(~) in the content identifier
 *
 *  Parameters    : [in] buffer => Content identifier
 *  Changes       :
 *  Returns       : NULL => If content seperator is not found in content identifier else
 *                          pointer after the content seperator is returned
 ******************************************************************************/
static UBYTE *SkipContentSeperator(UBYTE *buffer)
{
    UBYTE *skipped_seperator_buffer = NULL;
    /*Search for the content data seperator*/
    if(buffer != NULL)
    {
        skipped_seperator_buffer = (UBYTE *)strchr((char *)buffer,CU_CONTENT_DATA_SEPERATOR);
        if(skipped_seperator_buffer != NULL)
        {
            /*Skip the content data seperator*/
            skipped_seperator_buffer++;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SkipContentSeperator",
                                                               "Content seperator skipped"));
        }
    }
    return skipped_seperator_buffer;
}


/*******************************************************************************
 *  Function Name : SkipToOtherIdentifier
 *  Description   : Skips to other identifier. Other identifier is the identifier present after the
 *                  second content seperator
 *
 *  Parameters    : [in]buffer => Content identifier
 *  Changes       :
 *  Returns       : NULL => If other identifier is not found in content identifier else
 *                          pointer to the other identifier is returned
 ******************************************************************************/
static UBYTE *SkipToOtherIdentifier(UBYTE *buffer)
{
    UBYTE *other_identifier = NULL;

    if(buffer != NULL)
    {
        /*Skip the first seperator*/
        other_identifier = SkipContentSeperator(buffer);
        /*Skip the second seperator*/
        other_identifier = SkipContentSeperator(other_identifier);
    }
    return other_identifier;
}

/*******************************************************************************
 *  Function Name : GetObjectIDFromIdentifier
 *  Description   : Fetch object ID of group from the content identifier
 *
 *  Parameters    : [in] map => Map containing the details about the content identifier
 *                  [in] ref_type => Type of reference to fetch
 *                  [in] identifier => Content identifier
 *                  [out]content_data => Data structure to hold the content reference data
 *                  [in]content_data_len => The length of the content_data. This is used only in
 *                                           case where content reference data is a string
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ERROR => Failed to get the content reference
 ******************************************************************************/
static STATUS GetObjectIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    ULONG buffer_len_req = 0;
    int string_len_to_print = 0;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetObjectIDFromIdentifier",
                                                        "Content identifier: %s",identifier));

    identifier = SkipContentIdentifierPrefix(identifier);

    /*For the above content type and source conbination, object id is fetched from the location
          after a content seperator*/
    identifier = SkipContentSeperator(identifier);

    /*Object ID is till the next seperator*/
    string_len_to_print = SkipContentSeperator(identifier) - identifier - 1;

    if((identifier != NULL)&&(string_len_to_print > 0))
    {
        buffer_len_req = snprintf((char *)content_data,content_data_len,"%.*s",string_len_to_print,(char *)identifier);
        if(buffer_len_req < content_data_len)
        {
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetObjectIDFromIdentifier",
                                                               "String data fetched: %s",content_data));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetObjectIDFromIdentifier",
                                                       "Exit Status: %X",status));

    return status;
}

/*******************************************************************************
 *  Function Name : GetUDNFromIdentifier
 *  Description   : Fetch UDN from the content identifier
 *
 *  Parameters    : [in] map => Map containing the details about the content identifier
 *                  [in] ref_type => Type of reference to fetch
 *                  [in] identifier => Content identifier
 *                  [out]content_data => Data structure to hold the content reference data
 *                  [in]content_data_len => The length of the content_data. This is used only in
 *                                           case where content reference data is a string
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ERROR => Failed to get the content reference
 ******************************************************************************/
static STATUS GetUDNFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    ULONG buffer_len_req = 0;
    int string_len_to_print = 0;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetUDNFromIdentifier",
                                                        "Content identifier: %s",identifier));

    identifier = SkipContentIdentifierPrefix(identifier);

    /*For MRDVR, first string in content identifier is UDN*/
    string_len_to_print = SkipContentSeperator(identifier) - identifier - 1;

    if((identifier != NULL)&&(string_len_to_print > 0))
    {
        buffer_len_req = snprintf((char *)content_data,content_data_len,"%.*s",string_len_to_print,(char *)identifier);
        if(buffer_len_req < content_data_len)
        {
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetUDNFromIdentifier",
                                                               "String data fetched: %s",content_data));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetUDNFromIdentifier",
                                                       "Exit Status: %X",status));

    return status;
}

/*******************************************************************************
 *  Function Name : GetIntDataFromIdentifier
 *  Description   : Fetch a content reference of type integer from the content identifier
 *
 *  Parameters    : [in] map => Map containing the details about the content identifier
 *                  [in] ref_type => Type of reference to fetch
 *                  [in] identifier => Content identifier
 *                  [out]content_data => Data structure to hold the content reference data
 *                  [in]content_data_len => The length of the content_data. This is used only in
 *                                           case where content reference data is a string
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ERROR => Failed to get the content reference
 ******************************************************************************/
static STATUS GetIntDataFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *int_data_prefix = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetIntDataFromIdentifier",
                                                        "Content identifier: %s",identifier));

    identifier = SkipContentIdentifierPrefix(identifier);

    switch(map->content_type)
    {
        case CU_CONTENT_TYPE_PVR:
            if(map->content_source == CU_CONTENT_SOURCE_CMDC)
            {
                identifier = SkipContentSeperator(identifier);
            }
            int_data_prefix = PVR_CONTENT_PREFIX;
            break;
        case CU_CONTENT_TYPE_GROUP:
            switch(map->content_source)
            {
                case CU_CONTENT_SOURCE_PPS:
                    int_data_prefix = GROUP_CONTENT_PREFIX;
                    break;
                case CU_CONTENT_SOURCE_MRDVR:
                    identifier = SkipContentSeperator(identifier);
                    /*lint -fallthrough */
                case CU_CONTENT_SOURCE_LOCAL:
                    if(ref_type == CU_GET_REF_TYPE_SERIES_ID)
                    {
                        int_data_prefix = SERIES_CONTENT_PREFIX;
                    }
                    else if(ref_type == CU_GET_REF_TYPE_SIGNUP_ID)
                    {
                        /*Signup id present, should be present at the position of other identifier*/
                        identifier = SkipContentSeperator(identifier);
                        int_data_prefix = SIGNUP_CONTENT_PREFIX;
                    }
                    break;
                default:
                    break;
            }
            break;
        case CU_CONTENT_TYPE_LINK:
            if(map->content_source == CU_CONTENT_SOURCE_CMDC)
            {
                /*UPID if present, should be present at the position of other identifier*/
                identifier = SkipToOtherIdentifier(identifier);
                int_data_prefix = UPID_CONTENT_PREFIX;
            }
            break;
        default:
            break;
    }

    if((identifier != NULL)&&(int_data_prefix != NULL))
    {
        status = DecodeIntDataFromBuffer(identifier,int_data_prefix,(ULONG *)content_data);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetIntDataFromIdentifier","Exit Status: %X",status));

    return status;
}


/*******************************************************************************
 *  Function Name : GetServRefFromIdentifier
 *  Description   : Fetch the service reference from the content identifier
 *
 *  Parameters    : [in] map => Map containing the details about the content identifier
 *                  [in] ref_type => Type of reference to fetch
 *                  [in] identifier => Content identifier
 *                  [out]content_data => Data structure to hold the content reference data
 *                  [in]content_data_len => The length of the content_data. This is used only in
 *                                           case where content reference data is a string
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ERROR => Failed to get the content reference
 ******************************************************************************/
static STATUS GetServRefFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *serv_ref_buffer = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetServRefFromIdentifier",
                                                        "Content identifier: %s",identifier));

    serv_ref_buffer = SkipContentIdentifierPrefix(identifier);

    if(map->content_source == CU_CONTENT_SOURCE_CMDC)
    {
        /*If the source is CMDC, the serv ref can be found at the last position, after the first
          seperator*/
        /*Skip the first seperator*/
        serv_ref_buffer = SkipContentSeperator(serv_ref_buffer);
    }

    if(serv_ref_buffer != NULL)
    {
        status = DecodeServiceRefFromBuffer(serv_ref_buffer,(SERVICE_REF *)content_data);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetServRefFromIdentifier",
                                                       "Exit Status: %X",status));
    return status;
}


/*******************************************************************************
 *  Function Name : GetEventRefFromIdentifier
 *  Description   : Fetch the event reference from the content identifier
 *
 *  Parameters    : [in] map => Map containing the details about the content identifier
 *                  [in] ref_type => Type of reference to fetch
 *                  [in] identifier => Content identifier
 *                  [out]content_data => Data structure to hold the content reference data
 *                  [in]content_data_len => The length of the content_data. This is used only in
 *                                           case where content reference data is a string
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ERROR => Failed to get the content reference
 ******************************************************************************/
static STATUS GetEventRefFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *event_ref_buffer = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetEventRefFromIdentifier",
                                                        "Content identifier: %s",identifier));

    event_ref_buffer = SkipContentIdentifierPrefix(identifier);

    if(map->content_source == CU_CONTENT_SOURCE_CMDC)
    {
        /*If the source is CMDC, the event ref can be found at the last position, after the second
          seperator*/
        /*Skip the other identifier*/
        event_ref_buffer = SkipToOtherIdentifier(event_ref_buffer);
    }

    if(event_ref_buffer != NULL)
    {
        status = DecodeEventRefFromBuffer(event_ref_buffer,(DVB_EVENT_REF *)content_data);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetEventRefFromIdentifier",
                                                       "Exit Status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : GetContentIDFromIdentifier
 *  Description   : Fetch the content id from the content identifier
 *
 *  Parameters    : [in] map => Map containing the details about the content identifier
 *                  [in] ref_type => Type of reference to fetch
 *                  [in] identifier => Content identifier
 *                  [out]content_data => Data structure to hold the content reference data
 *                  [in] content_data_len => The length of the content_data. This is used only in
 *                                           case where content reference data is a string
 *  Changes       :
 *  Returns       : OK => Content ID fetched successfully
 *                  ERROR => Failed to get the content id
 ******************************************************************************/
static STATUS GetContentIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *content_id = NULL;
    UBYTE content_id_len_req = 0;
    UBYTE *first_seperator;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetContentIDFromIdentifier",
                          "Content identifier: %s, Buffer Length provided: %d",identifier,content_data_len));

    content_id = SkipContentIdentifierPrefix(identifier);

    /*Check if a seperator is present after prefix. This will indicate that content id not present
      and return error*/
    if(!IF_CONTENT_DATA_SEPERATOR(content_id))
    {
        first_seperator = SkipContentSeperator(content_id);
        /*If a seperator is present, then string from the prefix till the seperator is content id*/
        if(first_seperator != NULL)
        {
            /*Point before the seperator*/
            first_seperator--;
            /*Content id length is after the prefix till before the first seperator*/
            content_id_len_req = first_seperator - content_id;
        }
        else
        {
            /*If a seperator is not present, then the remaining string from the prefix is content id*/
            content_id_len_req = strlen((char *)content_id);
        }

        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetContentIDFromIdentifier",
                                              "Buffer len required: %d",content_id_len_req));

        if((content_data_len > content_id_len_req)&&(content_id_len_req > 0))
        {
            strncpy((char *)content_data,(char *)content_id,content_id_len_req);
            *((char *)content_data + content_id_len_req) = 0;
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetContentIDFromIdentifier",
                              "Content id: %s",content_data));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetContentIDFromIdentifier",
                                                       "Exit Status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : GetContentInstIDFromIdentifier
 *  Description   : Fetch the content instance id from the content identifier
 *
 *  Parameters    : [in] map => Map containing the details about the content identifier
 *                  [in] ref_type => Type of reference to fetch
 *                  [in] identifier => Content identifier
 *                  [out]content_data => Data structure to hold the content reference data
 *                  [out]content_data_len => The length of the content_data. This is used only in
 *                                           case where content reference data is a string
 *  Changes       :
 *  Returns       : OK => Content instance ID fetched successfully
 *                  ERROR => Failed to get the content instance id
 ******************************************************************************/
static STATUS GetContentInstIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,
                                             void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *content_inst_id = NULL;
    UBYTE content_inst_id_len_req = 0;
    UBYTE *second_seperator;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetContentInstIDFromIdentifier",
                      "Content identifier: %s, Buffer Length provided: %d",identifier,content_data_len));

    content_inst_id = SkipContentIdentifierPrefix(identifier);
    content_inst_id = SkipContentSeperator(content_inst_id);
    /*Check if a seperator is present immediately after the first seperator. This will indicate that
      content instance id is not present and return error*/
    if((content_inst_id != NULL)&&(!IF_CONTENT_DATA_SEPERATOR(content_inst_id)))
    {
        second_seperator = SkipContentSeperator(content_inst_id);
        if(second_seperator != NULL)
        {
            /*Point before the seperator*/
            second_seperator--;
            /*Content instance id length is after the first seperator till before the second seperator*/
            content_inst_id_len_req = second_seperator - content_inst_id;
        }

        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetContentInstIDFromIdentifier",
                          "Buffer len required: %d",content_inst_id_len_req));

        if((content_data_len > content_inst_id_len_req)&&(content_inst_id_len_req > 0))
        {
            strncpy((char *)content_data,(char *)content_inst_id,content_inst_id_len_req);
            *((char *)content_data + content_inst_id_len_req) = 0;
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetContentInstIDFromIdentifier",
                          "Content instance id: %s",content_data));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetContentInstIDFromIdentifier",
                                                       "Exit Status: %X",status));

    return status;
}

/*******************************************************************************
 *  Function Name : DecideDecodeFunc
 *  Description   : Decides the function to decode content reference from the content identifier
 *
 *  Parameters    : [in] map => Map to decide the decode function
 *                  [in] content_data_map => Content data map used to decide the decode function
 *                  [in] num_of_maps => Number of maps present for the content reference type
 *                  [out]decode_func => The function used to decode the content reference from
 *                                      the content identifier
 *  Changes       :
 *  Returns       : OK => Decode function mapped successfully
 *                  ERROR => Failed to map the decode function
 ******************************************************************************/
static STATUS DecideDecodeFunc(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_DATA_MAP *content_data_map,
                               UBYTE num_of_maps,DecodeDataFromBufferFunc *decode_func)
{
    STATUS status = ERROR;
    UBYTE map_index = 0;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"DecideDecodeFunc",
                      "Content data source: %d and type %d",content_data_map->content_source,
                                                            content_data_map->content_type));

    for(;map_index < num_of_maps;map_index++,content_data_map++)
    {
        if((content_data_map->content_type == CU_CONTENT_TYPE_INVALID)||
           (content_data_map->content_type == map->content_type))
        {
            if((content_data_map->content_source == CU_CONTENT_SOURCE_INVALID)||
               (content_data_map->content_source == map->content_source))
            {
                *decode_func = content_data_map->decode_func;
                status = OK;
                break;
            }
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DecideDecodeFunc","Exit Status: %X",status));

    return status;
}


/*******************************************************************************
 *  Function Name : MapGetDataTypeToDecodeFunc
 *  Description   : Maps the enum for fetching content reference to the proper decoding function
 *
 *  Parameters    : [in] map => Map to decide the decode function
 *                  [in] content_data_type => Type of reference to fetch
 *                  [out]decode_func => The function used to decode the content reference from
 *                                      the content identifier
 *  Changes       :
 *  Returns       : OK => Decode function mapped successfully
 *                  ERROR => Failed to map the decode function
 ******************************************************************************/
static STATUS MapGetDataTypeToDecodeFunc(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE content_data_type,
                                         DecodeDataFromBufferFunc *decode_func)
{
    STATUS status = ERROR;
    UBYTE num_of_maps = 0;
    CU_GET_CONTENT_DATA_MAP *content_data_map = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"MapGetDataTypeToDecodeFunc","Entry"));

    switch(content_data_type)
    {
        case CU_GET_REF_TYPE_EVENT_REF:
        {
            content_data_map = f_get_event_ref;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_event_ref);
            break;
        }
        case CU_GET_REF_TYPE_SERVICE_REF:
        {
            content_data_map = f_get_serv_ref;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_serv_ref);
            break;
        }
        case CU_GET_REF_TYPE_GROUP_ID:
        {
            content_data_map = f_get_group_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_group_id);
            break;
        }
        case CU_GET_REF_TYPE_PROGRAM_ID:
        {
            content_data_map = f_get_prog_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_prog_id);
            break;
        }
        /*Signup id uses the same map as Series id as both are valid fields for group content*/
        case CU_GET_REF_TYPE_SIGNUP_ID:
        case CU_GET_REF_TYPE_SERIES_ID:
        {
            content_data_map = f_get_series_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_series_id);
            break;
        }
        case CU_GET_REF_TYPE_PVR_ITEM_ID:
        {
            content_data_map = f_get_pvr_item_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_pvr_item_id);
            break;
        }
        case CU_GET_REF_TYPE_CONTENT_ID:
        {
            content_data_map = f_get_content_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_content_id);
            break;
        }
        case CU_GET_REF_TYPE_CONTENT_INST_ID:
        {
            content_data_map = f_get_content_inst_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_content_inst_id);
            break;
        }
        case CU_GET_REF_TYPE_UPID:
        {
            content_data_map = f_get_upid;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_upid);
            break;
        }
        case CU_GET_REF_TYPE_UDN:
        {
            content_data_map = f_get_udn;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_udn);
            break;
        }
        case CU_GET_REF_TYPE_OBJECT_ID:
        {
            content_data_map = f_get_object_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_object_id);
            break;
        }
        default:
            break;
    }

    status = DecideDecodeFunc(map,content_data_map,num_of_maps,decode_func);
    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"MapGetDataTypeToDecodeFunc",
                                "Exit Status: %X",status));
    return status;
}


/*Content Utility Interface Definitions*/
/*******************************************************************************
 *  Function Name : CU_CreateContentIdentifier
 *  Description   : Creates the content identifer string from the content data passed
 *                  in content_data.
 *
 *  Parameters    : [in] source => Source of the content.Has to be an enum defined under CU_SOURCE.
 *                  [in] type => Type of the content. Has to be an enum defined under CU_TYPE.
 *                  [in] content_data => Content Data from which the content identifier will be
 *                                       created.
 *                  [out]content_identifier => Buffer allocated by caller to store the content
 *                                             identifier string.
 *                  [in] buffer_length => Length of the buffer passed
 *  Changes       :
 *  Returns       : OK => Content ID string created successfully.
 *                  ILLEGAL_PARAMETER => Content ID string creation error. This is to handle invalid
 *                                       parameters.
 *                  ERROR => Buffer passed is insufficient in length to create the content
 *                           identifier string or any other error case.
 ******************************************************************************/
STATUS CU_CreateContentIdentifier(CU_CONTENT_SOURCE source,CU_CONTENT_TYPE type,void *content_data,
                                  UBYTE *content_identifier,ULONG buffer_length)
{
    STATUS status = ERROR;
    CU_CONTENT_ID_MAP *content_id_map = NULL;
    void *extra_data = NULL;
    CU_EXTRA_DATA_INT extra_int_data;
    ULONG prefix_len = 0;
    ULONG rem_buffer_length = 0;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"CU_CreateContentIdentifier",
               "Source: %d, Type: %d, Buffer Length: %lu",source,type,buffer_length));

    /*Check for valid input params*/
    if(INVALID_SOURCE(source) || INVALID_TYPE(type) ||
       NULL_PARAM(content_data) || NULL_PARAM(content_identifier))
    {
        status = ILLEGAL_PARAMETER;
        CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"CU_CreateContentIdentifier",
                                                               "Illegal parameter passed"));
    }
    else if(buffer_length >= MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)
    {
        content_id_map = FindContentIdMapBySourceType(source,type);
        if(content_id_map != NULL)
        {
            memset(content_identifier,0x0,buffer_length);
            /*Add the content identifer prefix*/
            prefix_len = snprintf((char *)content_identifier,buffer_length,"%s%c",
                                  content_id_map->content_identifier_prefix,CU_PREFIX_SEPERATOR);

            if(prefix_len < buffer_length)
            {
                rem_buffer_length = buffer_length - prefix_len;
                content_identifier += prefix_len;

                extra_data = content_id_map;

                /*For adding integer data to content identifier, we need to pass the integer value type ID in case
                  the content identifier needs to hold more than one integer value to identify the prefix*/
                if(content_id_map->encode_func == AddIntegerToBuffer)
                {
                    extra_int_data.extra_data = content_id_map;
                    extra_int_data.int_data_id = CU_INVALID_INT_ID;
                    extra_data = &extra_int_data;
                }

                /*Generate content id string based on source and type passed*/
                status = content_id_map->encode_func(content_data,extra_data,&content_identifier,
                                                                    &rem_buffer_length);

                CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CU_CreateContentIdentifier",
                                                       "Content Identifier: %s",content_identifier));
            }
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"CU_CreateContentIdentifier",
                                                       "Exit status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : CU_GetContentReference
 *  Description   : Used to fetch a specific reference of a content from the content identifier
 *
 *  Parameters    : [in] content_identifier => Content identifier string
 *                  [in] content_data_type => Type of reference to fetch
 *                  [out]content_data => Buffer to hold the content reference
 *                  [in] buffer_length => Length of the buffer passed
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ILLEGAL_PARAMETER => Illegal parameter passed
 *                  ERROR => Failed to get content reference
 ******************************************************************************/
STATUS CU_GetContentReference(UBYTE *content_identifier,CU_GET_CONTENT_REF_TYPE content_data_type,
                              void *content_data,ULONG buffer_length)
{
    STATUS status = ERROR;
    CU_CONTENT_ID_MAP *map = NULL;
    DecodeDataFromBufferFunc decode_func = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"CU_GetContentReference",
           "Content_identifier: %#X, content data type: %d",content_identifier,content_data_type));

    if(NULL_PARAM(content_identifier) || VALIDATE_GET_CONTENT_TYPE(content_data_type) ||
       NULL_PARAM(content_data))
    {
        status = ILLEGAL_PARAMETER;
        CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"CU_GetContentReference",
                          "Illegal parameter passed"));
    }
    else
    {
        map = FindContentIdMapByPrefix(content_identifier);
        if(map != NULL)
        {
            status = MapGetDataTypeToDecodeFunc(map,content_data_type,&decode_func);
            if(status == OK)
            {
                /*Decode the content reference from the content identifier*/
                status = decode_func(map,content_data_type,content_identifier,content_data,buffer_length);
            }
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"CU_GetContentReference",
                          "Exit status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : CU_GetContentType
 *  Description   : Gets the type of the content from the content identifier
 *
 *  Parameters    : [in] content_identifier => Content identifier
 *                  [out]type => Type of the content is passed here.
 *  Changes       :
 *  Returns       : OK => Type of the content is found
 *                  ERROR => Type of the content is not found
 ******************************************************************************/
STATUS CU_GetContentType(UBYTE *content_identifier,CU_CONTENT_TYPE *type)
{
    STATUS status = ERROR;
    CU_CONTENT_ID_MAP *content_id_map = NULL;

    if(NULL_PARAM(content_identifier) || NULL_PARAM(type))
    {
        status = ILLEGAL_PARAMETER;
        CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"CU_GetContentType",
                                                               "Illegal parameter passed"));
    }
    else
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"CU_GetContentType",
                                                   "Content identifier: %s",content_identifier));

        content_id_map = FindContentIdMapByPrefix(content_identifier);
        if(content_id_map != NULL)
        {
            *type = content_id_map->content_type;
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CU_GetContentType",
                                                               "Content Type: %d",*type));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"CU_GetContentType",
                                                       "Exit Status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : CU_GetContentSource
 *  Description   : Gets the source of the content from the content identifier
 *
 *  Parameters    : [in] content_identifier => Content identifier
 *                  [out]source => Source of the content is passed here.
 *  Changes       :
 *  Returns       : OK => Source of the content is found
 *                  ERROR => Source of the content is not found
 ******************************************************************************/
STATUS CU_GetContentSource(UBYTE *content_identifier,CU_CONTENT_SOURCE *source)
{
    STATUS status = ERROR;
    CU_CONTENT_ID_MAP *content_id_map = NULL;

    if(NULL_PARAM(content_identifier) || NULL_PARAM(source))
    {
        status = ILLEGAL_PARAMETER;
        CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"CU_GetContentSource",
                                                               "Illegal parameter passed"));
    }
    else
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"CU_GetContentSource",
                                                   "Content identifier: %s",content_identifier));

        content_id_map = FindContentIdMapByPrefix(content_identifier);
        if(content_id_map != NULL)
        {
            *source = content_id_map->content_source;
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CU_GetContentSource",
                                                               "Content Source: %d",*source));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"CU_GetContentSource",
                                                       "Exit Status: %X",status));
    return status;
}

