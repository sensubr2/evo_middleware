/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DVBSI: SI enquiry function prototypes
*  File Name           :  si_nq.h
*  Author              :  Ian Parsons
*  Originated          :  30 Jan 96
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.37  $$Author:   natarajanb  $$Date:   Aug 14 2007 12:53:36  $
*
******************************************************************************/
/* Phase 4.0 - Merged on top of 1.34 */

#ifndef SI_NQ_INCLUDED
#define SI_NQ_INCLUDED


/* Table lock timeouts */
#define BAT_TIMEOUT     3   /* timeout smaller as app should try again or return quickly if timeout */
#define CAT_TIMEOUT     30
#define EITSC_TIMEOUT   3   /* timeout smaller as app should try again or return quickly if timeout */
#define EITPF_TIMEOUT   3   /* timeout smaller as app should try again or return quickly if timeout */
#define EITREF_TIMEOUT  3   /* timeout smaller as app should try again or return quickly if timeout */

/* CQ28066 - the NIT timeout has been increased from 3 ticks to work around an intermittent */
/* problem with the Sky Brasil headend in which different transport streams carry different */
/* version numbers for the NIT. This causes the STB to reacquire and, hence, lock the NIT   */
/* every time the TS is changed. If the user tries to change TS twice in rapid succession,  */
/* then the second attempt may have to wait quite some time for the NIT to be unlocked by   */
/* dbman. 100 ticks has been chosen following testing in the field as the NIT repetition    */
/* is just less than a second                                                               */
#define NIT_TIMEOUT     100

#define PAT_TIMEOUT     30
#define PDT_TIMEOUT     3   /* timeout smaller as app should try again or return quickly if timeout */
#define PMT_TIMEOUT     50
#ifdef ENABLE_ATSC_SUPPORT
#define TVCT_TIMEOUT    20
#endif

#ifdef HBBTV_AIT_SUPPORT
#define AIT_TIMEOUT     10
#endif /* HBBTV_AIT_SUPPORT */

#define API_SDT_TIMEOUT 30   /* SDT timeout has been increased to 30 ticks from 3 ticks to avoid the SDT table timeout while request come from engine */
#define SDT_TIMEOUT     3   /* timeout smaller as Core re-tries with SDT-Others if SDT-Actual fails */
#define TDT_TIMEOUT     20
#define TOT_TIMEOUT     20
#define OCT_TIMEOUT     20
#define MO_TIMEOUT      3
#define APIT_TIMEOUT    30

#ifdef AZ_MODULE
#define AZT_TIMEOUT     60
#endif

#ifndef EXTENDED_DATA_LENGTH
#define EXTENDED_DATA_LENGTH     (255)  /*Default length of Extended info*/
#endif

/* PDT masks */
#define PDT_NOT_MATCHED_1 0x10
#define PDT_NOT_MATCHED_2 0x20
#define PDT_NOT_MATCHED_3 0x40
#define PDT_NOT_MATCHED_4 0x80

/* Bits Length */
#define BITS_CURRENT_NEXT       1
#define BITS_SECTION_SYNTAX_IND 1
#define BITS_RESERVED_1         1
#define BITS_RESERVED_2         2
#define BITS_RESERVED_3         3
#define BITS_PRESENTATION_INFO  3
#define BITS_RESERVED_4         4
#define BITS_RESERVED_5         5
#define BITS_RESERVED_6         6
#define BITS_VERSION_NUMBER     5
#define BITS_RESERVED_7         7
#define BITS_TABLE_ID           8
#define BITS_AUDIO_TYPE         8
#define BITS_SUBTITLE_TYPE      8
#define BITS_RESERVED_8         8
#define BITS_SERVICE_TYPE       8
#define BITS_ELEM_CELL_INFO     8
#define BITS_SECTION_NUMBER     8
#define BITS_LAST_SECTION_NUM   8
#define BITS_STREAM_TYPE        8
#define BITS_PROTOCOL_VERSION   8
#define BITS_SECTION_LENGTH     12
#define BITS_ORDER_NUMBER       12
#define BITS_PID                13
#define BITS_RESERVED_14        14
#define BITS_TS_ID              16
#define BITS_ON_ID              16
#define BITS_PAGE_IDS           16
#define BITS_EVENT_ID           16
#define BITS_SERVICE_ID         16
#define BITS_BOUQUET_ID         16
#define BITS_RESERVED_16        16
#define BITS_SERVICE_KEY        16
#define BITS_LOGICAL_CH_NO      16
#define BITS_ISO639LANG         24
#define BITS_PRIVATE_INDICATOR  1
#define BITS_DSMCC_IDENTITY     16
#define BITS_DATA_BROADCAST_ID  16
#define BITS_DBD_COMPONENT_TAG  8
#define BITS_CAROUSEL_TYPE_ID   2
#define BITS_TIMEOUT_DSI        32
#define BITS_TIMEOUT_DII        32
#define BITS_LEAK_RATE          22
#define BITS_DESCRIPTOR_TAG     (8)
#define BITS_DESCRIPTOR_LENGTH  (8)
#define BITS_PROGRAM_NUMBER     (16)
#define BITS_PCR_PID            (13)
#define BITS_ES_INFO_LENGTH     (12)
#define BITS_DESC_LOOP_LENGTH   (12)
#define BITS_EVT_START_TIME     (40)
#define BITS_EVT_DURATION       (24)
#define BITS_EVT_RUNNING_STATUS (3)
#define BITS_EVT_CA_MODE        (1)

#define BITS_TELETEXT_TYPE      5
#define BITS_TELETEXT_MAGAZINE  3
#define BITS_TELETEXT_PAGE      8

/* Closed Caption bit fields */
#define BITS_LINE_21_FIELD          (1)
#define BITS_CC_EASY_READER         (1)
#define BITS_CC_WIDE_ASPECT_RATIO   (1)
#define BITS_CAPTION_SERVICE        (6)

#define ISO639_LANG_DATA_LEN    (3)

#define UNUSED_EXTENSION        0
#define GET_16BITS(a) (USHORT)(((USHORT)*(a) << 8) | (*(a + 1)))

/* error conditions */
#define NOT_AVAILABLE   16
#define NO_REF_SERVICE  17
#define PID_NOT_PRESENT     (USHORT)0xFFFF
/* #define ENQUIRY_OUT_OF_BOUNDS 0xdbf0 */


/* status conditions */
#define WARN_DEFAULT_NAME           (0xdb40)
#define WARN_NOT_AVAILABLE          (0xdb41)
#define WARN_EVENT_NOT_AVAILABLE    (0xdb42)
#define WARN_SERVICE_NOT_AVAILABLE  (0xdb43)
#define WARN_NO_MORE_EVENT_AVAILABLE    (0xdb44)


#define ERR_NOT_AVAILABLE       0xdb80
#define ERR_NO_DESCRIPTOR       0xdb81
#define ERR_NO_TRANSPORT_STREAM 0xdb82
#define ERR_NO_STREAM_TYPE      0xdb83
#define ERR_INVALID_COUNT       0xdb84

#define ERR_TS_SERVICE_NOT_FOUND 0Xdb88

#define APIS_INFORMATION_WAITING        (0xdbfd)
#define APIS_INFORMATION_NOT_PRESENT    (0xdbfe)
#define APIS_INFORMATION_NOT_STORED     (0xdbfe)
#define API_APPLICATION_ERROR           (0x00ff)
#define API_OK                          OK
/*
#define APIS_SYNOPSIS_NOT_TRANSMITTED   (0xdbfe)
#define APIS_SYNOPSIS_NOT_STORED        (0xdbff)
*/
#define DB_SEGMENT_OUT_OF_RANGE 0x1234
#define EVENT_NOT_FOUND         0x1235

#define SUBTABLE_SCHEDULE_ALREADY_COMMENCED     (21)

#define FOUND                   0x00db

#define MAX_TVCT_SECTION_LENGTH (1021)
/* Invalid Section version */
#define INVALID_SEC_VERSION  (0xFF)


/* Header Offsets */
#define DT_OFFSET_CA                            (4)
#define DT_COMPONENT_SIZE                       (6)

#define LENGTH_OF_TDT                           (8)

#define ST_ALL_TYPES                            (0)


#define LOGICAL_CHANNEL_MAX 0xffff
#define LOGICAL_CHANNEL_MIN 0

#ifndef EVENT_UNAVAILABLE
#define EVENT_UNAVAILABLE       27
#endif

#define RETRIEVE_PAGES      0
#define COUNT_LANGUAGES     1
#define RETRIEVE_LANGUAGE   2

#ifndef SERVICE_PROVIDER
#define SERVICE_PROVIDER    0
#endif

#ifndef SERVICE_NAME
#define SERVICE_NAME        1
#endif

#define COUNT               1
#define EXTRACT             2

#define SIZE_EMPTY_EIT_SECTION (14)


#define SI_PRESENT_EVENT    (0)
#define SI_FOLLOWING_EVENT  (1)


#define SIZE_OF_KILOBYTE        (1024UL)


#define DSI_USED            (0x00)

#define NO_LANG_DESC 1
#define NO_COMP_DESC 2

#define NIT_ACTUAL_TABLE_ID ( 0x40 )
#define BAT_TID             ( 0x4A )
#define TID_NIT_OTHER       (UBYTE)0x41

#define MIN_TRANSPOSER_FREQ_LOOP_LENGTH     (5)
#define MIN_FREQUENCY_LOOP_LENGTH           (4)
#define DVB_T2_SHORT_DELIVERY_DESC_LENGTH   (4)
#define DVB_T2_INVALID_CELL_ID              (0xFFFF)

#define DIS_MAX_DVB_STRING_LENGTH        (255)

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
#define DIS_MAX_DELIMITER_LENGTH         (16)
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

typedef enum {ELEMENTARY, LOGICAL, LINKAGE}MOSAIC_ENQUIRY;

typedef struct
{
    USHORT pid;
    UBYTE comp_tag;
    ISO639 language;
    UBYTE audio_routing;
} LOWEST_COMP_LANG;

typedef struct
{
    USHORT pid;
    ISO639 language;
    UBYTE audio_routing;
} DEFAULT_PID;

typedef struct
{
    USHORT pid;
    UBYTE comp_tag;
} LOWEST_COMP;

typedef struct
{
    USHORT  first_ch;
    USHORT  prev_ch;
    USHORT  this_ch;
    USHORT  next_ch;
    USHORT  last_ch;
}PSEUDO_STORAGE;


typedef struct
{
    ULONG   language;
    ULONG   default_language;
    ULONG   country;
    ULONG   group;
}ENQ_PREFERRED_STORAGE;


extern ENQ_PREFERRED_STORAGE g_preferred_storage;

#define ENQ_PREFERRED_LANGUAGE  (3)
#define ENQ_DEFAULT_LANGUAGE    (2)
#define ENQ_MATCH_LANGUAGE      (1)
#define ENQ_NO_MATCH            (0)


typedef struct
{
    UBYTE   match;
    USHORT  service_id;
    USHORT  *pid;
}PMT_PID;


typedef struct
{
    USHORT  end_of_section;
    USHORT  subtable_id;
    USHORT  end_of_network_info;
}BAT_NIT_HEADER;

typedef struct
{
    USHORT  end_of_section;
    USHORT  network_id;
    USHORT  end_of_network_info;
}NIT_HEADER;


typedef struct
{
    USHORT  end_of_section;
    USHORT  bouquet_id;
    USHORT  end_of_bouquet_info;
}BAT_HEADER;





typedef struct
{
    UBYTE   user_byte_1;
    UBYTE   user_byte_2;
    UBYTE   user_byte_3;
    UBYTE   user_byte_4;
    USHORT  descriptor_loop_length;
}PDT_INNER_HEAD;






typedef struct
{
    USHORT  end_of_section;
    USHORT  transport_stream_id;
}PAT_HEADER;





typedef struct
{
    USHORT  end_of_section;
    USHORT  service_id;
    USHORT  pcr_pid;
    USHORT  end_of_program_info;
}PMT_HEADER;


typedef struct
{
    USHORT  end_of_section;
    USHORT  tabe_id_extension_1;
    USHORT  tabe_id_extension_2;
    USHORT  tabe_id_extension_3;
    USHORT  end_of_outer_loop;
}PDT_HEADER;


typedef struct
{
    UBYTE   table_id;
    USHORT  end_of_section;
    USHORT  end_of_inner_header;
}NON_STADARD_SECTION_HEADER;

typedef struct
{
    UBYTE   name_length;
    UBYTE   description_length;
    UBYTE   name[DIS_MAX_DVB_STRING_LENGTH];
    UBYTE   description[DIS_MAX_DVB_STRING_LENGTH];
}DTS_SHORT_EVENT;


typedef struct
{
    UBYTE   content;
    UBYTE   user;
}DTS_CONTENT;

typedef struct /* Holds the pointer to a NVOD reference service */
{
    USHORT   service_id;
    USHORT   event_id;
}DTS_TIME_SHIFTED;

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
typedef struct /* Serial Link information for event */
{
    ULONG    unique_event_id;
    ULONG    main_content_id;
    ULONG    main_group_id;
    USHORT   sub_content_id;
    USHORT   sub_group_id;
}IRDETO_SERIAL_LINK;
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

typedef struct
{
    UBYTE tag;
    DTS_SHORT_EVENT short_event;
    union
    {
        UBYTE           parental_rating;
        DTS_CONTENT     content;
        DTS_TIME_SHIFTED reference;   /* For NVOD services */
    }event;
}EVENT_INFORMATION;

typedef struct
{
    USHORT  transport_stream_id;
    USHORT  original_network_id;
    USHORT  end_of_ts_descriptor;
}TRANSPORT_HEADER;

#ifdef AZ_MODULE
typedef struct
{
    USHORT  end_of_section;
    USHORT  module_id;
}EMT_HEADER;

typedef struct
{
    USHORT  end_of_section;
    USHORT  iso_lang_code;
    UBYTE   service_map_version;
}LMT_HEADER;

typedef struct
{
    USHORT  end_of_section;
    UBYTE   service_map_version;
}SMT_HEADER;
#endif

typedef enum
{
    COMMENCE,
    UTALISE,
    FINISH
}TABLE_ACCESS;


/* Common Si enquiry functions */
UBYTE GetTableIdOfSubTable(void *sub_table );
BOOLEAN CountryCodeMatch(UBYTE *section, USHORT *bits_processed, DESCRIPTOR_HEAD *desc);
UBYTE TextLanguageMatch(ULONG isolang);
STATUS ExtractSdtHeader(UBYTE *section, USHORT *bits_processed, SDT_HEADER *sdthead);
STATUS ExtractServiceHeader(UBYTE *section, USHORT *bits_processed, SERVICE_HEADER *servicehead);
STATUS ExtractServiceName(SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size);

STATUS ExtractPmtHeader(UBYTE *section, USHORT *bits_processed, PMT_HEADER *pmthead);

STATUS ExtractBatNitHeader(UBYTE * section, USHORT * bits_processed, BAT_NIT_HEADER *b_n_head);
STATUS ExtractTransportStreamHeader(UBYTE *section, USHORT *bits_processed, TRANSPORT_HEADER *ts_head);

#ifdef ENABLE_SARFT_SUPPORT
STATUS UpdateNetworkTSServiceTable (USHORT service_id, ULONG network_ts_hashkey, ULONG Servhash_key);
#endif /* ENABLE_SARFT_SUPPORT */

STATUS BatNitCountNumServices(UBYTE *section, UBYTE service_type, USHORT *service_count);
STATUS BatNitServiceRef(UBYTE *section, USHORT service_number, UBYTE service_type, SERVICE_REF *service_ref, USHORT *service_count);
STATUS BatNitServiceType(UBYTE *section, SERVICE_REF *service_ref, UBYTE *service_type);
STATUS BatNitServiceRefToPseudoCh(UBYTE *section, SERVICE_REF *service_ref, USHORT *ch_no);
STATUS BatNitPseudoChToServiceRef(UBYTE *section, USHORT ch_no, SERVICE_REF *service_ref);
STATUS ProcessBATNITLinkageDescriptor(UBYTE * section, UBYTE linkage_type, UBYTE * private_data_buffer, USHORT * private_data_len, SERVICE_REF * linkage_service);
STATUS ProcessBATNITLinkageDescriptorEx(UBYTE *section,
                                           UBYTE linkage_type,
                                           USHORT start_index,
                                           USHORT *linkage_index,
                                           USHORT max_num_of_linkage_desc,
                                           USHORT *num_linkage_desc_info,
                                           LINKAGE_DESC_INFO **linkage_desc_info);

STATUS  AcquireGroupIDFromVODBarkerTS(ULONG *group_id,BOOLEAN forced_acquire);
STATUS AcquireGroupIDRefFromVODBarkerTS(GROUP_ID_REF *group_id_ref, BOOLEAN forced_acquire);

/* SDT common functions */
STATUS InitSdtAccess(SERVICE_REF *service_ref, TABLE_TYPE table_type, DB_ACCESS_CONTROL *access, UBYTE **section);

STATUS InitTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section, TABLE_TYPE table, USHORT extension, XCONNECTION xconnection);


/* Descriptor Headers */
STATUS ExtractShortEventDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, UBYTE *match);

#ifdef DVB_EXTENDED_INFO_SUPPORT
STATUS ExtractExtendedEventDescriptor(UBYTE *section, USHORT *bits_processed, XUCHAR *event_extended_description, UBYTE *match, USHORT max_size, USHORT *return_size);
#endif

STATUS ExtractContentDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, DESCRIPTOR_HEAD *desc, BOOLEAN nds_specifier);
STATUS ExtractParentalRatingDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, DESCRIPTOR_HEAD *desc);
STATUS ExtractTimeShiftedEventDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, DESCRIPTOR_HEAD *desc);

STATUS InitEitpfTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section, SERVICE_REF *service_ref, XCONNECTION xconnection);

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
STATUS InitEitpfoTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section, SERVICE_REF *service_ref, XCONNECTION xconnection);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

STATUS ProcessPFEvent(UBYTE *section, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *event_id);
STATUS ProcessEventInformation(UBYTE *section, USHORT event_id, EVENT_INFORMATION *event_info);
STATUS GetLinkageDescriptorEx( TABLE_TYPE table_type,
                               USHORT       nit_bat_id,
                               UBYTE        linkage_type,
                               USHORT start_index,
                               USHORT *num_linkage_desc_info,
                               LINKAGE_DESC_INFO *linkage_desc_info);
STATUS GetSDTLinkageDescriptorEx(SERVICE_REF  service,
                              UBYTE        linkage_type,
                              UBYTE*       private_data_buffer,
                              USHORT*      private_data_len,
                              SERVICE_REF* linkage_service);

STATUS GetEITPFLinkageDescriptorEx(const DVB_EVENT_REF *dvb_event_ref, LINKAGE_DESC_INFO *linkage_desc_info);


/* Language related function */
extern BOOLEAN LanguageEquivalent(ISO639 *language_a, ISO639 *language_b);
extern BOOLEAN LanguageEquivalentWithString(ISO639 *language_a, UBYTE *language_b);
extern BOOLEAN LanguageMatch(ULONG lang, ISO639 *language);
extern BOOLEAN CountryMatch(ULONG country, COUNTRY_CODE *country_c);

/* For North American Cable */
STATUS GetTsidFromSdt(SERVICE_REF *service);

extern STATUS ProcessSchGetEventInfoForEventIdList(USHORT *event_id_list,USHORT *num_events,
                     SERVICE_REF *service_ref, USHORT max_length, GENRE_SCH_GRID_LIST *event_info_grid_list );

extern STATUS ProcessSchGetEventInfoByEventId(DVB_EVENT_REF *dvb_event_ref,
                                       GENRE_SCH_GRID_EVENT *event_info,
                                       UBYTE max_size);

extern STATUS ExtractSeriesInfo(DVB_EVENT_REF event_ref, CRID_INFO *crid_info);
extern STATUS DVBSI_SchEventDescription(const DVB_EVENT_REF *dvb_event_ref,
                                NDS_TIME *date_time,
                                UBYTE *event_description,
                                UBYTE *max_size,
                                BOOLEAN time_search);
extern STATUS DVBSI_GetDVBExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref,
                                            NDS_TIME *date_time,
                                            UBYTE *event_description,
                                            USHORT *max_size,
                                            BOOLEAN time_search);

extern STATUS ProcessSchGetEventInfoByEventIdCAL(DVB_EVENT_REF *dvb_event_ref, GRID_EVENT_INFO *p_event_info);

/*******************************************************************************
 *
 *  Function Name : DVBSI_GetDescriptorInfo
 *  Description   : This funciton gets the descriptor information of the specified descriptor in the given table
 *
 *  Parameters    : desc - descriptor tag,
 *                  table_id,
 *                  priv_desc - private data speceifier
 *                  desc_input - descriptor input data
                    info_buffer - pointer to info buffer
 *                  info_buffer_length - pointer to buffer length
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DVBSI_GetDescriptorInfo(DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,DESC_INPUT_DATA  desc_input,
                                                                                         UBYTE* info_buffer,USHORT *info_buffer_length);
/*******************************************************************************
 *
 *  Function Name : DVBSI_GetServiceInfo
 *  Description   : Extracts the service info. out of the SDT for the specified
 *                  service.
 *
 *  Parameters    : SERVICE_REF service_reference - service
 *  Changes       : SERV_INFO *service_info - service info extracted from SDT
 *  Returns       : OK or error status
 *
 ******************************************************************************/

#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*******************************************************************************
 *
 *  Function Name : GetEitscStatusFromSDT
 *  Description   : Returns the eitsc status flag for a particular service.
 *  Parameters    : TRANSPORT_REF *transport_ref, TABLE_TYPE table_type, USHORT serv_id
 *  Changes       : None
 *  Returns       : EITSC flag status.
 *
 ******************************************************************************/
BOOLEAN GetEitscStatusFromSDT(TRANSPORT_REF *transport_ref, TABLE_TYPE table_type, USHORT serv_id);
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

#ifdef ENABLE_MHSI_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetLanguagesSetByApplication
 *  Description   : Extracts the languages set by application
 *
 *  Parameters    : language_data
 *  Returns       : None
 *
 ******************************************************************************/
void GetLanguagesSetByApplication(char *language_data);

/*******************************************************************************
 *
 *  Function Name : GetMHSIEventInformation
 *  Description   : This function will enquire on the schedule database and
 *                : return information about the requested service for the
 *                : requested time (in grid_event).  If the request is performed
 *                : OOB then the responce will have up to num_events in the
 *                : grid_event array filled, if the request is serviced form
 *                : the STB cache the grid_event will have one element filled.
 *                : The number of actual responses in the grid_event array
 *                : filled will be passed back to the calling function in the
 *                : num_events parameter. This is the internal Core interface to
 *                : this functionality.
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_size
 *                :     - max event name length of each grid event element
 *                : GENRE_SCH_GRID_EVENT *grid_event
 *                :     - event structure to write too
 *                : UBYTE *num_events
 *                :     - number of elements in grid_event
 *                : BOOLEAN use_on_demand_requests
 *                :     - FALSE - look in cached schedule only
 *                :     - TRUE  - look in cached schedule first and if not found
 *                :               then send request to OIG
 *
 *  Changes       : grid_event
 *                :     - holds event information
 *                : num_events
 *                :     - holds actual of elements in grid_event array used
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS GetMHSIEventInformation(SERVICE_REF *service_reference,
                                  UBYTE max_size,
                                  GENRE_SCH_GRID_EVENT *grid_event,
                                  UBYTE *num_events);

#endif

#ifdef PSEUDO_PF
/*******************************************************************************
 *
 *  Function Name : ExtractPFInfo
 *  Description   : Extracts the Pf info for present_following(0/1)section
 *
 *  Parameters    : SERVICE_REF service_ref
 *                  GENRE_SCH_GRID_EVENT *grid_event
 *                  UBYTE *description
 *                  UBYTE present_following
 *                  XCONNECTION xconnection
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ExtractPFInfo( SERVICE_REF service_ref,
                      GENRE_SCH_GRID_EVENT *grid_event,
                      UBYTE *description,
                      UBYTE present_following,
                      XCONNECTION xconnection);
#endif

#ifdef ENABLE_DATA_SERVICE
/****************************************************************************
 *
 *  Function Name : GetServiceRefFromSdtWithServiceType
 *  Description   : This function looks up the specified service (service type & ts id)
 *                  in the SDTA/SDT section and returns the matched service.
 *
 *  Arguments In  : xconnection
 *                  service_type - service type
 *                  transport_stream_id - ts id
 *                  service_ref - service ref
 *
 *  Modifies      : None
 *
 *  Returns       : OK if service was found else ERROR
 *
 ******************************************************************************/
STATUS GetServiceRefFromSdtWithServiceType(XCONNECTION xconnection,
                                           UBYTE service_type,
                                           USHORT transport_stream_id,
                                           SERVICE_REF *service_ref);
#endif /* ENABLE_DATA_SERVICE */

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
/*******************************************************************************
 *
 *  Function Name : BatGetServiceRefByServiceKey
 *  Description   : Return the service reference for the given service key
 *                : from from SKY_sub_bouquet_descriptor (0xB1)
 *
 *
 *  Parameters    : section - Area to put the table
 *                : service_key - service key of the service for which service ref
 *                : is needed
 *                : service_ref - returned once service found
 *  Changes       :
 *  Returns       : ERR_NO_DESCRIPTOR or OK
 *
 ******************************************************************************/
STATUS BatGetServiceRefByServiceKey(UBYTE *section, USHORT service_key, SERVICE_REF *service_ref);
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */

#endif

