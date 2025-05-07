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
#include "common_utils.h"
#include "apicagen.h"

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"
#include "cmi_cmm.h"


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

typedef STATUS (*ReleaseDataFromBufferFunc)(CU_CONTENT_ID_MAP *map,CU_RELEASE_CONTENT_REF_TYPE ref_type,UBYTE *buffer);

typedef struct
{
    CU_CONTENT_TYPE content_type;
    CU_CONTENT_SOURCE content_source;
    ReleaseDataFromBufferFunc release_func;
}CU_RELEASE_CONTENT_DATA_MAP;

/*Identifier for integer data, used to differentiate between mulitple integer values in
  the same content identifier*/
typedef enum
{
    CU_INVALID_INT_ID,
    CU_SERIES_ID,
    CU_SIGNUP_ID,
    CU_PROGRAM_ID,
    CU_GROUP_ID,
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
#define PROGRAM_ID_PREFIX                       USTRING("prgid://")
#define PROG_ID_PREFIX                          USTRING("XPRG:")
#define UPID_CONTENT_PREFIX                     USTRING("UPID://")
#define SHOW_ID_CONTENT_PREFIX                  USTRING("showid://")
#define IF_CONTENT_DATA_SEPERATOR(buf)          (buf[0] == CU_CONTENT_DATA_SEPERATOR)
#define GET_NUM_CONTENT_MAPS(map_array)         (sizeof(map_array)/sizeof(CU_GET_CONTENT_DATA_MAP))
#define RELEASE_NUM_CONTENT_MAPS(map_array)         (sizeof(map_array)/sizeof(CU_RELEASE_CONTENT_DATA_MAP))
#define INVALID_TYPE(X)                         (!((X > CU_CONTENT_TYPE_INVALID)&&(X < CU_CONTENT_TYPE_MAX)))
#define INVALID_SOURCE(X)                       (!((X > CU_CONTENT_SOURCE_INVALID)&&(X < CU_CONTENT_SOURCE_MAX)))
#define VALIDATE_GET_CONTENT_TYPE(X)            (!((X > CU_GET_REF_TYPE_INVALID)&&(X < CU_GET_REF_TYPE_MAX)))
#define VALIDATE_RELEASE_CONTENT_TYPE(X)            (!((X > CU_RELEASE_REF_TYPE_INVALID)&&(X < CU_RELEASE_REF_TYPE_MAX)))

#ifdef MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
#define MAX_CONTENT_URL_STRING_SIZE                    (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#else
#define MAX_CONTENT_URL_STRING_SIZE                    (2048)
#endif

#ifdef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
#define MAX_CONTENT_ID_LEN   (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)/* Content id length*/
#else
#define MAX_CONTENT_ID_LEN   (64)/* Content id length*/
#endif

#define MAX_DEVICE_ID_LENGTH     128
#define HEX_BYTE_STRING_LEN      2
#define MAX_SHOW_ID_PREFIX_LEN  (9)

typedef struct _CU_CONTENT_URL_INFO
{
    ULONG token_identifier;
    UBYTE content_url[MAX_CONTENT_URL_STRING_SIZE];
    struct _CU_CONTENT_URL_INFO *next;
}CU_CONTENT_URL_INFO;

static STATUS AddServRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddCMDCServiceToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddEventRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddIntegerToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddDeviceProgIdToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddStringToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddCMDCPVREventToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddMRDVRContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddContentRefToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddGroupContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buffer_len);
static STATUS AddLSContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len);
static STATUS AddPPSContentToBuffer(void * content_data,void * extra_data,UBYTE * * buffer,ULONG * rem_buf_len);
static STATUS AddPSContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len);
static STATUS AddURLContentToBuffer(void * content_data,void * extra_data,UBYTE **buffer,ULONG * rem_buf_len);
static STATUS AddProgramIdToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len);
static STATUS GetUDNFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetEventRefFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetServRefFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetIntDataFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetProgIdFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetContentIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetObjectIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetContentInstIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetPVRItemURIFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetCMDCServiceIDFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetGroupIdFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetOtherIdentifierFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetURLFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);
static STATUS GetStringDataFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len);

static STATUS ReleaseURLFromIdentifier(CU_CONTENT_ID_MAP *map,CU_RELEASE_CONTENT_REF_TYPE ref_type,UBYTE *identifier);
static STATUS GetCaChipId(char *ca_chip_id, UBYTE *ca_chip_id_length, char *check_digit);
static STATUS DecodeStringDataFromBuffer(UBYTE *buffer,UBYTE *data_prefix,UBYTE *data);

/*Structure defines*/
/*This structure holds the map for content identifier prefix based on the source and type*/
static CU_CONTENT_ID_MAP f_content_id_map[] =
{
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_LOCAL,USTRING("LSL"),AddServRefToBuffer},
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_CMDC,USTRING("LSC"),AddCMDCServiceToBuffer},
    {CU_CONTENT_TYPE_LINEAR,CU_CONTENT_SOURCE_LOCAL,USTRING("LEL"),AddEventRefToBuffer},
    {CU_CONTENT_TYPE_LINEAR,CU_CONTENT_SOURCE_CMDC,USTRING("LEC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_LOCAL,USTRING("PEL"),AddIntegerToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_DEVICE,USTRING("PED"),AddDeviceProgIdToBuffer},
    {CU_CONTENT_TYPE_LINK,CU_CONTENT_SOURCE_CMDC,USTRING("LLC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_MRDVR,USTRING("PEM"),AddMRDVRContentToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_PPS,USTRING("PEP"),AddPPSContentToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_CMDC,USTRING("PEC"),AddCMDCPVREventToBuffer},
    {CU_CONTENT_TYPE_VOD,CU_CONTENT_SOURCE_CMDC,USTRING("VAC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_DLNA,CU_CONTENT_SOURCE_HN,USTRING("DIM"),AddStringToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_CMDC,USTRING("GCC"),AddContentRefToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_LOCAL,USTRING("GCL"),AddGroupContentToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_PPS,USTRING("GCP"),AddIntegerToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_MRDVR,USTRING("GCM"),AddMRDVRContentToBuffer},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_SERVER,USTRING("GCS"),AddStringToBuffer},
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_HN,USTRING("LSH"),AddLSContentToBuffer},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_HN,USTRING("PEH"),AddPSContentToBuffer},
    {CU_CONTENT_TYPE_REMOTE,CU_CONTENT_SOURCE_HTTP,USTRING("RAH"),AddURLContentToBuffer}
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
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_INVALID,GetServRefFromIdentifier},
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_HN,GetServRefFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_GROUP_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_group_id[] =
{
        {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_PPS,GetIntDataFromIdentifier},
        {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_LOCAL,GetGroupIdFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_PROGRAM_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_prog_id[] =
{
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_LOCAL,GetIntDataFromIdentifier},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_DEVICE,GetProgIdFromIdentifier},
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_LOCAL,GetIntDataFromIdentifier},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_PPS,GetIntDataFromIdentifier},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_MRDVR,GetIntDataFromIdentifier},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_HN,GetIntDataFromIdentifier}
};

/* Map for CU_GET_REF_TYPE_PVR_ITEM_URI */
static CU_GET_CONTENT_DATA_MAP f_get_pvr_uri_item[] =
{
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_PPS,GetPVRItemURIFromIdentifier}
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
    {CU_CONTENT_TYPE_LINK,CU_CONTENT_SOURCE_CMDC,GetOtherIdentifierFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_UDN*/
static CU_GET_CONTENT_DATA_MAP f_get_udn[] =
{
    {CU_CONTENT_TYPE_INVALID,CU_CONTENT_SOURCE_MRDVR,GetUDNFromIdentifier},
    {CU_CONTENT_TYPE_DLNA,CU_CONTENT_SOURCE_HN,GetUDNFromIdentifier},
    {CU_CONTENT_TYPE_SERVICE,CU_CONTENT_SOURCE_HN,GetUDNFromIdentifier},
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_HN,GetUDNFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_OBJECT_ID*/
static CU_GET_CONTENT_DATA_MAP f_get_object_id[] =
{
    {CU_CONTENT_TYPE_PVR,CU_CONTENT_SOURCE_MRDVR,GetObjectIDFromIdentifier},
    {CU_CONTENT_TYPE_DLNA,CU_CONTENT_SOURCE_HN,GetObjectIDFromIdentifier}
};


static CU_GET_CONTENT_DATA_MAP f_get_cmdc_service_id[] =
{
    {CU_CONTENT_TYPE_SERVICE, CU_CONTENT_SOURCE_CMDC, GetCMDCServiceIDFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_OTHER_IDENTIFIER. */
static CU_GET_CONTENT_DATA_MAP f_get_other_identifier[] =
{
    {CU_CONTENT_TYPE_LINK,CU_CONTENT_SOURCE_CMDC,GetOtherIdentifierFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_URL. */
static CU_GET_CONTENT_DATA_MAP f_get_URL_identifier[] =
{
    {CU_CONTENT_TYPE_REMOTE,CU_CONTENT_SOURCE_HTTP, GetURLFromIdentifier}
};

/*Map for CU_RELEASE_REF_TYPE_URL. */
static CU_RELEASE_CONTENT_DATA_MAP f_release_URL_identifier[] =
{
    {CU_CONTENT_TYPE_REMOTE,CU_CONTENT_SOURCE_HTTP, ReleaseURLFromIdentifier}
};

/*Map for CU_GET_REF_TYPE_SHOW_ID */
static CU_GET_CONTENT_DATA_MAP f_get_show_id[] =
{
    {CU_CONTENT_TYPE_GROUP,CU_CONTENT_SOURCE_SERVER,GetStringDataFromIdentifier},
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
           (content_id_map->content_source == CU_CONTENT_SOURCE_MRDVR)||
           (content_id_map->content_source == CU_CONTENT_SOURCE_DEVICE))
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
            else if(int_data_id == CU_PROGRAM_ID)
            {
                *prefix_str = PROGRAM_ID_PREFIX;
            }
            else if(int_data_id == CU_GROUP_ID)
            {
                *prefix_str = GROUP_CONTENT_PREFIX;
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
 *  Function Name : AddDeviceProgIdToBuffer
 *  Description   : Add an integer and string data to the content identifier
 *                  for the new format PED:PVR://prog_id~device_id, device id is fetched and appended here.
 *  Parameters    : [in]content_data => This holds the program id to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => String added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddDeviceProgIdToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;
    ULONG buffer_len_req = 0;
    char chip_id[MAX_DEVICE_ID_LENGTH] = {0};
    UBYTE chip_id_length = MAX_DEVICE_ID_LENGTH;
    char check_digit;
    CU_DEVICE_CONTENT_REF *dev_content_data = NULL;
    char *sub_str = NULL;
    UBYTE stb_id_hex[MAX_DEVICE_ID_LENGTH] = {0};
    ULONG stb_id_length = 0;

    if(extra_data != NULL)
    {
        status = AddPrefixForIntDataToBuffer(extra_data,buffer,rem_buf_len);
    }
    dev_content_data = (CU_DEVICE_CONTENT_REF *)content_data;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    if(OK == strstr_s(dev_content_data->device_id,MAX_DEVICE_ID_LENGTH,"me",2,&sub_str))
#else
    if((NULL != (sub_str = strstr(dev_content_data->device_id, "me"))))
#endif
    {
        if(OK == GetCaChipId(chip_id, &chip_id_length, &check_digit))
        {
            dev_content_data->device_id = chip_id;
        }
    }

    if((dev_content_data->device_id != NULL)&&((status == OK)||(extra_data == NULL)))
    {
        buffer_len_req = snprintf((char *)*buffer, *rem_buf_len, "%lu-%s", dev_content_data->program_id, dev_content_data->device_id);

        if(buffer_len_req < *rem_buf_len)
        {
            (*rem_buf_len) -= buffer_len_req;
            (*buffer) += buffer_len_req;
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddDeviceProgIdToBuffer",
                                                               "Integer and String Data Added"));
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
 *  Function Name : AddProgramIdToBuffer
 *  Description   : Add a program id to the content identifier
 *
 *  Parameters    : [in]content_data => This holds the data to be put in content identifier
 *                  [in]extra_data => This holds any extra data to be used for creating the
 *                                    content identifier
 *                  [in-out]buffer => Buffer in which the content data to be put. This will be moved
 *                                   to the next write position based on the number or bytes written
 *                  [in-out]rem_buf_len => Remaining buffer length which can be filled. This is
 *                                         added by the number of bytes written to the buffer
 *  Changes       :
 *  Returns       : OK => Program Id added successfully to buffer else ERROR is returned
 ******************************************************************************/
static STATUS AddProgramIdToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;

    ULONG buffer_len_req = 0;
    buffer_len_req = snprintf((char *)*buffer,*rem_buf_len,"%s%lu",
                                                           PVR_CONTENT_PREFIX,
                                                           (ULONG *)content_data);
    if(buffer_len_req < *rem_buf_len)
    {
        (*rem_buf_len) -= buffer_len_req;
        (*buffer) += buffer_len_req;
        status = OK;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddProgramIdToBuffer",
                                                           "Program Id Added"));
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
    CU_GROUP_CONTENT_REF *group_content_ref = (CU_GROUP_CONTENT_REF *)content_data;
    CU_EXTRA_DATA_INT extra_data_int;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddGroupContentToBuffer","Entry"));

    extra_data_int.extra_data = extra_data;
    extra_data_int.int_data_id = CU_INVALID_INT_ID;

    if(group_content_ref->series_id)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding series ID to buffer"));
        extra_data_int.int_data_id  = CU_SERIES_ID;
        status = AddIntegerToBuffer(group_content_ref->series_id,&extra_data_int,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(group_content_ref->signup_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding signup ID to buffer"));
        extra_data_int.int_data_id = CU_SIGNUP_ID;
        status = AddIntegerToBuffer(group_content_ref->signup_id,&extra_data_int,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(group_content_ref->program_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding program ID to buffer"));
        extra_data_int.int_data_id = CU_PROGRAM_ID;
        status = AddIntegerToBuffer(group_content_ref->program_id,&extra_data_int,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(group_content_ref->group_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddGroupContentToBuffer",
                                                           "Adding group ID to buffer"));
        status = AddStringToBuffer(group_content_ref->group_id, &extra_data_int,buffer,rem_buf_len);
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
            *encode_func = AddStringToBuffer;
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
 *  Function Name : AddLSContentToBuffer
 *  Description   : Adds the UDN and service reference to the content identifier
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
static STATUS AddLSContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = OK;
    CU_LS_CONTENT_REF *ls_content_ref = (CU_LS_CONTENT_REF *)content_data;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddLSContentToBuffer","Entry"));

    if(ls_content_ref->udn)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddLSContentToBuffer",
                                                           "Adding UDN to buffer"));
        status = AddStringToBuffer(ls_content_ref->udn,extra_data,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddLSContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(ls_content_ref->service_ref != NULL))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddLSContentToBuffer",
                        "Adding service reference to buffer"));
        status = AddServRefToBuffer(ls_content_ref->service_ref,extra_data,buffer,rem_buf_len);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddLSContentToBuffer",
                                                       "Exit status: %X",status));
    return status;
}


/*******************************************************************************
 *  Function Name : AddPSContentToBuffer
 *  Description   : Adds the UDN and integer program id to the content identifier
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
static STATUS AddPSContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = OK;
    CU_PS_CONTENT_REF *ps_content_ref = (CU_PS_CONTENT_REF *)content_data;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddPSContentToBuffer","Entry"));

    if(ps_content_ref->udn)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddPSContentToBuffer",
                                                           "Adding UDN to buffer"));
        status = AddStringToBuffer(ps_content_ref->udn,extra_data,buffer,rem_buf_len);
    }

    if(status == OK)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddPSContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer,rem_buf_len);
    }

    if((status == OK)&&(ps_content_ref->program_id))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddPSContentToBuffer",
                        "Adding program id to buffer"));
        status = AddProgramIdToBuffer(ps_content_ref->program_id,extra_data,buffer,rem_buf_len);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddPSContentToBuffer",
                                                       "Exit status: %X",status));
    return status;
}


/*******************************************************************************
 *  Function Name : AddPPSContentToBuffer
 *  Description   : Adds the PPS data to the content identifier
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
static STATUS AddPPSContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;
    CU_EXTRA_DATA_INT extra_int_data = {0};
    CU_PPS_CONTENT_REF *pps_content_ref = (CU_PPS_CONTENT_REF *)content_data;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddPPSContentToBuffer","Entry"));

    if (pps_content_ref->prog_id_ref != NULL)
    {
        extra_int_data.extra_data = extra_data;
        extra_int_data.int_data_id = CU_INVALID_INT_ID;
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddPPSContentToBuffer",
                                                           "Adding prog ID to buffer"));
        status = AddIntegerToBuffer((void *)pps_content_ref->prog_id_ref, (void *)&extra_int_data, buffer, rem_buf_len);
    }
    if (OK == status)
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddPPSContentToBuffer",
                                                           "Adding seperator to buffer"));
        status = AddSeperatorToBuffer(buffer, rem_buf_len);
    }
    if ((OK == status) && (pps_content_ref->uri != NULL))
    {
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddPPSContentToBuffer",
                                                           "Adding URI to buffer"));
        status = AddStringToBuffer((void *)pps_content_ref->uri, extra_data, buffer, rem_buf_len);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddPPSContentToBuffer",
                                                       "Exit status: %X",status));
    return status;
}

/*******************************************************************************
 *  Function Name : AddURLContentToBuffer
 *  Description   : Create content identifier for the URL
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
static STATUS AddURLContentToBuffer(void *content_data,void *extra_data,UBYTE **buffer,ULONG *rem_buf_len)
{
    STATUS status = ERROR;
    UBYTE *req_url;
    UBYTE loc_URL_token[16] = {0};
    MEMORY_TAG req_tag;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"AddURLContentToBuffer","Entry"));

    /* Copy the URL into the buffer and generate a tag as content_identifier for this URL*/
    if((status = CMIMemoryRequest(&req_tag, 0, sizeof(UBYTE)*MAX_CONTENT_URL_STRING_SIZE)) == OK)
    {
        if((status = CMIMemoryLock(req_tag, (void **)&req_url)) == OK)
        {
            strcpy(req_url,(UBYTE *)content_data);
            (void)sprintf((char *)loc_URL_token, "%d", req_tag);
            status = AddStringToBuffer((void *)loc_URL_token, extra_data, buffer, rem_buf_len);
            CMIMemoryUnlock(req_tag);
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"AddURLContentToBuffer",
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
    UBYTE temp_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    if(strstr((char *)buffer,(char *)data_prefix) == (char *)buffer)
    {
        buffer += strlen((char *)data_prefix);
        if ((strncmp(data_prefix, PVR_CONTENT_PREFIX, strlen (PVR_CONTENT_PREFIX))) == 0)
        {
            /* PEL content should not contain non-numeric value, return error*/
            num_data_read = sscanf((char *)buffer,"%lu%s",data,temp_str);
            if(num_data_read == 1)
            {
                status = OK;
                CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeIntDataFromBuffer",
                                                                   "Data read: %lu",*data));
            }
            else
            {
                /*reset the data if read data is wrong*/
                *data = 0xFFFFFFFF;
            }
        }
        else
        {
            /*Other than PEL content, others may contain non-numeric values*/
            num_data_read = sscanf((char *)buffer,"%lu",data);
            if(num_data_read > 0)
            {
                status = OK;
                CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeIntDataFromBuffer",
                                                                   "Data read: %lu",*data));
            }
        }
    }
    return status;
}
/*******************************************************************************
 *  Function Name : DecodeProgIdDeviceIdFromBuffer
 *  Description   : Decodes any content reference of type integer from content identifier
 *
 *  Parameters    : [in] buffer => Content identifier
 *                  [in] data_prefix => Prefix for desired content reference
 *                  [out]data => Content reference
 *  Changes       :
 *  Returns       : OK => If content reference is fetched successfully
 *                  ERROR => Failure
 ******************************************************************************/
static STATUS DecodeProgIdDeviceIdFromBuffer(UBYTE *buffer,UBYTE *data_prefix,ULONG *data)
{
    STATUS status = ERROR;
    UBYTE num_data_read = 0;
    UBYTE temp_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    int str_operation_ret_status = OK;
    if(strstr((char *)buffer,(char *)data_prefix) == (char *)buffer)
    {
        buffer += strlen((char *)data_prefix);
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if (((OK == strncmp_s(data_prefix, strnlen_s((char *)data_prefix,MAX_CONTENT_ID_LEN),
              PVR_CONTENT_PREFIX,strnlen_s((char *)PVR_CONTENT_PREFIX,MAX_CONTENT_ID_LEN), &str_operation_ret_status)) &&
                    (!str_operation_ret_status)))
#else
        if ((strncmp(data_prefix, PVR_CONTENT_PREFIX, strlen (PVR_CONTENT_PREFIX))) == 0)
#endif
        {
            /* From PED id we read prog id as integer and deviced id as string*/
            num_data_read = sscanf((char *)buffer,"%lu-%s",data,temp_str);
            if(num_data_read == 2)
            {
                status = OK;
                CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProgIdDeviceIdFromBuffer",
                                                                   "Prog ID read: %lu, Device Id read:%s",*data,temp_str));
            }
            else
            {
                /*reset the data if read data is wrong*/
                CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProgIdDeviceIdFromBuffer",
                                 "Expected format is PED:PVR://ProgID~DeviceID ProgId being integer, device Id being a string"));
                *data = 0xFFFFFFFF;
            }
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : DecodeStringDataFromBuffer
 *  Description   : Decodes any content reference of type string from content identifier
 *
 *  Parameters    : [in] buffer => Content identifier
 *                  [in] data_prefix => Prefix for desired content reference
 *                  [out]data => Content reference
 *  Changes       :
 *  Returns       : OK => If content reference is fetched successfully
 *                  ERROR => Failure
 ******************************************************************************/
static STATUS DecodeStringDataFromBuffer(UBYTE *buffer,UBYTE *data_prefix,UBYTE *data)
{
    STATUS status = ERROR;
    UBYTE num_data_read = 0;
    int str_operation_ret_status = OK;
    char *sub_str = NULL;

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    if( (OK == strstr_s((char *)buffer,MAX_CONTENT_ID_LEN,(char *)data_prefix,MAX_SHOW_ID_PREFIX_LEN, &sub_str)) &&
        (buffer == sub_str))
#else
    if(strstr((char *)buffer,(char *)data_prefix) == (char *)buffer)
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        buffer += strnlen_s((char *)data_prefix,MAX_SHOW_ID_PREFIX_LEN);
#else
        buffer += strlen((char *)data_prefix);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    if (((OK == strncmp_s(data_prefix,strnlen_s((char *)data_prefix,MAX_SHOW_ID_PREFIX_LEN),
                            SHOW_ID_CONTENT_PREFIX,MAX_SHOW_ID_PREFIX_LEN, &str_operation_ret_status)) &&
                            (!str_operation_ret_status)))
#else
        if ((strncmp(data_prefix, SHOW_ID_CONTENT_PREFIX, strlen(SHOW_ID_CONTENT_PREFIX))) == 0)
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
        {
            num_data_read = sscanf((char *)buffer,"%s",data);
            if(num_data_read == 1)
            {
                status = OK;
                CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeStringDataFromBuffer",
                                                                   "Data read: %s",data));
            }
            else
            {
                /*reset the data if read data is wrong*/
                *data = '\0';
            }
        }
        else
        {
            status = NOT_OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeStringDataFromBuffer",
                                                               "Not Handled"));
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


static STATUS GetOtherIdentifierFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    ULONG buffer_len_req = 0;
    int string_len_to_print = 0;
    UBYTE *content_identifer_tail_ptr = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetOtherIdentifierFromIdentifier",
                                                        "Content identifier: %s",identifier));

    content_identifer_tail_ptr = identifier + MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
    identifier = SkipContentIdentifierPrefix(identifier);

    /* Skip To Other Identifier*/
    identifier = SkipToOtherIdentifier(identifier);

    string_len_to_print = content_identifer_tail_ptr - identifier;

    if((identifier != NULL)&&(string_len_to_print > 0))
    {
        buffer_len_req = snprintf((char *)content_data,content_data_len,"%.*s", (int)string_len_to_print,(char *)identifier);
        if(buffer_len_req < content_data_len)
        {
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetOtherIdentifierFromIdentifier",
                                                               "String data fetched: %s",content_data));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetOtherIdentifierFromIdentifier",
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
    UBYTE string_len_to_print = 0;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetUDNFromIdentifier",
                                                        "Content identifier: %s",identifier));

    identifier = SkipContentIdentifierPrefix(identifier);

    /*For MRDVR, first string in content identifier is UDN*/
    string_len_to_print = (UBYTE)(SkipContentSeperator(identifier) - identifier - 1);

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

static void GetPrefix(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE **identifier,UBYTE **int_data_prefix)
{
    switch(map->content_type)
    {
            case CU_CONTENT_TYPE_PVR:
                switch(map->content_source)
                {
                    case CU_CONTENT_SOURCE_CMDC:
                    {
                        *identifier = SkipContentSeperator(*identifier);
                        *int_data_prefix = PVR_CONTENT_PREFIX;
                    }
                    break;

                    case CU_CONTENT_SOURCE_MRDVR:
                    {
                        /*removal of content sepertor after XPRG*/
                        *identifier = SkipContentSeperator(*identifier);
                        *int_data_prefix = PROG_ID_PREFIX;
                    }
                    break;

                    case CU_CONTENT_SOURCE_HN:
                    {
                        /*removal of content sepertor after XPRG*/
                        *identifier = SkipContentSeperator(*identifier);
                        *int_data_prefix = PVR_CONTENT_PREFIX;
                    }
                    default:
                        *int_data_prefix = PVR_CONTENT_PREFIX;
                    break;
                }
                break;
            case CU_CONTENT_TYPE_GROUP:
                switch(map->content_source)
                {
                    case CU_CONTENT_SOURCE_PPS:
                        *int_data_prefix = GROUP_CONTENT_PREFIX;
                        break;
                    case CU_CONTENT_SOURCE_MRDVR:
                        *identifier = SkipContentSeperator(*identifier);
                        /*lint -fallthrough */
                    case CU_CONTENT_SOURCE_LOCAL:
                        if(ref_type == CU_GET_REF_TYPE_SERIES_ID)
                        {
                            *int_data_prefix = SERIES_CONTENT_PREFIX;
                        }
                        else if(ref_type == CU_GET_REF_TYPE_SIGNUP_ID)
                        {
                            /*Signup id present, should be present at the position of other identifier*/
                            *identifier = SkipContentSeperator(*identifier);
                            *int_data_prefix = SIGNUP_CONTENT_PREFIX;
                        }
                        else if(ref_type == CU_GET_REF_TYPE_PROGRAM_ID)
                        {
                            /*removal of content sepertor after series_id*/
                            *identifier = SkipContentSeperator(*identifier);
                            /*removal of content sepertor after signup_id*/
                            *identifier = SkipContentSeperator(*identifier);
                            *int_data_prefix = PROGRAM_ID_PREFIX;
                        }
                        else if(ref_type == CU_GET_REF_TYPE_GROUP_ID)
                        {
                            /*removal of content sepertor after sereis-Id*/
                            *identifier = SkipContentSeperator(*identifier);
                            /*removal of content sepertor after signup_id*/
                            *identifier = SkipContentSeperator(*identifier);
                            /*removal of content sepertor after program_id*/
                            *identifier = SkipContentSeperator(*identifier);
                            *int_data_prefix = GROUP_CONTENT_PREFIX;
                        }
                        break;

                    case CU_CONTENT_SOURCE_SERVER:
                        if(ref_type == CU_GET_REF_TYPE_SHOW_ID)
                        {
                            *int_data_prefix = SHOW_ID_CONTENT_PREFIX;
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
                    *identifier = SkipToOtherIdentifier(*identifier);
                    *int_data_prefix = UPID_CONTENT_PREFIX;
                }
                break;
            default:
                break;
        }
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
    GetPrefix(map,ref_type,&identifier,&int_data_prefix);
    if((identifier != NULL)&&(int_data_prefix != NULL))
    {
        status = DecodeIntDataFromBuffer(identifier,int_data_prefix,(ULONG *)content_data);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetIntDataFromIdentifier","Exit Status: %X",status));

    return status;
}
/*******************************************************************************
 *  Function Name : GetProgIdFromIdentifier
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

static STATUS GetProgIdFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *int_data_prefix = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetProgIdFromIdentifier",
                                                        "Content identifier: %s",identifier));

    identifier = SkipContentIdentifierPrefix(identifier);
    GetPrefix(map,ref_type,&identifier,&int_data_prefix);
    if((identifier != NULL)&&(int_data_prefix != NULL))
    {
        status = DecodeProgIdDeviceIdFromBuffer(identifier,int_data_prefix,(ULONG *)content_data);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetProgIdFromIdentifier","Exit Status: %X",status));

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

    if((map->content_source == CU_CONTENT_SOURCE_CMDC)
        || (map->content_source == CU_CONTENT_SOURCE_HN))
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
 *  Function Name : GetStringDataFromIdentifier
 *  Description   : Fetch a content reference of type string from the content identifier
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
static STATUS GetStringDataFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *int_data_prefix = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetStringDataFromIdentifier",
                                                        "Content identifier: %s",identifier));

    identifier = SkipContentIdentifierPrefix(identifier);
    GetPrefix(map,ref_type,&identifier,&int_data_prefix);
    if((identifier != NULL)&&(int_data_prefix != NULL))
    {
        status = DecodeStringDataFromBuffer(identifier,int_data_prefix,(UBYTE *)content_data);
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetStringDataFromIdentifier","Exit Status: %X",status));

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
 *  Function Name : DecideReleaseFunc
 *  Description   : Decides the function to release content reference from the content identifier
 *
 *  Parameters    : [in] map => Map to decide the release function
 *                  [in] content_data_map => Content data map used to decide the release function
 *                  [in] num_of_maps => Number of maps present for the release reference type
 *                  [out]decode_func => The function used to decode the content reference from
 *                                      the content identifier
 *  Changes       :
 *  Returns       : OK => Release function mapped successfully
 *                  ERROR => Failed to map the release function
 ******************************************************************************/
static STATUS DecideReleaseFunc(CU_CONTENT_ID_MAP *map,CU_RELEASE_CONTENT_DATA_MAP *content_data_map,
                               UBYTE num_of_maps,ReleaseDataFromBufferFunc *release_func)
{
    STATUS status = ERROR;
    UBYTE map_index = 0;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"DecideReleaseFunc",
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
                *release_func = content_data_map->release_func;
                status = OK;
                break;
            }
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DecideReleaseFunc","Exit Status: %X",status));

    return status;
}

/*******************************************************************************
 *  Function Name : GetPVRItemURIFromIdentifier
 *  Description   : Fetch PVR Item URI from the content identifier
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
static STATUS GetPVRItemURIFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    UBYTE string_len_to_print = 0;
    STATUS status = ERROR;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetPVRItemURIFromIdentifier",
                                                        "Content identifier: %s",identifier));

    ((UBYTE *)content_data)[0] = '\0';

    identifier = SkipContentSeperator(identifier);

    if(identifier != NULL)
    {
        string_len_to_print = strlen((char *)identifier);

        if((string_len_to_print > 0) &&
           (content_data_len > string_len_to_print))
        {
            (void)sprintf((char *)content_data, "%s", identifier);
            status = OK;
        }
        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetPVRItemURIFromIdentifier",
                          "Content id: [%s] len %d",content_data, string_len_to_print));
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetPVRItemURIFromIdentifier",
                                                       "Exit Status: %X",status));

    return status;
}


/*******************************************************************************
 *  Function Name : GetCMDCServiceIDFromIdentifier
 *  Description   : Fetch CMDC Service ID from the content identifier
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
static STATUS GetCMDCServiceIDFromIdentifier(CU_CONTENT_ID_MAP *map,
                                             CU_GET_CONTENT_REF_TYPE ref_type,
                                             UBYTE *identifier,
                                             void *content_data,
                                             ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE content_id_len_req = 0;
    UBYTE *first_seperator = NULL;
    UBYTE *content_id = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetCMDCServiceIDFromIdentifier",
                                                        "Content identifier: %s",identifier));

    ((UBYTE *)content_data)[0] = '\0';

    content_id = SkipContentIdentifierPrefix(identifier);

    /*Check if a seperator is present after prefix. This will indicate that
      CMDC service is not present and return error*/
    if(!IF_CONTENT_DATA_SEPERATOR(content_id))
    {
        first_seperator = SkipContentSeperator(content_id);

        /*If a seperator is present, then string from the prefix till the seperator is cmdc service id*/
        if(NULL != first_seperator)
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

        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetCMDCServiceIDFromIdentifier",
                                              "Buffer len required: %d",content_id_len_req));

        if((content_data_len > content_id_len_req)&&(content_id_len_req > 0))
        {
            strncpy((char *)content_data,(char *)content_id,content_id_len_req);
            *((char *)content_data + content_id_len_req) = 0;
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetCMDCServiceIDFromIdentifier",
                              "Content id: %s",content_data));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetCMDCServiceIDFromIdentifier",
                                                       "Exit Status: %X",status));
    return status;
}


/*******************************************************************************
 *  Function Name : GetGroupIdFromIdentifier
 *  Description   : Fetch Group ID string the content identifier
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
static STATUS GetGroupIdFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *group_id = NULL;
    UBYTE group_id_len_req = 0;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetGroupIdFromIdentifier",
                      "Content identifier: %s, Buffer Length provided: %d",identifier,content_data_len));

    group_id = SkipContentIdentifierPrefix(identifier);
    group_id = SkipContentSeperator(group_id);
    group_id = SkipContentSeperator(group_id);
    group_id = SkipContentSeperator(group_id);

    /*Check if group_id pointer after skipping prefix and separators is null. This will indicate that
      group_id is not present in the conent-identifier. Return error. */
    if(group_id != NULL)
    {
        /* what-ever is remaining string, is the length of the group-id */
        group_id_len_req = strlen(group_id);

        CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetGroupIdFromIdentifier",
                          "Buffer len required: %d",group_id_len_req));

        if((content_data_len > group_id_len_req)&&(group_id_len_req > 0))
        {
            strncpy((char *)content_data,(char *)group_id,group_id_len_req);
            *((char *)content_data + group_id_len_req) = '\0';
            status = OK;
            CONTENT_UTIL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetGroupIdFromIdentifier",
                          "Group id extracted: %s",content_data));
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetGroupIdFromIdentifier",
                                                       "Exit Status: %X",status));

    return status;
}

static STATUS GetURLFromIdentifier(CU_CONTENT_ID_MAP *map,CU_GET_CONTENT_REF_TYPE ref_type,UBYTE *identifier,void *content_data,ULONG content_data_len)
{
    STATUS status = ERROR;
    UBYTE *req_url;
    MEMORY_TAG req_tag;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"GetURLFromIdentifier",
                                                        "Content identifier: %s",identifier));

    identifier = SkipContentIdentifierPrefix(identifier);
    req_tag = (MEMORY_TAG)atoi(identifier);
    if((status = CMIMemoryLock(req_tag, (void **)&req_url)) == OK)
    {
        if (content_data_len > sizeof(req_url))
        {
            /* Copy can be avoided also*/
            strcpy(content_data, req_url);
            status = OK;
        }
        CMIMemoryUnlock(req_tag);
    }
    return status;
}

static STATUS ReleaseURLFromIdentifier(CU_CONTENT_ID_MAP *map,CU_RELEASE_CONTENT_REF_TYPE ref_type,UBYTE *identifier)
{
    STATUS status = ERROR;
    MEMORY_TAG req_tag;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"ReleaseURLFromIdentifier",
                                                        "Content identifier: %s",identifier));
    identifier = SkipContentIdentifierPrefix(identifier);
    req_tag = (MEMORY_TAG)atoi(identifier);
    (void)CMIMemoryRelease(&req_tag);
    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ReleaseURLFromIdentifier",
                                                       "Exit Status: %X",status));

    return status;
}

/*******************************************************************************
 *  Function Name : GetCaChipId
 *  Description   : Returns ca chip id as unsigned char array and check digit as
 *                  unsigned char after querying from CASM
 *
 *  Parameters    : [out] ca_chip_id => char array of chipId filled without check digit
 *                  [in_out] ca_chip_id_length => In - Array length passed,
 *                                                Out - CA Chip Id length Filled
 *                  [out] check_digit => char* to take chipId's check digit
 *                                          (not a pointer to an array)
 *  Changes       :
 *  Returns       : OK => On successful retrieval of ca chip id and check digit
 *                  ILLEGAL_PARAMETER => When null pointers are passed
 *                  ERROR => Failed to retrieve ca chip id and check digit
 ******************************************************************************/
static STATUS GetCaChipId(char *ca_chip_id, UBYTE *ca_chip_id_length, char *check_digit)
{
    STATUS status = ERROR;
    CA_STB_IDENTITY_EX ca_stb_identity_ex = {{0}};
    UBYTE nibble_str[HEX_BYTE_STRING_LEN] = {0};
    USHORT idx = 0, nibble_val = 0;
    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetCaChipId", "Entry"));

    if(NULL_PARAM(ca_chip_id) || NULL_PARAM(check_digit))
    {
        status = ILLEGAL_PARAMETER;
        CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetCaChipId",
                                   "Illegal parameter passed"));
    }
    else
    {
        if (APICaGetCaSTBIDEx(&ca_stb_identity_ex) != GCA_OK)
        {
            CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetCaChipId",
                                       "APICaGetCaSTBIDEx() failed"));
        }
        else
        {
            if(*ca_chip_id_length <= ca_stb_identity_ex.num_chip_digits - 1)
            {
                CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetCaChipId",
                   "number of valid chipId bytes exceeds the expected length number_of_valid_digits: %d  *ca_chip_id_len: %d",
                   ca_stb_identity_ex.num_chip_digits - 1, *ca_chip_id_length));
            }
            else
            {
                /* Extracting the ca chip id */
                for (idx = 0; idx < ca_stb_identity_ex.num_chip_digits - 1; idx++)
                {
                    nibble_val = ((idx % 2) != 0) ? (ca_stb_identity_ex.ca_chip_id[idx/2] & 0x0F) : ((ca_stb_identity_ex.ca_chip_id[idx/2] & 0xF0) >> 4);
                    sprintf((char *)nibble_str, "%x", nibble_val);
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    if(OK != strcat_s(ca_chip_id, ca_stb_identity_ex.num_chip_digits, nibble_str))
                    {
                        CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetCaChipId",
                                       "strcat_s() failed"));
                    }
#else
                    strcat(ca_chip_id, nibble_str);
#endif
                }
                *ca_chip_id_length = ca_stb_identity_ex.num_chip_digits - 1;
                ca_chip_id[*ca_chip_id_length] = '\0';

                /* Extracting the check digit */
                idx = ca_stb_identity_ex.num_chip_digits - 1;
                nibble_val = ((idx % 2) != 0) ? (ca_stb_identity_ex.ca_chip_id[idx/2] & 0x0F) : ((ca_stb_identity_ex.ca_chip_id[idx/2] & 0xF0) >> 4);
                *check_digit = nibble_val + 0x30; /* 0x30 is the ASCII value of 0 */
                status = OK;
            }
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetCaChipId",
                                "Exit Status: %X", status));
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
        case CU_GET_REF_TYPE_PVR_ITEM_URI:
        {
            content_data_map = f_get_pvr_uri_item;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_pvr_uri_item);
            break;
        }
        case CU_GET_REF_TYPE_CMDC_SERVICE_ID:
        {
            content_data_map = f_get_cmdc_service_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_cmdc_service_id);
            break;
        }

        case CU_GET_REF_TYPE_OTHER_IDENTIFIER:
        {
            content_data_map = f_get_other_identifier;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_other_identifier);
            break;
        }

        case CU_GET_REF_TYPE_URL:
        {
            content_data_map = f_get_URL_identifier;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_URL_identifier);
            break;
        }

        case CU_GET_REF_TYPE_SHOW_ID:
        {
            content_data_map = f_get_show_id;
            num_of_maps = GET_NUM_CONTENT_MAPS(f_get_show_id);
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


/*******************************************************************************
 *  Function Name : MapReleaseDataTypeToReleaseFunc
 *  Description   : Maps the enum for releasing content reference to the proper decoding function
 *
 *  Parameters    : [in] map => Map to decide the release function
 *                  [in] content_data_type => Type of reference to fetch
 *                  [out]release_func => The function used to release the content reference from
 *                                      the content identifier
 *  Changes       :
 *  Returns       : OK => Release function mapped successfully
 *                  ERROR => Failed to map the release function
 ******************************************************************************/
static STATUS MapReleaseDataTypeToReleaseFunc(CU_CONTENT_ID_MAP *map,CU_RELEASE_CONTENT_REF_TYPE content_data_type,
                                         ReleaseDataFromBufferFunc *release_func)
{
    STATUS status = ERROR;
    UBYTE num_of_maps = 0;
    CU_RELEASE_CONTENT_DATA_MAP *content_data_map = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"MapReleaseDataTypeToReleaseFunc","Entry"));

    switch(content_data_type)
    {
        case CU_RELEASE_REF_TYPE_URL:
        {
            content_data_map = f_release_URL_identifier;
            num_of_maps = RELEASE_NUM_CONTENT_MAPS(f_release_URL_identifier);
            break;
        }

        default:
            break;
    }

    status = DecideReleaseFunc(map,content_data_map,num_of_maps,release_func);
    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"MapReleaseDataTypeToReleaseFunc",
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
                if(content_id_map->encode_func == AddIntegerToBuffer || content_id_map->encode_func == AddDeviceProgIdToBuffer)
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
 *  Function Name : CU_ReleaseContentIdReference
 *  Description   : Used to release a reference of a content from the content identifier
 *
 *  Parameters    : [in] content_identifier => Content identifier string
 *                  [in] content_data_type => Type of reference to fetch
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ILLEGAL_PARAMETER => Illegal parameter passed
 *                  ERROR => Failed to get content reference
 ******************************************************************************/
STATUS CU_ReleaseContentIdReference(UBYTE *content_identifier,CU_RELEASE_CONTENT_REF_TYPE content_data_type)
{
    STATUS status = ERROR;
    CU_CONTENT_ID_MAP *map = NULL;
    ReleaseDataFromBufferFunc release_func = NULL;

    CONTENT_UTIL_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"CU_ReleaseContentIdReference",
           "Content_identifier: %#X, content data type: %d",content_identifier,content_data_type));

    if(NULL_PARAM(content_identifier) || VALIDATE_RELEASE_CONTENT_TYPE(content_data_type))
    {
        status = ILLEGAL_PARAMETER;
        CONTENT_UTIL_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"CU_ReleaseContentIdReference",
                          "Illegal parameter passed"));
    }
    else
    {
        map = FindContentIdMapByPrefix(content_identifier);
        if(map != NULL)
        {
            status = MapReleaseDataTypeToReleaseFunc(map,content_data_type,&release_func);
            if(status == OK)
            {
                /*Decode the content reference from the content identifier*/
                status = release_func(map,content_data_type,content_identifier);
            }
        }
    }

    CONTENT_UTIL_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"CU_ReleaseContentIdReference",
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

