/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV-API4
*  Task/Module Name    : SI Enquiry
*  File Name           : APISiEnq.h
*  Author              : Ian Parsons
*  Originated          : 25 Jan 96
*
*  Description         : Header file for the API of the SI Enquiry functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   basawarajb  $$Date:   Jul 04 2007 11:48:12  $
*
******************************************************************************/
/* Phase 4.0 - Merged on top of 1.20.1.1 */

#ifndef APISIENQ_H_INCLUDED

#define APISIENQ_H_INCLUDED /*!< API for SI enquiries is included  */
/*! \file apisienq.h
 *  \brief API for Service Information Enquiries
 *
 *  The Service Information Enquiries (SI ENQ) are used to extract specific data from the DVB
 *  tables residing in the DB Manager's section memory
 *
 */

 /*********************
 *  Defines           *
 *********************/


/*! \ingroup apisienq_defines
 * @{
 */


#define MAX_REQUESTED_EVENTS    (16) /*!< Maximum number of events requested  */

/* user byte mask definitions */
#define USER_BYTES_NONE         0 /*!< Zero user bytes  */
#define USER_BYTES_1            1 /*!< first user byte  */
#define USER_BYTES_1_2          2 /*!< second user byte   */
#define USER_BYTES_1_2_3        3 /*!< third user byte  */

#define USER_BYTES_ALL          4 /*!< number of total user bytes  */

/* Changed for IP_STREAMING*/
#define OOB_EI_GL_SORT_BY_TIME                  (0x0000)/*!< get OOB Event List Sorted by time  */
#define OOB_EI_GL_SORT_BY_AZ                    (0x0100)/*!< get OOB Event List Sorted Alphabetically  */
#define OOB_EI_SORT_BY_ORDER_NUM                (0x20)/*!< get OOB Event List Sorted by number  */

#define OOB_EI_NO_LOCATOR_FLAG                  (0x80)/*!< Get OOB Group Members from OIG without using locator data */

/* search criteria flags*/
#define OOB_EI_GL_DIRECTION                         (0x0004)/*!< Get OOB Event List in fwd/backward direction */
#define OOB_EI_GL_INCLUDE_CURRENT                   (0x0002)/*!< Include current Event or not  */
#define OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2        (0x0001)/*!< Filter by content Nibble 2 */

#define OOB_EI_IPPV_FLAG                            (0x8000)/*!< IPPV flag */

/* delivery descriptor tags as defined in dvb.h  -  CQ 18060 */
#define SAT_DELIVERY_SYSTEM                 (0x43) /*!< tag of delivery system(SAT)  */
#define CABLE_DELIVERY_SYSTEM               (0x44) /*!< tag of cable delivery system  */
#define TERRESTRIAL_DELIVERY_SYSTEM         (0x5A) /*!< tag of terrestrial delivery system   */
#define ANALOGUE_CABLE_DELIVERY_SYSTEM      (0xE6) /*!< tag of analog cable delivery system  */
#define ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM  (0xFA) /*!< tag of delivery system(ISDBT) for Engine reference*/


#define EXTENSION_DESCRIPTOR_TAG         (0x7F) /*!< extension descriptor tag used for dvb-t2 delivery system  */
#define T2_DELIVERY_EXTENDED_TAG        (0x04) /*!< extension tag used for dvb-t2 delivery system  */

#define IP_DELIVERY_SYSTEM              (0XE9) /* Added for Get IP-Zapper project. */
#define LOCATE_SERVICE_REF              (0x01) /*!<  Location of service reference */
#define LOCATE_EVENT_REF                (0x02) /*!< Location of event reference  */
#define LOCATE_LINKAGE_REF               (0x03) /*!< Location of linkage reference  */

#define LINKAGE_DESC_TAG                 (0x4A) /*!< linkage descriptor tag */
#define LINKAGE_TYPE_HOME_TS             (0x89) /*!< Home TS descriptor tag from BAT*/

/* lang set as {'0','0','0'} */
#define DEFAULT_LANG_NULL              0x303030 /*!< default null  */

/* EPG information in SDT will have a maximum of 15 bytes for Service Genre */
#define BYTES_SERVICE_GENRE_LEN (15) /*!<   Number of bytes allowed for service genre */

#define OOB_EI_IX_INCLUDE_SYNOPSIS (0x0001)         /*!< To Include Synopsis also */
#define INCLUDE_CRID_INFO                  (0x0008)         /*!< To Include crid information also */

#define CANCEL_ALL_REQ              (0x00)         /*!< To Cancel All the grid window requests made */
#define CANCEL_SPECIFIED_REQ        (0x01)         /*!< To Cancel a specific the grid window request */

#define NUM_EXTENDED_SI_REQUEST_INFO_BYTES (16)  /*!< max no of si request info bytes */

/* this will be used by application to validate the tag
 * returned in the descriptor AUDIO_DESC_EX */
#define INVALID_COMPONENT_TAG        ( 0xFF )

#define MAX_MEDIA_URI_LEN				512

/*! @} */
/**************
 *  typedefs  *
 **************/

/*! \ingroup apisienq_general_types
 * @{
 */

/*! \brief  description tag */
typedef ULONG DESC_TAG;
/*! \brief  description number */
typedef ULONG DESC_NUM;
/*! \brief  User Byte Mask parameters*/
typedef UBYTE USER_BYTE_MASK;
/*! \brief  Component Tag*/
typedef USHORT COMPONENT_TAG;
/* @} */

/**************
 *  structs   *
 **************/

/*! \ingroup apisienq_general_types
 * @{
 */

/*! \brief  structure for inner description parameters */
typedef struct
{
  UBYTE   user_byte_1;
  UBYTE   user_byte_2;
  UBYTE   user_byte_3;
  UBYTE   user_byte_4;
  USER_BYTE_MASK user_byte_mask;
}INNER_DESC;

/* ! \brief  Mosaic Logical Cell parameters */
typedef struct
{
  UBYTE   logical_cell_id;
  UBYTE   first_elem_cell;
  UBYTE   last_elem_cell;
  UBYTE  cell_presentation_info;
}LOGICAL_CELL;

/*! \brief   Bouquet reference parameters */
typedef struct tag_bouquet_id
{
  USHORT bouq_id;
}BOUQUET_REF;

/*! \brief   Mosaic Cell Linkage parameters */
typedef union
{
  BOUQUET_REF bouquet_ref;
  SERVICE_REF service_ref;
  DVB_EVENT_REF dvb_event_ref;
}CELLINK;

/*! \brief  structure giving information on event that may be repeat telecasted */
typedef struct
{
   ULONG   event_start_time;
   USHORT  event_start_day;
   USHORT  service_id;
   USHORT  transport_stream_id;
   USHORT  original_network_id;
   USHORT  reserved;
   UBYTE   event_genre;
   UBYTE   event_content;
}EVENT_REPEAT_INFO;

/*! \brief   Schedule Grid Event parameters */
typedef struct
{
  USHORT  event_start_day;
  ULONG   event_start_time;
  ULONG   event_duration;
  USHORT  event_id;
  UBYTE   event_genre;
  UBYTE   event_content;
  UBYTE   event_rating;
  UBYTE   *event_name; /*Max 30 but should add one for null terminator */
} GENRE_SCH_GRID_EVENT;

/*! \brief   Information about a Service */
typedef struct
{
  UBYTE eitsc_flag;
  UBYTE eitpf_flag;
  UBYTE free_ca_mode;
  UBYTE running_status;
}SERV_INFO;

/*! \brief   Reference Information on a Near-video-on-demand Service */
typedef struct
{
  ULONG  ref_event_start_time;
  ULONG  ref_event_duration;
  UBYTE  *event_name;
  USHORT  ref_event_start_day;
  USHORT  ref_event_id;
  UBYTE  event_content;
  UBYTE  event_genre;
  UBYTE  event_rating;
  UBYTE   event_name_length;
} NVOD_GENRE_REF_EVENT;

/*! \brief   Information about event which can be time-shifted (Near-video-on-demand)  */
typedef struct
{
  ULONG  ts_event_start_time;
  ULONG  ts_event_duration;
  USHORT  ts_event_start_day;
  USHORT  ts_event_id;
  SERVICE_REF  ts_service_ref;
  UBYTE  ts_event_content;
} NVOD_TIME_SHIFT_EVENT;

/*! \brief  Information about event which is extended by PVR service  */
typedef struct extended_event_info
{
    UBYTE *event_synopsis;
    UBYTE *event_title;
    UBYTE event_synopsis_length;
    UBYTE event_title_length;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    ULONG event_duration;
    UBYTE *default_event_title;
    UBYTE default_event_title_length;
}EXTENDED_EVENT_INFO;

/*! \brief   Schedule of the different events in the GRID list */
typedef struct gener_sch_grid_list
{
    SERVICE_REF service_ref;
    UBYTE *event_name;
    ULONG event_start_time;
    ULONG event_duration;
    USHORT event_start_day;
    USHORT event_id;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
}GENRE_SCH_GRID_LIST;

/*! \brief   Extended structure for schedule of the different events in the GRID list */
typedef struct gener_sch_grid_list_ex
{
    SERVICE_REF service_ref;
    UBYTE *event_name;
    ULONG event_name_length;
    ULONG event_start_time;
    ULONG event_duration;
    USHORT event_start_day;
    USHORT event_id;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    void *reserved1;                    /*!< Reserved for future usage */
    ULONG length_reserved1;             /*!< Reserved for future usage */
    void *reserved2;                    /*!< Reserved for future usage */
    ULONG length_reserved2;             /*!< Reserved for future usage */
}GENRE_SCH_GRID_LIST_EX;


/* Structures for Grid Window */

/*! \brief     Types of band: in_band or out of band(OOB) and distingishing between sync and async */
typedef enum tag_grid_flags
{
    GRID_FLAG_BAD_FLAG      = 0x00000000,
    GRID_FLAG_SYNC          = 0X00000001,
    GRID_FLAG_ASYNC         = 0X00000002,
    GRID_FLAG_CIRCULAR      = 0X00000004,   /* EPG set this flag always for Circular guide feature */
    GRID_FLAG_BACKWARD      = 0X00000008,   /* EPG set this flag only when query is done in backward direction for Circular guide feature */
    GRID_FLAG_IN_BAND       = 0x00000010,
    GRID_FLAG_OUT_OF_BAND   = 0X00000020
} GRID_FLAGS;
/*! \brief  payload structure for grid window response  */
typedef struct tag_pl_oob_grid_window
{
    ULONG error_code;
    ULONG req_id;
}PL_OOB_GRID_WINDOW;

/*! \brief  structure grid window request */
typedef struct tag_grid_window_req
{
    NDS_TIME    start_date_time;
    ULONG       window_duration;    /*End day_time*/
    UBYTE       include_current_event;
    USHORT      flag;               /*for synopsis_required, epg_info_required and CRID_info_required*/
}GRID_WINDOW_REQ;

/*! \brief  structure of grid window event */
typedef struct tag_grid_event_info
{
    CRID_INFO   *event_crid_info;
    NDS_TIME    start_date_time;
    ULONG       event_duration;
    USHORT      event_id;
    USHORT      price;
    USHORT      private_data_len;
    UBYTE       *private_data_byte;
    UBYTE       *additional_info;   /* #define  MAX_EPG_INFO_LENGTH   1 */
    UBYTE       *event_title;
    UBYTE       *synopsis;
    UBYTE       event_rating;
    UBYTE       event_content;
    UBYTE       user_nibble;
    UBYTE       flag;               /* synopsis_included , is_ippv , is_oppv , reserved */
}GRID_EVENT_INFO;

/*! \brief  structure of grid window service */
typedef struct tag_grid_service_info
{
    SERVICE_REF     serv_ref;
    GRID_EVENT_INFO *p_grid_event;
    USHORT          private_data_len;
    UBYTE           *private_data_byte;
    UBYTE           no_of_events;
}GRID_SERVICE_INFO;

/*! \brief     event posses catch up capability or not */
typedef enum event_property_type
{
    CATCH_UP_AVAILABILITY = 0,
    EVENT_PROPERTY_LONG_SYNOPSIS = 1,
    RESTART_AVAILABILITY = 2,
    EVENT_PROPERTY_LAST /*only to denote last element, don't use as constant*/
}EVENT_PROPERTY_TYPE;

/*! \brief  union of event_property_val use to signal whether catch up capability exist
for the event or not*/
typedef union event_property_val
{
    UBYTE byte_val;
    ULONG long_val;
    USHORT short_val;
    BOOLEAN bool_val;
    void * void_ptr;
}EVENT_PROPERTY_VAL;

/*event properies*/
typedef struct event_properties
{
    EVENT_PROPERTY_TYPE type;
    EVENT_PROPERTY_VAL property_val;
}EVENT_PROPERTY;


/*! \brief  structure of grid window response */
typedef struct tag_grid_window_resp
{
    GRID_SERVICE_INFO   *grid_resp_serv;
    USHORT              private_data_len;
    UBYTE               *private_data_byte;
    UBYTE               num_services;
    UBYTE               no_of_events;
    UBYTE               max_title_length;
    UBYTE               max_synopsis_length;
    UBYTE               max_epg_info_length;
}GRID_WINDOW_RESP;

/*! \brief   description about audio of the service */
typedef struct audio_desc
{
    ISO639 lang;
    AUDIO_COMPONENT_TYPE type;
}AUDIO_DESC;

/*! \brief   Information about references for linkage  */
typedef struct
{
    USHORT bat_nit_id;
    UBYTE linkage_type;
}LINKAGE_REF;

/*! \brief   decscription of input data to get  the descriptor information of the specified descriptor from EIT or SDT */
typedef struct
{
      UBYTE tag;
      DESC_NUM desc_num;
      union DESC_INPUT_
      {
            DVB_EVENT_REF *event_ref;
            SERVICE_REF *service_ref;
            LINKAGE_REF *linkage_ref;
      } type;
} DESC_INPUT_DATA;

/*! \brief   Extended description about audio of the service */
typedef struct audio_desc_ex
{
    AUDIO_COMPONENT_TYPE type;
    ISO639 lang;
    COMPONENT_TAG component_tag;
    void *reserved;
} AUDIO_DESC_EX;

/*! \brief   component tag and service reference to fetch descriptor data for that tag */
typedef struct _COMPONENT_DESC_DATA_
{
    DVB_EVENT_REF event_ref;
    COMPONENT_TAG component_tag;
    ULONG         reserved;
} COMPONENT_DESC_DATA;

/*! \brief   Structure giving information for EPG from Service Description Table */
typedef struct epg_info_from_sdt
{
    UBYTE num_of_genres;
    UBYTE service_genre_bytes[BYTES_SERVICE_GENRE_LEN];
}EPG_INFO_FROM_SDT;

/*! \brief   Structure giving information for EPG from Service Description Table.
 *  This has the same structure as #EPG_INFO_FROM_SDT. Going forward,
 *  #EPG_INFO_FROM_SDT shall be deprecated. */

typedef struct _DESC_GENRE_INFO_
{
    UBYTE num_of_genres;
    UBYTE service_genre_bytes[BYTES_SERVICE_GENRE_LEN];
    USHORT service_genre_order_bytes[BYTES_SERVICE_GENRE_LEN];
}DESC_GENRE_INFO;

/*! \brief   decscribes the type of group of events,either belonging to series CRID or push CRID    */
typedef enum group_type
{
     NO_GROUP=0,
     S_GROUP,     /* Series CRID */
     P_GROUP        /*Push Crid*/
}GROUP_TYPE;

/*! \brief  the linkage info required to search in NIT/BAT/SDT/EIT */
typedef struct linkage_desc_request_info
{
  TABLE_TYPE table_type; /* Currently supported - BAT/NIT/SDT/EIT */
  UBYTE linkage_type; /* DVB or Private range */
  union
  {
    USHORT network_id; /* MUST - if Table Type is NIT */
    USHORT bouquet_id; /* MUST - if Table Type is BAT */
    SERVICE_REF service; /* MUST - if Table Type is SDT */
    DVB_EVENT_REF event_ref; /* MUST - if Table Type is EIT */
    UBYTE reserved[NUM_EXTENDED_SI_REQUEST_INFO_BYTES];
 /* To accomodate ts_id, service_id, event_id, tag & others in future */
  }si_request_info;
}LINKAGE_DESC_REQUEST_INFO;

/*! \brief   Information about Linkage Descriptor */
typedef struct linkage_descriptor_info
{
    UBYTE*      private_data_buffer;
    /* __IN/OUT__ Private data. Buffer has to be allocated by app */
    USHORT      private_data_len; /* __IN/OUT__ Private data length */
    SERVICE_REF linkage_service; /* __IN/OUT__ Linkage Service */
}LINKAGE_DESC_INFO;

/*! \brief   Information about OPPV Price */
typedef struct EVENT_PRICE_INFO
{
    UBYTE* price;                       /*!< [Out]Price Information */
    ULONG* price_info_length;           /*!< [In/Out]Price Information length */
} EVENT_PRICE_INFO;

/*! \brief   Contains content list request status */
typedef struct content_list_req_status
{
    STATUS status;                      /*!< [Out]Content list request status */
    ULONG max_events;                   /*!< [Out]Number of events the response contains */
}CONTENT_LIST_REQ_STATUS;

/*! \brief   */
typedef void (*ContentListCb)(CONTENT_LIST_REQ_STATUS request_status,
                              USHORT request_handle);

typedef struct _REQUEST_AUX_INFO
{
    DVB_EVENT_REF event_ref;
    AUX_DATA_COMP_TYPE Aux_Comp_type;
}REQUEST_AUX_INFO;

typedef struct service_drm_attributes_{
    BOOLEAN is_drm_free;
    BOOLEAN is_subscription;
    BOOLEAN is_oppv;
    BOOLEAN is_bundle;
    BOOLEAN is_isu;
    BOOLEAN has_fecm;
    BOOLEAN is_ippv;
}SERVICE_DRM_ATTRIBUTES;

typedef struct service_media_{
    UBYTE uri[MAX_MEDIA_URI_LEN];
    UBYTE mimetype[MAX_MEDIA_URI_LEN];
    ULONG uri_len;
    ULONG mimetype_len;
    ULONG classification_type;
    BOOLEAN adult;
}SERVICE_MEDIA;
/* @} */
/**************
 *  Protos    *
 **************/

/*! \ingroup apisienq_functions
 * @{
 */

/*! \brief   Function Prototypes */

/*sdt_nq.c */
/****************************************************************************
 *
 *  Function Name : APICommenceServiceEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                  This function opens and locks the SDT ready for a sequence of enquiries. This
 *                          prevents the Database (DB) Manager from updating the SDT while it is being
 *                          accessed. Although each service enquiry function individually prevents table
 *                          updating, this function allows a succession of enquiries to be made to a
 *                          consistent database.
 *
 *  \param[]             none
 *  \return                STATUS                      OK,  Non-zero error code
 *
 *****************************************************************************/
STATUS APICommenceServiceEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIFinishServiceEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                 This function closes and unlocks the SDT after a sequence of enquiries.
 *
 *  \param[]            none
 *  \return               STATUS                        OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIFinishServiceEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIServiceName
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the service name for a specified service in the SDT.
 *
 *  \param[in]          *service_ref        Pointer to the service reference(service, transport
 *                                          stream and original network identifications) of the
 *                                          service for which the service name is required.
 *  \param[out]         *name               Pointer to buffer in which to store the NULL
 *                                          terminated service name.
 *  \param[in]          max_size            Maximum size of the service name (in
 *                                          bytes), including the string terminator.
 *  \return               STATUS            OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name : APIServiceProvider
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the name of the service provider (for example, "BBC")
 *                          for a specified service in the SDT.
 *
 *  \param[in]          *service_ref        Pointer to the service reference (service, transport
 *                                          stream and original network identifications) of the
 *                                          service for which the service provider's
 *                                          name is required
 *  \param[out]        *provider            Pointer to buffer which will store the NULL
 *                                          terminated service provider's name
 *  \param[in]          max_size            Maximum size of the service provider's
 *                                          name (in bytes), including the string terminator.
 *  \return                STATUS           OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIServiceProvider(const SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name : APIServiceInfo
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the service information for a specified service in the SDT.
 *
 *  \param[in]          *service_ref                  Pointer to the service reference (service, transport
 *                                                    stream and original network identifications) of the
 *                                                    service for which the service information is required.
 *  \param[out]         *service_info                 Pointer to the service information.
 *  \return                STATUS                        OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info);

/* apiserv.c */
/****************************************************************************
 *
 *  Function Name : APINumServices
 *
 ******************************************************************************/
/*!
 *  \brief                   This function counts the number of services of a specified type available
 *                 within the SDT.
 *
 *  \param[in]           service_type             The type of service to be counted.
 *                                    Service type described in DVB EN 300 468
 *  \param[out]         *service_count         Pointer to the number of services of the specified type
 *  \return                STATUS                   OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINumServices(UBYTE service_type, USHORT *service_count);
/****************************************************************************
 *
 *  Function Name : APIServiceRef
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the service reference data for a particular service
 *                   of a specified service type in the SDT.
 *  \param[in]              service_type                    The type of service for which to retrieve the
 *                                         service reference data. Service type
 *                                        described in DVB EN 300 468
 *  \param[in]              service_number               The number of the service of the
 *                                                                      specified type for which to retrieve the
 *                                         service reference data.
 *  \param[out]            *service_ref                     Pointer to the service reference data.
 *  \return                   STATUS                           OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref);
/****************************************************************************
 *
 *  Function Name : APIServiceType
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the service type for a specified service in the SDT.
 *
 *  \param[in]              *service_ref                        Pointer to the service reference (service,
 *                                                                          transport stream and original network
 *                                            identifications) of the service for which
 *                                          the service type is required.
 *  \param[out]           *service_type                       Pointer to the service type.
 *                                            Service type described in DVB EN 300 468
 *  \return                   STATUS                               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIServiceType(const SERVICE_REF *service_ref, UBYTE *service_type);


/* apipseudo.c */
/****************************************************************************
 *
 *  Function Name : APINextPseudoChNum
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the pseudo channel number of the next channel,
 *                  with reference to a specified channel number
 *
 *  \param[in]              this_ch                    Reference pseudo channel number.
 *  \param[out]            *next_ch                Pointer to the next pseudo channel number
 *  \param[in]              bouquet_id             The bouquet identifier for a pseudo channel number
 *                                                             relative to a bouquet. This value is ignored for a
 *                                  pseudo channel number relative to the whole network
 *  \param[in]              table                      Table type for the pseudo channel number.
 *
 *  \return                   STATUS                  OK
 *                                                           DB_TABLE_INVALID if the TABLE_TYPE is not BAT ot NIT.
 *
 ******************************************************************************/
STATUS APINextPseudoChNum(USHORT this_ch, USHORT *next_ch, USHORT bouquet_id, TABLE_TYPE table);
/****************************************************************************
 *
 *  Function Name : APIPrevPseudoChNum
 *
 ******************************************************************************/
/*!
 *  \brief                     This function extracts the pseudo channel number of the previous channel,
 *                  with reference to a specified channel number.
 *
 *  \param[in]              this_ch                Reference pseudo channel number.
 *  \param[out]            table                  Pointer to the previous pseudo channel number.
 *  \param[out]            *prev_ch            The bouquet ID for a pseudo channel number relative to
 *                                                        a bouquet. This value is ignored  for a pseudo channel
 *                                 number relative to the whole network.
 *  \param[in]              bouquet_id         Table type for the pseudo channel number
 *  \return                   STATUS               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPrevPseudoChNum(USHORT this_ch, USHORT *prev_ch, USHORT bouquet_id, TABLE_TYPE table);

/* apisienq.c */
/****************************************************************************
 *
 *  Function Name : APIPseudoChToServiceRef
 *
 ******************************************************************************/
/*!
 *  \brief                          This function extracts the service reference for a specified
 *                     pseudo channel number
 *
 *  \param[in]                  ch_no                       Reference pseudo channel number.
 *  \param[out]                *service                   Pointer to the service reference data.
  *  \param[in]                 table                        Table type for the pseudo channel number.
 *  \return                        STATUS                    OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPseudoChToServiceRef(USHORT ch_no, SERVICE_REF *service, TABLE_TYPE table);
/****************************************************************************
 *
 *  Function Name : APIServiceRefToPseudoCh
 *
 ******************************************************************************/
/*!
 *  \brief                         This function will convert a service reference into a
 *                                   pseudo channel number
 *
 *  \param[in]                  *service            Service reference to retrieve the Pseudo
 *                                       channel numer
 *  \param[out]                *ch_no               Contain retrieved pseudo channel number
 *  \param[in]                  table               Table type could be NIT or BAT
 *  \return                       STATUS            OK - Success
 *                                      NOT_OK - Failure
 *                                      DB_TABLE_INVALID - if not BAT or NIT
 *
 ******************************************************************************/
STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service, USHORT *ch_no, TABLE_TYPE table);
/****************************************************************************
 *
 *  Function Name : APISetSiLang
 *
 ******************************************************************************/
/*!
 *  \brief                          This function sets the language code which is subsequently used for the
 *                                    extraction of language dependent data from the SI.
 *
 *  \param[in]                  language             Specifies the language in which to extract the SI data.
 *  \return                       STATUS               OK
 *
 ******************************************************************************/
STATUS APISetSiLang(ISO639 language);

/****************************************************************************
 *
 *  Function Name : APISetAlternateLangCode
 *
 ******************************************************************************/
/*!
 *  \brief                          This function sets the alternate language code which is
 *                                    subsequently used for the extraction of language
 *                                     dependent data for all components(Audio, Subtitles.
 *                                      Teletext, SI)
 *
 *  \param[in]                  *alt_lang_codes          pointer to structure containing
 *                                                        pointer to an array of structures having
 *                                                        actual language codes,
 *                                                        pointer to an array of structures having
 *                                                        alternate language codes,
 *                                                        count of no of language codes and
 *                                                         component mask.
 *                                                         Component mask is used to indicate whether
 *                                                         alternate language code should be applied
 *                                                         to all components or specific components
 *                                                         currently not used . A value is 0 is passed
 *  \return                       STATUS                   OK Success
 *                                      ILLEGAL_PARAMETER  Failure
 *
 ******************************************************************************/
STATUS APISetAlternateLangCode(ALTERNATE_LANG_CODES *alt_lang_codes);

/****************************************************************************
 *
 *  Function Name : APISetSiCountryCode
 *
 ******************************************************************************/
/*!
 *  \brief                          This function sets the country code which is subsequently used for the
 *                                     extraction of country dependent data from the SI.
 *
 *  \param[in]                  country                  Specifies the country code required for the SI data.
 *  \return                        STATUS              OK
 *
 ******************************************************************************/
STATUS APISetSiCountryCode(COUNTRY_CODE country);
/****************************************************************************
 *
 *  Function Name :APISetSiDefaultLang
 *
 ******************************************************************************/
/*!
 *  \brief                      This function sets the default language code which is subsequently used
*                                 for the extraction of language dependent data from the SI if it does
*                                not contain data in the language specified using the APISetSiLang function.
*
 *  \param[in]               language                   Specifies the default language in which to extract
 *                                       the SI data.
 *  \return                      STATUS                    OK
 *
 ******************************************************************************/
STATUS APISetSiDefaultLang(ISO639 language);
/****************************************************************************
 *
 *  Function Name : APIGetTableVersion
 *
 ******************************************************************************/
/*!
 *  \brief                      This API gives the version number of the table that is cached by Core
 *                  for a given table type
 *
 *  \param[in]              table_type                      DVB Table whose version is requested.
 *  \param[in]              *table_params                This is a pointer to the structure required
 *                                        information for the given table type
 *  \param[out]           *version_number             The actual version is written to this parameter
 *                                       on successful call. Else it is 0xFF.
 *  \param[in]             xconn                            associated xconnection number for the table type
 *  \return                  OK                          Successful Call.
 *                              ERROR                        Unsuccessful Call.
 *                              PARAMETER_ERROR         for invalid parameters
 *                              FEATURE_NOT_SUPPORTED  if feature is not supported for given table type.
 *                              DATA_NOT_AVAILABLE           if the data is not available and all
 *                                             parameters are correct.
 *
 ******************************************************************************/
STATUS APIGetTableVersion(const TABLE_TYPE table_type,TABLE_PARAMS *table_params,UBYTE *version_number, XCONNECTION xconn);

/* eitpf_nq.c */
/****************************************************************************
 *
 *  Function Name : APIPfCommenceEventPFEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                  This function opens and locks the EIT_PF ready for a sequence of enquiries.
*                             This prevents the DB Manager from updating the EIT_PF while it is being
*                             accessed. Although each event enquiry function individually prevents table
*                             updating, this function allows a succession of enquiries to be made to a
*                             consistent database.
 *
 *  \param[]             none
 *  \return                STATUS                               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPfCommenceEventPFEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIPfFinishEventPFEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                  This function closes and unlocks the EIT_PF after a sequence of enquiries.
 *  \param[]             none
 *  \return                STATUS                               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPfFinishEventPFEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIPfEvent
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the start date, start time, duration and event
 *                               identifier for either the present or following event of a specified service.
 *
 *  \param[in]              *service_ref                        Pointer to the service reference (service,
*                                                                           transport stream and original network
*                                           identifications) of the service for which
*                                            the event information is required.
 *  \param[in]               present_following               Specifies the present (0) or the following
 *                                           (1) event.
 *  \param[out]             *nds_time                           Pointer to the event start date and time.
 *  \param[out]             *duration                           Pointer to the event duration (specified
 *                                          in seconds).
 * \param[out]              event_id                            Pointer to the event identifier.
 *  \return                     STATUS                               OK, NOT_OK
 *
 ******************************************************************************/
STATUS APIPfEvent(const SERVICE_REF *service_ref, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *event_id);
/****************************************************************************
 *
 *  Function Name : APIPfEventName
 *
 ******************************************************************************/
/*!
 *  \brief                       This function extracts the name of an event.
 *
 *  \param[in]               *dvb_event_ref              Pointer to the event reference (event, service
 *                                                                       , transport stream and original network
 *                                          identifications) of the event for which the
 *                                          event name is required.
 *  \param[out]             *event_name                    Pointer to buffer in which to store the
 *                                          NULL terminated event name.
 *  \param[in]               max_size                          Maximum size of the event name (in
*                                                                         bytes), including the string terminator.
 *  \return                     STATUS                            OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPfEventName(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_name, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name : APIPfEventDescription
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the description of an event.
 *  \param[in]               *dvb_event_ref                 Pointer to the event reference (event, service,
 *                                                                         transport stream and origina network
 *                                            identifications) of the event for which the
 *                                           event name is required.
 *  \param[in]               max_size                          Maximum size of the event name (in
*                                                                         bytes), including the string terminator.
 *  \param[out]             *event_description             Pointer to buffer in which to store the NULL
 *                                           terminated event description
 *  \return                     STATUS                            OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPfEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name : APIPfEventRating
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the parental rating of an event. The parental rating
 *                                 is a rating of the programme based on age or other criteria that provides
 *                                a guide as to a programme's suitability for children of different ages.
 *  \param[in]              *dvb_event_ref                  Pointer to the event reference (event, service
 *                                                                        , transport stream and original network
 *                                               identifications) of the eventfor which the
 *                                           parental rating isrequired.
 *  \param[out]            *parental_rating                 Pointer to the parental rating for the event.
 *  \return                     STATUS                            OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPfEventRating(const DVB_EVENT_REF *dvb_event_ref, UBYTE *parental_rating);
/****************************************************************************
 *
 *  Function Name : APIPfEventContent
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the first and second level content identifiers and
 *                                the two broadcaster-defined user_nibbles of an event.
 *  \param[in]              *dvb_event_ref                  Pointer to the event reference (event,
 *                                                                       service, transport stream and original
 *                                         network identifications) of the eventfor
 *                                         which the parental rating isrequired.
 *  \param[out]            *content                            Pointer to the two content identifiers
 *                                                                        (each content identifier is a 4-bitnibble).
 *  \param[out]            *user                                Pointer to the two user_nibbles.
  *  \return                     STATUS                            OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIPfEventContent(const DVB_EVENT_REF *dvb_event_ref, UBYTE *content, UBYTE *user);
/****************************************************************************
 *
 *  Function Name : APICaReplacementServiceLinkage
 *
 ******************************************************************************/
/*!
 *  \brief                           The current service/event needs to be replaced with an other one in
 *                      case when
*                                      1) User requests for additional information related to a specific entity
*                        described by the SI system
*                                      2) CA denies access to the event
*                                      3) The running status of current service is set to not running
*                                      4) The actual service is no longer available under its serice_id.
*                                      A service replacement is provided, in case when CA denies access
*                        to a specific entity (of the service).
 *  \param[in]                   *dvb_event_ref                     Pointer to event reference.
 *  \param[out]                *linkage_service                    Service reference type
 *  \param[out]                *event_id                              The event id from the descriptor.
  *  \param[out]               *duration                               Event duration in secs from descriptor.
 *
 *  \return                        STATUS
*DB_SECTION_UNAVAILABLE          If unable to locate the first section of EIT_PF/EIT_REF subtable.
 * DB_TABLE_INVALID                    If EIT_PF / EIT_REF table not present (the table pointer = NULL)
 *                              or if locating sub table fails.
 * DB_TABLE_TIMEOUT                    If acquiring lock to EIT_PF / EIT_REF table is not possible within
 *                              the timeout value specified.
 * DB_SUB_TABLE_UNAVAILABLE     If unable to locate EIT_PF/EIT_REF subtable from the
 *                              respective tables.
* ERR_NO_DESCRIPTOR                 If not able to retrieve the  event information ( event id or the
*                               duration ) from the Linkage Descriptor
 * OK                                             Successful, no errors
 ******************************************************************************/
STATUS APICaReplacementServiceLinkage(const DVB_EVENT_REF *dvb_event_ref, SERVICE_REF *linkage_service, USHORT *event_id, ULONG *duration);
/****************************************************************************
 *
 *  Function Name : APIGetReplacementServiceBATLinkage
 *
 ******************************************************************************/
/*!
 *  \brief                    This API is used to get the linkage service reference and private data
 *                             from BAT table by giving bouquet id and linkage type.
 *
 *  \param[in]           bouquet_id                                Bouquet ID
 *  \param[in]           linkage_type                             Linkage type
 *  \param[out]         *private_data_buffer                 Private data
 *  \param[out]         *private_data_len                     Private data length
 *  \param[out]         *linkage_service                       Linkage service reference
 *
 * \todo                    linkage_service - service specified in linkage descriptor
 *                            private_data_buffer - updated with any private data found
 *                            private_data_len - updated with actual number of bytes found
 *
 *  \return                OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/
STATUS APIGetReplacementServiceBATLinkage(USHORT bouquet_id, UBYTE linkage_type, UBYTE * private_data_buffer, USHORT * private_data_len, SERVICE_REF * linkage_service);


/* bat_nq.c */

/****************************************************************************
 *
 *  Function Name : APICommenceBouquetEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                  This function opens and locks the BAT ready for a sequence of enquiries.This
 *                            prevents the DB Manager from updating the BAT while it is being accessed.
 *                            Although each bouquet enquiry function individually prevents table updating,
 *                            this function allows a succession of enquiries to be made to a consistent
 *                            database.
 *  \param[]             none
 *  \return                OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/
STATUS APICommenceBouquetEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIFinishBouquetEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                       This function closes and unlocks the BAT after a sequence of enquiries.
 *
 *  \param[]                  none
 *  \return                     STATUS                            OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIFinishBouquetEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APINumBouquetServices
 *
 ******************************************************************************/
/*!
 *  \brief                   This function counts the number of services of a specified type in a
 *                  specified bouquet.
 *  \param[in]           service_type                   Type of service to be counted.
 *                                      Service type described in DVB EN 300 468
 *  \param[in]           bouquet_id                      Identifier for the specific bouquet.
 *  \param[out]         *service_count                Pointer to the number of services of the
 *                                      specified type.
 *  \return                 STATUS                         OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINumBouquetServices(UBYTE service_type, USHORT bouquet_id, USHORT *service_count);
/****************************************************************************
 *
 *  Function Name : APIBouquetServiceRef
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the service reference data for a particular service of
 *                            a specified service type in a specified bouquet.
 *  \param[in]          service_type                  The type of service for which to retrieve the
 *                                     service reference. Service type described in
 *                                      DVB EN 300 468
 *  \param[in]          bouquet_id                    Identifier for the specific bouquet.
  *  \param[in]         *service_number           The number of the service of the
 *                                                               specified type for which to retrieve the
 *                                      service reference.
 *  \param[out]        *service_ref                  Pointer to the service reference.
 *
 *  \return                 STATUS                       OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIBouquetServiceRef(UBYTE service_type, USHORT bouquet_id, USHORT service_number, SERVICE_REF *service_ref);
/****************************************************************************
 *
 *  Function Name : APIBouquetServiceType
 *
 ******************************************************************************/
/*!
 *  \brief                    This function extracts the service type for a specified service in a
 *                  specified bouquet.
 *
 *  \param[in]            *service_ref                Pointer to the service reference (service,
  *                                                              transport stream and original network identifications)
  *                                       of the service for which the service type is required.
 *  \param[in]            bouquet_id                  Identifier for the specific bouquet.
 *  \param[out]            *service_type            Pointer to the service type.
 *  \return                 STATUS                       OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIBouquetServiceType(USHORT bouquet_id, const SERVICE_REF *service_ref, UBYTE *service_type);

/* api_net.c */
/****************************************************************************
 *
 *  Function Name : APIBouquetName
 *
 ******************************************************************************/
/*!
 *  \brief                     This function extracts the name of a specified bouquet.
 *
 *  \param[in]            bouquet_id                                Identifier for the bouquet for which the
 *                                              name is required.
 *  \param[out]          *name                                      Pointer to buffer in which to store the
 *                                            NULL terminated bouquet name.
  *  \param[in]           max_size                                  Maximum size of the bouquet name (in
 *                                                                             bytes), including the string terminator.
 *  \return                 STATUS                                    OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIBouquetName(USHORT bouquet_id, UBYTE *name, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name : APINetworkName
 *
 ******************************************************************************/
/*!
 *  \brief                    This function extracts the name of the network.
 *
 *  \param[out]          *name                         Pointer to buffer which stores the NULL terminated
 *                                       network name.
 *  \param[in]             max_size                    Maximum size of the network name (in bytes),
 *
 *  \return                  STATUS                       OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINetworkName(UBYTE *name, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptor
 *
 ******************************************************************************/
/*!
 *  \brief                   This function extracts the delivery descriptor for a specified transport
 *
  *
 *  \param[in]           *transport_ref                      Pointer to the transport stream for which the
 *                                                                       required. The service_id member of the
 *                                          structure is ignored.
 *  \param[in,out]      *delivery                  Pointer to the delivery descriptor
 *  \return                  STATUS                             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescriptor(const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery);
/****************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptorTagByTransportRef
 *
 ******************************************************************************/
/*!
 *  \brief                   This function extracts the delivery descriptor tag for a specified transport
 *
  *
 *  \param[in]           *transport_ref                      Pointer to the transport stream for which the
 *                                                                       required.
 *  \param[out]      *desc_tag                  Pointer to the delivery descriptor tag
 *  \return                  STATUS                             OK,  NOT_OK
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescriptorTagByTransportRef(const TRANSPORT_REF  *transport_ref, UBYTE *desc_tag);

/****************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptorTagsByServiceRef
 *
 ******************************************************************************/
/*!
 *  \brief                   This function extracts the delivery descriptor tag for a specified service ref
 *
  *
 *  \param[in]           *service_ref                      Pointer to the service reference for which the
 *                                                                    delivery descriptor tags is required.
 *  \param[out]      *desc_tags                  Pointer to the delivery descriptor tags list
 *  \return                  STATUS                             OK,  NOT_OK
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescriptorTagsByServiceRef(const SERVICE_REF *service_ref, UBYTE *desc_tags);

/****************************************************************************
 *
 *  Function Name : APIGetAssociatedDeliveryType
 *
 ******************************************************************************/
/*!
 *  \brief                   This function extracts the service delivery type for a specified service ref
 *
  *
 *  \param[in]           *service_ref                      Pointer to the service reference for which the
 *                                                                    delivery type is required.
 *  \param[in]           desc_tag_mask                  desc_tag_mask associated with the service
 *  \param[out]      *del_type                  Pointer to the service delivery type
 *  \return                  STATUS                             OK,  NOT_OK
 *
 ******************************************************************************/
STATUS APIGetAssociatedDeliveryType(const SERVICE_REF *service_ref, UBYTE desc_tag_mask, UBYTE *del_type);

/****************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptor
 *
 ******************************************************************************/
/*!
 *  \brief                   This API gives the list of delivery descriptors that are available in NIT for
 *                   a given network id
  *
 *  \param[in]          network_id               The network_id for which the delivery descriptors
 *                                     are requested
 *  \param[out]        *delivery_desc       This is a pointer to the delivery descriptor buffer where
 *                                  the required the number of descriptors are filled by Core
 *  \param[in,out]    *num_of_delivery_desc    The number of descriptors requested by the
 *                                  application. On return this contains the actual
 *                                  number of descriptors obtained
 *  \return                  STATUS                 OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescriptors(USHORT network_id, DELIVERY_DESC *delivery_desc, UBYTE *num_of_delivery_desc);
/****************************************************************************
 *
 *  Function Name : APIGetDescriptor
 *
 ******************************************************************************/
/*!
 *  \brief                  This function is used to get the descriptor information  based on the
 *                      input descriptor tag.
 *  \param[in]          desc                        The descriptor tag as signalled in SI
 *  \param[in]          table_id                    The table type to be used to find the
 *                                          descriptor
 *  \param[in]          priv_desc                   The private data specifier descriptor tag
 *  \param[in]          desc_input              The information needed to locate a
 *                                           particular descriptor in a section
 *  \param[out]             info_buffer             The buffer where the output
 *                                          information is stored
 *  \param[in,out]           info_buffer_length         The length of the input buffer
 *                                          passed to this API. Returns the number
 *                                          of bytes copied on to the output
 *  \return                     STATUS                  OK, NOT_OK, NOT_AVAILABLE
 *                                          , PARAMETER_ERROR
 *
 ******************************************************************************/
STATUS APIGetDescriptor(DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,
                         DESC_INPUT_DATA  desc_input,
                         UBYTE* info_buffer,USHORT *info_buffer_length);

/****************************************************************************
 *
 *  Function Name : APIGetLinkageDescriptorEx
 *
 ******************************************************************************/
/*!
 *  \brief            Gets multiple linkage descriptor information if available
 *                        from the specified index in the specified table.
 *  \param[in]        linkage_desc_req_info - descriptor specifying the linkage
 *                        descriptor request
 *  \param[in]        start_index - the index from where to start the search in
 *                         the table,it is reqd when multiple linkage descriptors available
 *  \param[in,out]    num_linkage_desc_info - no of linkage descriptors requested
 *                             and no of descriptors copied is returned as output
 *
 *  \param[out]       linkage_desc_info   The buffer where the output
 *                                          information is stored
 *  \return           STATUS - OK, STATUS_MORE_DATA_AVAILABLE, ERROR, ILLEGAL_PARAMETER
 *
 *
 ******************************************************************************/

 /*  NOTE: Currently this API supports search in only NIT & BAT table */

/* The below api is an extension of the existing api APIGetNITLinkageDescriptor,
    and the projects using APIGetNITLinkageDescriptor can start using this new api
     and thereafter APIGetNITLinkageDescriptor api can be deprecated */

STATUS APIGetLinkageDescriptorEx(LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info,
                                  USHORT start_index,
                                  USHORT *num_linkage_desc_info,
                                  LINKAGE_DESC_INFO *linkage_desc_info);


/****************************************************************************
 *
 *  Function Name : APIGetNumberOfDeliveryDescriptors
 *
 ******************************************************************************/
/*!
 *  \brief                   This API gives the list of delivery descriptors that are available in NIT for
 *                   a given network id
  *
 *  \param[in]          network_id               The network_id for which the delivery descriptors
 *                                     are requested
 *  \param[in]        delivery_tag              API Delivery tag from apisvm.h
 *
 *  \param[in,out]    *num_of_delivery_desc      The number of descriptors returned for the requested
 *                                  application delivery tag.
 *
 *  \return                  STATUS                 OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetNumberOfDeliveryDescriptors(USHORT network_id, UBYTE delivery_tag, ULONG *num_of_delivery_desc);

/*******************************************************************************
 *
 *  Function Name : APIGetTranspondersList
 *  Description   : Get transpoders list for given original network id
 *
 *  Parameters    : IN:
 *                      USHORT network_id
 *                                : Pass the network id for which
 *                                  TP list is requested.
 *                  IN_OUT:
 *                      USHORT *num_of_transponder_ids
 *                                : Max number of TPs requested. On return
 *                                  it contains the actual number of TPs copied.
 *                  OUT:
 *                      USHORT *transponder_ids
 *                                : a pointer to the array buffer to which the
 *                                  transpoders values are copied. The array
 *                                  size should be same as the num_of_transponders
 *                                  parameter.
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetTranspondersList(USHORT network_id, UBYTE *num_of_transponder_ids, USHORT *transponder_ids);

/*nit_nq.c */
/****************************************************************************
 *
 *  Function Name : APICommenceNetworkEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                  This function opens and locks the NIT ready for a sequence of enquiries. It
 *                            prevents the DB Manager from updating the NIT, while it is being accessed.
 *                            Although each network enquiry function individually prevents table updating;
 *                            this function allows a succession of enquiries, to be made to a consistent
 *                 database.
 *  \param[]            none
 *  \return               STATUS                             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APICommenceNetworkEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIFinishNetworkEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                This function closes and unlocks the NIT after a sequence of enquiries.
 *  \param[]           none
 *  \return              STATUS                             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIFinishNetworkEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APINumNetworkServices
 *
 ******************************************************************************/
/*!
 *  \brief                 This function counts the number of services of a specified service type
 *                              in the NIT.
 *  \param[in]         service_type                           Type of service to be counted.
 *                                           Service type described in DVB EN 300 468
 *  \param[out]      *service_count                         Pointer to the number of services of the
 *                                          v
 *  \return              STATUS                                   OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINumNetworkServices(UBYTE service_type, USHORT *service_count);
/****************************************************************************
 *
 *  Function Name :APINetworkServiceRef
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the service reference data for a particular service
 *                  of a specified service type in the NIT.
  *
  *  \param[in]        service_type                              The type of service for which to retrieve
 *                                           the service reference. Service type
 *                                          described in DVB EN 300 468
 *  \param[in]        service_number                         The number of the service of the
 *                                                                         specified type for which to retrieve
 *                                           the service reference.
 *  \param[out]      *service_ref                     Pointer to the service reference.
 *
 *  \return              STATUS                                    OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINetworkServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref);
/****************************************************************************
 *
 *  Function Name : APINetworkServiceType
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the service type for a specified service in the NIT.
 *  \param[in]          *service_ref                                Pointer to the service reference (service,
 *                                              transport stream and original
 *                                                                             network identifications) of the service
 *                                           for which the service type is required.
 *  \param[out]        *service_type                              Pointer to the service type.
 *                                             Service type described in DVB EN 300 468
 *  \return                STATUS                                      OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINetworkServiceType(const SERVICE_REF *service_ref, UBYTE *service_type);
/****************************************************************************
 *
 *  Function Name : APIRegisterRegion
 *
 ******************************************************************************/
/*!
 *  \brief              This function sets the internal region code which determines which
 *                        satellite/cable delivery descriptor is returned by the function
 *                        APIGetDeliveryDescriptor (see Section 4.6.5) in systems where the
 *                        satellite/cable delivery descriptor has been modified to support
 *               multi-country operation.
 *  \param[in]      region                                            The region code.
 *  \return           STATUS                                          OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIRegisterRegion(USHORT region);
/****************************************************************************
 *
 *  Function Name : APIGetNITLinkageDescriptor
 *
 ******************************************************************************/
/*!
 *  \brief                This function looks up the specified linkage type in the
 *                          NIT and then parses the linkage descriptor, if one is
 *                          present, and returns the contained service.
 *
 *  \param[in]       network_id                       network_id to look up in the NIT
 *  \param[in]         linkage_type                     linkage type to look for
 *  \param[in,out     * private_data_buffer        buffer to receive any private data
 *                                                                 or NULL to ignore any private data
 *  \param[in,out]    * private_data_len            length of buffer
 *  \param[out]       * linkage_service          The service reference of the  linked service
 *
 * \todo                   linkage_service                service specified in linkage descriptor
 *                           private_data_buffer          updated with any private data found
 *                           private_data_len              updated with actual number of bytes found
 *
 *  \return               OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/
STATUS APIGetNITLinkageDescriptor(USHORT network_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len, SERVICE_REF* linkage_service);

/* pmt_nq.c */
/****************************************************************************
 *
 *  Function Name : APINumAudioLangs
 *
 ******************************************************************************/
/*!
 *  \brief                  This function counts the number of MPEG-1, MPEG-2 and Dolby AC-3 audio
 *                            components in the PMT for a specified service on a given xconnection.
 *  \param[in]          *service_ref                        Pointer to the service reference (service,
*                                                                      transport stream and original network
 *                                                                     identifications) of the service for which the
 *                                      number of audiocomponents is required.
 *  \param[out]         *language_count                 Pointer to the number of audio components
 *                                       for the specified service.
*  \param[in]            xconnection                        The xconnection associated with the
*                                           specified service.
 *  \return                STATUS                              OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINumAudioLangs(const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection);
/****************************************************************************
 *
 *  Function Name :APIAudioLang
 *
 ******************************************************************************/
/*!
 *  \brief          This function uses the service reference which can have more than one
 *               language.xconnection gives details about if event is live,recording or playback.
 *              The function gives the particular language to which the language number refers to.
 *  \param[in]        *service_ref                         Pointer to the service reference (service, transport
*                                                                     stream and original network identifications) of the
 *                                                                    service for which the number of audio
 *                                      components is required.
 *  \param[out]      *language               pointer toi the language that is to be used
 *  \param[in]        language_number            gives the reference to the particular
 *                                      language to be used
 *  \param[in]        xconnection               The xconnection associated with the
 *                                      specified service.
 *  \return              STATUS                 OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APIAudioLang(const SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, XCONNECTION xconnection);
/****************************************************************************
 *
 *  Function Name : APIGetAudioLangDesc
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the ISO 639 language code and the audio component
 *                            type (MPEG-1, MPEG-2 or Dolby AC-3) from the PMT for a specified audio
 *                            component of a specified service on a given xconnection.
 *  \param[in]          *service_ref                        Pointer to the service reference (service,
 *                                                                     transport stream and original  network
 *                                         identifications) of the service containing
 *                                        the audio component.
 *  \param[in]          lang_num                            The audio component for which the
 *                                                                      language code and audio component
 *                                          type are required.
 *  \param[out]       *desc                                    Pointer to the language code and audio
 *                                                                      component type for the audio component.
 *  \param[in]          xconnection                          The xconnection associated with the
 *                                         specified service.
 *  \return                STATUS                               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetAudioLangDesc(const SERVICE_REF *service_ref, USHORT lang_num, AUDIO_DESC *desc, XCONNECTION xconnection);
/****************************************************************************
 *
 *  Function Name :APINumSubtitleLangs
 *
 ******************************************************************************/
/*!
 *  \brief                  This function counts the number of subtitle components in the PMT for a
 *                            specified service on a given xconnection.
  *  \param[in]          *service_ref                        Pointer to the service reference (service,
 *                                                                       transport stream and original network
  *                                                                      identifications) of the service for which the
  *                                       number of subtitle components is required.
 *  \param[out]        *language_count                   Pointer to the number of subtitle compo
 *                                         nents for the specified service.
 *  \param[in]          xconnection                          The xconnection associated with the
 *                                          specified service.
 *  \return                STATUS                               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINumSubtitleLangs(const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection);
/****************************************************************************
 *
 *  Function Name : APISubtitleLang
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the ISO 639 language code from the PMT for a
 *                          specified   subtitle component of a specified service on a given xconnection.
 *  \param[in]          *service_ref                        Pointer to the service reference (service,
 *                                        transport stream and original
 *                                                                     network identifications) of the service
 *                                       containing  the subtitle component.
 *  \param[in]          language_number               The subtitle component for which the language
 *                                          code is required.
 *  \param[out]        *language                          Pointer to the language code for the
 *                                       subtitle component.
 *  \param[in]          xconnection                         The xconnection associated with
 *                                          the specified service.
 *  \return                STATUS                              OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISubtitleLang(const SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : APIGetSubtitleInfo
 *
 ******************************************************************************/
/*!
 *  \brief                              This function extracts the ISO 639 language code from the PMT for a
 *                                      specified subtitle component of a specified service on a given xconnection.
 *  \param[in]          *service_ref    Pointer to the service reference (service,
 *                                      transport stream and original
 *                                      network identifications) of the service
 *                                      containing  the subtitle component.
 *  \param[in]          language_number The subtitle component for which the language
 *                                      code is required.
 *  \param[out]        *language        Pointer to the language code for the
 *                                      subtitle component.
 *  \param[out]        *subtitle_info        Pointer to the subtitle information- standard and subtitle type
 *                                      of the subtitle component.
 *  \param[in]          xconnection     The xconnection associated with
 *                                      the specified service.
 *  \return             STATUS          OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetSubtitleInfo(const SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, SUBTITLE_INFO * subtitle_info, XCONNECTION xconnection);


/* mos_nq.c */
/****************************************************************************
 *
 *  Function Name : APICommenceMosaicEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief              This function opens and locks the SDT ready for a sequence of enquiries. This
 *                        prevents the DB Manager from updating the SDT while it is being accessed.
 *                        Although each mosaic enquiry function individually prevents table updating,
 *                        this function allows a succession of enquiries to be made to a consistent
 *              database.
 *
 *  \param[]         none
 *  \return                STATUS                              OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APICommenceMosaicEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIFinishMosaicEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                    This function closes and unlocks the SDT after a sequence of enquiries.
 *  \param[]               none
  *  \return                STATUS                              OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIFinishMosaicEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APIMosaicInfo
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the grid size (in elementary cells) for a specified mosaic
 *                service.
 *  \param[in]          *mosaic_service                             Pointer to the service reference (service,
 *                                                                                transport stream and original network
 *                                              identifications) of the mosaic service for
 *                                              which the grid size is required.
 *  \param[out]        *horizontal                                     Pointer to the number of elementary
 *                                                                                cells in the mosaic grid in the horizontal
 *                                              direction.
 *  \param[out]        *vertical                                        Pointer to the number of elementary
 *                                                                                cells in the mosaic grid in the vertical
 *                                               direction.
 *  \param[out]        *entry_point                                  Pointer to the indication of whether or
 *                                                                               not the mosaic is the highest mosaic in a
 *                                                                                tree structure of mosaics. If the mosaic is
 *                                               the highest mosaic or there isno structure,
 *                                               the value TRUE is stored, otherwise the
 *                                               value FALSE is stored.
 *  \return                STATUS                                       OK,  Non-zero error code
  *
 ******************************************************************************/
STATUS APIMosaicInfo(const SERVICE_REF *mosaic_service, USHORT *horizontal, USHORT *vertical, BOOLEAN *entry_point);
/****************************************************************************
 *
 *  Function Name : APIMosaicCells
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the position and presentation type for the logical cells
 *                  in a specified mosaic service.
 *  \param[in]           *mosaic_service                    Pointer to the service reference (service,
 *                                                                          transport stream and original network
 *                                                                         identifications) of the mosaic service for
 *                                          identifications) of the mosaic service for
 *                                          which the logical cell
 *  \param[out]        *logical_cells                           Pointer to an array of structures
 *                                                                         containing the information for the logical
 *                                          cells in the mosaic.
 *  \param[out]        *cell_count                              Pointer to the number of logical cells
 *                                                                         for which information has been extracted.
 *  \param[out]        max_cell_count                       Maximum number of logical cells for which
 *                                                                         information is to be extracted (that is, the
 *                                           number of structures in the array pointed
 *                                           to by logical_cells).
 *  \return                STATUS                                  OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIMosaicCells(const SERVICE_REF *mosaic_service, LOGICAL_CELL *logical_cells, UBYTE *cell_count, UBYTE max_cell_count);
/****************************************************************************
 *
 *  Function Name :APIMosaicCellLinkage
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the linkage type and linkage information for a specified
 *                             logical cell in a specified mosaic service.
 *  \param[in]          *mosaic_service                 Pointer to the service reference (service, transport
 *                                                                   stream and original  network identifications) of the
 *                                                                    mosaic service for which the logical cell linkage
 *                                      information is required.
 *  \param[in]           logical_cell_id                    Identifier of the logical cell for which
 *                                                                    the linkage information is required.
 *  \param[out]        *linkage_type                     Pointer to the linkage type. The value stored
 *                                                                    at this location indicates the manner in which
 *                                                                    the data in the CELLINK union should be interpreted
 *                                                                    . If the value is 1 interpret the union as a
 *                                      BOUQUET_REF. If the value is 2 or 3interpret the
 *                                       union as a SERVICE_REF. If the value is 4 interpret
 *                                                                   the union as  a DVB_EVENT_REF.
 *  \param[out]        *cell_linkage
 *  \return                STATUS                             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIMosaicCellLinkage(const SERVICE_REF *mosaic_service, UBYTE logical_cell_id, UBYTE *linkage_type, CELLINK *cell_linkage);

/*eitsc_nq.c */
/****************************************************************************
 *
 *  Function Name :  APISchGetEventInfoByTime
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts event information for the event being transmitted on a
 *                            specified service at a specified date and time, or the event after this event.
 *
 *  \param[in]          *service_ref              Pointer to the service reference (service, transport
 *                                                            stream and original network identifications) of the
 *                                  service on which the event is transmitted.
 *  \param[in]          present_following       Specifies the present (0) or the following (1) event.
 *  \param[in]          max_size                  Specifies the present (0) or the following (1) event.
 * \param[in,out]     grid_event                 Pointer to structure containing the event information
 *
 * \todo                   grid_event                 holds event information
 *
 *  \return                STATUS                    OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchGetEventInfoByTime(const SERVICE_REF *service_ref, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event);
/****************************************************************************
 *
 *  Function Name :APISchEventDescription
 *
 ******************************************************************************/
/*!
 *  \brief              This function extracts the event description for the event on a specified service
 *                        and with a specified event identifier.
 *
 *  \param[in]      *dvb_event_ref                Pointer to the event reference (event, service,
 *                                                              transport stream and original network identifications)
 *                                   of the event for which the event description is required.
 *  \param[in]      *date_time                       Pointer to the date and time to be
 *                                                              used in the search criteria, if specified.
 *  \param[out]    *event_description           Pointer to buffer in which to store the
 *                                                              NULL terminated event description.
 *  \param[in]      *max_size                       Pointer to the maximum size of the
 *                                                             event description (in bytes), including the
 *                                  string terminator.
 *  \param[in]      time_search                    TRUE if the earliest date and time at which
 *                                                              the event will be transmitted is specified in
 *                                  the structure pointed to by the date_time
 *                                  parameter; otherwise FALSE.
 *
 *  \todo               *event_description          description of event
 *  \return            STATUS                        OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchEventDescription(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search);
/****************************************************************************
 *
 *  Function Name :APIRetrieveExtendedEventInfo
 *
 ******************************************************************************/
/*!
 *  \brief       This function extracts the extended event description for the event
 *               on a specified service. This is the DVB Extended Info from EIT PF or EIT SC
 *            APISchEventExtendedInfo API is deprecated in future as this API supports
 *            retrieving extended event information from both EIT PF and EIT SC
 *
 *  \param[in]       *dvb_event_ref      Pointer to the event reference (event, service,
 *                                       transport stream and original network identifications)
 *                                       of the event for which the extended event info is required.
 *  \param[in]       *date_time          Pointer to the date and time to be
 *                                       used in the search criteria, if specified.
 *  \param[out]      *event_description  Pointer to buffer in which to store the
 *                                       NULL terminated event description. The size of this
 *                                       buffer should be passed in the param max_size.
 *  \param[in,out]   *max_size           Pointer to the maximum size of the
 *                                       event description (in bytes), including the
 *                                       string terminator.
 *  \param[in]       time_search         TRUE if the earliest date and time at which
 *                                       the event will be transmitted is specified in
 *                                       the structure pointed to by the date_time
 *                                       parameter; otherwise FALSE.
 *
 *  \todo        *event_description  description of event
 *               *max_size           actual size of data copied is written back
 *  \return      STATUS              OK                  Successful call. Data is available.
 *                                   ILLEGAL_PARAMETER   wrong param is passed.
 *                                   DATA_NOT_AVAILABLE  Successful cal but no data available.
 *
 *
 ******************************************************************************/
STATUS APIRetrieveExtendedEventInfo (const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, USHORT *max_size, BOOLEAN time_search);
/****************************************************************************
 *
 *  Function Name :APISchEventExtendedInfo
 *
 ******************************************************************************/
/*!
 *  \brief       This function extracts the extended event description for the event
 *               on a specified service. This is the DVB Extended Info
 *
 *  \param[in]       *dvb_event_ref      Pointer to the event reference (event, service,
 *                                       transport stream and original network identifications)
 *                                       of the event for which the extended event info is required.
 *  \param[in]       *date_time          Pointer to the date and time to be
 *                                       used in the search criteria, if specified.
 *  \param[out]      *event_description  Pointer to buffer in which to store the
 *                                       NULL terminated event description. The size of this
 *                                       buffer should be passed in the param max_size.
 *  \param[in,out]   *max_size           Pointer to the maximum size of the
 *                                       event description (in bytes), including the
 *                                       string terminator.
 *  \param[in]       time_search         TRUE if the earliest date and time at which
 *                                       the event will be transmitted is specified in
 *                                       the structure pointed to by the date_time
 *                                       parameter; otherwise FALSE.
 *
 *  \todo        *event_description  description of event
 *               *max_size           actual size of data copied is written back
 *  \return      STATUS              OK                  Successful call. Data is available.
 *                                   ILLEGAL_PARAMETER   wrong param is passed.
 *                                   DATA_NOT_AVAILABLE  Successful cal but no data available.
 *
 *
 ******************************************************************************/
STATUS APISchEventExtendedInfo(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, USHORT *max_size, BOOLEAN time_search);
/****************************************************************************
 *
 *  Function Name : APISchGetEventInfoByEventId
 *
 ******************************************************************************/
/*!
 *  \brief               This function extracts event information for an event specified by event identifier.
 *
 *  \param[in]       *dvb_event_ref                     Pointer to the event reference (event, service,
 *                                                                    transport stream and original network
 *                                       identifications) of the event for which the
 *                                       event information is required.
 *  \param[in]       max_size            max event name length
 *
 *  \param[out]      *event_info                          Pointer to the structure containing the
 *                                       event information.
 * \todo                event_info
  *  \return            STATUS                                OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchGetEventInfoByEventId(const DVB_EVENT_REF *dvb_event_ref, GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name :APISchEventServiceGroup
 *
 ******************************************************************************/
/*!
 *  \brief               This function will enquire on the schedule database and
 *                         return information about the requested service for the
 *                         requested time (in grid_event).  If the request is performed
 *                        OOB then the responce will have up to num_events in the
 *                        grid_event array filled, if the request is serviced form
 *                        the STB cache the grid_event will have one element filled.
 *                        The number of actual responses in the grid_event array
 *                        filled will be passed back to the calling function in the
 *                        num_events parameter.
 *
 *  \param[in]      *service_reference               service to enquire about
 *  \param[in]      present_following                  include the present event in the
 *                                      response or not
 *  \param[in]      max_size                             max event name length of each
 *                                      grid event element
 *  \param[out]      *grid_event                          event structure to write too
 *  \param[out]      *num_events                       number of elements in grid_event
 *  \param[in]      use_on_demand_requests     FALSE - look in cached schedule only
 *                                                                  TRUE  - look in cached schedule first and
 *                                                                              if not found then send request to OIG
 *
 * \todo               grid_event                           holds event information
 *
 *                       num_events                        holds actual of elements in grid_event array used
 *
 *  \return           STATUS                               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchEventServiceGroup(SERVICE_REF *service_reference, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event, UBYTE *num_events, BOOLEAN use_on_demand_requests);
/****************************************************************************
 *
 *  Function Name : APIGetExtendedEventInfo
 *
 ******************************************************************************/
/*!
 *  \brief               This function will retrieve (from the OOB channel) extended
 *                         information about a specified event_id.
 *
 *  \param[in]      *service_reference            service to enquire on
 *  \param[in]      event_id                     event_id for extended information request
 *  \param[out]    *event_info                     event information structure to hold response
 *  \todo             event_info             holds extended event information
 *
 *
 *  \return         STATUS
 *
 ******************************************************************************/
STATUS APIGetExtendedEventInfo(SERVICE_REF *service_reference, USHORT event_id, EXTENDED_EVENT_INFO *event_info);
/****************************************************************************
 *
 *  Function Name :APIGetEventList
 *
 ******************************************************************************/
/*!
 *  \brief                   This function will retrieve (from the OOB channel) a filtered and sorted list
 *                            of events to the EPG based on the parameters it passes to NDS Core.
 *                            the response from the SI-Servers will be sorted
 *                            in accordance to the flags field.  Full information about
 *                            this function can be found in ER.TN.CRX.149
 *
 *  \param[out]        *p_grid_list                      This is a pointer to an array of GENRE_SCH_
 *                                                                 GRID_LIST structures for data to be written into,
 *                                      the array should have max_events elements
 *  \param[out]       *max_events                    This is the number of events which can be
 *                                                                  written into the p_grid_list structure.  On
 *                                      return the value of this parameter will hold
 *                                       the actual number of events written to the
 *                                                                 p_grid_events parameter which may be less
 *                                      than the original value but will not be more.
 *                                                                 Valid values are those greater than zero
 *  \param[in]          flags                               This is a flags field specifying search and
 *                                      sort options and should be a bit-wise OR
 *                                     combination of some flags
 *                           OOB_EI_GL_SORT_BY_TIME
 *                           OOB_EI_GL_SORT_BY_AZ
 *                           OOB_EI_GL_DIRECTION
 *                           OOB_EI_GL_INCLUDE_CURRENT
 *                           OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2
 *  \param[in]          filter_bouquet_id              The bouquet_id to filter on. If set to zero the
 *  \param[in]          filter_content                    bouquet is not a filtering parameter Filter
 *                                        content nibbles.  If either the higher nibble
 *                                        (content_nibble_1) or the lower nibble
  *                                                                 (content_nibble_2) are set to zero they are
  *                                      not filtered for in the search criteria
 *  \param[in]         *loc_start_date_time         This is the location start time of the sorted list
 *  \param[in]         *loc_service_ref                Service reference start point of the sorted list
 *  \param[in]         *p_loc_title                        NULL terminated string to search for
 *                                       (only applicable to A-Z searches)
 *
 * \todo                  event_info                         holds extended event information
 *
 *  \return              STATUS
 *                           OK                                   The request was successful
 *                          ERROR                              The request failed
 *
 ******************************************************************************/
STATUS APIGetEventList(GENRE_SCH_GRID_LIST *p_grid_list, UBYTE *max_events, USHORT flags, USHORT filter_bouquet_id, UBYTE filter_content, NDS_TIME *loc_start_date_time, SERVICE_REF *loc_service_ref, UBYTE *p_loc_title);

/* oobcfgnq.c*/
/****************************************************************************
 *
 *  Function Name : APISetOobSiHmacKey
 *
 ******************************************************************************/
/*!
 *  \brief                     This API is used to set the secret string used for the HMAC digest of OOB
 *                              -SI configuration sections.  This key will be stored in CMI Memory
 *                              Note: This function should be called before Application start
 *
 *  \param[in]            *key                          Key String, NULL Terminated.
 *  \param[in]            key_length                 Length of the key (string)
 *  \return                 STATUS                      ERROR / OK
 *
 ******************************************************************************/
STATUS APISetOobSiHmacKey(UBYTE *key, UBYTE key_length);

/* api_nvod.cv*/
/****************************************************************************
 *
 *  Function Name : APISchNumRefEvent
 *
 ******************************************************************************/
/*!
 *  \brief                 This function counts the number of reference events for a specified
 *                   reference service.
 *
 *  \param[in]         *nvod_ref             Pointer to the service reference (service and original
 *                                                      network identifications) of the reference service for
 *                                                      which the number of reference events is required.
 *                                                      The transport_stream_id member of the structure
 ]*                             is ignored.
 *  \param[out]       *p_count               Pointer to the number of reference
 *                                                      events for the specified reference service
 *  \todo                  *p_count
 *  \return               STATUS                OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchNumRefEvent(const SERVICE_REF *nvod_ref, USHORT *p_count);
/****************************************************************************
 *
 *  Function Name :APISchGetEventInfoByRefEventNum
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the event information for a specified reference event.
 *
 *  \param[in]           *nvod_ref                 Pointer to the service reference (service and original
 *                                                            network identifications) of the reference service with
 *                                                           which the reference event is associated. The transport
 *                                                           _stream_id member of the structure is ignored.
 *  \param[in]           ref_event_number     The number of the reference event for
 *                                                            which the event information is required.
 *  \param[in]          short_form_flag          Determines which members of the
 *                                                            NVOD_GENRE_REF_EVENT structure are populated.
 *  \param[out]        *p_event                   Pointer to the event information.
 *
 *  \todo                    *p_event
 *  \return                STATUS                     OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchGetEventInfoByRefEventNum(const SERVICE_REF *nvod_ref, USHORT ref_event_number, BOOLEAN short_form_flag, NVOD_GENRE_REF_EVENT *p_event);
/****************************************************************************
 *
 *  Function Name : APISchNumTimeShiftEvent
 *
 ******************************************************************************/
/*!
 *  \brief                  This function counts the number of time-shifted events for a specified
 *                   reference event.
 *
 *  \todo                  *p_count
 *  \param[in]          *dvb_event_ref                      Pointer to the event reference (event,
 *                                                                        reference service and original network
 *                                           identifications) of the reference event
 *                                                                        for which the number of time-shifted
 *                                          events is required. The transport_
 *                                                                        stream_id member of the structure is ignored.
 *  \param[out]        *p_count                                Pointer to the number of time-shifted events.
  *  \return                STATUS                               OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchNumTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT *p_count);
/****************************************************************************
 *
 *  Function Name :APISchTimeShiftEvent
 *
 ******************************************************************************/
/*!
 *  \brief             This function extracts the attributes of a specified time-shifted event.
 *
 *  \todo              *p_event
 *  \param[in]      *dvb_event_ref            Pointer to the event reference (event, reference
 *                                                          service and original network identifications) of the
 ]*                                 reference event with which the time-shifted event is
 *                                                          associated. The transport_stream_id member of the
 *                                  structure is ignored.
 *  \param[in]      ts_event_number         The number of the time-shifted event
 *                                                          for which the event attributes are required.
 *  \param[out]    *p_event                     Pointer to the event attributes.
 *  \return            STATUS                       OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APISchTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT ts_event_number,NVOD_TIME_SHIFT_EVENT *p_event);
/****************************************************************************
 *
 *  Function Name : APIRefEventDescription
 *
 ******************************************************************************/
/*!
 *  \brief                   This function extracts the description of a specified reference event.
 *
 *  \param[in]           *dvb_event_ref                 Pointer to the event reference (event, reference
 *                                                                    service and original network identifications) of
 *                                      the reference event for which the event description
 *                                                                   is  required. The transport_stream_id member
 *                                      of the structure is ignored.
 *  \param[out]        *event_description             Pointer to buffer in which to store the
 *                                                                   NULL terminated event description.
 *  \param[in]           max_size                          Maximum size of the event description
*                                                                    (in bytes), including the string terminator.
 *  \return               STATUS                            OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIRefEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size);
/****************************************************************************
 *
 *  Function Name :APINumTimeShiftedServices
 *
 ******************************************************************************/
/*!
 *  \brief                This function counts the number of time-shifted services for a specified
 ]*                  reference service.
 *
 *  \param[in]        *reference_service                Pointer to the service reference (service and
 *                                                                    original network identifications) of the reference
 *                                       service for which the number of timeshifted
 *                                                                    services is required. The transport_stream_id
 *                                                                    member of the structure is ignored.
 *  \param[out]      *service_count                     Pointer to the number of time-shifted services.
 *  \return               STATUS                              OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APINumTimeShiftedServices(const SERVICE_REF *reference_service, USHORT *service_count);
/****************************************************************************
 *
 *  Function Name : APITimeShiftedServiceRef
 *
 ******************************************************************************/
/*!
 *  \brief              This function extracts the service reference data for a specified time-shifted
 *                        service associated with a specified reference service.
 *
 *  \todo               Overwrites *p_time_shifted_service
 *  \param[in]       *reference_service              Pointer to the service reference (service and
 *                                                                  original network identifications) of the reference
 *                                                                  service with which the time-shifted service is
 *                                        associated. The transport_stream_id member
 *                                                                  of the structure is ignored.
 *  \param[in]       service_number                  The number of the time-shifted service
 *                                                                  for which to retrieve the service reference data.
 *  \param[out]     *time_shifted_service          Pointer to the time-shifted service reference data.
 *
 *  \return            STATUS                              OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APITimeShiftedServiceRef(const SERVICE_REF *reference_service, USHORT service_number, SERVICE_REF *time_shifted_service);
/****************************************************************************
 *
 *  Function Name :APIPfTimeShiftedEvent
 *
 ******************************************************************************/
/*!
 *  \brief                This function extracts event timing information for either the present or
 *                         following time-shifted event on a specified time-shifted service. The event
 *                         information includes the service reference and event identifier of the associated
*                          reference event.

 *  \param[in]        *time_shifted_service              Pointer to the service reference (service,
 *                                                                      transport stream and original network identifi
 *                                                                      cations) of the timeshifted service for which the
 *                                         event  timing information is required.
 *  \param[in]        present_following                   Specifies the present (0) or the following (1) event.
 *  \param[out]      *nds_time                              Pointer to the event start date and time.
 *  \param[out]      *duration                               Pointer to the event duration (specified in seconds).
 *  \param[out]      *ts_event_id                          Pointer to the event identifier.
 *  \param[out]      *reference_service_ref           Pointer to the associated reference service data.
 *  \param[out]      *reference_event_id               Pointer to the associated reference event identifier.
 *  \return              STATUS                                OK,  Non-zero error code
 *
******************************************************************************/
STATUS APIPfTimeShiftedEvent(const SERVICE_REF *time_shifted_service, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *ts_event_id, SERVICE_REF *reference_service_ref, USHORT *reference_event_id);
/****************************************************************************
 *
 *  Function Name : APIGetRecordReplayAccessInfo
 *
 ******************************************************************************/
/*!
 *  \brief                    This function will return the record replay access information from the
 *                                xtv_record_replay_descriptor.
 *
 *  \param[in]             TABLE_TYPE table_type    table type of the table in which record replay access info needs to be enquired
 *
 *  \param[in]             DESC_INPUT_DATA          desc_input  structure that contains event reference structure or service reference
 *                                                   structure for which record replay access status needs to be enquired
 *
 *  \param[out]            UBYTE  *access_info     pointer sent by the application to get filled with the record replay access details for the event specified
 *
 *  \return                STATUS
 *                         - OK - Success
 *                         - NOT_OK - Failure and data not available case
 ******************************************************************************/
STATUS APIGetRecordReplayAccessInfo(TABLE_TYPE table_type, DESC_INPUT_DATA  desc_input, UBYTE  *access_info);
/****************************************************************************
 *
 *  Function Name : APIGetRecordReplayAccessInfoEx
 *
 ******************************************************************************/
/*!
 *  \brief                This function will return number of bytes specified from xtv_record_replay_descriptor
 *
 *  \param[in]            TABLE_TYPE table_type    table type of the table in which record replay access info needs to be enquired
 *
 *  \param[in]            DESC_INPUT_DATA          desc_input  structure that contains event reference structure or service reference
 *                                                   structure for which record replay access status needs to be enquired
 *
 *  \param[out]           UBYTE  *access_info     pointer sent by the application to get filled with the record replay access details for the event specified
 *
 *  \param[in]            UBYTE  num_bytes      number of bytes to copy from xtv_record_replay_descriptor
 *  \return               STATUS
 *                         - OK - Success
 *                         - NOT_OK - Failure and data not available case
 ******************************************************************************/
STATUS APIGetRecordReplayAccessInfoEx(TABLE_TYPE table_type, DESC_INPUT_DATA  desc_input, UBYTE  *access_info, UBYTE num_bytes);

/****************************************************************************
 *  Function Name : APIPfGetRecordReplayAccessInfo
 ******************************************************************************/
/*!
 *  \brief                This function will return number of bytes specified from xtv_record_replay_descriptor from EIT-PF
 *
 *  \param[in]            TABLE_TYPE table_type    table type of the table in which record replay access info needs to be enquired
 *
 *  \param[in]            DESC_INPUT_DATA          desc_input  structure that contains event reference structure or service reference
 *                                                   structure for which record replay access status needs to be enquired
 *
 *  \param[out]           UBYTE  *access_info     pointer sent by the application to get filled with the record replay access details for the event specified
 *
 *  \param[in]            UBYTE  num_bytes      number of bytes to copy from xtv_record_replay_descriptor
 *  \return               STATUS
 *                         - OK - Success
 *                         - NOT_OK - Failure and data not available case
 ******************************************************************************/
STATUS APIPfGetRecordReplayAccessInfo(DESC_INPUT_DATA desc_input, UBYTE *access_info, UBYTE num_bytes);

/****************************************************************************
 *
 *  Function Name : APISchGetSeriesCridInfo
 *
 ******************************************************************************/
/*!
 *  \brief                    This API is used to retrieve the CRID information of an event.
 *                              The CRID contains series_id upid and expiration details .
 *  \param[in]             event_ref                event reference to retrieve the CRID information
 *  \param[out]           *crid_info                Contains retrieved CRID information
 *  \return                  STATUS
 *                              - OK - Success
 *                               - NOT_OK - Failure and data not available case
 ******************************************************************************/
STATUS APISchGetSeriesCridInfo(DVB_EVENT_REF event_ref, CRID_INFO  *crid_info);
/****************************************************************************
 *
 *  Function Name :APISchCheckEvGroup
 *
 ******************************************************************************/
/*!
 *  \brief          This API checks whether the event still belongs to a particular push group just
 *                  before the actual recording happens.
 *
 *  \param[in]      event_ref           Event reference of the event which is to checked, whether
 *                              it still belongs to the same push group
 *  \param[in]      group_id            Push group to which the passed event is to be checked,
 *                                  whether it still belongs to it
 *  \param[in]      group_type     reference to either Series group or Push group
 *  \return          STATUS            OK, NOT_ OK
 *
 ******************************************************************************/
STATUS APISchCheckEvGroup (DVB_EVENT_REF event_ref,ULONG group_id,GROUP_TYPE group_type);
/****************************************************************************
 *
 *  Function Name : APISignupResSetQuickSearchInterval
 *
 ******************************************************************************/
/*!
 *  \brief          This API configures the interval for the quick search
 *  \param[in]        search_interval           Specifies the intervals between two quick searches.
 *  \return             STATUS                  OK,  NOT _OK
 *
 ******************************************************************************/
STATUS APISignupResSetQuickSearchInterval (ULONG search_interval);
/****************************************************************************
 *
 *  Function Name :APISignupResSetJITWindow
 *
 ******************************************************************************/
/*!
 *  \brief           The application will configure the window for the quick search using this API.
 *  \param[in]           jit_search_window          The time window from the current time of
 *                                          which the events are searched.
 *  \return                    STATUS                   OK,  NOT _OK
 *
 *
 ******************************************************************************/
STATUS APISignupResSetJITWindow (ULONG jit_search_window);

/* PPV_MULTIOFFER_SUPPORT */
/****************************************************************************
 *
 *  Function Name : APIGetNumberOfOffers
 *
 ******************************************************************************/
/*!
 *  \brief                   This API gives the number of offers (Program and Package offer) that are
 *                  associated with a given event.
  *
 *  \param[in]           *event_reference                       event associated with the service
 *  \param[out]         *num_of_offers                          a call by reference to retrieve the
 *                                            number of offers
  * \todo                   *num_of_offers                          holds the number of offers associated
  *                                            with this event
 *  \return                STATUS                                     OK - Success
  *                                                                           NOT_OK - Failure
 *                                                                            PARAMETER_ERROR - Failure
 *                                                                            DATA_NOT_AVAILABLE - While caching
 *
 ******************************************************************************/
STATUS APIGetNumberOfOffers(const DVB_EVENT_REF  *event_reference, USHORT  *num_of_offers );
/****************************************************************************
 *
 *  Function Name :APIGetOffers
 *
 ******************************************************************************/
/*!
 *  \brief                     holds the number of offers associated with this event
 *
 *  \param[in]            *event_reference                      event associated with the service
 *  \param[in,out]      *num_of_offers                         number of events requested
 *  \param[out]          *offer_info_list                          Holds the offer information for the
 *                                              given num_of_offers.
 *                                                                            The caller has to allocate memory for
 *                                              the offer info list
 *  \todo                   *num_of_offers                         number of offers retrieved
 *                             *offer_info_list                          holds the offer information for the
 *                                            given num_of_offers
 *  \return                 STATUS                                    OK - Success
  *                                                                           NOT_OK - Failure
 *                                                                            PARAMETER_ERROR - Failure
 *                                                                            DATA_NOT_AVAILABLE - While caching
 *
 ******************************************************************************/
STATUS APIGetOffers (const DVB_EVENT_REF *event_reference, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list);
/****************************************************************************
 *
 *  Function Name : APIGetProgramOffersInPackage
 *
 ******************************************************************************/
/*!
 *  \brief                       This API gives offer information for the given offer_id.
 *
 *  \todo                      *num_of_offers, *offer_info_list
 *  \param[in]               offer_id                                  to retrieve the event or offer id of this offer
 *                                Package offer ID
 *  \param[in,out]         *num_of_offers                       number of event index(es) or offer(s)
 *                                              information requested
 *  \param[out]            *offer_info_list                        Holds the offer information for the
 *                                            given offer_id.
 *  \return                    STATUS                                 OK - Success
 *                                                                            NOT_OK - Failure
 *                                                                            PARAMETER_ERROR - Failure
 *                                                                            DATA_NOT_AVAILABLE - While caching
 *
 ******************************************************************************/
STATUS APIGetProgramOffersInPackage ( const USHORT offer_id, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list);
/****************************************************************************
 *
 *  Function Name :APIGetProgramOffers
 *
 ******************************************************************************/
/*!
 *  \brief                           This API gives the program offer information based on page size and
 *                       page requested.
 *
 *  \param[in]                    page_size                         Number of records per page
 *  \param[in]                    page_num                        Offers page number to retrieve the offers.
 *                                            This page varies based on page size.
  *                                                                           ( eg: if the page size is 10 and page number
  *                                          is 5, the program offers starting from 40 to
  ]*                                                 49 will be exposed )
  * \param[in]                   genre                            Genre of expected offers
 *  \param[out]                  *num_offers_retrieved      Holds the number of offers retrieved
 *  \param[out]                  *offer_info_list                  Holds the offer information for the
 *                                               given page_size.
 *                                                                             The caller has to allocate memory for the
 *                                             offer info list based on page size
 *  \todo                           *num_offers_retrieved       number of offers retrieved. This field is
 *                                           useful when a page contains less number
 *                                              of offers than the page size.
 *                                    *offer_info_list                   holds the program offer information
 *  \return                       STATUS                                 OK - Success
 *                                                                            NOT_OK - Failure
 *                                                                            PARAMETER_ERROR - Failure
 *                                                                            DATA_NOT_AVAILABLE - While caching
 *
 ******************************************************************************/
STATUS APIGetProgramOffers(const USHORT page_size, const USHORT page_num, const UBYTE genre, USHORT *num_offers_retrieved,PPV_MULTIOFFER_INFO *offer_info_list);

/****************************************************************************
 *
 *  Function Name : APIGetPackageOffers
 *
 ******************************************************************************/
/*!
 *  \brief                        number of offers retrieved. This field is useful when a page contains less
 *                  number of offers than the page size.
 *
 *  \param[in]                program_offer_id                 Program offer id to retrieve the packages
 *  \param[in,out]          *num_of_offers                    number of events requested
 *    \param[out]            *offer_info_list                     Holds the offer information for the given
 *                                          num_of_offers.
 *                                                                           The caller has to allocate memory for the offer info list
 *  \todo                      *num_offers_retrieved         number of offers retrieved.
 *
 *  \return                     STATUS                               OK - Success
 *                                                                            NOT_OK - Failure
 *                                                                            PARAMETER_ERROR - Failure
 *                                                                            DATA_NOT_AVAILABLE - While caching

 *
 ******************************************************************************/
STATUS APIGetPackageOffers (const USHORT program_offer_id,USHORT *num_of_offers,
                                PPV_MULTIOFFER_INFO *offer_info_list);
/****************************************************************************
 *
 *  Function Name : APIGetEventsInOffer
 *
 ******************************************************************************/
/*!
 *  \brief                 This API is for retrieving events which are associated with the given program
 *                or package offer id.
*
*  \todo             USHORT *num_of_events       Total number fo events that are stored
*                                                    so far for the given program/package offer.
*                       GENRE_SCH_GRID_LIST *event_info_list         Event information
 *  \param[in]           offer_id                               This offer id is either program offer id or
 *                                           package offer id.
 *  \param[in]           start_index                               Starting index from which the events
 *                                             associated with the given offer id  should
 *                                             be fetched.  This starts from 0,1,2...N
 *  \param[in,out]     *num_of_events                    As input parameter this gives the
 *                                           maximum number of events  engine is
 *                                              expecting. As output parameter this gives
 *                                          the number of events in that page for
 *                                          which information is available.
 *  \param[in]        max_length                   Holds maximum length of event name
 *  \param[out]       *event_info_list                    Holds information regarding the events
 *                                           within the offer. The caller has to allocate
 *                                              memory for storing this information.
 *  \return              STATUS                     OK - Success
 *                                          NOT_OK - Failure
 *                                          PARAMETER_ERROR - Failure
 *                                          DATA_NOT_AVAILABLE - While caching
 *
 ******************************************************************************/
STATUS APIGetEventsInOffer (USHORT offer_id,
                                   USHORT start_index, USHORT *num_of_events, USHORT max_length,
                                   GENRE_SCH_GRID_LIST *event_info_list);

/****************************************************************************
 *
 *  Function Name : APIGetOffersByCAReferenceCode
 *
 ******************************************************************************/
/*!
 *  \brief                  This API gives all those offer(s) which have CA offer reference value
 *                 requested by application CA_reference parameter

*  \todo                   num_of_offers
*                          offer_info_list
 *  \param[in]          *ca_reference            CA reference string passed by engine
 *  \param[in]          ca_ref_length             Holds the length of CA_reference
 *  \param[in,out]      *num_of_offers        Acts as number of offers requested during input.
 *                                   Number of offers retrieved as output.
 *  \param[out]        *offer_info_list           Holds the offer information for the given num_of_offers.
 *                                  The caller has to allocate memory for the offer info list
 *  \return               STATUS                OK - Success
 *                                  NOT_OK - Failure
 *                                  PARAMETER_ERROR - Failure
 *                                  DATA_NOT_AVAILABLE - While caching
 *
 ******************************************************************************/
STATUS APIGetOffersByCAReferenceCode(UBYTE *ca_reference,  UBYTE ca_ref_length,
                     USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list);

/*Repeat Event Info */
/****************************************************************************
 *
 *  Function Name : APIGetEventRepeatInfo
 *
 ******************************************************************************/
/*!
 *  \brief                       This API gives repeat information of a given event.
 *  \param[in]               *event_reference                           This API gives repeat information
 *                                                  of a given event.
 *  \param[in, out]          *num_repeat_info                          Number of repeat info present.
 *  \param[out]             *event_repeat_info                         a call by reference to retrieve the
 *                                                      repeat information
 * \todo                         event_repeat_info
 *  \return                     STATUS                                      OK - Success
  *                                                                               NOT_OK - Failure
  *                                                                              INVALID_PARAMETER - Invalid Parameter
 *                                                                 DATA_NOT_AVAILABLE - Repeat info not available.
 *
 ******************************************************************************/
STATUS APIGetEventRepeatInfo(const DVB_EVENT_REF *event_reference,  UBYTE *num_repeat_info,
                           EVENT_REPEAT_INFO *event_repeat_info);


 /****************************************************************************
 *
 *  Function Name : APIGetCurrentStreamInfo
 *
 ******************************************************************************/
/*!
 *  \brief              This function retrieves the Auxillary metadata,
                        after parsing the info_buffer is filled with private
                        data and buffer length is updated to data copied.
 *  \param[in]          xconnection           The xconnection associated with the
 *                                            specified service.
 *  \param[in]          table_type            Table to extract the information
 *  \param[in]          desc_input_data       The information component type for
 *                                            which the private info is retrived.
 *  \param[out]         info_buffer           The buffer where the output
 *                                            information is stored
 *  \param[in,out]     info_buffer_length     The length of the input buffer
 *                                            passed to this API. Returns the number
 *                                            of bytes copied on to the output
 *  \return                STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetCurrentStreamInfo( XCONNECTION xconnection,
                                PDT_DATA_TYPE table_type,
                                REQUEST_AUX_INFO  *desc_input_data,
                                void *info_buffer,
                                USHORT *info_buffer_length);


/*! \brief    PDT is not acquired any more from application, this will be deleted in
the final release of the XTV-Core. ZZZZZZZZZ. Anxo */
#ifdef REDUNDANT_APIS
/*! \brief   pdt_nq.c */
/****************************************************************************
 *
 *  Function Name : APICommencePDTEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief                  To acquire the PDT table pointer and restrict the access on it
 *
 *  \param[]             none
 *  \return               STATUS
 *                           DB_TABLE_INVALID                    ACCESS TO PDT TYPE SUBTABLE VIA
 *                                               OpenTable () is restricted.
 *                           OK                                             Successful, no errors
 *
 ******************************************************************************/
STATUS APICommencePDTEnquiry(void);
/****************************************************************************
 *
 *  Function Name :APIFinishPDTEnquiry
 *
 ******************************************************************************/
/*!
 *  \brief          This API is called to close the access to PDT table after all enquires are completed
 *  \param[]         none
 *  \return            STATUS               DB_TABLE_CLOSED,  DB_TABLE_STILL_OPEN
 *
 ******************************************************************************/
STATUS APIFinishPDTEnquiry(void);
/****************************************************************************
 *
 *  Function Name : APINumOutPDTDesc
 *
 ******************************************************************************/
/*!
 *  \brief                      This function counts the number of descriptors with a specified descriptor
 *                  tag in the outer descriptors loop of the PDT.
 *  \param[in]             decriptor_tag                    Tag of the specific descriptor to be counted
 *  \param[out]          *outer_count                     Pointer to the number of outer descriptors
 *                                          with the specified tag.
 *  \return                  STATUS                            OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APINumOutPDTDesc(UBYTE decriptor_tag, USHORT *outer_count);
/****************************************************************************
 *
 *  Function Name :APIOuterPDTDesc
 *
 ******************************************************************************/
/*!
 *  \brief              This function extracts verbatim the data from a specified PDT outer descriptor.
 *
 *  \param[in]              decriptor_tag                      Tag of the specific descriptor required.
 *  \param[in]              descriptor_number          The number of the descriptor with the specified
 *                                          tag for which to retrieve the data.
 *  \param[in,out]        *max_size                       Pointer to the maximum number of bytes
 *                                       to be stored. On output, the value at this location is
 *                                                                     overwritten by the actual number of bytes stored.
 *  \param[out]           *descriptor_data                   Pointer to the descriptor data. The data bytes
 *                                          are not NULL terminated
 *  \return                   STATUS                               OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APIOuterPDTDesc(UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data);
/****************************************************************************
 *
 *  Function Name : APINumInnerPDTDesc
 *
 ******************************************************************************/
/*!
 *  \brief                  This function counts the number of descriptors of a specified type and with a
 *                              specified descriptor tag in the inner descriptor loops of the PDT
 *                 (Private Data Table).
 *
 *  \param[in]         *inner_descriptor                    Pointer to the structure specifying the user
 *                                                                       bytes and user byte mask to use to match
 *                                          the inner descriptors
 *  \param[in]         decriptor_tag                          Tag of the specific descriptor to be counted
 *  \param[out]       *inner_count                          Pointer to the number of inner descriptors of
 *                                          the specified type and with the specified tag.
  *  \return              STATUS                                OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APINumInnerPDTDesc(INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT *inner_count);
/****************************************************************************
 *
 *  Function Name :APIInnerPDTDesc
 *
 ******************************************************************************/
/*!
 *  \brief                  This function extracts the data from a specified PDT (Private Data Table)
 *                 inner descriptor
 *
 *  \param[in]          *inner_descriptor                   Pointer to the structure specifying the user
 *                                                                       bytes and user byte mask to use to match
 *                                         the inner descriptor
 *  \param[in]          decriptor_tag                        Tag of the specific descriptor required
 *  \param[in]          descriptor_number               The number of the descriptor with the specified
 *                                        user bytes, user byte mask and tag for which
 *                                        to retrieve the data.
 *  \param[in,out]      *max_size                           Pointer to the maximum number of bytes to
 *                                              be stored. On output, the value at this location
 *                                                                      is  overwritten by the actual number
 *                                         of bytes stored
 *  \param[out]        *descriptor_data                    Pointer to the descriptor data. The data bytes
 *                                        are not NULL terminated.
  *  \return               STATUS                               OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APIInnerPDTDesc(INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data);
/****************************************************************************
 *
 *  Function Name : APINumMainPDTloop
 *
 ******************************************************************************/
/*!
 *  \brief              This function counts the number of main loops in the PDT
 *  \param[out]         *loop_count         Pointer to the number of main loops
 *  \return                 STATUS          OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APINumMainPDTloop(USHORT *loop_count);
/****************************************************************************
 *
 *  Function Name :APIMainPDTDesc
 *
 ******************************************************************************/
/*!
 *  \brief                      This function extracts the user bytes of a specified main loop in the PDT.
 *  \param[in]              loop_number              The number of the main loop for which to retrieve
 *                                      the user bytes.
 *  \param[out]            *main_loop                 Pointer to the structure containing the user bytes.
 *                                                                The user_byte_mask  member in the structure is
 *                                      set to USER_BYTES_ALL, since the number of
 *                                                             user bytes having meaning cannot be determined
 *  \return                    STATUS                       OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIMainPDTDesc(USHORT loop_number, INNER_DESC *main_loop);
#endif

/****************************************************************************
 *
 *  Function Name :APIGetSDTEpgInformation
 *
 ******************************************************************************/
/*!
 *  \brief              The Application requires EPG information from the SDT to interpret the
 *                  same as per the broadcaster requirement. For this the Core requires
 *                  that it gives the data by parsing through the descriptor in SDT called
 *                  EPG Information which has to be interpreted by the Application.
 *                  The information carried in the descriptor is just raw data for Core
 *                  which is only interpreted at Application level as per the
 *                  Broadcaster's requirements.
 *
 *  \todo                       epg_information      fills in the structure
 *
 *  \param[in]              service_ref                 The service reference that is to be validated
 *                                      whether it falls into the Service Genre
 *  \param[out]           *epg_information      The EPG information that is extracted from
 *                                       the EPG_INFO_DESCRIPTOR
 *  \return               OK if the EPG_INFO_DESCRIPTOR is found
 *                            DB_TABLE_INVALID
 *                               NOT_AVAILABLE if failure
 *                        DB_TABLE_TIMEOUT
 *                     DB_SUB_TABLE_UNAVAILABLE
 *
 ******************************************************************************/
STATUS APIGetSDTEpgInformation(SERVICE_REF service_ref, EPG_INFO_FROM_SDT *epg_information);
/****************************************************************************
 *
 *  Function Name :APIGetSchEpgInformation
 *
 ******************************************************************************/
/*!
 *  \brief                   The EPG requires that it displays events that fall into a
 *                         particular Box Office type. Any event can be associated with
 *                         different Box office types. For this the Core requires that it
 *                         gives the EPG the information regarding the Box Office categories
 *                         to which an event belongs. This is done by parsing through the
 *                             descriptor EPG_INFO_DESCRIPTOR in EIT which gives the Box Office
 *                             categories of the event in terms of a Bit Field.
 *
  *  \param[in]          service_reference           The service in which the event of
 *                                                                  event_id belongs.
 *  \param[in]           event_id                 Event for which the Epg Information is to be extracted.
 *  \param[out]           *epg_info                     The EPG information that is extracted from the
 *                                          EPG_INFO_DESCRIPTOR in EIT represented in a
 *                                      bit pattern that is to be interpreted by the EPG.
 *  \param[in]           epg_info_length             length of the epg_info_bits to be extracted
 *  \return         OK on success else NOT_OK
 *
 ******************************************************************************/
STATUS APIGetSchEpgInformation( SERVICE_REF service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length);
/****************************************************************************
 *
 *  Function Name : APISchGetContentIdentifier
 *
 ******************************************************************************/
/*!
 *  \brief              To get the Content identifier for the a particular event and give EPG the
 *                  programme id.
 *  \param[in]      event_id                Event for which Content Identifier is to be extracted.
 *  \param[in]      service_ref         The service in which the event of event_id belongs.
 *  \param[in]      content_identifier_type The Content Identifier type of which the identifier
 *                                  has to be extracted from the
 *                                  EVENT_IDENTIFIER_DESC in EIT.
 *
 *  \param[out]      *content_identifier        The Content Identifier that is extracted.
 *  \return             STATUS              OK, NOT_OK
 *
 ******************************************************************************/
STATUS APISchGetContentIdentifier (USHORT event_id, SERVICE_REF service_ref, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier);

/****************************************************************************
 *
 *  Function Name : APISchGridWindowEventsRequest
 *
 ******************************************************************************/
/*!
 *  \brief                  This fuction gets the grid event details through a single core call.
 *                            This also supports synchronous and asynchronous responses for
 *                            both in-band and out-of-band events.
 *
 *  \param[in]           grid_flags                     Grid request flags..Determines
 *                                                               if In-band or Out-of-Band(OOB) call
 *  \param[in]           *grid_req                     Request done with start date,time,lasting-duration,
 *                                                               present or following event.
 *  \param[in,out]      *request_handle           Request handler to post an event to the application
 *                                                               indicating the completion of the request, after the
 *                                                               the requested events are acquired by the Core
 *  \param[in,out]      *grid_resp                   Response having window-info,
 *                                                               service-info and event-info
 *
 *  \return                STATUS
 *                            OK                               On success
 *                            NOT_OK                       On failure
 *                            ILLEGAL_PARAMETER    If one or more parameter is not valid.
 *                            ILLEGAL_FEATURE         If requested call is not supported
 *............................STATUS_ASYNCHRONOUS  On failure when this API is used as
 *                                                 asynchronous.
 *
 *****************************************************************************/
STATUS APISchGridWindowEventsRequest(UBYTE flag, GRID_WINDOW_REQ *grid_req, TAG *request_handle, GRID_WINDOW_RESP *grid_resp);

/****************************************************************************
 *
 *  Function Name : APIGetEventPropertySync
 *
 ******************************************************************************/
/*!
 *  \brief                  This function will retrieve the requested information about a single event and write it
 *                       into the property_val parameter of the output.
 *
 *  \param[in]           event                          Event of which properties are requested
 *  \param[in,out]     *event_property           Pointer to struct array containing all requested properties
 *                                                               in the type field and allocated, initialized memory in
 *                                                               property_value field which will be returned by the API.
 *  \param[in,out]      *num_properties          Pointer to number of requested properties.
 *                                                               The output value will contain number of properties returned.
 *
 *  \return                STATUS
                               OK                               If atleast one property is successfully returned.
 *                            NOT_OK :                      If all property retrievals fail.
 *                            ILLEGAL_PARAMETER :   Input pointers are Null or num_properties is 0.
 *****************************************************************************/
STATUS APIGetEventPropertySync(DVB_EVENT_REF event, EVENT_PROPERTY *event_property, UBYTE *num_properties);

/******************************************************************************
 * Function: APISchCancelGridWindowEventsRequest
 ******************************************************************************/
/*!
 *  \brief           This function is to cancel the previous Grid window request
 *
 *  \param[in]        flag                          determines if specific or all requests needs to be cancelled
 *  \param[in]        *request_handle        Request handler to specify the desired request.
 *
 * \return              STATUS                   OK, ERROR
 *
 ******************************************************************************/
STATUS APISchCancelGridWindowEventsRequest(UBYTE flag, TAG *request_handle);

/****************************************************************************
 *
 *  Function Name : APISchGridWindowEvents
 *
 ******************************************************************************/
/*!
 *  \brief                  This fuction gets the grid event details through a single core call.
 *                            This also supports synchronous and asynchronous responses for
 *                            both in-band and out-of-band events.
 *
 *  \param[in]           grid_flags                     Grid request flags..Determines
 *                                                               if In-band or Out-of-Band(OOB) call
 *  \param[in]           *grid_req                     Request done with start date,time,lasting-duration,
 *                                                               present or following event.
 *  \param[in,out]      *request_handle           Request handler to post an event to the application
 *                                                               indicating the completion of the request, after the
 *                                                               the requested events are acquired by the Core
 *  \param[in,out]      *grid_resp                   Response having window-info,
 *                                                               service-info and event-info
 *
 *  \return                STATUS
 *                            OK                               On success
 *                            NOT_OK                       On failure
 *                            ILLEGAL_PARAMETER    If one or more parameter is not valid.
 *                            ILLEGAL_FEATURE         If requested call is not supported
 *
 *****************************************************************************/
STATUS APISchGridWindowEvents (UBYTE flag, GRID_WINDOW_REQ *grid_req, TAG *request_handle, GRID_WINDOW_RESP *grid_resp);

/******************************************************************************
 * Function: APICancelGridWindowRequest
 ******************************************************************************/
/*!
 *  \brief           This function is to cancel the previous Grid window request
 *
 *  \param[in]        flag                          determines if specific or all requests needs to be cancelled
 *  \param[in]        *request_handle        Request handler to specify the desired request.
 *
 * \return              STATUS                   OK, ERROR
 *
 ******************************************************************************/
STATUS APICancelGridWindowRequest (UBYTE flag, TAG *request_handle);

/****************************************************************************
 *
 *  Function Name : APIGetAudioLangDescEx
 *
 ******************************************************************************/
/*!
 *  \brief        This function extracts the ISO 639 language code and the audio component
 *                type (MPEG-1, MPEG-2 or Dolby AC-3) and component tagfrom the PMT for a
 *                specified audio component of a specified service on a given xconnection.
 *
 *  \param[in]     xconnection       The xconnection associated with the
 *                                   specified service.
 *
 *  \param[in]     *service_ref      Pointer to the service reference (service,
 *                                   transport stream and original  network
 *                                   identifications) of the service containing
 *                                   the audio component.
 *
 *  \param[in]     start_index       The starting index from where application wants
 *                                   language code, audio component type & the component
 *                                   tag.
 *
 *  \param[in,out] *total_num_audios The total number of audios for which data is required,
 *                                   starting from the lang_num index.
 *
 *  \param[out]   *descriptor        Pointer to the language code ,audio
 *                                   component type and component tag for the
 *                                   audio component.
 *
 *  \return       STATUS             OK
 *                                   ERROR
 *
 ******************************************************************************/
STATUS APIGetAudioLangDescEx(XCONNECTION xconnection, SERVICE_REF *service_ref, USHORT start_index, USHORT *total_num_audios, AUDIO_DESC_EX *descriptor);

/****************************************************************************
 *
 *  Function Name : APIGetComponentDescriptor
 *
 ******************************************************************************/
/*!
 *  \brief         This function extracts the component descriptor based on the component
 *                 tag provided by Application
 *
 *  \param[in]     xconnection        The xconnection to which the current
 *                                    request corresponds to.
 *
 *  \param[in]     table_type         Table to extract the information
 *
 *  \param[in]     desc_input_data    The information needed to locate a
 *                                    particular descriptor in a section
 *
 *  \param[out]    info_buffer        The buffer where the output information is stored
 *
 *  \param[in,out] info_buffer_length The length of the input buffer
 *                                    passed to this API. Returns the number
 *                                    of bytes copied on to the output
 *
 *  \return        STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetComponentDescriptor( XCONNECTION xconnection,
                                  TABLE_TYPE table_type, COMPONENT_DESC_DATA *desc_input_data,
                                  void *info_buffer, USHORT *info_buffer_length);

/****************************************************************************
 *
 *  Function Name : APIGetNetworkId
 *
 ******************************************************************************/
/*!
 *  \brief         This function extracts the network id from NIT-A.
 *
 *  \param[out]    NetwkId If NIT-A is available, this will be filled with the
 *                         id & returned to caller.
 *  \return        STATUS   OK      If NIT-A is available.
 *                          NOT_OK  If NIT-A is not available.
 *
 ******************************************************************************/
STATUS APIGetNetworkId(ULONG *NetwkId);

/*******************************************************************************
 *
 *  Function Name : APIGetOPPVEventPriceInfo
 *
*******************************************************************************/
/*!
 *  \brief         This API returns the SI indicative price which is sent
 *                  through event information, this is not the real CA price.
 *                  This first gets the currency id from Casm and gives it to
 *                  MHSI to get the token value required for the event requested.
 *                  Then Using that token value it gets the actual price
 *                  information from casm which extracted from Currency Table.
 *
 *  \param[in]     event_reference      Event details
 *
 *  \param[in/out] price_info           Pointer to EVENT_PRICE_INFO having
 *                                      information
 *                                  of event price buffer and price buffer length
 *                  price             - price buffer pointer
 *                  price_info_length -
 *                  Application will specify the length of the buffer provided
 *                  for the price information and CORE will return the actual
 *                  length for the number of bytes copied. if the buffer size is
 *                  not enough then middleware returns as parameter error.
 *
 *  \return        STATUS               OK - success,
 *                                      NOT_OK - error,
 *                                      ILLEGAL_FEATURE - feature not supported,
 *                                      ILLEGAL_PARAMETER - parameter error
 *
*******************************************************************************/
STATUS APIGetOPPVEventPriceInfo (
                                DVB_EVENT_REF* event_reference,
                                EVENT_PRICE_INFO* price_info);

/****************************************************************************
 *
 *  Function Name : APIContentListRequest
 *
 ******************************************************************************/
/*!
 *  \brief         This api is used to get the content list filtered and sorted
 *                 based on bits set in request flag.
 *
 *  \param[out]     GENRE_SCH_GRID_LIST_EX *p_grid_list - This is a pointer
 *                        to an array of GENRE_SCH_GRID_LIST_EX structures for data
 *                        to be written into, the array should have max_events elements
 *  \param[in]     ULONG max_events - This is the number of events which can be
 *                        written into the p_grid_list structure.
 *  \param[in]     USHORT flags - This is a flags field specifying search and
 *                        sort options and should be a bit-wise OR combination of some flags.
 *  \param[in]     UBYTE filter_content - Filter content nibbles.  If either the higher
 *                        nibble (content_nibble_1) or the lower nibble (content_nibble_2) is
 *                        set to zero they are not filtered for in the search criteria.
 *  \param[in]     NDS_TIME *start_date_time - This is the request start time
 *  \param[in]     NDS_TIME *end_date_time - This is the request end time
 *  \param[in]     SERVICE_REF *loc_service_ref - Service reference start point of the
 *                        sorted list
 *  \param[in]     SERVICE_REF *service_list - List of services
 *  \param[in]     ULONG num_of_services - Number of services in the service list passed
 *                        as an input parameter
 *  \param[in]     UBYTE *p_loc_title - NULL terminated string to search for (only applicable
 *                        to A-Z searches)
 *  \param[out]    USHORT *request_handle - Uniquely identifies the content list request
 *  \param[in]     ContentListCb callback- Callback function, to be called once the content
 *                        list is ready
 *  \return       : STATUS - STATUS_ASYNCHRONOUS:CORE is processing the request.
 *                             INVALID_PARAMETER:If any of the parameters provided is incorrect.
 *
 *
 ******************************************************************************/
STATUS APIContentListRequest(GENRE_SCH_GRID_LIST_EX *p_grid_list,
                             ULONG max_events,
                             USHORT flags,
                             UBYTE filter_content,
                             NDS_TIME *start_date_time,
                             NDS_TIME *end_date_time,
                             SERVICE_REF *loc_service_ref,
                             SERVICE_REF *service_list,
                             ULONG num_of_services,
                             UBYTE *p_loc_title,
                             USHORT *request_handle,
                             ContentListCb callback);

/****************************************************************************
 *
 *  Function Name : APICancelContentListRequest
 *
 ******************************************************************************/
/*!
 *  \brief        To cancel content list request
 *
 *  \param[in]    USHORT request_handle
 *
 *  \return       STATUS
 *
 *
 ******************************************************************************/
STATUS APICancelContentListRequest(USHORT request_handle);

/****************************************************************************
 *
 *  Function Name :APIGetGenreInfo
 *
 ******************************************************************************/
/*!
 *  \brief      Application requires service genre information from the SDT
 *              The information carried in the descriptor is just raw data for Core
 *              which is only interpreted at Application level as per the
 *              Broadcaster's requirements.
 *              The descriptor in which the required data is broadcasted depends
 *              on the HE. So, to provide flexibility, this unified API is
 *              introduced. By passing various tag values, Application can
 *              extract service genre for a service as per the HE applicable
 *              for the project.
 *
 *  \param[in]  service_ref  The service reference for which genre is required.
 *  \param[in]  tag          This is dependent on HE. Based on the transmission
 *                           mechanism, Application can based the appropriate value.

 *  \param[out] desc_data   The service genre shall be filled in this in below
 *                          format.
 *                          i.  For NDS transmission system, the genre data can be
 *                              variable. The data shall be filled & 'num_of_genres'
 *                              member shall be updated accordingly.
 *                          ii. For non-NDS transmission(currently only Embratel),
 *                              the 'num_of_genres' shall be 1 always & the 1-byte
 *                              data shall be filled in service_genre_bytes[0].
 *
 *  \return     OK                  Successful scenario
 *              ILLEGAL_PARAMETER   One or more parameters are invalid
 *              ERROR               Possible Reasons:
 *                                  i.  Descriptor not available
 *                                  ii. Lock table failed
 *                                  iii. SDT for given ts_ref not available
 *                                  iv. service reference not available in SDT
 *
 ******************************************************************************/
STATUS APIGetGenreInfo (SERVICE_REF service_ref, DESC_GENRE_INFO *desc_data, UBYTE tag);

/****************************************************************************
 *
 *  Function Name : APIGetServiceDeliverySubType
 *
 ******************************************************************************/
/*!
 *  \brief        To get service delivery sub type. i.e., ABR, MULTICAST etc
 *
 *  \param[in]    service_ref  The service reference for which delivery sub type is needed.
 *
 *  \param[out]   sub_type  Service delivery sub type.
 *
 *  \return      OK                 On Success
 *               NOT_OK             On failure
 *               ILLEGAL_PARAMETER  One or more parameter are invalid
 *
 ******************************************************************************/
STATUS APIGetServiceDeliverySubType(const SERVICE_REF *service_ref,SERVICE_DEL_SUB_TYPE *sub_type);

#ifdef ENABLE_SECTION_FILTER_SUPPORT
/*******************************************************************************
 *
 *  Function Name : APIGetTableSize
 *
*******************************************************************************/
/*!
 *  \brief         This API will be called by the Application to get the table size
 *                   by providing the table type as input.
 *
 *  \param[in]  table                Table type for the requested table
 *                   xconn               Xconnection number
 *                   tid_extensions   Object of TID_EXTENSIONS structure to locate sub_table
 *
 *  \param[out]   size                  Size of requested table
 *
 *  \return        STATUS       OK - success,
 *                                      NOT_OK - error,
 *                                      ILLEGAL_PARAMETER - parameter error
 *
*******************************************************************************/
STATUS APIGetTableSize(TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* size, XCONNECTION xconn);

/*******************************************************************************
 *
 *  Function Name : APIGetTableData
 *
*******************************************************************************/
/*!
 *  \brief         This API will be called by the Application to get the table data
 *           by providing the table type as input.
 *
 *  \param[in]     table                Table type for the requested table
 *                      xconn               Xconnection number
 *                      tid_extensions   Object of TID_EXTENSIONS structure to locate sub_table
 *
 *  \param[in/out]   length          Length of the data buffer
 *
 *  \param[out]   data                 Data buffer to store table data
 *
 *  \return        STATUS       OK - success,
 *                                      NOT_OK - error,
 *                                      ILLEGAL_PARAMETER - parameter error
 *
*******************************************************************************/
STATUS APIGetTableData(TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* length, UBYTE* data, XCONNECTION xconn);
#endif /*ENABLE_SECTION_FILTER_SUPPORT*/

/****************************************************************************
 *
 *  Function Name : APIGetCurrencyCodeFromCurrencyId
 *
 ******************************************************************************/
/*!
 *  \brief              This function gets the ISO 4217 currency code from currency id
 *  \param[in]          currency_id         currency id
 *  \param[out]         currency_code       currency code
 *  \return             STATUS              OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetCurrencyCodeFromCurrencyId(USHORT currency_id, UBYTE *currency_code);
/*! @} */

/*******************************************************************************
 *
 *  Function Name : APIGetServiceRefFromSubBouquetByServiceKey
 *  Description   : Retrieve service ref from service key from
 *                  SKY_sub_bouquet_descriptor
 *
 *  Parameters    : service_key - service key for which service ref has to be found
 *                  service_ref - returned once service found
 *  Changes       :
 *  Returns       : OK if service ref is found else error
 *
 ******************************************************************************/
STATUS APIGetServiceRefFromSubBouquetByServiceKey(USHORT service_key, SERVICE_REF *service_ref);

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
/****************************************************************************
 *
 *  Function Name  : APICommenceSITableEnquiry
 *  Description    : This function lock given table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments In   : XCONNECTION - xconnection
 *  Arguments Out  : access_hanlde - It refers the db access control.
 *
 *  Returns        : OK if Given table type locked else ERROR
 *
 ******************************************************************************/
STATUS APICommenceSITableEnquiry(TABLE_TYPE table_type,
                                 XCONNECTION xconnection, DB_HANDLE *access_handle);

/****************************************************************************
 *
 *  Function Name  : APIFinishSITableEnquiry
 *  Description    : This function unlock given table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments Out  : access_hanlde - It refers the db access control.
 *
 *  Returns        : OK if Given table type unlocked else ERROR
 *
 ******************************************************************************/
STATUS APIFinishSITableEnquiry(TABLE_TYPE table_type, DB_HANDLE *access_handle);

/****************************************************************************
 *
 *  Function Name  : APIGetTotalSectionsLength
 *  Description    : This function copies the SI sections to the buffer passed
 *                   based on table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments In   : extension - Either service id or network id or NA
 *  Arguments Out  : num_of_sections - Number of sections
 *  Arguments Out  : section_buffer - Allocate memory for buffer to copy all
 *                   the NIT sections.
 *  Arguments Out  : access_hanlde - It refers the db access control.
 *
 *  Returns        : OK if SI sections are copied else ERROR
 *
 ******************************************************************************/
STATUS APIGetTotalSectionsLength(TABLE_TYPE table_type,
                          TID_EXTENSIONS tid_extensions, USHORT *num_of_sections,
                          USHORT *total_sections_length, DB_HANDLE *access_handle);


/****************************************************************************
 *
 *  Function Name  : APIAcquireSections
 *  Description    : This function copies the SI sections to the buffer passed
 *                   based on table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments In   : tid_extensions - Either service id or network id or NA
 *  Arguments Out  : section_buffer - Allocate memory for buffer to copy all
 *                   the NIT sections.
 *  Arguments Out  : access_hanlde - It refers the db access control.
 *
 *  Returns        : OK if SI sections are copied else ERROR
 *
 ******************************************************************************/
STATUS APIAcquireSections(TABLE_TYPE table_type, TID_EXTENSIONS tid_extensions,
                                     UBYTE *section_buffer, DB_HANDLE *access_handle);
/* END_IRIS_DATA_SER_DISCOVERY */

/****************************************************************************
 *
 *  Function Name  : APIGetServiceRefForMatchingDeliveryDescr
 *  Description    : This function will open the NIT table and attempt to find
 *                 : matching delivery descriptor, on match populate SERVICE_REF
 *
 *  Arguments In   : delivery - descriptor
 *  Arguments Out  : transport_ref 
 *
 *  Returns        : TRUE if match found
 *
 ******************************************************************************/
BOOLEAN APIGetServiceRefForMatchingDeliveryDescr(DELIVERY_DESC *delivery, SERVICE_REF *transport_ref);

#endif

