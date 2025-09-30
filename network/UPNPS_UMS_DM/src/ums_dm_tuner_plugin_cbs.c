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
*  Task/Module Name  : Tuner Container
*  File Name         : ums_dm_tuner_plugin_cbs.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the definitions of the functions required to register container,
*                      item properties, and to allocate and free search and sort filters and list handle
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "type.h"
#include "device.h"

#include "apitype.h"
#include "apidbm.h"
#include "xtvtypes.h"
#include "apisienq.h"
#include "api_upnp.h"
#include "apisvm.h"
#include "systemstring.h"

#ifdef ENABLE_EMD_SUPPORT
#include "locator.h"
#include "service_common.h"

#include "system_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "service_api.h"
#else
#include "sdbm_util.h"
#include "sdbm.h"
#endif
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_cds.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "tv_core.h"
#include "upnp_mgr.h"
#include "ums_cds_callbacks.h"
#include "ums_dm_tuner_plugin_cbs.h"
#include "ums_dm_tuner_plugin.h"
#include "ums_dm_plugin_common_utils.h"
#include "ums_scp_tree_stack.h"
/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE


#define UMS_DM_OPTIONAL_URIS_START_INDEX        2
#define UMS_DM_LIVE_STREAMING_URL_SCHEME                "http://"

#define TUNER_CONTAINER_CLIENT_NAME        "TUNER_CONTAINER"

#define SERVICE_MATCHED                    0   /*Used to check if two services have matched or not*/
#define SKIP_SEARCH_FILTER_TYPE_DATA       1
#define SKIP_SEARCH_DBS_TYPE               1
#define TUNERCONT_VIDEO_ITEM_CLASS         "object.item.videoItem.videoBroadcast"
#define TUNERCONT_AUDIO_ITEM_CLASS         "object.item.audioItem.audioBroadcast"
#define RES_PROTOCOL_INFO                  "internal:%s:*:*"
#define SERVICE_TYPE_DIGITAL               "DIGITAL"
#define PROP_VALUE_FALSE                   "False"
#define PROP_VALUE_TRUE                    "True"
#define SERVICE_TYPE_SI                    "SI"
#define SERVICE_TYPE_IP                    "IP"

#define RES_LIVE_STREAMING_PROTOCOL_PREFIX    "http-get:*: X-nds-vgtranscode/mpeg:"  /* http get protocol prefix */
#define RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_PN  "DLNA.ORG_PN"
#define RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_OP  "DLNA.ORG_OP"
#define RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_CI  "DLNA.ORG_CI"
#define RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_FLAGS  "DLNA.ORG_FLAGS"
#define RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_FLAGS_RESERVED_DATA  "000000000000000000000000"
typedef enum _dlna_org_live_streaming_flag
{
    DLNA_ORG_LIVE_STREAMING_FLAG_TM_S = 0x00800000,
    DLNA_ORG_LIVE_STREAMING_FLAG_TM_B = 0x00200000,
}DLNA_ORG_LIVE_STREAMING_FLAG;
#ifdef ENABLE_EMD_SUPPORT
#define IS_ONS_SERVICE(_X_)                (_X_.serv_index >= ONS_DISPLAY_ORDER_START)
#define IS_BAT_SERVICE(_X_)                (_X_.serv_index < ONS_DISPLAY_ORDER_START)
#else
#define IS_ONS_SERVICE(_X_)                (_X_.db_type == SDBM_ONSDB)
#define IS_BAT_SERVICE(_X_)                (_X_.db_type == SDBM_BATDB)
#endif

/*SDBM dbs to search. Required for bouquet based filter*/
typedef enum
{
    INVALID_DB_TO_SEARCH    = 0x00,
    SEARCH_IN_SDBM_BATDB    = 0x01,
    SEARCH_IN_SDBM_ONSDB    = 0x02,
    SEARCH_IN_SDBM_FAVDB    = 0x04,
    SEARCH_IN_SDBM_BLKDB    = 0x08,
    SEARCH_IN_SDBM_SKCHDB   = 0x10
}TUNERCONT_SEARCH_DBS;

/*Assuming that SDBM would not have any db of this value*/
#define TUNERCONT_INVALID_DB_TYPE          (0xFF)

/*This is the default dbs to search in. This would be used when the search query doesn't specify in which DB
  to search in. The DB to search in can be specified by using vx:X_serviceFlags@inBouquet in the search query*/
#define TUNERCONT_DEAFULT_SEARCH_DBS       (SEARCH_IN_SDBM_BATDB|SEARCH_IN_SDBM_ONSDB)

#define ALLOWED_VIDEO_SERVICE_TYPES        (SERV_TYPE_MASK_DIGITAL_TV|SERV_TYPE_MASK_AVC_SD_DIGITAL_TV| \
                                           SERV_TYPE_MASK_AVC_HD_DIGITAL_TV|SERV_TYPE_MASK_MPEG2_HD_DIGITAL_TV| \
                                           SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_DIGITAL_TV)

#define ALLOWED_AUDIO_SERVICE_TYPES        (SERV_TYPE_MASK_DIGITAL_RADIO|SERV_TYPE_MASK_FM_RADIO)

#define ALLOWED_SERVICE_TYPES              (ALLOWED_VIDEO_SERVICE_TYPES|ALLOWED_AUDIO_SERVICE_TYPES)

#define SEARCH_PARAM_NULL                  0x00
#define SEARCH_PARAM_SERVICE_NAME_FOUND    0x01
#define SEARCH_PARAM_SERVICE_ID_FOUND      0x02
#define SEARCH_PARAM_LCN_FOUND             0x04
#define SEARCH_PARAM_CLASS_FOUND           0x08
#define SEARCH_PARAM_GENRE_FOUND           0x10
#define SEARCH_PARAM_IN_BOUQUET_FOUND      0x20
#define SEARCH_PARAM_HAS_CA_FOUND          0x40

#define BASIC_OPERATOR_NULL                0x00
#define BASIC_OPERATOR_EQ                  0x01
#define BASIC_OPERATOR_LTE                 0x02
#define BASIC_OPERATOR_GTE                 0x04
#define BASIC_OPERATOR_LT                  0x08
#define BASIC_OPERATOR_GT                  0x10

#define BINARY_OPERATOR_NULL               0x00
#define BINARY_OPERATOR_AND_FOUND          0x01
#define BINARY_OPERATOR_OR_FOUND           0x02

#define MAX_LEN_OF_IPV4_ADDRESS            16 /*XXX.XXX.XXX.XXX"*/
#define SERVICE_ID_INST_GET_SERVICE_NUMBER          0
#define SERVICE_ID_INST_GET_SERVICE_REF             1
#define SERVICE_ID_INST_GET_ALTERNATE_SERVICE_REF   2
/*These are used to assign the proper class to audio and video broadcast item*/
#define AUDIO_BROADCAST_ITEM               0
#define VIDEO_BROADCAST_ITEM               1

/*Denotes the classes of search filter*/
typedef enum
{
    INVALID_SEARCH_FILTER,
    EPG_SERV_LIST_FILTER,
    GENERIC_SEARCH_FILTER
}TUNERCONT_SEARCH_FILTER_CLASS;

/*Denotes the types of search filter*/
typedef enum
{
    TYPE_SEARCH_FILTER_INVALID,
    TYPE_EPG_SERVICE_LIST_FILTER,
    TYPE_GENERIC_FILTER,
    TYPE_GENERIC_FILTER_LCN,
    TYPE_GENERIC_FILTER_SERV_REF,
    TYPE_GENERIC_FILTER_MAX
}TUNERCONT_SEARCH_FILTER_TYPE;

/*Stores the opertors found for a particular search criteria*/
typedef struct
{
    UBYTE binary_ops_found;     /*Binary operators found*/
    UBYTE unary_ops_found;      /*Unary operators found*/
    UBYTE search_param_found;   /*Search parameters found*/
}TUNERCONT_SEARCH_OPER_DETAILS;

/*Stores the details of search params/filter requirements required for a given search critearia*/
typedef struct
{
    ULONG num_of_params;                /*Number of params found*/
    UBYTE search_property;              /*Search properties found*/
    TUNERCONT_SEARCH_FILTER_CLASS filter_class;   /*Class of filter required */
}TUNERCONT_SEARCH_PARAM_DETAILS;

/*Stores the index and db details of a searched service*/
typedef struct
{
    USHORT serv_index;          /*Index of the service in db*/
#ifdef ENABLE_EMD_SUPPORT
    unsigned long long service_triplet; /*Service triplet in db*/
#else
    SDBM_DB_TYPE db_type;       /*The db in which the service is found*/
#endif
}TUNERCONT_SERVICE_SEARCH_INFO;

/*Stores the propeties of a searched service*/
typedef struct
{
    EPG_SERVICE_INFO epg_serv_info;
    EXTENDED_DVB_SERVICE_INFO ex_dvb_serv_info;
    UBYTE service_name[MAX_DVB_TITLE + 1];
}TUNERCONT_SERVICE_INFO;

typedef struct
{
    TUNERCONT_SERVICE_SEARCH_INFO serv_search_info;
    TUNERCONT_SERVICE_INFO serv_info;
}TUNERCONT_CURRENT_SERVICE_INFO;

#ifndef ENABLE_EMD_SUPPORT
typedef STATUS (*PropBasedSearchFunc)(void *serv_ref,BOOLEAN *is_serv_found,USHORT *serv_idx_in_db,SDBM_DB_TYPE db_type);
#endif

typedef UBYTE (*ValidateParamFunc)(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_oper_details);

/*Stores the info about the current service queried by UMS*/
static TUNERCONT_CURRENT_SERVICE_INFO f_current_service_info;

static void UmsDmTunerPluginGetURIDetailByInst(TUNERCONT_CURRENT_SERVICE_INFO *service_info,
                                                   uint32_t instance,
                                                   UMS_DM_TUNER_URI_TYPE *uri_type,
                                                   uint32_t *uri_instance);

/* DB client handle assigned by DB module for TUNER Container client */
#ifdef ENABLE_EMD_SUPPORT
static DBC_CLIENT_HANDLE f_tcont_db_handle;
#else
static SDBM_CLIENT_HANDLE f_tcont_db_handle;
#endif

extern ULONG f_tuner_container_id;

extern STATUS UMS_DM_MW_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT dest_buffer_len);
extern STATUS DvbStringLength(const UBYTE *string, USHORT *length);

/*******************************************************************************
 *  Function Name : TUNERContainerGetServiceRefByIndex
 *  Description   : Gets the service reference from the service index
 *
 *  Parameters    : [in]serv_search_info
 *                  [out]serv_ref
 *  Changes       :
 *  Returns       : OK if success else ERROR
 ******************************************************************************/
static STATUS TUNERContainerGetServiceRefByIndex(
        TUNERCONT_SERVICE_SEARCH_INFO *serv_search_info, SERVICE_REF *serv_ref)
{
    STATUS status = ERROR;
#ifndef ENABLE_EMD_SUPPORT
    LOCATOR serv_locator;

    status = SDBM_API_GetLocatorByIndex(f_tcont_db_handle, &serv_locator,
                serv_search_info->serv_index, serv_search_info->db_type);
    if (OK == status)
    {
        *serv_ref = serv_locator.loc.srv_ref;
    }
#else
    DP_GET_SERVICE_REF(serv_search_info->service_triplet, serv_ref);
    status = OK;
#endif
    return status;
}

/*******************************************************************************
 *  Function Name : TUNERContainerEPGServiceInfoForAlternateService
 *  Description   : Gets the alternate instance of the service
 *
 *  Parameters    : [in]*epg_serv_info
 *                  [out]*epg_serv_info_alternate
 *  Changes       :
 *  Returns       : OK if success else ERROR
 ******************************************************************************/
static STATUS TUNERContainerEPGServiceInfoForAlternateService(
            EPG_SERVICE_INFO *epg_serv_info,
            EPG_SERVICE_INFO *epg_serv_info_alternate)
{
    STATUS status = ERROR;

#ifdef ENABLE_EMD_SUPPORT
    status = (DP_API_STATUS_OK == DBS_API_GetEPGServiceInfoForAlternateService(
        &(epg_serv_info->serv_locator), epg_serv_info_alternate)) ? OK : ERROR;
#else
    status = SDBM_API_GetEPGServiceInfoByIndex(f_tcont_db_handle,
        epg_serv_info_alternate, epg_serv_info->hybrid_serv_info.alternate_index,
        SDBM_BATDB);
#endif
    return status;
}

/*******************************************************************************
 *  Function Name : IsServiceTypeAudio
 *  Description   : Checks if the service type is audio service type or not
 *
 *  Parameters    : [in]serv_type => The service type of the service which needs
 *                                   to be checked
 *  Changes       :
 *  Returns       : TRUE => If Audio service
 *                  FALSE => Not an audio service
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
 *  Function Name : IsServiceTypeAV
 *  Description   : Checks if the service type is audio/video service type or not
 *
 *  Parameters    : [in]serv_type => The service type of the service which needs
 *                                   to be checked
 *  Changes       :
 *  Returns       : TRUE => If Audio/Video service
 *                  FALSE => Not an audio/video service
 ******************************************************************************/
static BOOLEAN IsServiceTypeAV(UBYTE serv_type)
{
    BOOLEAN av_service = FALSE;
    if((serv_type == SRVC_TYPE_DIGITAL_TV)||
       (serv_type == SRVC_TYPE_MPEG2_HD_DIGITAL_TV)||
       (serv_type == SRVC_TYPE_AVC_SD_DIGITAL_TV)||
       (serv_type == SRVC_TYPE_AVC_HD_DIGITAL_TV)||
       (serv_type == SRVC_TYPE_3D_HD_DIGITAL_TV))
    {
        av_service = TRUE;
    }

    return av_service;
}

/*******************************************************************************
 *  Function Name : IsValidServiceType
 *  Description   : Checks if the service type is audio/video or audio service
 *                  *****Please Note*******
 *                  This function considers a service to be valid only if it is
 *                  either audio/video or audio service
 *
 *  Parameters    : [in]serv_type => The service type of the service which needs
 *                                   to be checked
 *  Changes       :
 *  Returns       : TRUE => If valid service
 *                  FALSE => Not valid service
 ******************************************************************************/
static BOOLEAN IsValidServiceType(UBYTE serv_type)
{
    BOOLEAN valid_service;

    valid_service = IsServiceTypeAudio(serv_type);
    if(valid_service == FALSE)
    {
        valid_service = IsServiceTypeAV(serv_type);
    }

    return valid_service;
}


/*******************************************************************************
 *  Function Name : IsSortableProperty
 *  Description   : Checks if the property is sortable or not for TUNER container
 *
 *  Parameters    : [in]prop => Tuner container property which needs to be checked
 *  Changes       :
 *  Returns       : TRUE => If sortable property
 *                  FALSE => Not sortable property
 ******************************************************************************/
static BOOLEAN IsSortableProperty(TUNERCONT_EVENT_PROPERTY prop)
{
    BOOLEAN is_sortable_prop = FALSE;

    switch(prop)
    {
        /*SDBM doesn't support any property which is sortable so always return FALSE.
          To implement if SDBM supports any sortable property*/
        default:
            break;
    }

    return is_sortable_prop;
}

/*******************************************************************************
 *
 *  Function Name : GetStringBasedonDeliveryType
 *  Description   : Get constant string from delivery type
 *
 *
 *  Parameters    : [in]delivery_type => delivery type
 *                  [in]buff_length => buffer length to copy
 *                  [out]pStr=> buffer pointer for the string
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void GetStringBasedonDeliveryType(UBYTE delivery_type, UBYTE *pStr, uint32_t buff_length)
{
    switch(delivery_type)
    {
        case SERVICE_DELIVERY_TYPE_SAT:
            snprintf((char *)pStr,buff_length,SERVICE_TYPE_SI);
            break;

        case SERVICE_DELIVERY_TYPE_IP:
            snprintf((char *)pStr,buff_length,SERVICE_TYPE_IP);
            break;

        default:
            break;
    }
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
static STATUS GetIfConstantString(TUNERCONT_EVENT_PROPERTY client_prop_id,uint32_t instance,UBYTE *pStr,uint32_t buff_length)
{
    STATUS status = OK;
    UBYTE delivery_type = SERVICE_DELIVERY_TYPE_NONE;
    UMS_DM_TUNER_URI_TYPE uri_type;
    uint32_t uri_instance;
	char iface_str_IpAddress[MAX_LEN_OF_IPV4_ADDRESS] = "";
#ifdef ENABLE_LIVE_STREAMING
    UMS_DM_TRANSCODER_CONFIG *transcoder_config;
#endif /* ENABLE_LIVE_STREAMING */

    TUNERCONT_FUNC_ENTRY();

    switch(client_prop_id)
    {
        /*String for upnp:class*/
        case TUNERCONT_EVENT_PROP_CLASS:
        {
            if(IsServiceTypeAudio(f_current_service_info.serv_info.epg_serv_info.serv_type) == TRUE)
            {
                snprintf((char *)pStr,buff_length,TUNERCONT_AUDIO_ITEM_CLASS);
            }
            else if(IsServiceTypeAV(f_current_service_info.serv_info.epg_serv_info.serv_type) == TRUE)
            {
                snprintf((char *)pStr,buff_length,TUNERCONT_VIDEO_ITEM_CLASS);
            }
            else
            {
                status = NOT_OK;
            }
            break;
        }
        /*String for res@protocolInfo*/
        case TUNERCONT_EVENT_PROP_RES_PROTOCOL_INFO:
        {

			UmsDmTunerPluginGetURIDetailByInst (&f_current_service_info,
                                                instance,
                                                &uri_type,
                                                &uri_instance);

            switch (uri_type)
            {
                case UMS_DM_TUNER_URI_TYPE_SERVICE:
                case UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE:

                    status = UPNP_MGR_GetIPv4AddressAsString(iface_str_IpAddress);

                    if(status == OK)
                    {
                        snprintf((char *)pStr,buff_length,RES_PROTOCOL_INFO,iface_str_IpAddress);
                    }
                break;

#ifdef ENABLE_LIVE_STREAMING

            case UMS_DM_TUNER_URI_TYPE_SERVICE_STREAMING:
            case UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE_STREAMING:

                transcoder_config = UMS_DM_GetTranscoderConfig();

                /* Forming the protocol info.  */
                snprintf((char *)
                        pStr,
                        buff_length,
                        RES_LIVE_STREAMING_PROTOCOL_PREFIX""\
                            RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_PN"=%s;"\
                                RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_OP"=00;"\
                                    RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_CI"=1;"\
                                        RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_FLAGS"=%08X"\
                                            RES_LIVE_STREAMING_PROTOCOL_DLNA_ORG_FLAGS_RESERVED_DATA,
                        transcoder_config->profiles[uri_instance].dlna_org_pn,
                        DLNA_ORG_LIVE_STREAMING_FLAG_TM_S);

                break;
#endif /* ENABLE_LIVE_STREAMING */

                default:
                    status = NOT_OK;
                    break;
            }
            break;
        }
        /*String for upnp:channelId@type. This property has two instances.
          First instance is of type "DIGITAL", Second type is "SI"
          These types are indicated in UPNP SRS spec*/
        case TUNERCONT_EVENT_PROP_SERVICE_ID_TYPE:
        {
            delivery_type = f_current_service_info.serv_info.epg_serv_info.hybrid_serv_info.delivery_type;
            if(instance == SERVICE_ID_INST_GET_SERVICE_REF)
            {
                GetStringBasedonDeliveryType(delivery_type,pStr, buff_length);
            }
            else if(instance == SERVICE_ID_INST_GET_SERVICE_NUMBER)
            {
                snprintf((char *)pStr,buff_length,SERVICE_TYPE_DIGITAL);
            }
            else if ((instance == SERVICE_ID_INST_GET_ALTERNATE_SERVICE_REF)
                    && (HYBRID_SERVICE == f_current_service_info.serv_info.epg_serv_info.hybrid_serv_info.delivery_type_mask))
            {
                /*Here we need to get alternate delivery type for alternate service ref*/
                delivery_type = (HYBRID_SERVICE & (~delivery_type));
                GetStringBasedonDeliveryType(delivery_type, pStr, buff_length);
            }
            else
            {
                status = NOT_OK;
            }
            break;
        }
        /*Default case handles all the properties whose value is not a constant string*/
        default:
        {
            status = NOT_OK;
            break;
        }
    }
    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : GetPropValueString
 *  Description   : Called to fetch property values from the global structure
 *                  'f_current_service_info' whose data type is string
 *
 *  Parameters    : [in]instance => The instance of the property
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [out]buff_length => The length of the buffer passed to store the data
 *                  [in]*pStr => The buffer where the data is returned
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS GetPropValueString(ULONG instance,TUNERCONT_EVENT_PROPERTY prop_id,ULONG buff_length,UBYTE *pStr)
{
    STATUS status = OK;
    EPG_SERVICE_INFO epg_serv_info = {{0}};
    TUNERCONT_CURRENT_SERVICE_INFO *service_info = NULL;
    USHORT dvbstrlen =0;
    char ip_address[MAX_LEN_OF_IPV4_ADDRESS] = "";
    UMS_DM_TUNER_URI_TYPE uri_type;
    uint32_t uri_instance;
#ifdef ENABLE_LIVE_STREAMING
    UMS_DM_TRANSCODER_CONFIG *transcode_config;

    transcode_config = UMS_DM_GetTranscoderConfig ();
#endif

    TUNERCONT_FUNC_ENTRY();

    service_info = &f_current_service_info;

    memset(pStr,0,buff_length);

    switch(prop_id)
    {
        case TUNERCONT_EVENT_PROP_SERVICE_NAME:
        case TUNERCONT_EVENT_PROP_TITLE:
        {
            DvbStringLength((const UBYTE *)service_info->serv_info.ex_dvb_serv_info.title, &dvbstrlen);
            if (UMS_DM_MW_ConvertEncTypeDVBToUTF8(pStr, (UBYTE *)service_info->serv_info.ex_dvb_serv_info.title,dvbstrlen, buff_length) != OK)
            {
                memcpy(pStr, (char *)service_info->serv_info.ex_dvb_serv_info.title,dvbstrlen );
            }
            break;
        }
        case TUNERCONT_EVENT_PROP_RES:
        {
            UmsDmTunerPluginGetURIDetailByInst(
                        service_info,
                        instance,
                        &uri_type,
                        &uri_instance);

                switch (uri_type)
                {
                    case UMS_DM_TUNER_URI_TYPE_SERVICE:
                    snprintf((char *)pStr,buff_length,"dvb://%04hX.%04hX.%04hX",
                                                      service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                                                      service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                                                      service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.service_id);
                        break;

                    case UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE:
                        if ((service_info->serv_info.epg_serv_info.hybrid_serv_info.delivery_type_mask==HYBRID_SERVICE)
                                && (OK == TUNERContainerEPGServiceInfoForAlternateService(
                                                            &(service_info->serv_info.epg_serv_info),
                                                            &epg_serv_info)))
                    {
                        snprintf((char *)pStr,buff_length,"dvb://%04hX.%04hX.%04hX",
                                                          epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                                                          epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                                                          epg_serv_info.serv_locator.loc.srv_ref.service_id);
                    }
                        break;

#ifdef ENABLE_LIVE_STREAMING
                    case UMS_DM_TUNER_URI_TYPE_SERVICE_STREAMING:
                    UPNP_MGR_GetIPv4AddressAsString(ip_address);

                    snprintf((char *)pStr,
                                buff_length,
                                        "http://""%s:%u/%s/CHAN:%d:%d:%d:%s.ts",
                                ip_address,
                                        (unsigned int)transcode_config->content_live_streaming.port_no,
                                         (char*)transcode_config->content_live_streaming.uri_prefix,
                                 service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                                 service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                                         service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.service_id,
                                         transcode_config->profiles[uri_instance].profile_name);

                        break;

                    case UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE_STREAMING:
                        if((service_info->serv_info.epg_serv_info.hybrid_serv_info.delivery_type_mask==HYBRID_SERVICE)
                                && (OK == TUNERContainerEPGServiceInfoForAlternateService(
                                                            &(service_info->serv_info.epg_serv_info),
                                                            &epg_serv_info)))
                    {
                        UPNP_MGR_GetIPv4AddressAsString(ip_address);

                        snprintf((char *)pStr,
                                    buff_length,
                                        "http://""%s:%u/%s/CHAN:%d:%d:%d:%s.ts",
                                    ip_address,
                                        (unsigned int)transcode_config->content_live_streaming.port_no,
                                         (char*)transcode_config->content_live_streaming.uri_prefix,
                                        epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                                        epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                                            epg_serv_info.serv_locator.loc.srv_ref.service_id,
                                            transcode_config->profiles[uri_instance].profile_name);
                    }
                        break;
#endif /*ENABLE_LIVE_STREAMING*/

                    default:
                          status = NOT_OK;
                        break;

                    }

            break;
        }
        case TUNERCONT_EVENT_PROP_SUB_GENRE:
        case TUNERCONT_EVENT_PROP_FLAGS:
        case TUNERCONT_EVENT_PROP_SERVICE_FLAGS:
        {
            pStr[0] = '\0';  /*Empty String*/
            break;
        }
        case TUNERCONT_EVENT_PROP_SFLAGS_MANUALLY_ADDED:
        {
            snprintf((char *)pStr, buff_length,
                IS_ONS_SERVICE(service_info->serv_search_info) ? PROP_VALUE_TRUE : PROP_VALUE_FALSE);
            break;
        }
        case TUNERCONT_EVENT_PROP_SFLAGS_IN_BOUQUET:
        {
            snprintf((char *)pStr, buff_length,
                IS_BAT_SERVICE(service_info->serv_search_info) ? PROP_VALUE_TRUE : PROP_VALUE_FALSE);
            break;
        }
        case TUNERCONT_EVENT_PROP_SFLAGS_HAS_CA:
        {
            snprintf((char *)pStr,buff_length,(service_info->serv_info.epg_serv_info.serv_info.free_ca_mode == 1)?PROP_VALUE_TRUE:PROP_VALUE_FALSE);
            break;
        }
        default:
        {
            status = NOT_OK;
            break;
        }
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : GetPropValueShort
 *  Description   : Called to fetch property values from the global structure
 *                  'f_current_service_info' whose data type is short
 *
 *  Parameters    : [in]instance => The instance of the property
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [out]*pVal => The value of the property is returned here
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS GetPropValueShort(ULONG instance,TUNERCONT_EVENT_PROPERTY prop_id,USHORT *pVal)
{
    STATUS status = NOT_OK;
    TUNERCONT_SERVICE_INFO *service_info = NULL;
    TUNERCONT_FUNC_ENTRY();

    service_info = &f_current_service_info.serv_info;
    switch(prop_id)
    {
        case TUNERCONT_EVENT_PROP_SERVICE_NUMBER:
        {
            *pVal = service_info->epg_serv_info.actual_channel_num;
            status = OK;
            break;
        }
        default:
        {
            break;
        }
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : GetPropValueLong
 *  Description   : Called to fetch property values from the global structure
 *                  'f_current_service_info' whose data type is long
 *
 *  Parameters    : [in]instance => The instance of the property
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [out]*pVal => The value of the property is returned here
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS GetPropValueLong(ULONG instance,TUNERCONT_EVENT_PROPERTY prop_id,ULONG *pVal)
{
    STATUS status = NOT_OK;
    TUNERCONT_SERVICE_INFO *service_info = NULL;
    TUNERCONT_FUNC_ENTRY();

    service_info = &f_current_service_info.serv_info;
    switch(prop_id)
    {
        case TUNERCONT_EVENT_PROP_GENRE:
        {
            if(instance <= service_info->epg_serv_info.service_genre.genre_list_size)
            {
                *pVal = service_info->epg_serv_info.service_genre.genre_list[instance];
                status = OK;
            }
            break;
        }
        default:
        {
            break;
        }
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : GetPropValueByte
 *  Description   : Called to fetch property values from the global structure
 *                  'f_current_service_info' whose data type is byte
 *
 *  Parameters    : [in] instance => The instance of the property
 *                  [in] prop_id => The property for which value needs to be fetched
 *                  [out]*pVal => The value of the property is returned here
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS GetPropValueByte(ULONG instance,TUNERCONT_EVENT_PROPERTY prop_id,UBYTE *pVal)
{
    STATUS status = NOT_OK;
    TUNERCONT_SERVICE_INFO *service_info = NULL;

    TUNERCONT_FUNC_ENTRY();

    service_info = &f_current_service_info.serv_info;
    switch(prop_id)
    {
        case TUNERCONT_EVENT_PROP_FLAGS_HD:
        {
            *pVal = 0u;
            if((service_info->epg_serv_info.serv_type == SRVC_TYPE_MPEG2_HD_DIGITAL_TV)||
               (service_info->epg_serv_info.serv_type == SRVC_TYPE_AVC_HD_DIGITAL_TV)||
               (service_info->epg_serv_info.serv_type == SRVC_TYPE_3D_HD_DIGITAL_TV))
            {
                *pVal = 1u;
            }
            status = OK;
            break;
        }
        default:
        {
            break;
        }
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ConvertUpnpDataFormatToServRef
 *  Description   : Converts Upnp ChannelId format to SERVICE_REF structure
 *
 *  Parameters    : [in]*data => The UPNP event id value
 *                  [out]*serv_ref => Converted service reference
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void ConvertUpnpDataFormatToServRef(_in_ UBYTE *data,_out_ SERVICE_REF *serv_ref)
{
    TUNERCONT_FUNC_ENTRY();

    sscanf((char *)data,"%hu%*[,.]%hu%*[,.]%hu",&serv_ref->original_network_id,&serv_ref->transport_stream_id,&serv_ref->service_id);

    TUNERCONT_FUNC_EXIT(OK);
}

/*Defination of callbacks for fetching item properties*/
/*******************************************************************************
 *  Function Name : TUNERContainer_GetNumOfPropertyInst
 *  Description   : Returns the number of instances present for the given property
 *
 *  Parameters    : [in] *client_prop_id => The property id for which the number of instances is enquired
 *                  [in] object => The handle of the object for which the property detail is enquired
 *                  [in] *priv => The private data which is passed to UMS while registering item properties
 *                  [out]*num_prop_inst => Number of instances for the given property is returned
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetNumOfPropertyInst(void *client_prop_id,UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t *num_prop_inst)
{
#ifdef ENABLE_LIVE_STREAMING
    UMS_DM_TRANSCODER_CONFIG    *transcoder_config;
#endif

    TUNERCONT_FUNC_ENTRY();

    /*upnp:channelID is mulitvalued and has 2 instances and hybrid service has 3 instances*/
    if(*(TUNERCONT_EVENT_PROPERTY *)client_prop_id == TUNERCONT_EVENT_PROP_SERVICE_ID)
    {
        if (HYBRID_SERVICE == f_current_service_info.serv_info.epg_serv_info.hybrid_serv_info.delivery_type_mask)
        {
            *num_prop_inst = 3u;
        }
        else
        {
            *num_prop_inst = 2u;
        }
    }
    /*vx:X_genre is multivalued*/
    else if(*(TUNERCONT_EVENT_PROPERTY *)client_prop_id == TUNERCONT_EVENT_PROP_GENRE)
    {
        *num_prop_inst = f_current_service_info.serv_info.epg_serv_info.service_genre.genre_list_size;
    }
    else if (*(TUNERCONT_EVENT_PROPERTY *)client_prop_id == TUNERCONT_EVENT_PROP_RES)
    {

        if (HYBRID_SERVICE == f_current_service_info.serv_info.epg_serv_info.hybrid_serv_info.delivery_type_mask)
        {
            *num_prop_inst = 2u;
        }
        else
        {
            *num_prop_inst= 1u;
        }

#ifdef ENABLE_LIVE_STREAMING
        transcoder_config = UMS_DM_GetTranscoderConfig();

        *num_prop_inst += ((*num_prop_inst) * transcoder_config->num_profiles);
#endif
    }
    /*Rest all the properties have only single instance*/
    else
    {
        *num_prop_inst = 1u;
    }

    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop Id: %d, Num of inst: %d",
                                                                 *(TUNERCONT_EVENT_PROPERTY *)client_prop_id,*num_prop_inst));
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);

    return UMS_CDS_CB_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetPropertyString
 *  Description   : Called to fetch the value of every property whose value is of
 *                  type string
 *
 *  Parameters    : [in] *client_prop_id => The property id for which the number of instances is enquired
 *                  [in] instance => The instance of the property
 *                  [in] object => The object handle for which the property value is enquired
 *                  [out]*prop_value_buffer => The buffer where the property value needs to be returned
 *                  [in] buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetPropertyString(void *client_prop_id,uint32_t instance,
                                               UMS_CDS_OBJECT_HANDLE object,void *priv,
                                               uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    STATUS status;

    TUNERCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1)&&(object != 0)&&
       (memcmp((TUNERCONT_SERVICE_SEARCH_INFO *)object,&f_current_service_info.serv_search_info,
                                                        sizeof(TUNERCONT_SERVICE_SEARCH_INFO)) == SERVICE_MATCHED))
    {
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop Id: %d,Instance: %d",
                                                                     *(TUNERCONT_EVENT_PROPERTY *)client_prop_id,instance));

        status = GetIfConstantString(*(TUNERCONT_EVENT_PROPERTY *)client_prop_id,instance,prop_value_buffer,buffer_length);

        if(status != OK)
        {
            /*If the property value is not a constant string, the value will be fetched by EITDB*/
            status = GetPropValueString(instance,*(TUNERCONT_EVENT_PROPERTY *)client_prop_id,buffer_length,prop_value_buffer);
        }
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop value: %s",prop_value_buffer));
        sys_status = (status == OK)?UMS_CDS_CB_STATUS_OK:UMS_CDS_CB_STATUS_FAILED;
    }
    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetServiceID
 *  Description   : Called to fetch the value of property 'upnp:channelID'.
 *                  "Channel" in UPNP term is synonymous to "Service" in DVB.
 *                  Format is according to UPNP spec.This property is multivalued
 *
 *  Parameters    : [in] *client_prop_id => The property id for which the number of instances is enquired
 *                  [in] instance => The instance of the property
 *                  [in] object => The object handle for which the property value is enquired
 *                  [in] *priv => Private data passed to the plugin (Currently unused)
 *                  [out]*prop_value_buffer => The buffer where the property value needs to be returned
 *                  [in] buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetServiceID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                          uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    TUNERCONT_SERVICE_INFO *service_info;
    EPG_SERVICE_INFO epg_serv_info = {{0}};
    TUNERCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1)&&(object != 0)&&
       (memcmp((TUNERCONT_SERVICE_SEARCH_INFO *)object,&f_current_service_info.serv_search_info,
                                                        sizeof(TUNERCONT_SERVICE_SEARCH_INFO)) == SERVICE_MATCHED))
    {
        service_info = &f_current_service_info.serv_info;
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop Id: %d,Instance: %d",
                                                                     *(TUNERCONT_EVENT_PROPERTY *)client_prop_id,instance));
        /*Get the value for type "DIGITAL"*/
        if(instance == SERVICE_ID_INST_GET_SERVICE_NUMBER)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hu,0",service_info->epg_serv_info.actual_channel_num);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
        /*Get the value for type "SI"*/
        else if(instance == SERVICE_ID_INST_GET_SERVICE_REF)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hu,%hu,%hu",
                                                    service_info->epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                                                    service_info->epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                                                    service_info->epg_serv_info.serv_locator.loc.srv_ref.service_id);

            sys_status = UMS_CDS_CB_STATUS_OK;
        }
        else if (instance == SERVICE_ID_INST_GET_ALTERNATE_SERVICE_REF)
        {
            if (OK == TUNERContainerEPGServiceInfoForAlternateService(&(service_info->epg_serv_info), &epg_serv_info))
            {
                snprintf((char*)prop_value_buffer,buffer_length,"%hu,%hu,%hu",
                                                epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                                                epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                                                epg_serv_info.serv_locator.loc.srv_ref.service_id);
                sys_status = UMS_CDS_CB_STATUS_OK;
            }
        }
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop value: %s",prop_value_buffer));
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : TUNERContainer_GetPropertyByte
 *  Description   : Called to fetch the value of every property whose value is of type byte
 *
 *  Parameters    : [in]*client_prop_id => The property id for which the number of instances is enquired
 *                  [in]instance => The instance of the property
 *                  [in]object => The object handle for which the property value is enquired
 *                  [out]*prop_value_buffer => The buffer where the property value needs to be returned
 *                  [in]buffer_length => Length of the buffer 'prop_value_buffer' provided
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetPropertyByte(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;;
    STATUS status;
    UBYTE value;

    TUNERCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1)&&(object != 0)&&
       (memcmp((TUNERCONT_SERVICE_SEARCH_INFO *)object,&f_current_service_info.serv_search_info,
                                                       sizeof(TUNERCONT_SERVICE_SEARCH_INFO)) == SERVICE_MATCHED))
    {
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop Id: %d,Instance: %d",
                                                             *(TUNERCONT_EVENT_PROPERTY *)client_prop_id,instance));

        status = GetPropValueByte(instance,*(TUNERCONT_EVENT_PROPERTY *)client_prop_id,&value);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hhu",value);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop value: %s",prop_value_buffer));
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : TUNERContainer_GetPropertyShort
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
SYSTEM_STATUS TUNERContainer_GetPropertyShort(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                              uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;;
    STATUS status;
    USHORT value;

    TUNERCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1)&&(object != 0)&&
       (memcmp((TUNERCONT_SERVICE_SEARCH_INFO *)object,&f_current_service_info.serv_search_info,
                                                                        sizeof(TUNERCONT_SERVICE_SEARCH_INFO)) == SERVICE_MATCHED))
    {
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop Id: %d,Instance: %d",
                                                                     *(TUNERCONT_EVENT_PROPERTY *)client_prop_id,instance));

        status = GetPropValueShort(instance,*(TUNERCONT_EVENT_PROPERTY *)client_prop_id,&value);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%hu",value);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop value: %s",prop_value_buffer));
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : TUNERContainer_GetPropertyInteger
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
SYSTEM_STATUS TUNERContainer_GetPropertyInteger(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                               uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;;
    STATUS status;
    ULONG value;

    TUNERCONT_FUNC_ENTRY();

    if((client_prop_id != NULL)&&(prop_value_buffer != NULL)&&(buffer_length > 1)&&(object != 0)&&
       (memcmp((TUNERCONT_SERVICE_SEARCH_INFO *)object,&f_current_service_info.serv_search_info,
                                                                        sizeof(TUNERCONT_SERVICE_SEARCH_INFO)) == SERVICE_MATCHED))
    {
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop Id: %d,Instance: %d",
                                                                     *(TUNERCONT_EVENT_PROPERTY *)client_prop_id,instance));

        status = GetPropValueLong(instance,*(TUNERCONT_EVENT_PROPERTY *)client_prop_id,&value);
        if(status == OK)
        {
            snprintf((char *)prop_value_buffer,buffer_length,"%lu",value);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Prop value: %s",prop_value_buffer));
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  CQ 1482892
 *  Function Name : TUNERContainer_ContGetNumOfPropertyInst
 *  Description   : Returns the number of instances present for the given property for TUNER container
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  object => The handle of the object for which the property detail is enquired
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  *num_prop_inst => Number of instances for the given property is returned
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/

SYSTEM_STATUS TUNERContainer_ContGetNumOfPropertyInst(void *client_prop_id,
                                     UMS_CDS_OBJECT_HANDLE object,void *priv,
                                     uint32_t *num_prop_inst)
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
 *  CQ 1482892
 *  Function Name : TUNERContainer_ReadContProp
 *  Description   : Called to fetch the value of PVR container properties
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

SYSTEM_STATUS TUNERContainer_ReadContProp(void *client_prop_id,
                                        uint32_t instance,
                                        UMS_CDS_OBJECT_HANDLE object,
                                        void *priv,
                                        uint8_t *prop_value_buffer,
                                        uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    TUNERCONT_CLIENT_CONT_PROP_DETAILS *prop_table_entry = NULL;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer) && (buffer_length > 0))
    {
        sys_status = UMS_CDS_CB_STATUS_OK;

        prop_table_entry = (TUNERCONT_CLIENT_CONT_PROP_DETAILS *)client_prop_id;

        switch(prop_table_entry->global_table_prop_id)
        {
            case PROP_INDEX_TITLE:
            {
                snprintf((char *)prop_value_buffer,buffer_length,TUNERCONT_NAME);
            }
            break;

            case PROP_INDEX_CLASS:
            {
                snprintf((char *)prop_value_buffer,buffer_length,TUNERCONT_UPNP_CLASS);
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
 *  Function Name : TUNERContainer_BrowseStart
 *  Description   : To notify the underlying database about starting of browse action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void TUNERContainer_BrowseStart(void *priv)
{
    TUNERCONT_FUNC_ENTRY();
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : TUNERContainer_SearchStart
 *  Description   : To notify the underlying database about starting of search action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void TUNERContainer_SearchStart(void *priv)
{
    TUNERCONT_FUNC_ENTRY();
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : TUNERContainer_BrowseEnd
 *  Description   : To notify the underlying database about end of browse action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void TUNERContainer_BrowseEnd(void *priv)
{
    TUNERCONT_FUNC_ENTRY();
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : TUNERContainer_SearchEnd
 *  Description   : To notify the underlying database about end of search action.
 *                  Currently not used
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                  item properties
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void TUNERContainer_SearchEnd(void *priv)
{
    TUNERCONT_FUNC_ENTRY();
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : TUNERContainer_IsDbAvailable
 *  Description   : Returns if the underlying database is available for query
 *
 *  Parameters    : *priv => The private data which is passed to UMS while registering
 *                           item properties
 *                  *db_is_available => database is available or not
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_IsDbAvailable(void *priv,bool *db_is_available)
{
    TUNERCONT_FUNC_ENTRY();
    *db_is_available = true;
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
    return UMS_CDS_CB_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : AllocateSortOrder
 *  Description   : Allocates the sort order handle
 *
 *  Parameters    : [in]*sort_criteria => The sort criteria
 *  Changes       :
 *  Returns       : Valid sort order handle else NULL if no free sort order handle
 ******************************************************************************/
static PLUGIN_RESOURCE_DATA *AllocateSortOrder(const struct UMS_CDS_SortCriteria *sort_criteria)
{
    STATUS status = NOT_OK;
    PLUGIN_RESOURCE_DATA *tcont_sort_order = NULL;
    status = PluginGetResource(TYPE_SORT_ORDER,&tcont_sort_order);
    if(status == OK)
    {
        tcont_sort_order->data = UPNP_MGR_MemoryAllocate(sort_criteria->num_criterion * sizeof(LIST_SORT_CRITERIA));
        if(tcont_sort_order->data == NULL)
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to get memory for sort order"));
            PluginFreeResource(TYPE_SORT_ORDER,tcont_sort_order);
            tcont_sort_order = NULL;
        }
    }
    else
    {
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to get a free sort order"));
    }

    return tcont_sort_order;
}

/*******************************************************************************
 *  Function Name : AssignSortCriteriaToSortOrder
 *  Description   : Assigns the sort params to the sort order handle obtained in
 *                  AllocateSortOrder
 *
 *  Parameters    : [in] sort_criteria => The sort criteria
 *                  [out]tcont_sort_order => Sort order handle
 *  Changes       :
 *  Returns       : TRUE => If the assignment is success else FALSE.
 ******************************************************************************/
static BOOLEAN AssignSortCriteriaToSortOrder(const struct UMS_CDS_SortCriteria *sort_criteria,PLUGIN_RESOURCE_DATA *tcont_sort_order)
{
    BOOLEAN sort_criteria_valid = FALSE;
    LIST_SORT_CRITERIA *sdbm_sort_criteria = NULL;
    uint32_t sort_criteria_idx = 0;
    TUNERCONT_EVENT_PROPERTY *client_prop_id = NULL;
    LIST_SORT_TYPE sdbm_sort_type = LIST_SORT_TYPE_NONE;

    tcont_sort_order->num_of_data_units = sort_criteria->num_criterion;
    sdbm_sort_criteria = (LIST_SORT_CRITERIA *)tcont_sort_order->data;

    /*Copy the sort criterias into EITDB sort order by checking if the property is sortable or not.
      If a wrong sort criteria is given the sort criteria will be invalid*/
    for(sort_criteria_idx = 0;sort_criteria_idx < sort_criteria->num_criterion;sort_criteria_idx++)
    {
        /* CQ 1482892  */
        UMS_CDS_UmsPropToItemProp(TUNERContainer_GetItemType(),
                                  sort_criteria->criterion[sort_criteria_idx].ums_prop_id,
                                  (void **)&client_prop_id);

        if(NULL != client_prop_id)
        {
            sort_criteria_valid = IsSortableProperty(*client_prop_id);
            if(sort_criteria_valid == TRUE)
            {
                /*TODO: To convert the client prop id to sdbm sort type*/
                sdbm_sort_criteria->type = sdbm_sort_type;

                sdbm_sort_criteria->order = (sort_criteria->criterion[sort_criteria_idx].ascending == true)?
                                            LIST_SORT_ORDER_ASCENDING:
                                            LIST_SORT_ORDER_DESCENDING;
                sdbm_sort_criteria++;

                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"SDBM sort type id: %d",sdbm_sort_type));
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"SDBM sort order: %d",sdbm_sort_criteria->order));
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
    return sort_criteria_valid;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_SortCriteriaToSortOrder
 *  Description   : Convert a sort criteria to a sort order. The sort order will
 *                  be used in TUNERContainer_GetList for sorting
 *
 *  Parameters    : *sort_criteria => The sort criteria to convert
 *                  *priv => The private data which is passed to UMS while registering
 *                           item properties
 *                  object_filter => search filter to be associated with the sort order
 *                  *sort_order => The sort handle returned to caller
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 *                  UMS_CDS_CB_STATUS_INVALID_SORT => Unsupported sort criteria
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_SortCriteriaToSortOrder(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                     void *priv,UMS_CDS_FILTER_HANDLE object_filter,
                                                     UMS_CDS_SORT_ORDER *sort_order)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    BOOLEAN sort_criteria_valid = FALSE;
    PLUGIN_RESOURCE_DATA *tcont_sort_order = NULL;

    TUNERCONT_FUNC_ENTRY();

    if((sort_criteria == NULL)||(sort_order == NULL))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    /*TODO: To check with SDBM how many number of sort crtierias supported simultaneously in a filter*/
    else if(sort_criteria->num_criterion != 0)
    {
        tcont_sort_order = AllocateSortOrder(sort_criteria);
        if(tcont_sort_order != NULL)
        {
            /*Assign the sort criteria to sort order*/
            sort_criteria_valid = AssignSortCriteriaToSortOrder(sort_criteria,tcont_sort_order);

            if(sort_criteria_valid == TRUE)
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sort criteria is valid"));
                /*Pass the sort order handle to UMS*/
                *sort_order = (UMS_CDS_SORT_ORDER)tcont_sort_order;
                sys_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid sort criteria"));
                PluginFreeResource(TYPE_SORT_ORDER,tcont_sort_order);
                sys_status = UMS_CDS_CB_STATUS_INVALID_SORT;
            }
        }
        else
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to get memory for sort order"));
        }
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : TUNERContainer_FreeSortOrder
 *  Description   : Frees an earlier acquired sort order
 *
 *  Parameters    : sort_order => The sort order to free
 *                  *priv => The private data which is passed to UMS while registering
 *                           item properties
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failed to free sort order
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_FreeSortOrder(UMS_CDS_SORT_ORDER sort_order,void *priv)
{
    STATUS status;
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    PLUGIN_RESOURCE_DATA *sort_order_handle = (PLUGIN_RESOURCE_DATA *)sort_order;

    TUNERCONT_FUNC_ENTRY();

    if(sort_order_handle != NULL)
    {
        status = PluginFreeResource(TYPE_SORT_ORDER,sort_order_handle);
        if(status == OK)
        {
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    else
    {
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Null sort order handle"));
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

#ifndef ENABLE_EMD_SUPPORT
/*******************************************************************************
 *  Function Name : AddSearchResultToResultList
 *  Description   : Adds the searched service indexes to the final reult list based
 *                  on start_index,req_num_items.
 *
 *  Parameters    : [in]sdbm_search_list => Search Result List provided by SDBM
 *                  [in]sdbm_db_type => Which db the search was performed on
 *                  [in]req_num_items => The required number of items in the result list
 *                  [in-out] start_index => The start index from which the results
 *                                          in the sdbm search list should be considered
 *                  [out]actual_num_items = > Actual num of results in the result list
 *                  [out]total_num_items => Total num of items found for the search query
 *                  [out]search_result_List => Final Result list where service indexes
 *                                             are updated
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void AddSearchResultToResultList(SDBM_FILTERED_LIST *sdbm_search_list,SDBM_DB_TYPE sdbm_db_type,uint32_t req_num_items,
                                        uint32_t *start_index,uint32_t *actual_num_items,uint32_t *total_num_items,
                                        TUNERCONT_SERVICE_SEARCH_INFO **search_result_list)
{
    USHORT *total_result_cache_index = NULL;
    ULONG valid_results_in_db = 0;

    /*Get the total number of items found for the search*/
    *total_num_items += sdbm_search_list->num_services;

    if((*start_index < *total_num_items)&&(*actual_num_items < req_num_items))
    {
        /*Start index needs to be modified here for the mentioned scenario
          1. The first set of number of search results returns less than start_index
          2. In the second set of search results the total num of results bypassed the start index,
             now the start_index should be modifed accoding to the second set search results */
        if(*start_index > 0)
        {
            *start_index -= (*total_num_items - sdbm_search_list->num_services);
        }
        /*Required results fall under the found results so advance to the first required result*/
        total_result_cache_index = sdbm_search_list->cache_index + *start_index;

        /*Calculate the number of results which can be taken from the above search result*/
        valid_results_in_db = sdbm_search_list->num_services - *start_index;
        if((req_num_items - *actual_num_items) < valid_results_in_db)
        {
            valid_results_in_db = req_num_items - *actual_num_items;
        }
        *actual_num_items += valid_results_in_db;
        while(valid_results_in_db--)
        {
            (*search_result_list)->serv_index = *total_result_cache_index++;
            (*search_result_list)->db_type = sdbm_db_type;
            (*search_result_list)++;
        }
        /*Start index is reset here, as once the total number of items found are greater than the
          start index, for the following dbs search results all the results fall after the start
          index*/
        *start_index = 0;
    }
}

/*********************************************************************************
 *  Function Name : GetDBTypeToSearch
 *  Description   : Decides the SDBM db type to search in from the Tuner container
 *                  search DB enmus filled from the search query/default
 *
 *  Parameters    : [in] dbs_to_search => Bitmask containing the DBs to search in
 *                  [in-out]db_type => It takes the last DB found in dbs_to_search
 *                                     and updates it with the next DB found in
 *                                     dbs_to_search
 *
 *                  [Important]
 *                  When this function is called for the first time the value for
 *                  '*db_type' should be specified as TUNERCONT_INVALID_DB_TYPE.
 *                  Subsequent calls to this function should give the same value
 *                  of db_type as returned from this function in the previous call
 *
 *
 *  Changes       :
 *  Returns       : OK => Success, NOT_OK => Failure
 ******************************************************************************/
static STATUS GetDBTypeToSearch(TUNERCONT_SEARCH_DBS dbs_to_search,SDBM_DB_TYPE *db_type)
{
    STATUS status = NOT_OK;
    UBYTE db_check_mask = 0x01;
    UBYTE db_found = 0;

    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"dbs_to_search: %X, last db_type found: %d",dbs_to_search,*db_type));

    *db_type = (*db_type == TUNERCONT_INVALID_DB_TYPE)?0:(*db_type + 1);

    db_check_mask <<= *db_type;

    while(db_check_mask)
    {
        if((db_found = (dbs_to_search & db_check_mask)) != 0)
        {
            status = OK;
            switch(db_found)
            {
                case SEARCH_IN_SDBM_BATDB:
                {
                    *db_type = SDBM_BATDB;
                    break;
                }
                case SEARCH_IN_SDBM_ONSDB:
                {
                    *db_type = SDBM_ONSDB;
                    break;
                }
                case SEARCH_IN_SDBM_BLKDB:
                {
                    *db_type = SDBM_BLKDB;
                    break;
                }
                case SEARCH_IN_SDBM_FAVDB:
                {
                    *db_type = SDBM_FAVDB;
                    break;
                }
                case SEARCH_IN_SDBM_SKCHDB:
                {
                    *db_type = SDBM_SKCHDB;
                    break;
                }
                default:
                    break;
            }
            break;
        }
        else
        {
            db_check_mask <<= 1;
            while((db_check_mask != 0) && ((dbs_to_search & db_check_mask) == 0))
            {
                db_check_mask <<= 1;
            }
        }
    }
    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Return status: %d, db_type found: %d",status,*db_type));
    return status;
}

/*********************************************************************************
 *  Function Name : ServRefBasedSearch
 *  Description   : Performs a search based on Serv Ref using SDBM prop specific APIs
 *
 *  Parameters    : [in] serv_ref => The service reference to search for
 *                  [out]is_serv_found => Final Result list where search
 *                                             results are updated
 *                  [out]serv_idx_in_db => The index of the service in db
 *                  [in] db => The database to search in
 *  Changes       :
 *  Returns       : OK => Success, NOT_OK => Failure
 ******************************************************************************/
static STATUS ServRefBasedSearch(void *serv_ref,BOOLEAN *is_serv_found,USHORT *serv_idx_in_db,SDBM_DB_TYPE db_type)
{
    STATUS status = NOT_OK;
    LOCATOR serv_locator;

    memcpy(&serv_locator.loc.srv_ref,serv_ref,sizeof(SERVICE_REF));

    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Searching for service <%hu,%hu,%hu>",
                                                                 serv_locator.loc.srv_ref.original_network_id,
                                                                 serv_locator.loc.srv_ref.transport_stream_id,
                                                                 serv_locator.loc.srv_ref.service_id));

    status = SDBM_API_IsServiceRefIsInDb(f_tcont_db_handle, &serv_locator,
                    is_serv_found, serv_idx_in_db, db_type);

    return status;
}

/*********************************************************************************
 *  Function Name : LCNBasedSearch
 *  Description   : Performs a search based on LCN using SDBM prop specific APIs
 *
 *  Parameters    : [in] pseudo_ch_num => The channel number to search for
 *                  [out]is_serv_found => Final Result list where search
 *                                             results are updated
 *                  [out]serv_idx_in_db => The index of the service in db
 *                  [in] db => The database to search in
 *  Changes       :
 *  Returns       : OK => Success, NOT_OK => Failure
 ******************************************************************************/
static STATUS LCNBasedSearch(void *pseudo_ch_num,BOOLEAN *is_serv_found,USHORT *serv_idx_in_db,SDBM_DB_TYPE db_type)
{
    STATUS status = NOT_OK;
    USHORT pcn_to_search = (USHORT)(*((ULONG *)pseudo_ch_num));

    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Searching for service LCN: %hu",pcn_to_search));

    status = SDBM_API_CheckIfPseudoChIsInDb(f_tcont_db_handle, pcn_to_search,
        is_serv_found,serv_idx_in_db,FALSE,db_type);

    return status;
}

/*********************************************************************************
 *  Function Name : MapFilterTypeToSearchFunction
 *  Description   : Maps the search filter type to specific search functions. This
 *                  is required as SDBM exposes specific search functions for specific
 *                  properties
 *
 *  Parameters    : [in] filter_type => Search filter type
 *                  [out]search_func => Search function to be used for performing the search
 *                  [out]data_unit_size => Size of a single search filter data
 *  Changes       :
 *  Returns       : OK => Success, NOT_OK => Failure
 ******************************************************************************/
static STATUS MapFilterTypeToSearchFunction(TUNERCONT_SEARCH_FILTER_TYPE filter_type,PropBasedSearchFunc *search_func,ULONG *data_unit_size)
{
    STATUS status = OK;

    switch(filter_type)
    {
        case TYPE_GENERIC_FILTER_SERV_REF:
        {
            *data_unit_size = sizeof(SERVICE_REF);
            *search_func = ServRefBasedSearch;
            break;
        }
        case TYPE_GENERIC_FILTER_LCN:
        {
            *data_unit_size = sizeof(ULONG);
            *search_func = LCNBasedSearch;
            break;
        }
        default:
        {
            status = NOT_OK;
            break;
        }
    }
    return status;
}
#else
/*******************************************************************************
 *  Function Name : IsServiceFilterMatches
 *  Description   : Checks if the service is part of the filter criteria specified
 *
 *  Parameters    : [in]serv_idx_in_db => Display order field in DB
 *  Changes       :
 *  Returns       : TRUE => If filter matches
 *                  FALSE => If filter not matches
 ******************************************************************************/
static BOOLEAN IsServiceFilterMatches(USHORT serv_idx_in_db,
            TUNERCONT_SEARCH_DBS dbs_to_search)
{
    BOOLEAN filter_matches = FALSE;

    if (SEARCH_IN_SDBM_BATDB & dbs_to_search)
    {
        filter_matches = (serv_idx_in_db < ONS_DISPLAY_ORDER_START) ? TRUE : FALSE;
        if ((FALSE == filter_matches) && (SEARCH_IN_SDBM_ONSDB & dbs_to_search))
        {
            filter_matches = (serv_idx_in_db >= ONS_DISPLAY_ORDER_START) ? TRUE : FALSE;
        }
    }
    else if (SEARCH_IN_SDBM_ONSDB & dbs_to_search)
    {
        filter_matches = (serv_idx_in_db >= ONS_DISPLAY_ORDER_START) ? TRUE : FALSE;
    }
    return filter_matches;
}

/*******************************************************************************
 *  Function Name : AddSearchResultToResultList
 *  Description   : Adds the searched service triplet to the final result list.
 *
 *  Parameters    : [in]dbs_search_list => Search Result List provided by EMD
 *                  [out]actual_num_items = > Actual num of results in the result list
 *                  [out]search_result_List => Final Result list where service indexes
 *                                             are updated
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void AddSearchResultToResultList(DBS_FILTERED_LIST *dbs_search_list,uint32_t *actual_num_items,
                                        TUNERCONT_SERVICE_SEARCH_INFO **search_result_list)
{
    unsigned long long *serv_tripet_list = dbs_search_list->service_triplet;
    USHORT *serv_index_list = dbs_search_list->service_index;
    USHORT service_index;

    for (service_index = 0; service_index < *actual_num_items;
            service_index ++, (*search_result_list)++)
    {
        (*search_result_list)->serv_index = *serv_index_list ++;
        (*search_result_list)->service_triplet = *serv_tripet_list ++;
    }
}
#endif

/*********************************************************************************
 *  Function Name : PerformServiceListBasedSearch
 *  Description   : Performs a search using the SDBM EPG Service List filter
 *
 *  Parameters    : [in]search_filter => Search filter having the search criteria
 *                  [out]search_result_List => Final Result list where search
 *                                             results are updated
 *                  [in]req_num_items => The required number of items in the result list
 *                  [in]start_index => The start index from which the results in the sdbm search
 *                                     list should be considered
 *                  [out]actual_num_items = > Actual num of results in the result list
 *                  [out]total_num_items => Total num of items found for the search query
 *  Changes       :
 *  Returns       : OK => Success, NOT_OK => Failure
 ******************************************************************************/
static STATUS PerformServiceListBasedSearch(PLUGIN_RESOURCE_DATA *search_filter,TUNERCONT_SERVICE_SEARCH_INFO *search_result_list,
                                            uint32_t start_index,uint32_t req_num_items,
                                            uint32_t *actual_num_items,uint32_t *total_num_items)
{
    STATUS status = OK; /* CQ 1301104 */
    ULONG sdbm_filter_idx = 0;
    EPG_SERVICE_LIST_FILTER *service_list_filter = NULL;
    LIST_SORT_CRITERIA sort_criteria;
    TUNERCONT_SEARCH_DBS *dbs_to_search = NULL;
#ifdef ENABLE_EMD_SUPPORT
    DBS_FILTERED_LIST search_filtered_list = {0};
    DBS_DB_SERVICE_TYPE db_serv_type = DBS_DB_SERVICE_TYPE_INVALID;
#else
    SDBM_FILTERED_LIST search_filtered_list = {0,NULL};
    STATUS db_status = NOT_OK;
    USHORT num_of_serv_in_db = 0;
    SDBM_DB_TYPE sdbm_db_type;
#endif

    TUNERCONT_FUNC_ENTRY();

    dbs_to_search = (TUNERCONT_SEARCH_DBS *)((TUNERCONT_SEARCH_FILTER_TYPE *)search_filter->data + SKIP_SEARCH_FILTER_TYPE_DATA);

    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
        "DBs to search in: %X num_of_data_units: %X",
        *dbs_to_search, search_filter->num_of_data_units));

    service_list_filter = (EPG_SERVICE_LIST_FILTER *)((TUNERCONT_SEARCH_DBS *)dbs_to_search + SKIP_SEARCH_DBS_TYPE);

    for(sdbm_filter_idx = 0;sdbm_filter_idx < search_filter->num_of_data_units;sdbm_filter_idx++,service_list_filter++)
    {
#ifdef ENABLE_EMD_SUPPORT
        if (SEARCH_IN_SDBM_BATDB & *dbs_to_search)
        {
            db_serv_type = DBS_DB_SERVICE_TYPE_SAT | DBS_DB_SERVICE_TYPE_IP;
        }
        if (SEARCH_IN_SDBM_ONSDB & *dbs_to_search)
        {
            db_serv_type |= DBS_DB_SERVICE_TYPE_ONS_STORED;
        }

        search_filtered_list.start_index = start_index;
        search_filtered_list.num_services = req_num_items;
        search_filtered_list.service_index =
            (USHORT *)UPNP_MGR_MemoryAllocate(sizeof(USHORT)*req_num_items);
        search_filtered_list.service_triplet =
            (unsigned long long *)UPNP_MGR_MemoryAllocate(sizeof(unsigned long long)*req_num_items);

        if ((NULL != search_filtered_list.service_index) &&
            (NULL != search_filtered_list.service_triplet))
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service list filter mask: %X",
                                                                          service_list_filter->filter_mask));

            search_filtered_list.total_result = (USHORT *)total_num_items;
            if (DP_API_STATUS_OK == DBS_API_CreateFilteredList(
                    db_serv_type, service_list_filter, &sort_criteria,
                    &search_filtered_list))
            {
                status = OK;
                *actual_num_items = search_filtered_list.num_services;
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
                        "Search succesful. Number of results: %d Current results: %d",
                        *total_num_items, *actual_num_items));

                AddSearchResultToResultList(&search_filtered_list,
                            actual_num_items, &search_result_list);
            }
            else
            {
                status = NOT_OK;
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search failed"));
            }
        }
        else
        {
            /* CQ 1301104 */
            TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                           "Memory Allocation failed !!!"));
            status = NOT_OK;
        }
        if (NULL != search_filtered_list.service_index)
        {
            UPNP_MGR_MemoryFree(search_filtered_list.service_index);
        }
        if (NULL != search_filtered_list.service_triplet)
        {
            UPNP_MGR_MemoryFree(search_filtered_list.service_triplet);
        }
        search_filtered_list.num_services = 0;
 #else
        /*Important: Initialising sdbm_db_type with this value is required to make the below logic work*/
        sdbm_db_type = (SDBM_DB_TYPE)TUNERCONT_INVALID_DB_TYPE;

        /*Perform the search now in all databases supported*/
        for(db_status = GetDBTypeToSearch(*dbs_to_search,&sdbm_db_type);(db_status == OK);
                db_status = GetDBTypeToSearch(*dbs_to_search,&sdbm_db_type))
        {
            SDBM_API_GetNumOfServices(f_tcont_db_handle, &num_of_serv_in_db, sdbm_db_type);

            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"num_of_serv_in_db: %d",
                    num_of_serv_in_db));
            if(num_of_serv_in_db > 0)
            {
                search_filtered_list.num_services = num_of_serv_in_db;
                search_filtered_list.cache_index = (USHORT *)UPNP_MGR_MemoryAllocate(sizeof(USHORT)*num_of_serv_in_db);

                if(search_filtered_list.cache_index != NULL)
                {
                    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service list filter mask: %X",
                                                                                  service_list_filter->filter_mask));

                    status = SDBM_API_CreateFilteredList(f_tcont_db_handle, &search_filtered_list,
                                service_list_filter, &sort_criteria, sdbm_db_type);
                    if(status == OK)
                    {
                        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search succesful. Number of results: %d",
                                                                                     search_filtered_list.num_services));
                        AddSearchResultToResultList(&search_filtered_list,sdbm_db_type,req_num_items,&start_index,
                                                     actual_num_items,total_num_items,&search_result_list);
                    }
                    else
                    {
                        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search failed"));
                    }
                    UPNP_MGR_MemoryFree(search_filtered_list.cache_index);
                }
                else
                {
                    /* CQ 1301104 */
                    TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                                   "Memory Allocation failed !!!"));
                    status = NOT_OK;
                }
                search_filtered_list.num_services = 0;
            }
        }
#endif
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*********************************************************************************
 *  Function Name : PerformPropertyBasedSearch
 *  Description   : Performs search on SDBM using search APIs based on corresponding
 *                  search params
 *
 *  Parameters    : [in] search_filter => Search filter data
 *                  [out]search_result_list => The list containing the search result
 *                  [in] start_index => Start index of the results
 *                  [in] req_num_items => Required number of results
 *                  [out]actual_num_items => Actual number of results returned as result
 *                  [out]total_num_items => Total number of results found on search
 *  Changes       :
 *  Returns       : OK => Success, NOT_OK => Failure
 ******************************************************************************/
static STATUS PerformPropertyBasedSearch(PLUGIN_RESOURCE_DATA *search_filter,TUNERCONT_SERVICE_SEARCH_INFO *search_result_list,
                                         uint32_t start_index,uint32_t req_num_items,uint32_t *actual_num_items,
                                         uint32_t *total_num_items)
{
    STATUS status = NOT_OK;
    ULONG data_unit_size = 0;
    void *search_data;
    ULONG serv_ref_idx = 0;
    BOOLEAN is_serv_found = FALSE;
    USHORT serv_idx_in_db = 0;
    EPG_SERVICE_INFO epg_service_info;
    TUNERCONT_SEARCH_FILTER_TYPE *filter_type;
    TUNERCONT_SEARCH_DBS *dbs_to_search = NULL;
#ifdef ENABLE_EMD_SUPPORT
    LOCATOR service_locator;
    USHORT pcn_to_search;
#else
    STATUS db_status = NOT_OK;
    SDBM_DB_TYPE sdbm_db_type;
    PropBasedSearchFunc search_function = NULL;
#endif

    TUNERCONT_FUNC_ENTRY();

    filter_type = (TUNERCONT_SEARCH_FILTER_TYPE *)search_filter->data;

#ifdef ENABLE_EMD_SUPPORT
    dbs_to_search = (TUNERCONT_SEARCH_DBS *)(filter_type + SKIP_SEARCH_FILTER_TYPE_DATA);
    search_data = (void *)(dbs_to_search + SKIP_SEARCH_DBS_TYPE);

    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
        "DBs to search in: %X num_of_data_units: %X",
        *dbs_to_search, search_filter->num_of_data_units));

    for(serv_ref_idx = 0;serv_ref_idx < search_filter->num_of_data_units;serv_ref_idx++,is_serv_found = FALSE)
    {
        if (TYPE_GENERIC_FILTER_SERV_REF == *filter_type)
        {
            data_unit_size = sizeof(SERVICE_REF);
            memcpy(&service_locator.loc.srv_ref, search_data, sizeof(SERVICE_REF));

            status = (DBS_API_GetEPGServiceInfoByLocator(&service_locator,
                &epg_service_info, NULL, &serv_idx_in_db)) ? OK : ERROR;
        }
        else if (TYPE_GENERIC_FILTER_LCN == *filter_type)
        {
            data_unit_size = sizeof(ULONG);
            pcn_to_search = (USHORT)(*((ULONG *)search_data));

            status = (DBS_API_GetEPGServiceInfoByLCN(pcn_to_search,
                &epg_service_info, NULL, &serv_idx_in_db)) ? OK : ERROR;
        }

        if ((OK == status) && (IsValidServiceType(epg_service_info.serv_type))
            && (IsServiceFilterMatches(serv_idx_in_db, *dbs_to_search)))
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service found"));
                    (*total_num_items)++;
            /*Add the service to the result list based on start index and re num of items*/
            if((start_index < *total_num_items)&&(*actual_num_items < req_num_items))
            {
                search_result_list->serv_index = serv_idx_in_db;
                search_result_list->service_triplet =
                    DP_GET_SERVICE_TRIPLET(
                        epg_service_info.serv_locator.loc.srv_ref.original_network_id,
                        epg_service_info.serv_locator.loc.srv_ref.transport_stream_id,
                        epg_service_info.serv_locator.loc.srv_ref.service_id);
                search_result_list++;
                (*actual_num_items)++;
            }
        }
        search_data = (UBYTE *)search_data + data_unit_size;
    }
#else
    status = MapFilterTypeToSearchFunction(*filter_type,&search_function,&data_unit_size);
    if(status == OK)
    {
        dbs_to_search = (TUNERCONT_SEARCH_DBS *)(filter_type + SKIP_SEARCH_FILTER_TYPE_DATA);
        search_data = (void *)(dbs_to_search + SKIP_SEARCH_DBS_TYPE);

        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
            "DBs to search in: %X num_of_data_units: %X",
            *dbs_to_search, search_filter->num_of_data_units));

        for(serv_ref_idx = 0;serv_ref_idx < search_filter->num_of_data_units;serv_ref_idx++,is_serv_found = FALSE)
        {
            /*Important: Initialising sdbm_db_type with this value is required to make the below logic work*/
            sdbm_db_type = (SDBM_DB_TYPE)TUNERCONT_INVALID_DB_TYPE;

            for(db_status = GetDBTypeToSearch(*dbs_to_search,&sdbm_db_type);(db_status == OK);
                    db_status = GetDBTypeToSearch(*dbs_to_search,&sdbm_db_type))
            {
                status = search_function(search_data,&is_serv_found,&serv_idx_in_db,sdbm_db_type);
                if ((OK == status) && (TRUE == is_serv_found))
                {
                    memset(&epg_service_info,0x0,sizeof(EPG_SERVICE_INFO));

                    status = SDBM_API_GetEPGServiceInfoByIndex(f_tcont_db_handle,
                                &epg_service_info, serv_idx_in_db, sdbm_db_type);
                    if ((OK == status) && (IsValidServiceType(epg_service_info.serv_type)))
                    {
                        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service found"));
                                    (*total_num_items)++;
                        /*Add the service to the result list based on start index and re num of items*/
                        if((start_index < *total_num_items)&&(*actual_num_items < req_num_items))
                        {
                            search_result_list->serv_index = serv_idx_in_db;
                            search_result_list->db_type = sdbm_db_type;
                            search_result_list++;
                            (*actual_num_items)++;
                        }
                    }
                    break;
                }
            }
            search_data = (UBYTE *)search_data + data_unit_size;
        }
    }
#endif

    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetList
 *  Description   : Searches SDBM and creates an service list(index in the db and db type) based on
 *                  the search and sort parameter passed on to it according to the start index
 *                  provided to it
 *
 *  Parameters    : [in] get_list_params => pointer to a structure havinf the requrest parameters
 *                  [out]*total_num_items => Total number of services found for the given search query
 *                  [out]*actual_num_items => Actual number of services returned for the given search query
 *                  [out]*list => List handle referring to the list of services found for the given search query
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetList(const struct UMS_CDS_GetListParams *get_list_params,
                                     uint32_t *total_num_objs,
                                     uint32_t *actual_num_objs,
                                     UMS_CDS_LIST_HANDLE *list)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status = NOT_OK;
    /*Memory tags*/
    PLUGIN_RESOURCE_DATA *search_filter = NULL;
    /*Currently sort order param is not used as SDBM doesn;t support any sortable property.
      Should be handle if SDBM supports any sortable property*/
    /*PLUGIN_RESOURCE_DATA *sort_order_param = (PLUGIN_RESOURCE_DATA *)sort_order;*/
    PLUGIN_RESOURCE_DATA *search_list_handle = NULL;
    TUNERCONT_SEARCH_FILTER_TYPE filter_type = TYPE_SEARCH_FILTER_INVALID;
    /*Memory pointers to SDBM search and sort strutures*/
    TUNERCONT_SERVICE_SEARCH_INFO *search_result_list;
    ULONG result_list_size = 0;

    TUNERCONT_FUNC_ENTRY();

    /*Verify the params*/
    if((get_list_params == NULL)||(total_num_objs == NULL)||(actual_num_objs == NULL)||(list == NULL)||
       (ValidatePluginResource(TYPE_SEARCH_FILTER,(PLUGIN_RESOURCE_DATA *)get_list_params->filter) == NOT_OK))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid parameters passed to TUNERContainer_GetList"));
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
        search_filter = (PLUGIN_RESOURCE_DATA *)get_list_params->filter;

        *actual_num_objs = 0;
        *total_num_objs = 0;
        /*Get a free list handle before performing the search*/
        status = PluginGetResource(TYPE_LIST_HANDLE,&search_list_handle);
        if(status == OK)
        {
            /*Making the status as NOT_OK. status will be OK is the search is succesful*/
            status = NOT_OK;
            /*Allocate the result list memory to store the search results*/
            result_list_size = sizeof(TUNERCONT_SERVICE_SEARCH_INFO) * get_list_params->req_num_objs;
            search_list_handle->data = UPNP_MGR_MemoryAllocate(result_list_size);

            if(search_list_handle->data != NULL)
            {
                search_result_list = (TUNERCONT_SERVICE_SEARCH_INFO *)search_list_handle->data;
                memset(search_result_list,0x0,result_list_size);

                filter_type = (*(TUNERCONT_SEARCH_FILTER_TYPE *)search_filter->data);

                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Filter type to use for search: %d",filter_type));

                /*Search for services based on the type of search filter*/
                if(filter_type == TYPE_EPG_SERVICE_LIST_FILTER)
                {
                    status = PerformServiceListBasedSearch(search_filter,search_result_list,
                                get_list_params->start_index,get_list_params->req_num_objs,
                                actual_num_objs,total_num_objs);
                }
                else if((filter_type > TYPE_GENERIC_FILTER)&&(filter_type < TYPE_GENERIC_FILTER_MAX))
                {
                    status = PerformPropertyBasedSearch(search_filter,
                                      search_result_list,
                                      get_list_params->start_index,
                                      get_list_params->req_num_objs,
                                      actual_num_objs,total_num_objs);
                }

                /*Decide the return status of the function*/
                if(status == OK)
                {
                    /*Search status is OK. Look out for any error because of start index/req nuber of results*/
                    if((*total_num_objs > 0)&&(get_list_params->start_index < *total_num_objs))
                    {
                        search_list_handle->num_of_data_units = *actual_num_objs;
                        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of services returned: %d",*actual_num_objs));
                        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of services found: %d",*total_num_objs));
                        *list = (UMS_CDS_LIST_HANDLE)search_list_handle;
                    }
                    else
                    {
                        *actual_num_objs = 0;
                        *list = UMS_CDS_NULL_LIST_HANDLE;
                    }
                    sys_status = UMS_CDS_CB_STATUS_OK;
                }
            }
            /*If something's wrong or no results found, free up the search list*/
            if((status != OK)||(sys_status != UMS_CDS_CB_STATUS_OK)||(*list == UMS_CDS_NULL_LIST_HANDLE))
            {
                PluginFreeResource(TYPE_LIST_HANDLE,search_list_handle);
            }
        }
    }
    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : TUNERContainer_FreeList
 *  Description   : Frees the list referred by the list handle
 *
 *  Parameters    : [in]list_handle => The handle of the list holding the objects.
 *                                     Returned by TUNERContainer_GetList
 *                  [in]priv => The private data which is passed to UMS while
 *                              registering item properties
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_FreeList(UMS_CDS_LIST_HANDLE list_handle,void *priv)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_OK;
    PLUGIN_RESOURCE_DATA *serv_list_handle = (PLUGIN_RESOURCE_DATA *)list_handle;

    TUNERCONT_FUNC_ENTRY();

    if(serv_list_handle != NULL)
    {
        PluginFreeResource(TYPE_LIST_HANDLE,serv_list_handle);
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetListObject
 *  Description   : Fetch the details of the object from the list provided
 *
 *  Parameters    : [in] list_handle => The handle of the list holding the objects
 *                  [in] object_index => The index of the object in the list which
 *                                       needs to be fetched
 *                  [in] priv => The private data which is passed to UMS while
 *                               registering item properties
 *                  [out]object => Pointer to hold the handle of the fetched object
 *                  [out]object_type => Pointer to the object type corresponding to the object_index
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetListObject(UMS_CDS_LIST_HANDLE list_handle,uint32_t object_index,void *priv,
                                           UMS_CDS_OBJECT_HANDLE *object,uint32_t *object_type)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
#ifndef ENABLE_EMD_SUPPORT
    STATUS status;
#else
    LOCATOR service_locator;
    USHORT serv_index;
#endif
    PLUGIN_RESOURCE_DATA *serv_list_handle = (PLUGIN_RESOURCE_DATA *)list_handle;
    TUNERCONT_SERVICE_SEARCH_INFO *search_result_list;
    TUNERCONT_CURRENT_SERVICE_INFO *current_service_info = &f_current_service_info;

    TUNERCONT_FUNC_ENTRY();

    if((serv_list_handle != NULL) && (object != NULL) && (object_type != NULL) &&
       (ValidatePluginResource(TYPE_LIST_HANDLE,(PLUGIN_RESOURCE_DATA *)list_handle) == OK))
    {
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"List passed: %X",list_handle));
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Object Index: %d",object_index));
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Total objects present: %d",serv_list_handle->num_of_data_units));
        /*Check if the object index passed is within the list*/
        if(object_index < serv_list_handle->num_of_data_units)
        {
            search_result_list = (TUNERCONT_SERVICE_SEARCH_INFO *)serv_list_handle->data;
            search_result_list += object_index;

            memset(current_service_info,0x0,sizeof(TUNERCONT_CURRENT_SERVICE_INFO));
            current_service_info->serv_info.ex_dvb_serv_info.title = current_service_info->serv_info.service_name;
            current_service_info->serv_info.ex_dvb_serv_info.title_length = MAX_DVB_TITLE;

#ifdef ENABLE_EMD_SUPPORT
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service Triplet: %llu",
                                search_result_list->service_triplet));

            service_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            DP_GET_SERVICE_REF(search_result_list->service_triplet,
                (&service_locator.loc.srv_ref));

            if (DP_API_STATUS_OK == DBS_API_GetEPGServiceInfoByLocator(&service_locator,
                &current_service_info->serv_info.epg_serv_info,
                    &current_service_info->serv_info.ex_dvb_serv_info, &serv_index))
            {
                /*Assign the object handle*/
                current_service_info->serv_search_info.serv_index = serv_index;
                current_service_info->serv_search_info.service_triplet =
                    DP_GET_SERVICE_TRIPLET(
                        service_locator.loc.srv_ref.original_network_id,
                        service_locator.loc.srv_ref.transport_stream_id,
                        service_locator.loc.srv_ref.service_id);

                *object = (UMS_CDS_OBJECT_HANDLE)search_result_list;
                *object_type = TUNERContainer_GetItemType(); /* CQ 1482892 */
                sys_status = UMS_CDS_CB_STATUS_OK;
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Successfully fetched the properties of the object"));
            }
#else
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service Index: %d",search_result_list->serv_index));
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service found in db: %d",search_result_list->db_type));

            status = SDBM_API_GetEPGServiceInfoByIndex(f_tcont_db_handle,
                        &current_service_info->serv_info.epg_serv_info,search_result_list->serv_index,
                        search_result_list->db_type);

            if(status == OK)
            {
                /* CQ 1301096 - If SDT is not acquired for some reason the service name retreival
                   will fail in that case we should not return error as the browse/search would fail
                   Hence we proceed giving the object handle but service name will be empty */
                if(SDBM_API_GetDVBServiceExtendedInfoByLocator(f_tcont_db_handle,
                        &current_service_info->serv_info.ex_dvb_serv_info,
                        &current_service_info->serv_info.epg_serv_info.serv_locator,
                        search_result_list->db_type) != OK)
                {
                    TUNERCONT_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                   "SDBM_API_GetDVBServiceExtendedInfoByLocator failed but Ignoring it !!!"));
                }
                /*Assign the object handle*/
                current_service_info->serv_search_info.db_type = search_result_list->db_type;
                current_service_info->serv_search_info.serv_index = search_result_list->serv_index;
                *object = (UMS_CDS_OBJECT_HANDLE)search_result_list;
                *object_type = TUNERContainer_GetItemType(); /* CQ 1482892 */
                sys_status = UMS_CDS_CB_STATUS_OK;
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Successfully fetched the properties of the object"));
            }
            if(status != OK)
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Error in fetching the EPG service info"));
            }
#endif
        }
    }
    else
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_FreeObject
 *  Description   : Frees the object referred by the object handle
 *
 *  Parameters    : [in]object => The handle of the object which needs to be freed
 *                  [in]priv => The private data which is passed to UMS while
 *                              registering item properties
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_FreeObject(UMS_CDS_OBJECT_HANDLE object,void *priv)
{
    TUNERCONT_FUNC_ENTRY();
    /*Freeing of object is not required as the objects are not created*/
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
    return UMS_CDS_CB_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetItemRefId
 *  Description   : Returns if the object is modifiable or not
 *
 *  Parameters    : [in] object => The handle of the object for which the ref id is required
 *                  [in] priv => The private data which is passed to UMS while
 *                               registering item properties
 *                  [in] buffer_length => The length of the buffer provided to return the ref id
 *                  [out]refCdsId_buffer => The buffer provided to return the ref id
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetItemRefId(UMS_CDS_OBJECT_HANDLE object,void *priv,
                                        uint32_t buffer_length,uint8_t *refCdsId_buffer)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    TUNERCONT_FUNC_ENTRY();
    if(refCdsId_buffer != NULL)
    {
    /*This is always going to be a null string as there are no events referred from other container*/
        *refCdsId_buffer = 0;
        status = UMS_CDS_CB_STATUS_OK;
    }
    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetItemRestricted
 *  Description   : Returns if the object is modifiable or not
 *
 *  Parameters    : [in] object => The handle of the object
 *                  [in] priv => The private data which is passed to UMS while
 *                               registering item properties
 *                  [out]restricted => status of restriction returned to caller
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetItemRestricted(UMS_CDS_OBJECT_HANDLE object,void *priv,bool *restricted)
{
    TUNERCONT_FUNC_ENTRY();
    /*This is always true as none of the event properties can be modifed from companion device*/
    *restricted = (bool)TRUE;
    TUNERCONT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);
    return UMS_CDS_CB_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetItemLocator
 *  Description   : Returns the item locator for the object handle passed
 *                  Item Locator Format: <NwId.TsId.ServId>
 *
 *  Parameters    : [in] object => The handle of the object for which the item locator is required
 *                  [in] priv => The private data which is passed to UMS while registering item properties
 *                  [in] buffer_length => The length of the buffer provided for returning the item locator
 *                  [out]locator_buffer => The buffer provided for returning the item locator
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Inavlid param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetItemLocator(UMS_CDS_OBJECT_HANDLE object,void *priv,
                                          uint32_t buffer_length,uint8_t *locator_buffer)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status = NOT_OK;
    TUNERCONT_SERVICE_SEARCH_INFO *serv_search_info = (TUNERCONT_SERVICE_SEARCH_INFO *)object;
    SERVICE_REF serv_ref;

    TUNERCONT_FUNC_ENTRY();

    if((serv_search_info == NULL)||(buffer_length <= 1)||(locator_buffer == NULL))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Error!! Invalid parameter passed"));
    }
    else
    {
        status = TUNERContainerGetServiceRefByIndex(serv_search_info, &serv_ref);
        if (status == OK)
        {
            /*Create the object locator*/
            snprintf((char *)locator_buffer,buffer_length,"%hu.%hu.%hu",serv_ref.original_network_id,
                                                                        serv_ref.transport_stream_id,
                                                                        serv_ref.service_id);
            sys_status = UMS_CDS_CB_STATUS_OK;
        }
    }
    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : TUNERContainer_GetLocatedObject
 *  Description   : Returns the object handle indicated by locator which is obtained
 *                  from EPGContainer_GetItemLocator
 *
 *  Parameters    : [in] item_type - Item type registered for TUNER container using UMS_CDS_RegisterItemType()
 *                  [in] locator => The locator for the object
 *                  [in] priv => The private data which is passed to UMS while registering item properties
 *                  [out]object => The object handle which is returned to the caller
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 *                  UMS_CDS_CB_STATUS_FAILED => Failure
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Parameter
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetLocatedObject(uint32_t item_type,
                                              const UMS_String locator,
                                              void *priv,UMS_CDS_OBJECT_HANDLE *object)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
#ifndef ENABLE_EMD_SUPPORT
    STATUS db_status = NOT_OK;
    STATUS status;
    TUNERCONT_SEARCH_DBS dbs_to_search = TUNERCONT_DEAFULT_SEARCH_DBS;
    /*Important: Initialising sdbm_db_type with this value is required to make the below logic work*/
    SDBM_DB_TYPE sdbm_db_type = TUNERCONT_INVALID_DB_TYPE;
#endif
    LOCATOR serv_locator;
    BOOLEAN is_serv_found = FALSE;
    USHORT serv_index_in_db = 0;
    TUNERCONT_CURRENT_SERVICE_INFO *current_service_info;

    TUNERCONT_FUNC_ENTRY();

    if((object == NULL)||(locator == NULL))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        current_service_info = &f_current_service_info;
        memset(current_service_info,0x0,sizeof(TUNERCONT_CURRENT_SERVICE_INFO));
        current_service_info->serv_info.ex_dvb_serv_info.title = current_service_info->serv_info.service_name;
        current_service_info->serv_info.ex_dvb_serv_info.title_length = MAX_DVB_TITLE;

        memset(&serv_locator,0x0,sizeof(LOCATOR));

        /*Create the object reference from the object locator*/
        ConvertUpnpDataFormatToServRef((UBYTE *)locator,&serv_locator.loc.srv_ref);

#ifdef ENABLE_EMD_SUPPORT
        sys_status = DBS_API_GetEPGServiceInfoByLocator(&serv_locator,
                &current_service_info->serv_info.epg_serv_info,
                &current_service_info->serv_info.ex_dvb_serv_info,
                &serv_index_in_db);

        if (DP_API_STATUS_OK == sys_status)
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Object handle returned for the located object"));

            /*Pass the object handle to UMS*/
            current_service_info->serv_search_info.serv_index = serv_index_in_db;
            current_service_info->serv_search_info.service_triplet = DP_GET_SERVICE_TRIPLET(
                current_service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.original_network_id,
                current_service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.transport_stream_id,
                current_service_info->serv_info.epg_serv_info.serv_locator.loc.srv_ref.service_id);
            *object = (UMS_CDS_OBJECT_HANDLE)&current_service_info->serv_search_info;
            sys_status = UMS_CDS_CB_STATUS_OK;
            is_serv_found = TRUE;
        }
#else
        /*Perform the search now in all databases supported*/
        for(db_status = GetDBTypeToSearch(dbs_to_search,&sdbm_db_type);(db_status == OK);
                                                            db_status = GetDBTypeToSearch(dbs_to_search,&sdbm_db_type))
        {
            status = SDBM_API_IsServiceRefIsInDb(f_tcont_db_handle,
                        &serv_locator,&is_serv_found,&serv_index_in_db,sdbm_db_type);

            if((status == OK)&&(is_serv_found == TRUE))
            {
                status =  SDBM_API_GetEPGServiceInfoByIndex(f_tcont_db_handle,
                            &current_service_info->serv_info.epg_serv_info,
                            serv_index_in_db,sdbm_db_type);

                if(status == OK)
                {
                    /* CQ 1301096 - If SDT is not acquired for some reason the service name retreival
                       will fail in that case we should not return error as the browse/search would fail
                       Hence we proceed giving the object handle but service name will be empty */
                    if(SDBM_API_GetDVBServiceExtendedInfoByLocator(f_tcont_db_handle,
                            &current_service_info->serv_info.ex_dvb_serv_info,
                            &current_service_info->serv_info.epg_serv_info.serv_locator,
                            sdbm_db_type) != OK)
                    {
                        TUNERCONT_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                       "SDBM_API_GetDVBServiceExtendedInfoByLocator failed But ignoring it !!!"));
                    }
                    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Object handle returned for the located object"));
                    /*Pass the object handle to UMS*/
                    current_service_info->serv_search_info.db_type = sdbm_db_type;
                    current_service_info->serv_search_info.serv_index = serv_index_in_db;
                    *object = (UMS_CDS_OBJECT_HANDLE)&current_service_info->serv_search_info;
                    sys_status = UMS_CDS_CB_STATUS_OK;
                    break;
                }
                if(status != OK)
                {
                    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Error in fetching the EPG service info"));
                }
            }
        }
#endif
        if(is_serv_found == FALSE)
        {
            /*Object whose handle is passed is not found */
            sys_status = UMS_CDS_CB_NO_SUCH_OBJECT;
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Object handle not found for the located object"));
        }
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}


/*******************************************************************************
 *  Function Name : AssignDefaultFilterParams
 *  Description   : Assigns the default filter params to the search filter
 *
 *  Parameters    : [in] default_search_filter => The default search filter
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void AssignDefaultFilterParams(PLUGIN_RESOURCE_DATA *default_search_filter)
{
    TUNERCONT_SEARCH_FILTER_TYPE *filter_type;
    EPG_SERVICE_LIST_FILTER *epg_serv_list_filter;
    TUNERCONT_SEARCH_DBS *dbs_to_search_in;

    default_search_filter->num_of_data_units = 1u;

    filter_type = (TUNERCONT_SEARCH_FILTER_TYPE *)default_search_filter->data;
    *filter_type = TYPE_EPG_SERVICE_LIST_FILTER;

    dbs_to_search_in = (TUNERCONT_SEARCH_DBS *)(filter_type + SKIP_SEARCH_FILTER_TYPE_DATA);
    *dbs_to_search_in = TUNERCONT_DEAFULT_SEARCH_DBS;

    epg_serv_list_filter = (EPG_SERVICE_LIST_FILTER *)(dbs_to_search_in + SKIP_SEARCH_DBS_TYPE);
    /*Create the default search criteria*/
    memset(epg_serv_list_filter,0x0,sizeof(EPG_SERVICE_LIST_FILTER));

    /*As this is the default search criteria, this should return all AV services present in
      home network and/or other network so filtering only based on service type*/
    epg_serv_list_filter->serv_type_mask = (ULONG)ALLOWED_SERVICE_TYPES;
    epg_serv_list_filter->filter_mask = DVB_SERVICE_FILTER_MASK_SERVICE_TYPE;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetDefaultObjectFilter
 *  Description   : Returns a default search filter. The default filter is used only during
 *                  browsing the TUNER container, i.e. to get all the services of TUNER container
 *
 *  Parameters    : [in] priv => The private data which is passed to UMS while registering item properties
 *                  [out]object_filter => The object filter which is passed to the caller which contains the
 *                                    default search criteria
 *
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => For success
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM => Invalid Parameter
 *                  UMS_CDS_CB_STATUS_FAILED => Failed
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_GetDefaultObjectFilter(void *priv,UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    PLUGIN_RESOURCE_DATA *default_search_filter;

    TUNERCONT_FUNC_ENTRY();

    if(object_filter == NULL)
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        /*Fetch a free search filter for use*/
        status = PluginGetResource(TYPE_SEARCH_FILTER,&default_search_filter);
        if(status == OK)
        {
            default_search_filter->data = UPNP_MGR_MemoryAllocate(sizeof(TUNERCONT_SEARCH_FILTER_TYPE) + sizeof(TUNERCONT_SEARCH_DBS) +
                                                                  sizeof(EPG_SERVICE_LIST_FILTER));

            if(default_search_filter->data != NULL)
            {
                /*Assign the defualt filter params*/
                AssignDefaultFilterParams(default_search_filter);

                /*Passing the object filter to UMS*/
                *object_filter = (UMS_CDS_FILTER_HANDLE)default_search_filter;
                sys_status = UMS_CDS_CB_STATUS_OK;
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Default search filter created Handle: %X",*object_filter));
            }
            else
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Memory Request Failed"));
                PluginFreeResource(TYPE_SEARCH_FILTER,default_search_filter);
            }
        }
        else
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"No free search filters"));
        }
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : ValidateServiceNameParam
 *  Description   : Validates the service name parameter present in the search query.
 *                  Validity is decided based on the supported search queries
 *
 *  Parameters    : [in] p_node => Node containing the service name search param
 *                  [out]search_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : SEARCH_PARAM_NULL => Service name param is not valid
 *                  SEARCH_PARAM_SERVICE_NAME_FOUND => Service name param is valid
 ******************************************************************************/
static UBYTE ValidateServiceNameParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_details)
{
    UBYTE search_param = SEARCH_PARAM_NULL;
    if(p_node->operation.relOp.cds_op == UMS_SCP_OP_CONTAINS)
    {
        /*For single service name param*/
        if(search_details->search_param_found == SEARCH_PARAM_NULL)
        {
            search_param = SEARCH_PARAM_SERVICE_NAME_FOUND;
        }
        /*For multiple service name params*/
        else if((search_details->search_param_found == SEARCH_PARAM_SERVICE_NAME_FOUND)&&
                (search_details->binary_ops_found == BINARY_OPERATOR_OR_FOUND))
        {
            search_param = SEARCH_PARAM_SERVICE_NAME_FOUND;
        }
        /*For service name and genre param*/
        else if((search_details->search_param_found == SEARCH_PARAM_GENRE_FOUND)&&
                (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))
        {
            search_param = SEARCH_PARAM_SERVICE_NAME_FOUND;
        }
    }
    return search_param;
}

/*******************************************************************************
 *  Function Name : ValidateServiceRefParam
 *  Description   : Validates the service ref parameter present in the search query.
 *                  Validity is decided based on the supported search queries
 *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]search_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : SEARCH_PARAM_NULL => Service ref param is not valid
 *                  SEARCH_PARAM_SERVICE_ID_FOUND => Service ref param is valid
 ******************************************************************************/
static UBYTE ValidateServiceRefParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_details)
{
    UBYTE search_param = SEARCH_PARAM_NULL;
    if((search_details->search_param_found == SEARCH_PARAM_NULL)||
       (search_details->search_param_found == SEARCH_PARAM_SERVICE_ID_FOUND))
    {
        if((p_node->operation.relOp.cds_op == UMS_SCP_OP_EQ)&&
           ((search_details->binary_ops_found == BINARY_OPERATOR_OR_FOUND)||(search_details->binary_ops_found == BINARY_OPERATOR_NULL)))
        {
            search_param = SEARCH_PARAM_SERVICE_ID_FOUND;
        }
    }
    return search_param;
}

/*******************************************************************************
 *  Function Name : ValidateLCNParam
 *  Description   : Validates the service number parameter present in the search query.
 *                  Validity is decided based on the supported search queries
 *                  For upnp:channelNr property following search criterias are possible
 *                   1. upnp:channelNr = 'LCN'
 *                   2. upnp:channelNr = 'LCN1' or ...... upnp:channelNr = 'LCN n'
 *                   3. upnp:channelNr >= 'LCN1' and upnp:channelNr <= 'LCN2'
 *                   4. upnp:channelNr >= 'LCN'
 *                   5. upnp:channelNr <= 'LCN'
 *                   6. upnp:channelNr > 'LCN1' and upnp:channelNr < 'LCN2'
 *                   7. upnp:channelNr > 'LCN'
 *                   8. upnp:channelNr < 'LCN' *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]search_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : SEARCH_PARAM_NULL => Service number param is not valid
 *                  SEARCH_PARAM_LCN_FOUND => Service number param is valid
 ******************************************************************************/
static UBYTE ValidateLCNParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_details)
{
    UBYTE search_param = SEARCH_PARAM_NULL;

    if((search_details->search_param_found == SEARCH_PARAM_NULL)||(search_details->search_param_found == SEARCH_PARAM_LCN_FOUND))
    {
        switch(p_node->operation.relOp.cds_op)
        {
            /*Every case statement here verifies the operators supported with
              the opertor in case*/
            /*e.g. For Equal to operator, only single or multitple LCN search params are allowed*/
            case UMS_SCP_OP_EQ:
            {
                if((search_details->unary_ops_found == BASIC_OPERATOR_EQ)&&
                   (search_details->binary_ops_found == BINARY_OPERATOR_OR_FOUND))
                {
                    search_param = SEARCH_PARAM_LCN_FOUND;
                }
                else if(search_details->unary_ops_found == BASIC_OPERATOR_NULL)
                {
                    search_details->unary_ops_found = BASIC_OPERATOR_EQ;
                    search_param = SEARCH_PARAM_LCN_FOUND;
                }
                break;
            }
            case UMS_SCP_OP_GTE:
            {
                if(((search_details->unary_ops_found & (BASIC_OPERATOR_LTE|BASIC_OPERATOR_LT))&&
                    (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))||
                   (search_details->unary_ops_found == BASIC_OPERATOR_NULL))
                {
                    search_details->unary_ops_found |= BASIC_OPERATOR_GTE;
                    search_param = SEARCH_PARAM_LCN_FOUND;
                }
                break;
            }
            case UMS_SCP_OP_LTE:
            {
                if(((search_details->unary_ops_found & (BASIC_OPERATOR_GTE|BASIC_OPERATOR_GT))&&
                    (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))||
                   (search_details->unary_ops_found == BASIC_OPERATOR_NULL))
                {
                    search_details->unary_ops_found |= BASIC_OPERATOR_LTE;
                    search_param = SEARCH_PARAM_LCN_FOUND;
                }
                break;
            }
            case UMS_SCP_OP_GT:
            {
                if(((search_details->unary_ops_found & (BASIC_OPERATOR_LTE|BASIC_OPERATOR_LT))&&
                    (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))||
                   (search_details->unary_ops_found == BASIC_OPERATOR_NULL))
                {
                    search_details->unary_ops_found |= BASIC_OPERATOR_GT;
                    search_param = SEARCH_PARAM_LCN_FOUND;
                }
                break;
            }
            case UMS_SCP_OP_LT:
            {
                if(((search_details->unary_ops_found & (BASIC_OPERATOR_GTE|BASIC_OPERATOR_GT))&&
                    (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))||
                   (search_details->unary_ops_found == BASIC_OPERATOR_NULL))
                {
                    search_details->unary_ops_found |= BASIC_OPERATOR_LT;
                    search_param = SEARCH_PARAM_LCN_FOUND;
                }
                break;
            }
            default:
                break;
        }
    }
    return search_param;
}

/*******************************************************************************
 *  Function Name : ValidateServiceClassParam
 *  Description   : Validates the class parameter present in the search query.
 *                  Validity is decided based on the supported search queries
 *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]search_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : SEARCH_PARAM_NULL => Class param is not valid
 *                  SEARCH_PARAM_CLASS_FOUND => Class param is valid
 ******************************************************************************/
static UBYTE ValidateServiceClassParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_details)
{
    UBYTE search_param = SEARCH_PARAM_NULL;

    if((search_details->search_param_found == SEARCH_PARAM_NULL)||(search_details->search_param_found == SEARCH_PARAM_CLASS_FOUND))
    {
        if((p_node->operation.relOp.cds_op == UMS_SCP_OP_EQ)&&
           ((search_details->binary_ops_found == BINARY_OPERATOR_NULL)||(search_details->binary_ops_found == BINARY_OPERATOR_OR_FOUND)))
        {
            if((strcmp(p_node->operation.relOp.value,TUNERCONT_VIDEO_ITEM_CLASS) == 0)||
               (strcmp(p_node->operation.relOp.value,TUNERCONT_AUDIO_ITEM_CLASS) == 0))
            {
                search_param = SEARCH_PARAM_CLASS_FOUND;
            }
        }
    }
    return search_param;
}

/*******************************************************************************
 *  Function Name : ValidateServiceGenreParam
 *  Description   : Validates the Service genre parameter present in the search query.
 *                  Validity is decided based on the supported search queries
 *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]search_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : SEARCH_PARAM_NULL => Service genre param is not valid
 *                  SEARCH_PARAM_GENRE_FOUND => Service genre param is valid
 ******************************************************************************/
static UBYTE ValidateServiceGenreParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_details)
{
    UBYTE search_param = SEARCH_PARAM_NULL;
    if(p_node->operation.relOp.cds_op == UMS_SCP_OP_EQ)
    {
        /*For single service genre params*/
        if(search_details->search_param_found == SEARCH_PARAM_NULL)
        {
            search_param = SEARCH_PARAM_GENRE_FOUND;
        }
        /*For multiple service genre params*/
        else if((search_details->search_param_found == SEARCH_PARAM_GENRE_FOUND)&&
                (search_details->binary_ops_found == BINARY_OPERATOR_OR_FOUND))
        {
            search_param = SEARCH_PARAM_GENRE_FOUND;
        }
       /*For service genre and service name param*/
        else if((search_details->search_param_found == SEARCH_PARAM_SERVICE_NAME_FOUND)&&
                (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))
        {
            search_param = SEARCH_PARAM_GENRE_FOUND;
        }
    }
    return search_param;
}

/*******************************************************************************
 *  Function Name : ValidateInBouquetParam
 *  Description   : Validates the vx:X_serviceFlags@inBouquet parameter present in the search query.
 *                  Validity is decided based on the supported search queries
 *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]search_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : SEARCH_PARAM_NULL => In bouquet param is not valid
 *                  SEARCH_PARAM_IN_BOUQUET_FOUND => In bouquet param is valid
 ******************************************************************************/
static UBYTE ValidateInBouquetParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_details)
{
    UBYTE search_param = SEARCH_PARAM_NULL;
    BOOLEAN bool_value = FALSE;
    STATUS status = NOT_OK;

    if(p_node->operation.relOp.cds_op == UMS_SCP_OP_EQ)
    {
        /*For single inBouquet param*/
        if(search_details->search_param_found == SEARCH_PARAM_NULL)
        {
            search_param = SEARCH_PARAM_IN_BOUQUET_FOUND;
        }
        /*For inBouquet and hasCA param together*/
        else if((search_details->search_param_found == SEARCH_PARAM_HAS_CA_FOUND)&&
                (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))
        {
            search_param = SEARCH_PARAM_IN_BOUQUET_FOUND;
        }

        /*Validate the value of the vx:X_serviceFlags@inBouquet property*/
        if(search_param != SEARCH_PARAM_NULL)
        {
            status = ValidateUPNPBooleanString(p_node->operation.relOp.value,&bool_value);
            if(status != OK)
            {
                search_param = SEARCH_PARAM_NULL;
            }
        }
    }
    return search_param;
}

/*******************************************************************************
 *  Function Name : ValidateHasCAParam
 *  Description   : Validates the vx:X_serviceFlags@hasCA parameter present in the search query.
 *                  Validity is decided based on the supported search queries
 *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]search_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : SEARCH_PARAM_NULL => hasCA param is not valid
 *                  SEARCH_PARAM_GENRE_FOUND => hasCA param is valid
 ******************************************************************************/
static UBYTE ValidateHasCAParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_details)
{
    UBYTE search_param = SEARCH_PARAM_NULL;
    STATUS status = NOT_OK;
    BOOLEAN bool_value = FALSE;

    if(p_node->operation.relOp.cds_op == UMS_SCP_OP_EQ)
    {
        /*For single hasCA param*/
        if(search_details->search_param_found == SEARCH_PARAM_NULL)
        {
            search_param = SEARCH_PARAM_HAS_CA_FOUND;
        }
        /*For hasCA and inBouquet param together*/
        else if((search_details->search_param_found == SEARCH_PARAM_IN_BOUQUET_FOUND)&&
                (search_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND))
        {
            search_param = SEARCH_PARAM_HAS_CA_FOUND;
        }

        /*Validate the value of the vx:X_serviceFlags@hasCA property*/
        if(search_param != SEARCH_PARAM_NULL)
        {
            status = ValidateUPNPBooleanString(p_node->operation.relOp.value,&bool_value);
            if(status != OK)
            {
                search_param = SEARCH_PARAM_NULL;
            }
        }
    }
    return search_param;
}

/*******************************************************************************
 *  Function Name : MapPropertyToValidationFunc
 *  Description   : Maps the search param to the function for validation of the
 *                  parameter
 *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]validate_func => Function used for validating
 *
 *  Changes       :
 *  Returns       : OK => Validation function found for the search param
 *                  SEARCH_PARAM_CLASS_FOUND => Validation function not found
 ******************************************************************************/
static STATUS MapPropertyToValidationFunc(struct UMS_SCP_Node *p_node,ValidateParamFunc *validate_func)
{
    STATUS status = OK;
    TUNERCONT_EVENT_PROPERTY *prop_id = NULL;

    /* CQ 1482892 */
    UMS_CDS_UmsPropToItemProp(TUNERContainer_GetItemType(),
                              p_node->operation.relOp.ums_prop_id,
                              (void **)&prop_id);

    if(NULL != prop_id)
    {
        switch(*prop_id)
        {
            case TUNERCONT_EVENT_PROP_SERVICE_NAME:
            {
                *validate_func = ValidateServiceNameParam;
                break;
            }
            case TUNERCONT_EVENT_PROP_SERVICE_ID:
            {
                *validate_func = ValidateServiceRefParam;
                break;
            }
            case TUNERCONT_EVENT_PROP_SERVICE_NUMBER:
            {
                *validate_func = ValidateLCNParam;
                break;
            }
            case TUNERCONT_EVENT_PROP_CLASS:
            {
                *validate_func = ValidateServiceClassParam;
                break;
            }
            case TUNERCONT_EVENT_PROP_GENRE:
            {
                *validate_func = ValidateServiceGenreParam;
                break;
            }
            case TUNERCONT_EVENT_PROP_SFLAGS_IN_BOUQUET:
            {
                *validate_func = ValidateInBouquetParam;
                break;
            }
            case TUNERCONT_EVENT_PROP_SFLAGS_HAS_CA:
            {
                *validate_func = ValidateHasCAParam;
                break;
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
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : ValidateSearchParam
 *  Description   : Validates the search param in the search query. Validity is
 *                  decided based on the search criterias allowed
 *
 *  Parameters    : [in] p_node => Node containing the search param
 *                  [out]search_oper_details => Search param details found till this node
 *                                         is found
 *
 *  Changes       :
 *  Returns       : TRUE => Service genre param is not valid
 *                  SEARCH_PARAM_GENRE_FOUND => Service genre param is valid
 ******************************************************************************/
static BOOLEAN ValidateSearchParam(struct UMS_SCP_Node *p_node,TUNERCONT_SEARCH_OPER_DETAILS *search_oper_details)
{
    STATUS status;
    BOOLEAN valid_search_param = FALSE;
    ValidateParamFunc validate_func = NULL;
    UBYTE parsed_search_param = SEARCH_PARAM_NULL;

    status = MapPropertyToValidationFunc(p_node,&validate_func);
    if(status == OK)
    {
        parsed_search_param = validate_func(p_node,search_oper_details);
        if(parsed_search_param != SEARCH_PARAM_NULL)
        {
            search_oper_details->search_param_found |= parsed_search_param;
            valid_search_param = TRUE;
        }
    }
    return valid_search_param;
}

/*******************************************************************************
 *  Function Name : PopulateSearchParamDetails
 *  Description   : Populates the search param details based on the search params
 *                  found and after checking their validity
 *
 *  Parameters    : [in] search_oper_details => Search operator details found
 *                  [out]search_param_details => Search param details
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PopulateSearchParamDetails(TUNERCONT_SEARCH_OPER_DETAILS *search_oper_details,TUNERCONT_SEARCH_PARAM_DETAILS *search_param_details)
{
    search_param_details->search_property = search_oper_details->search_param_found;

    switch(search_oper_details->search_param_found)
    {
        /*All the cases where num of filter params are overwritten with 1,
          indicates that to perform the search only 1 filter params are required.
          This is only in case of searching with EPG service list filter*/
        case SEARCH_PARAM_LCN_FOUND:
        {
            if(search_oper_details->binary_ops_found == BINARY_OPERATOR_AND_FOUND)
            {
                search_param_details->num_of_params = 1u;
                search_param_details->filter_class = EPG_SERV_LIST_FILTER;
            }
            else if((search_oper_details->binary_ops_found == BINARY_OPERATOR_NULL)&&
                    (search_oper_details->unary_ops_found != BASIC_OPERATOR_EQ))
            {
                search_param_details->filter_class = EPG_SERV_LIST_FILTER;
            }
            else if(search_oper_details->unary_ops_found == BASIC_OPERATOR_EQ)
            {
                search_param_details->filter_class = GENERIC_SEARCH_FILTER;
            }
            break;
        }
        case SEARCH_PARAM_HAS_CA_FOUND:
        case SEARCH_PARAM_IN_BOUQUET_FOUND:
        case (SEARCH_PARAM_IN_BOUQUET_FOUND|SEARCH_PARAM_HAS_CA_FOUND):
        case (SEARCH_PARAM_SERVICE_NAME_FOUND|SEARCH_PARAM_GENRE_FOUND):
        case SEARCH_PARAM_CLASS_FOUND:
        {
            search_param_details->num_of_params = 1u;
            search_param_details->filter_class = EPG_SERV_LIST_FILTER;
            break;
        }
        case SEARCH_PARAM_SERVICE_NAME_FOUND:
        {
            search_param_details->filter_class = EPG_SERV_LIST_FILTER;
            break;
        }
        case SEARCH_PARAM_SERVICE_ID_FOUND:
        {
            search_param_details->filter_class = GENERIC_SEARCH_FILTER;
            break;
        }
        case SEARCH_PARAM_GENRE_FOUND:
        {
            /*SDBM filter currently allows maximum 15 genres to be searched in one single filter.
              Calculating the number of searach filters required here.*/
            search_param_details->num_of_params--;
            search_param_details->num_of_params /= BYTES_SERVICE_GENRE_LEN;
            search_param_details->num_of_params++;
            search_param_details->filter_class = EPG_SERV_LIST_FILTER;
            break;
        }
        default:
            break;
    }
}

/*******************************************************************************
 *  Function Name : ValidateBinaryOperator
 *  Description   : Validates the binary operator found in the search query
 *
 *  Parameters    : [in] p_node => The node having the binary operator
 *                  [in]found_binary_ops => Binary ops found till this node is found
 *
 *  Changes       :
 *  Returns       : TRUE => Valid
 *                  FALSE => Invalid
 ******************************************************************************/
static BOOLEAN ValidateBinaryOperator(struct UMS_SCP_Node *p_node,UBYTE *found_binary_ops)
{
    BOOLEAN valid_bin_op = TRUE;

    if(p_node->operation.binaryOp.cds_op == UMS_SCP_OP_AND)
    {
        if(*found_binary_ops == BINARY_OPERATOR_NULL)
        {
            *found_binary_ops = BINARY_OPERATOR_AND_FOUND;
        }
        else
        {
            valid_bin_op = FALSE;
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Multiple 'AND' params and 'AND' with 'OR' is not allowed"));
        }
    }
    else if(p_node->operation.binaryOp.cds_op == UMS_SCP_OP_OR)
    {
        if(*found_binary_ops == BINARY_OPERATOR_NULL)
        {
            *found_binary_ops = BINARY_OPERATOR_OR_FOUND;
        }
        else if(*found_binary_ops != BINARY_OPERATOR_OR_FOUND)
        {
            valid_bin_op = FALSE;
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"'OR' param is not allowed with 'AND'"));
        }
    }
    return valid_bin_op;
}

/*******************************************************************************
 *  Function Name : ValidateAndGetParamDetails
 *  Description   : Parses the search tree and extract the search param details
 *
 *  Parameters    : [in]tree => The search tree which needs to parsed
 *                  [out]search_param_details => Search param details extracted
 *                                               from the search tree
 *  Changes       :
 *  Returns       : TRUE => If the search criteria is valid
 *                  FASLE => The search criteria is invalid
 ******************************************************************************/
static BOOLEAN ValidateAndGetParamDetails(const struct UMS_SCP_Tree *tree,TUNERCONT_SEARCH_PARAM_DETAILS *search_param_details)
{
    struct UMS_SCP_Node *p_node;
    BOOLEAN valid_search_criteria = TRUE;
    UMS_SCP_TsHandle stack_handle;
    TUNERCONT_SEARCH_OPER_DETAILS search_oper_details = {BINARY_OPERATOR_NULL,BASIC_OPERATOR_NULL,SEARCH_PARAM_NULL};

    TUNERCONT_FUNC_ENTRY();

    stack_handle = UMS_SCP_TsCreate();
    if(stack_handle != (UMS_SCP_TsHandle)NULL)
    {
        p_node = tree->pNode;

        UMS_SCP_TsPush(stack_handle,p_node);

        while((UMS_SCP_TsIsEmpty(stack_handle) == false)&&(valid_search_criteria == TRUE))
        {
            p_node = UMS_SCP_TsPeek(stack_handle);

            if(p_node->opType == UMS_SCP_BINARY)
            {
                if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
                {
                    UMS_SCP_TsSetBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH,true);
                    /*Validate the binary node once while parsing through the node*/
                    valid_search_criteria = ValidateBinaryOperator(p_node,&search_oper_details.binary_ops_found);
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
                }
            }
            else if(p_node->opType == UMS_SCP_UNARY)
            {
                UMS_SCP_TsPop(stack_handle);

                UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
            }
            else
            {
                valid_search_criteria = ValidateSearchParam(p_node,&search_oper_details);
                if(valid_search_criteria == TRUE)
                {
                    search_param_details->num_of_params++;
                }
                p_node = UMS_SCP_TsPop(stack_handle);
            }
        }

        /*After all the search params are validated, construct the search param details*/
        if(valid_search_criteria == TRUE)
        {
            PopulateSearchParamDetails(&search_oper_details,search_param_details);
        }

        UMS_SCP_TsDelete(stack_handle);
    }

    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Params required: %lu",search_param_details->num_of_params));
    TUNERCONT_FUNC_EXIT((valid_search_criteria == TRUE)?OK:NOT_OK);

    return valid_search_criteria;
}

/*******************************************************************************
 *  Function Name : AddServiceNumValueToFilter
 *  Description   : Adds the value of the service num parameter to the search filter
 *
 *  Parameters    : [in]p_node => Node containing the service number param
 *                  [out]filter_data => Search filter
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void AddServiceNumValueToFilter(struct UMS_SCP_Node *p_node,void **filter_data)
{
    EPG_SERVICE_LIST_FILTER *serv_list_filter = (EPG_SERVICE_LIST_FILTER *)(*filter_data);
    ULONG *lcn_list_to_search = (ULONG *)(*filter_data);
    switch(p_node->operation.relOp.cds_op)
    {
        case UMS_SCP_OP_GTE:
        {
            serv_list_filter->start_chan_num = atoi(p_node->operation.relOp.value);
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start Channel Number: %d",serv_list_filter->start_chan_num));
            serv_list_filter->filter_mask |= DVB_SERVICE_FILTER_MASK_START_CHANNEL;
            break;
        }
        case UMS_SCP_OP_LTE:
        {
            serv_list_filter->end_chan_num = atoi(p_node->operation.relOp.value);
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"End Channel Number: %d",serv_list_filter->end_chan_num));
            serv_list_filter->filter_mask |= DVB_SERVICE_FILTER_MASK_END_CHANNEL;
            break;
        }
        case UMS_SCP_OP_GT:
        {
            serv_list_filter->start_chan_num = atoi(p_node->operation.relOp.value);
            if(serv_list_filter->start_chan_num < MAX_ULONG_VALUE)
            {
               serv_list_filter->start_chan_num++;
            }
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start Channel Number: %d",serv_list_filter->start_chan_num));
            serv_list_filter->filter_mask |= DVB_SERVICE_FILTER_MASK_START_CHANNEL;
            break;
        }
        case UMS_SCP_OP_LT:
        {
            serv_list_filter->end_chan_num = atoi(p_node->operation.relOp.value);
            if(serv_list_filter->end_chan_num > 0)
            {
                serv_list_filter->end_chan_num--;
            }
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"End Channel Number: %d",serv_list_filter->end_chan_num));
            serv_list_filter->filter_mask |= DVB_SERVICE_FILTER_MASK_END_CHANNEL;
            break;
        }
        case UMS_SCP_OP_EQ:
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Channel Number Added: %d",atoi(p_node->operation.relOp.value)));
            *lcn_list_to_search++ = atoi(p_node->operation.relOp.value);
            *filter_data = lcn_list_to_search;
            break;
        }
        default:
            break;
    }
}

/*******************************************************************************
 *  Function Name : AddPropValuesToFilter
 *  Description   : Adds the value of search parameters to the search filter
 *
 *  Parameters    : [in]p_node => Node containing the service number param
 *                  [out]filter_data => Search filter
 *                  [in-out]num_filter_params => Number of filter params
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void AddPropValuesToFilter(struct UMS_SCP_Node *p_node,void **filter_data,
                                  ULONG *num_filter_params, TUNERCONT_SEARCH_DBS *dbs_to_search_in)
{
    EPG_SERVICE_LIST_FILTER *epg_serv_list_filter = (EPG_SERVICE_LIST_FILTER *)*filter_data;
    SERVICE_REF *serv_ref_list_to_search = (SERVICE_REF *)*filter_data;
    TUNERCONT_EVENT_PROPERTY *prop_id = NULL;
    UBYTE service_genre_index;
    BOOLEAN bin_prop_value;

    /* CQ 1482892 */
    UMS_CDS_UmsPropToItemProp(TUNERContainer_GetItemType(),
                              p_node->operation.relOp.ums_prop_id,
                              (void **)&prop_id);

    if(NULL != prop_id)
    {
        switch(*prop_id)
        {
            case TUNERCONT_EVENT_PROP_SERVICE_NUMBER:
            {
                AddServiceNumValueToFilter(p_node,filter_data);
                break;
            }
            case TUNERCONT_EVENT_PROP_SERVICE_ID:
            {
                ConvertUpnpDataFormatToServRef((UBYTE *)p_node->operation.relOp.value,serv_ref_list_to_search);
                serv_ref_list_to_search++;
                *filter_data = serv_ref_list_to_search;
                break;
            }
            case TUNERCONT_EVENT_PROP_SERVICE_NAME:
            {
                (*num_filter_params > 0)?(*num_filter_params)--:*num_filter_params;
                strncpy((char *)epg_serv_list_filter->search_string,p_node->operation.relOp.value,MAX_STRING_NAME_LEN);
                epg_serv_list_filter->filter_mask |= DVB_SERVICE_FILTER_MASK_STRING_TYPE;
                epg_serv_list_filter->string_search_criteria = (USHORT)START_WITH;
                if(*num_filter_params)
                {
                    epg_serv_list_filter++;
                    *filter_data = epg_serv_list_filter;
                }
                break;
            }
            case TUNERCONT_EVENT_PROP_CLASS:
            {
                if(strcmp(p_node->operation.relOp.value,TUNERCONT_VIDEO_ITEM_CLASS) == 0)
                {
                    epg_serv_list_filter->serv_type_mask |= (ULONG)ALLOWED_VIDEO_SERVICE_TYPES;
                }
                if(strcmp(p_node->operation.relOp.value,TUNERCONT_AUDIO_ITEM_CLASS) == 0)
                {
                    epg_serv_list_filter->serv_type_mask |= (ULONG)ALLOWED_AUDIO_SERVICE_TYPES;
                }
                epg_serv_list_filter->filter_mask = DVB_SERVICE_FILTER_MASK_SERVICE_TYPE;
                break;
            }
            case TUNERCONT_EVENT_PROP_GENRE:
            {
                service_genre_index = epg_serv_list_filter->service_genre_info.genre_list_size;
                if(service_genre_index == BYTES_SERVICE_GENRE_LEN)
                {
                   epg_serv_list_filter++;
                   *filter_data = epg_serv_list_filter;
                   service_genre_index = 0;
                }
                epg_serv_list_filter->service_genre_info.genre_list[service_genre_index] = atoi(p_node->operation.relOp.value);
                epg_serv_list_filter->service_genre_info.genre_list_size++;
                epg_serv_list_filter->service_genre_info.exclude = (UBYTE)FALSE;
                epg_serv_list_filter->filter_mask |= DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY;
                break;
            }
            case TUNERCONT_EVENT_PROP_SFLAGS_HAS_CA:
            {
                /*Get the value of this property. No need to check for the validity status as it is already
                  checked before*/
                ValidateUPNPBooleanString(p_node->operation.relOp.value,&bin_prop_value);
                epg_serv_list_filter->ca_type_mask = (bin_prop_value == TRUE)?CA_TYPE_MASK_SCRAMBLED:CA_TYPE_MASK_FTA;
                epg_serv_list_filter->filter_mask = DVB_SERVICE_FILTER_MASK_CA_TYPE;
                break;
            }
            case TUNERCONT_EVENT_PROP_SFLAGS_IN_BOUQUET:
            {
                /*Get the value of this property. No need to check for the validity status as it is already
                  checked before*/
                ValidateUPNPBooleanString(p_node->operation.relOp.value,&bin_prop_value);
                *dbs_to_search_in = (bin_prop_value == TRUE)?SEARCH_IN_SDBM_BATDB:SEARCH_IN_SDBM_ONSDB;
                break;
            }
            default:
                break;
        }
    }
}

/*******************************************************************************
 *  Function Name : ParseTreeAndCreateParamsList
 *  Description   : Parses the search tree and creates the search filter
 *
 *  Parameters    : [in] tree => Tree denoting the search criteria
 *                  [out]filter_data => Search filter
 *                  [in] num_filter_params => Num of search filters
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ******************************************************************************/
static STATUS ParseTreeAndCreateParamsList(const struct UMS_SCP_Tree *tree,void *filter_data,
                                           ULONG num_filter_params, TUNERCONT_SEARCH_DBS *dbs_to_search_in)
{
    UMS_SCP_TsHandle stack_handle;
    struct UMS_SCP_Node *p_node;
    STATUS status = NOT_OK;

    TUNERCONT_FUNC_ENTRY();

    stack_handle = UMS_SCP_TsCreate();
    if((stack_handle != (UMS_SCP_TsHandle)NULL)&&(tree != NULL))
    {
        p_node = tree->pNode;

        UMS_SCP_TsPush(stack_handle,p_node);

        while(UMS_SCP_TsIsEmpty(stack_handle) == false)
        {
            p_node = UMS_SCP_TsPeek(stack_handle);

            if(p_node->opType == UMS_SCP_BINARY)
            {
                if(UMS_SCP_TsIsBranchVisited(stack_handle,UMS_SCP_TS_LEFT_BRANCH) == false)
                {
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
                }
            }
            else if(p_node->opType == UMS_SCP_UNARY)
            {
                UMS_SCP_TsPop(stack_handle);

                UMS_SCP_TsPush(stack_handle,p_node->operation.unaryOp.expr);
            }
            else
            {
                AddPropValuesToFilter(p_node,&filter_data,&num_filter_params,dbs_to_search_in);
                p_node = UMS_SCP_TsPop(stack_handle);
            }
        }
        UMS_SCP_TsDelete(stack_handle);
        status = OK;
    }
    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : DecideFilterTypeFromSearchParams
 *  Description   : Decides the search type based on the search params found in
 *                  search criteria
 *
 *  Parameters    : [in] search_param_details => Search params found
 *                  [out]filter_type => Filter type required
 *                  [out]filter_data_unit_size => Size of a single search filter
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ******************************************************************************/
static STATUS DecideFilterTypeFromSearchParams(TUNERCONT_SEARCH_PARAM_DETAILS *search_param_details,TUNERCONT_SEARCH_FILTER_TYPE *filter_type,
                                               ULONG *filter_data_unit_size)
{
    STATUS status = NOT_OK;

    if(search_param_details->filter_class == EPG_SERV_LIST_FILTER)
    {
        *filter_type = TYPE_EPG_SERVICE_LIST_FILTER;
        *filter_data_unit_size = sizeof(EPG_SERVICE_LIST_FILTER);
        status = OK;
    }
    else if(search_param_details->filter_class == GENERIC_SEARCH_FILTER)
    {
        switch(search_param_details->search_property)
        {
            case SEARCH_PARAM_LCN_FOUND:
            {
                *filter_type = TYPE_GENERIC_FILTER_LCN;
                *filter_data_unit_size = sizeof(ULONG);
                status = OK;
                break;
            }
            case SEARCH_PARAM_SERVICE_ID_FOUND:
            {
                *filter_type = TYPE_GENERIC_FILTER_SERV_REF;
                *filter_data_unit_size = sizeof(SERVICE_REF);
                status = OK;
                break;
            }
            default:
                break;
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : AddDefaultSearchParamstoFilter
 *  Description   : Adds the default param filters to service list filter over the
 *                  params set from the serach criteria. This is used to search
 *                  only between audio/video services
 *
 *  Parameters    : [in-out] service_list_filter => Service list filter used to
 *                                                  perform the search
 *                  [in] num_of_filters => Number of search filters
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void AddDefaultSearchParamstoFilter(EPG_SERVICE_LIST_FILTER *service_list_filter,ULONG num_of_filters)
{
    /*Set the service type mask, only if the search request is not made for service types explicitly.
      We should filter only audio/video services except interactive services*/
    while(num_of_filters--)
    {
        if(!(service_list_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE))
        {
            service_list_filter->serv_type_mask = (ULONG)ALLOWED_SERVICE_TYPES;
            service_list_filter->filter_mask |= DVB_SERVICE_FILTER_MASK_SERVICE_TYPE;
        }
        service_list_filter++;
    }
}

/*******************************************************************************
 *  Function Name : CreateSearchFilter
 *  Description   : Creates the search filter from the search params found from
 *                  the search tree
 *
 *  Parameters    : [in] tree => Search tree
 *                  [in] search_param_details => Search param details found and validated
 *                  [out]search_filter => Search filter to be returned to UMS
 *  Changes       :
 *  Returns       : OK => Success
 *                  NOT_OK => Failure
 ******************************************************************************/
static STATUS CreateSearchFilter(const struct UMS_SCP_Tree *tree,TUNERCONT_SEARCH_PARAM_DETAILS *search_param_details,
                                 PLUGIN_RESOURCE_DATA *search_filter)
{
    STATUS status = NOT_OK;
    TUNERCONT_SEARCH_FILTER_TYPE filter_type = TYPE_SEARCH_FILTER_INVALID;
    TUNERCONT_SEARCH_FILTER_TYPE *search_filter_type;
    TUNERCONT_SEARCH_DBS *dbs_to_search_in = NULL;
    void *filter_data = NULL;
    ULONG filter_data_size = 0;
    ULONG filter_data_unit_size = 0;

    TUNERCONT_FUNC_ENTRY();

    status = DecideFilterTypeFromSearchParams(search_param_details,&filter_type,&filter_data_unit_size);
    if(status == OK)
    {
        filter_data_size = filter_data_unit_size * search_param_details->num_of_params;
        search_filter->data = UPNP_MGR_MemoryAllocate(sizeof(filter_type) + sizeof(*dbs_to_search_in) + filter_data_size);
        if(search_filter->data != NULL)
        {
            search_filter_type = (TUNERCONT_SEARCH_FILTER_TYPE *)search_filter->data;
            /*Assign the filter type*/
            *search_filter_type++ = filter_type;

            /*Assign the memory to store the dbs to search in*/
            dbs_to_search_in = (TUNERCONT_SEARCH_DBS *)search_filter_type;
            /*Important: Reset the dbs to search in to INVALID_DB_TO_SEARCH. This would get filled based on if the search query
                         has vx:X_serviceFlags@inBouquet*/
            *dbs_to_search_in = INVALID_DB_TO_SEARCH;

            /*Assign the memory for filter data*/
            filter_data = (void *)(dbs_to_search_in + SKIP_SEARCH_DBS_TYPE);

            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search filter data pointer: %X",filter_data));
            memset(filter_data,0x0,filter_data_size);
        }
    }

    if((search_filter->data != NULL)&&(filter_data != NULL))
    {
        status = ParseTreeAndCreateParamsList(tree,filter_data,search_param_details->num_of_params,dbs_to_search_in);
        if(status == OK)
        {
            if(filter_type == TYPE_EPG_SERVICE_LIST_FILTER)
            {
                AddDefaultSearchParamstoFilter(filter_data,search_param_details->num_of_params);
            }

            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"DBs to search in from query: %X",*dbs_to_search_in));

            /*This would indicate that the db is not decided from the search query so search in both
              BATDB(For Bouquet services) and ONSDB(Other network services which are scanned and added)*/
            if(*dbs_to_search_in == 0)
            {
                *dbs_to_search_in = TUNERCONT_DEAFULT_SEARCH_DBS;
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"DBs to search by default: %X",*dbs_to_search_in));
            }
        }
        else
        {
            UPNP_MGR_MemoryFree(search_filter->data);
            search_filter->data = NULL;
        }
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*CQ:1287154 : Please go through the attached PDF in CQ database to know the supported
               search criterias*/
/*******************************************************************************
 *  Function Name : TUNERContainer_CdsGetObjectFilter
 *  Description   : Creates a search filter based on the search criteria provided as parameter.
 *
 *  Parameters    : [in] search_criteria => String having the search criterua to be converted to a search filter
 *                  [in] priv => The priv data which is registered for item during item registration
 *                  [out]object_filter => The filter handle which is passed back to the caller
 *  Changes       :
 *  Returns       : UMS_SCP_STATUS_OK => Succes
 *                  UMS_SCP_STATUS_INVALID_PARAM  => Invalid Param
 *                  UMS_SCP_STATUS_FAILED => Failure
 *                  UMS_SCP_STATUS_INVALID_SEARCH => Search query entered is invalid
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_CdsGetObjectFilter(const UMS_String search_criteria,
                                              void *priv,
                                              UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    BOOLEAN valid_search_criteria = FALSE;
    TUNERCONT_SEARCH_PARAM_DETAILS search_param_details = {0,SEARCH_PARAM_NULL,INVALID_SEARCH_FILTER};
    PLUGIN_RESOURCE_DATA *search_filter;
    struct UMS_SCP_Tree *tree = NULL;

    TUNERCONT_FUNC_ENTRY();

    if((search_criteria == NULL)||(object_filter == NULL))
    {
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        /*Get a free search filter*/
        status = PluginGetResource(TYPE_SEARCH_FILTER,&search_filter);
        if(status == OK)
        {
            /* CQ 1482892 Create the parse tree for the search criteria */
            sys_status = UMS_SCP_Parse((const char *)search_criteria, &tree);

            if(sys_status == UMS_SCP_STATUS_OK)
            {
                /*Get the number of params required to store the search params by parsing the search tree*/
                valid_search_criteria = ValidateAndGetParamDetails(tree,&search_param_details);
                if((valid_search_criteria == TRUE)&&(search_param_details.num_of_params > 0))
                {
                    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Search critaria is valid"));
                    search_filter->num_of_data_units = search_param_details.num_of_params;
                    status = CreateSearchFilter(tree,&search_param_details,search_filter);
                    if(status == OK)
                    {
                        TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Search filter created successfully"));
                        /*Pass the object filter to UMS*/
                        *object_filter = (UMS_CDS_FILTER_HANDLE)search_filter;
                        sys_status = UMS_CDS_CB_STATUS_OK;
                    }
                    else
                    {
                        TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Search filter creation failed"));
                    }
                }
                else
                {
                    TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Search criteria is invalid"));
                    sys_status = UMS_CDS_CB_STATUS_INVALID_SEARCH;
                }
            }
            else
            {
                TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Search criteria is Not supported"));
                /*CQ1909688: Return UMS_CDS_CB_STATUS_INVALID_SEARCH to UMS in case the search criteria
                is not supported so that upnp error code 708 will be correctly returned to CD.*/
                sys_status = UMS_CDS_CB_STATUS_INVALID_SEARCH;
            }

            if(sys_status != UMS_CDS_CB_STATUS_OK)
            {
                PluginFreeResource(TYPE_SEARCH_FILTER,search_filter);
            }
        }
        else
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Failed to get a free search filter"));
        }
    }

    if(NULL != tree)
    {
        /* Free the parse tree if it was created successfully */
        UMS_SCP_FreeParseTree(tree);
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_FreeObjectFilter
 *  Description   : Free a search filter previously acquired before through
 *                  TUNERContainer_CdsGetObjectFilter or TUNERContainer_GetDefaultObjectFilter
 *
 *  Parameters    : [in]object_filter => The handle to the object filter which needs to be freed
 *                  [in]priv => The priv data which is registered for item during item registration
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success,
 *                  UMS_CDS_CB_STATUS_INVALID_PARAM  => Invalid Param
 ******************************************************************************/
SYSTEM_STATUS TUNERContainer_FreeObjectFilter(UMS_CDS_FILTER_HANDLE object_filter,void *priv)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_OK;
    PLUGIN_RESOURCE_DATA *search_filter = (PLUGIN_RESOURCE_DATA *)object_filter;

    TUNERCONT_FUNC_ENTRY();

    if(search_filter != NULL)
    {
        PluginFreeResource(TYPE_SEARCH_FILTER,search_filter);
    }
    else
    {
        TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"TUNERCONT: Null filter handle"));
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    TUNERCONT_FUNC_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *
 *  Function Name : TUNERContainerNotificationCb
 *  Description   : This will perform the registration of Tuner container plugin
 *                  as a client to SDBM.
 *
 *  Parameters    : [in]event => Event to be notified
 *                  [in]payload => Payload of the event containing data related to
 *                                 the event
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef ENABLE_EMD_SUPPORT
static void TUNERContainerNotificationCb(DBC_CLIENT_HANDLE handle, ULONG event,
    void *payload)
{
    switch(event)
    {
        case EVENT_DBS_BAT_UPDATED:
        case EVENT_DBS_SDT_UPDATED:
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
                "Tuner Container notification received from EMD, event: %d",event));
            UMS_CDS_ContainerUpdate(f_tuner_container_id);
            break;
        }
        default:
            break;
    }
}
#else
static void TUNERContainerNotificationCb(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload)
{
    switch(event)
    {
        case EVENT_SDBM_BAT_UPDATED:
        case EVENT_SDBM_SDT_UPDATED:
        {
            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
                "Tuner Container notification received from SDBM, event: %d",event));
            UMS_CDS_ContainerUpdate(f_tuner_container_id);
            break;
        }
        default:
            break;
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : TunerContainer_DB_Init
 *  Description   : This will perform the registration of Tuner container plugin
 *                  as a client to DB.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS TunerContainer_DB_Init(void)
{
    STATUS status = ERROR;
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    client_info.callback = (DBC_CallbackFunction)TUNERContainerNotificationCb;
    snprintf((char *)client_info.name, DBC_MAX_CLIENT_NAME_LENGTH, TUNER_CONTAINER_CLIENT_NAME);

    system_status = DBC_RegisterClient(&client_info, &f_tcont_db_handle);
    if (system_status == DP_API_STATUS_OK)
    {
        status = OK;
    }
    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
        "DBC_RegisterClient: system_status[0x%x] status[%d] handle[0x%x]",
            system_status, status, f_tcont_db_handle));
#else
    SDBM_CLIENT_PARAMS tcont_sdbm_params;

    /*Fill the SDBM client parms for tuner container*/
    snprintf((char *)tcont_sdbm_params.name,MAX_CLIENT_NAME_LENGTH,TUNER_CONTAINER_CLIENT_NAME);
    tcont_sdbm_params.callback = TUNERContainerNotificationCb;

    /*Register Tuner container with SDBM client*/
    status = SDBM_API_RegisterClient(&tcont_sdbm_params,&f_tcont_db_handle);
    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
        "SDBM_API_RegisterClient: status[%d] handle[0x%x]",
        status, f_tcont_db_handle));
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : TunerContainer_DB_Term
 *  Description   : This will perform the deregistration of Tuner container plugin
 *                  from EMD.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS TunerContainer_DB_Term(void)
{
    STATUS status = ERROR;
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;

    /*Deregister TUNER Container as client from EMD*/
    system_status = DBC_DeRegisterClient(f_tcont_db_handle);
    if (system_status == DP_API_STATUS_OK)
    {
        status = OK;
    }
    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
        "DBC_DeRegisterClient: system_status[0x%x] status[%d]",
        system_status, status));
#else
    /*Deregister TUNER Container as client from SDBM*/
    status = SDBM_API_DeRegisterClient(f_tcont_db_handle);
    TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
        "SDBM_API_DeRegisterClient: status[%d]", status));
#endif
    return status;
}

/*******************************************************************************
 *  UmsDmPlannerPluginGetURIDetailByInst
 *  is to get uri details based on the uri instance.
 *
 *  param[in] obj_handle - object handle.
 *  param[in] instance - uri instance.
 *  param[out] uri_type - pvr container uri type.
 *  param[out] uri_instance - uri instance of type uri_type
 *
 *  Returns None
 ******************************************************************************/
static void UmsDmTunerPluginGetURIDetailByInst(TUNERCONT_CURRENT_SERVICE_INFO *service_info,
                                                   uint32_t instance,
                                                   UMS_DM_TUNER_URI_TYPE *uri_type,
                                                   uint32_t *uri_instance)
{
#ifdef ENABLE_LIVE_STREAMING
    UMS_DM_TRANSCODER_CONFIG *transcoder_config;
#endif

    *uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    *uri_instance = 0;

    do
    {
        if (instance == 0)
        {
            *uri_type = UMS_DM_TUNER_URI_TYPE_SERVICE;
            break;
        }

        if ((instance == 1) && (HYBRID_SERVICE == service_info->serv_info.epg_serv_info.hybrid_serv_info.delivery_type_mask))
        {
            *uri_type = UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE;
            break;
        }

#ifdef ENABLE_LIVE_STREAMING

        transcoder_config = UMS_DM_GetTranscoderConfig();

        if (transcoder_config->num_profiles > 0)
        {
            if ((HYBRID_SERVICE == service_info->serv_info.epg_serv_info.hybrid_serv_info.delivery_type_mask)
                &&(instance <= ((transcoder_config->num_profiles*2)+1)))
            {
                *uri_instance = (instance-2)/2;

                if(instance&1)
                {
                    *uri_type = UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE_STREAMING;
                }
                else
                {
                    *uri_type = UMS_DM_TUNER_URI_TYPE_SERVICE_STREAMING;
                }
            }
            else if (instance <= transcoder_config->num_profiles)
            {
                *uri_type = UMS_DM_TUNER_URI_TYPE_SERVICE_STREAMING;
                *uri_instance = instance - 1;
            }
			break;
        }
#endif

    }while(0);
}

/*******************************************************************************
 *
 *  Function Name : UMS_DM_TUNER_PLUGIN_ParseUri
 *
 *  Description   : This function scans the given URI and if it matches the format of
 *                  Recorded Content streaming uri, then it extracts the
 *                  details from the uri.

 *  param[in] uri - the uri to be parsed.
 *  param[out] extract - the extracts from the given uri.
 *
 *  Changes       :
 *  Returns       : #OK, NOT_OK
 *
 *
 ******************************************************************************/
STATUS UMS_DM_TUNER_PLUGIN_ParseUri(UBYTE *uri,
                                           UMS_DM_URI_EXTRACT *extract)

{
    STATUS  status = NOT_OK;
#ifdef ENABLE_LIVE_STREAMING
    char temp_buffer[UMS_DM_TRANSCODING_URI_PARSER_BUFFER_LENGTH] = {0};
    char *temp_ptr;
    char *uri_parser;
    int i;
    UMS_DM_TRANSCODER_CONFIG *transcoder_config;
    ULONG nw_id = 0;
    ULONG ts_id = 0;
    ULONG ser_id = 0;

    transcoder_config = UMS_DM_GetTranscoderConfig();

    if (uri != NULL)
    {
        TUNERCONT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "UMS_DM_TUNER_PLUGIN_ParseUri",
                            "%s",
                            uri));
        //http://192.168.1.3:4730/trans/CHAN:210:22:2207:Profile_AVC_BP_L4_AAC_ADTS_HE_400x224_25FPS_16X9_1024Kbps.ts

        uri_parser  = (char *)uri;

        do
        {
            if (UPNP_MGR_GetIPv4AddressAsString(temp_buffer) != OK)
            {
                TUNERCONT_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "Getting IP Address Failed"));
                break;
            }

            /* 1. URL Scheme verification */
            temp_ptr = strstr((char *)uri_parser, UMS_DM_LIVE_STREAMING_URL_SCHEME);

            if (temp_ptr != uri_parser)
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "URL Scheme Mismatch"));
                break;
            }
            uri_parser += strlen (UMS_DM_LIVE_STREAMING_URL_SCHEME);

            /* 2. IP Address verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {

                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "IP ADDRESS Mismatch"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            /* 3. IP Address:Port No delimiter Verification */
            if (*uri_parser != ':')
            {

                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "IP ADDRESS: Port delimiter Mismatch"));
                break;
            }
            uri_parser += 1;

            sprintf (temp_buffer, "%lu/", transcoder_config->content_live_streaming.port_no);
            /* 4. Port No Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {

                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "Port No. Mismatch"));
                break;
            }
            uri_parser += strlen (temp_buffer);

            /* 5. URI Prefix Verification */
            temp_ptr = strstr((char *)uri_parser, (char *)transcoder_config->content_live_streaming.uri_prefix);
            if (temp_ptr != uri_parser)
            {

                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "Transcode URI Prefix Mismatch"));
                break;
            }
            uri_parser += strlen ((char *)transcoder_config->content_live_streaming.uri_prefix);
            if (extract == NULL)
            {
                status = OK;
                break;
            }


            sprintf (temp_buffer, "/CHAN");
            /* 6. PVR Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "/PVR: Missing or Misplaced"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            if (extract == NULL)
            {
                status = OK;
                break;
            }

            /* 7. Folder Name extraction */

            temp_ptr = strstr((char *)uri_parser, ":");
            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= UMS_DM_TRANSCODING_URI_PARSER_BUFFER_LENGTH))
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Unknown Program Name"));
                break;
            }
            uri_parser += 1;

            if (sscanf(uri_parser, "%d:%d:%d",(int*)&nw_id,
                                               (int*)&ts_id,
                                               (int*)&ser_id) == 3)
            {
                extract->extract.live_streaming.nw_id = nw_id;
                extract->extract.live_streaming.ts_id = ts_id;
                extract->extract.live_streaming.ser_id = ser_id;

                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "service triplet from URI : %d %d %d",
                                extract->extract.live_streaming.nw_id,
                                extract->extract.live_streaming.ts_id,
                                extract->extract.live_streaming.ser_id));

            }
            else
            {
                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_TUNER_PLUGIN_ParseUri",
                                "Failed to fetch service triplet from URI"));
                break;

            }


            temp_ptr = strstr((char *)uri_parser, ":");
            if (temp_ptr == NULL)
            {
                break;
            }
            uri_parser = temp_ptr+1;
            temp_ptr = strstr((char *)uri_parser, ":");
            if (temp_ptr == NULL)
            {
                break;
            }

            uri_parser = temp_ptr+1;
            // :2207:Profile_AVC_BP_L4_AAC_ADTS_HE_400x224_25FPS_16X9_1024Kbps.ts
            temp_ptr = strstr((char *)uri_parser, ":");
            if (temp_ptr == NULL)
            {
                break;
            }
            uri_parser = temp_ptr+1;


            /* 8. Profile name extraction */
            temp_ptr = strstr((char *)uri_parser, ".ts");

            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= UMS_DM_TRANSCODER_PROFILE_NAME_MAX_LENGTH))
            {

                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Unknown Profile Name"));
                break;
            }
            /* Convert Profile name to Profile ID */
            for (i=0;i<transcoder_config->num_profiles;i++)
            {

                if (strncmp(uri_parser,
                            (char *)transcoder_config->profiles[i].profile_name,
                            transcoder_config->profiles[i].profile_name_len) == 0)
                {
                    extract->extract.live_streaming.profile_id = transcoder_config->profiles[i].profile_id;
                    break;
                }
            }

            if (i>=transcoder_config->num_profiles)
            {

                TUNERCONT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Unknown Profile Name"));
                break;
            }

            extract->uri_type       = UMS_DM_TUNER_URI_TYPE_LIVE_STREAMING;
            extract->container_type = UMS_DM_CONTAINER_TYPE_TUNER;

            status = OK;
        }while (0);
    }
#endif
    return status;

}

