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
#define APISIENQ_H_INCLUDED

#define MAX_REQUESTED_EVENTS    (16)

/* user byte mask definitions */
#define USER_BYTES_NONE         0
#define USER_BYTES_1            1
#define USER_BYTES_1_2          2
#define USER_BYTES_1_2_3        3
#define USER_BYTES_ALL          4

/* Changed for IP_STREAMING*/
#define OOB_EI_GL_SORT_BY_TIME                      (0x0000)
#define OOB_EI_GL_SORT_BY_AZ                        (0x0100)

/* search criteria flags*/
#define OOB_EI_GL_DIRECTION                         (0x0004)
#define OOB_EI_GL_INCLUDE_CURRENT                   (0x0002)
#define OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2        (0x0001)

#define OOB_EI_IPPV_FLAG							(0x8000)					   
/* delivery descriptor tags as defined in dvb.h  -  CQ 18060 */
#define SAT_DELIVERY_SYSTEM	            (0x43)
#define CABLE_DELIVERY_SYSTEM           (0x44)
#define TERRESTRIAL_DELIVERY_SYSTEM		(0x5A)
#define ANALOGUE_CABLE_DELIVERY_SYSTEM	(0xE6)

#define LOCATE_SERVICE_REF            0x01
#define LOCATE_EVENT_REF               0x02

/* lang set as {'0','0','0'} */
#define DEFAULT_LANG_NULL              0x303030

/* EPG information in SDT will have a maximum of 15 bytes for Service Genre */
#define BYTES_SERVICE_GENRE_LEN (15)

typedef ULONG DESC_TAG;
typedef ULONG DESC_NUM;
/* User Byte Mask parameters */
typedef UBYTE USER_BYTE_MASK;

typedef struct INNER_DESC_
{
  UBYTE   user_byte_1;
  UBYTE   user_byte_2;
  UBYTE   user_byte_3;
  UBYTE   user_byte_4;
  USER_BYTE_MASK user_byte_mask;
}INNER_DESC;

/* Mosaic Logical Cell parameters */
typedef struct LOGICAL_CELL_
{
  UBYTE   logical_cell_id;
  UBYTE   first_elem_cell;
  UBYTE   last_elem_cell;
  UBYTE  cell_presentation_info;
}LOGICAL_CELL;

/* Mosaic Cell Linkage parameters */
typedef struct tag_bouquet_id
{
  USHORT bouq_id;
}BOUQUET_REF;

typedef union CELLINK_
{
  BOUQUET_REF bouquet_ref;
  SERVICE_REF service_ref;
  DVB_EVENT_REF dvb_event_ref;
}CELLINK;

/* Schedule Grid Event parameters */
typedef struct GENRE_SCH_GRID_EVENT_
{
  USHORT  event_start_day;
  ULONG   event_start_time;
  ULONG   event_duration;
  USHORT  event_id;
  UBYTE   event_genre;
  UBYTE   event_content;
  UBYTE   event_rating;
  UBYTE   *event_name /* \XRPC SIZENULL */;  /*Max 30 but should add one for null terminator */

} GENRE_SCH_GRID_EVENT;

/* Information about a Service */
typedef struct SERV_INFO_
{
  UBYTE eitsc_flag;
  UBYTE eitpf_flag;
  UBYTE free_ca_mode;
  UBYTE running_status;
}SERV_INFO;

typedef struct NVOD_GENRE_REF_EVENT_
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

typedef struct NVOD_TIME_SHIFT_EVENT_
{
  ULONG  ts_event_start_time;
  ULONG  ts_event_duration;
  USHORT  ts_event_start_day;
  USHORT  ts_event_id;
  SERVICE_REF  ts_service_ref;
  UBYTE  ts_event_content;
} NVOD_TIME_SHIFT_EVENT;

typedef struct extended_event_info_
{
    UBYTE *event_synopsis/* \XRPC SIZENULL */;
    UBYTE *event_title /* \XRPC SIZENULL */;
    UBYTE event_synopsis_length;
    UBYTE event_title_length;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    ULONG event_duration;
}EXTENDED_EVENT_INFO;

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

typedef enum AUDIO_COMPONENT_TYPE_
{
    NO_AUDIO,
    MPEG_ONE_AUDIO,
    MPEG_TWO_AUDIO,
    MPEG_FOUR_AUDIO,
    AC3_AUDIO,
    AC3_PLUS_AUDIO
} AUDIO_COMPONENT_TYPE;

typedef struct audio_desc
{
    ISO639 lang;
    AUDIO_COMPONENT_TYPE type;
}AUDIO_DESC;

typedef struct DESC_INPUT_DATA_
{
      UBYTE tag;
      DESC_NUM desc_num;
      union DESC_INPUT_
      {
            DVB_EVENT_REF *event_ref;
            SERVICE_REF *service_ref;
      } type;
} DESC_INPUT_DATA;

typedef struct epg_info_from_sdt
{
    UBYTE num_of_genres;
    UBYTE service_genre_bytes[BYTES_SERVICE_GENRE_LEN];
}EPG_INFO_FROM_SDT;

typedef enum group_type
{
	 NO_GROUP=0,
     S_GROUP,     /* Series CRID */
     P_GROUP     	/*Push Crid*/
}GROUP_TYPE;

/* Function Prototypes */
/* sdt_nq.c */
STATUS APICommenceServiceEnquiry(void);
STATUS APIFinishServiceEnquiry(void);
STATUS APIServiceName(const SERVICE_REF *service_ref /* \XRPC IN */, UBYTE *name /*\XRPC OUT SIZEPARAM(max_size)*/, UBYTE max_size);

/* Not supported by \XRPC */
STATUS APIServiceProvider(const SERVICE_REF *service_ref /* \XRPC IN */, UBYTE *provider /*\XRPC OUT SIZEPARAM(max_size)*/, UBYTE max_size);
STATUS APIServiceInfo(const SERVICE_REF *service_ref/* \XRPC IN */, SERV_INFO *service_info/*\XRPC OUT */);


/* apiserv.c */
STATUS APINumServices(UBYTE service_type, USHORT *service_count /*\XRPC OUT */);

STATUS APIServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref /*\XRPC OUT*/);

STATUS APIServiceType(const SERVICE_REF *service_ref /* \XRPC IN */, UBYTE *service_type /*\XRPC OUT */);


/* apipseudo.c */
STATUS APINextPseudoChNum(USHORT this_ch, USHORT *next_ch /*\XRPC OUT*/, USHORT bouquet_id, TABLE_TYPE table);
STATUS APIPrevPseudoChNum(USHORT this_ch, USHORT *prev_ch /*\XRPC OUT*/, USHORT bouquet_id, TABLE_TYPE table);

/* apisienq.c */
STATUS APIPseudoChToServiceRef(USHORT ch_no, SERVICE_REF *service /*\XRPC OUT*/, TABLE_TYPE table);
STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service /*\XRPC IN*/, USHORT *ch_no /*\XRPC OUT*/, TABLE_TYPE table);
STATUS APISetSiLang(ISO639 language);
STATUS APISetSiCountryCode(COUNTRY_CODE country);
STATUS APISetSiDefaultLang(ISO639 language);

/* eitpf_nq.c */
STATUS APIPfCommenceEventPFEnquiry(void);
STATUS APIPfFinishEventPFEnquiry(void);
STATUS APIPfEvent(const SERVICE_REF *service_ref /* \XRPC IN*/, UBYTE present_following, NDS_TIME *nds_time /* \XRPC IN OUT */, ULONG *duration /* \XRPC IN OUT */, USHORT *event_id /* \XRPC IN OUT */);
STATUS APIPfEventName(const DVB_EVENT_REF *dvb_event_ref /* \XRPC IN*/, UBYTE *event_name /* \XRPC IN OUT SIZEPARAM(max_size) */, UBYTE max_size);
STATUS APIPfEventDescription(const DVB_EVENT_REF *dvb_event_ref /* \XRPC IN*/, UBYTE *event_description /* \XRPC IN OUT SIZEPARAM(max_size)*/, UBYTE max_size);
/* \XRPC_OFF */
STATUS APIPfEventRating(const DVB_EVENT_REF *dvb_event_ref, UBYTE *parental_rating);
STATUS APIPfEventContent(const DVB_EVENT_REF *dvb_event_ref, UBYTE *content, UBYTE *user);
STATUS APICaReplacementServiceLinkage(const DVB_EVENT_REF *dvb_event_ref, SERVICE_REF *linkage_service, USHORT *event_id, ULONG *duration);
STATUS APIGetReplacementServiceBATLinkage(USHORT bouquet_id, UBYTE linkage_type, UBYTE * private_data_buffer, USHORT * private_data_len, SERVICE_REF * linkage_service);
/* \XRPC_ON */
/* bat_nq.c */
STATUS APICommenceBouquetEnquiry(void);
STATUS APIFinishBouquetEnquiry(void);
STATUS APINumBouquetServices(UBYTE service_type, USHORT bouquet_id, USHORT *service_count /* \XRPC OUT */);
STATUS APIBouquetServiceRef(UBYTE service_type, USHORT bouquet_id, USHORT service_number, SERVICE_REF *service_ref /* \XRPC OUT */);
STATUS APIBouquetServiceType(USHORT bouquet_id, const SERVICE_REF *service_ref /* \XRPC IN */, UBYTE *service_type /* \XRPC OUT */);

/* \XRPC_OFF */
STATUS APIGetReplacementServiceBATLinkage(USHORT bouquet_id, UBYTE linkage_type, UBYTE * private_data_buffer, USHORT * private_data_len, SERVICE_REF * linkage_service);

/* api_net.c */
STATUS APIBouquetName(USHORT bouquet_id, UBYTE *name, UBYTE max_size);
STATUS APINetworkName(UBYTE *name, UBYTE max_size);
STATUS APIGetDeliveryDescriptor(const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery);
STATUS APIGetDescriptor(DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,DESC_INPUT_DATA  desc_input,
                                                                                         UBYTE* info_buffer,USHORT *info_buffer_length);

/* nit_nq.c */
STATUS APICommenceNetworkEnquiry(void);
STATUS APIFinishNetworkEnquiry(void);
STATUS APINumNetworkServices(UBYTE service_type, USHORT *service_count);
STATUS APINetworkServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref);
STATUS APINetworkServiceType(const SERVICE_REF *service_ref, UBYTE *service_type);
STATUS APIRegisterRegion(USHORT region);
STATUS APIGetNITLinkageDescriptor(USHORT network_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len, SERVICE_REF* linkage_service);

/* pmt_nq.c */
STATUS APINumAudioLangs(const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection);
STATUS APIAudioLang(const SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, XCONNECTION xconnection);
STATUS APIGetAudioLangDesc(const SERVICE_REF *service_ref, USHORT lang_num, AUDIO_DESC *desc, XCONNECTION xconnection);
STATUS APINumSubtitleLangs(const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection);
STATUS APISubtitleLang(const SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, XCONNECTION xconnection);

/* mos_nq.c */
STATUS APICommenceMosaicEnquiry(void);
STATUS APIFinishMosaicEnquiry(void);
STATUS APIMosaicInfo(const SERVICE_REF *mosaic_service, USHORT *horizontal, USHORT *vertical, BOOLEAN *entry_point);
STATUS APIMosaicCells(const SERVICE_REF *mosaic_service, LOGICAL_CELL *logical_cells, UBYTE *cell_count, UBYTE max_cell_count);
STATUS APIMosaicCellLinkage(const SERVICE_REF *mosaic_service, UBYTE logical_cell_id, UBYTE *linkage_type, CELLINK *cell_linkage);

/* eitsc_nq.c */
/* \XRPC_ON */
STATUS APISchGetEventInfoByTime(const SERVICE_REF *service_ref/*\XRPC IN*/, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event /* \XRPC IN OUT */);
STATUS APISchEventDescription(const DVB_EVENT_REF *dvb_event_ref /*\XRPC IN*/, NDS_TIME *date_time /* \XRPC IN OUT */, UBYTE *event_description /* \XRPC OUT */, UBYTE *max_size /* \XRPC OUT */, BOOLEAN time_search);
STATUS APISchGetEventInfoByEventId(const DVB_EVENT_REF *dvb_event_ref  /*\XRPC IN*/, GENRE_SCH_GRID_EVENT *event_info/* \XRPC IN OUT */);
STATUS APISchEventServiceGroup(SERVICE_REF *service_reference/*\XRPC IN*/, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event  /* \XRPC IN OUT */, UBYTE *num_events /* \XRPC IN */, BOOLEAN use_on_demand_requests);

STATUS APIGetExtendedEventInfo(SERVICE_REF *service_reference/*\XRPC IN*/, USHORT event_id, EXTENDED_EVENT_INFO *event_info /* \XRPC OUT */);
/* \XRPC_OFF */
STATUS APIGetEventList(GENRE_SCH_GRID_LIST *p_grid_list, UBYTE *max_events, USHORT flags, USHORT filter_bouquet_id, UBYTE filter_content, NDS_TIME *loc_start_date_time, SERVICE_REF *loc_service_ref, UBYTE *p_loc_title);

/*oobcfgnq.c*/
STATUS APISetOobSiHmacKey(UBYTE *key, UBYTE key_length);

/* api_nvod.cv*/
STATUS APISchNumRefEvent(const SERVICE_REF *nvod_ref, USHORT *p_count);
STATUS APISchGetEventInfoByRefEventNum(const SERVICE_REF *nvod_ref, USHORT ref_event_number, BOOLEAN short_form_flag, NVOD_GENRE_REF_EVENT *p_event);
STATUS APISchNumTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT *p_count);
STATUS APISchTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT ts_event_number,NVOD_TIME_SHIFT_EVENT *p_event);
STATUS APIRefEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size);
STATUS APINumTimeShiftedServices(const SERVICE_REF *reference_service, USHORT *service_count);
STATUS APITimeShiftedServiceRef(const SERVICE_REF *reference_service, USHORT service_number, SERVICE_REF *time_shifted_service);
STATUS APIPfTimeShiftedEvent(const SERVICE_REF *time_shifted_service, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *ts_event_id, SERVICE_REF *reference_service_ref, USHORT *reference_event_id);
STATUS APISchGetSeriesCridInfo(DVB_EVENT_REF event_ref, CRID_INFO  *crid_info);
STATUS APISchCheckEvGroup (DVB_EVENT_REF event_ref,ULONG group_id,GROUP_TYPE group_type);
STATUS APISignupResSetQuickSearchInterval (ULONG search_interval);
STATUS APISignupResSetJITWindow (ULONG jit_search_window);
/* PDT is not acquired any more from application, this will be deleted in
the final release of the XTV-Core. ZZZZZZZZZ. Anxo */
#ifdef REDUNDANT_APIS
/* pdt_nq.c */
STATUS APICommencePDTEnquiry(void);
STATUS APIFinishPDTEnquiry(void);
STATUS APINumOutPDTDesc(UBYTE decriptor_tag, USHORT *outer_count);
STATUS APIOuterPDTDesc(UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data);
STATUS APINumInnerPDTDesc(INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT *inner_count);
STATUS APIInnerPDTDesc(INNER_DESC *inner_descriptor, UBYTE decriptor_tag, USHORT descriptor_number, UBYTE *max_size, UBYTE *descriptor_data);
STATUS APINumMainPDTloop(USHORT *loop_count);
STATUS APIMainPDTDesc(USHORT loop_number, INNER_DESC *main_loop);
#endif

STATUS APIGetSDTEpgInformation(SERVICE_REF service_ref, EPG_INFO_FROM_SDT *epg_information);
STATUS APIGetSchEpgInformation( SERVICE_REF service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length);
STATUS APISchGetContentIdentifier (USHORT event_id, SERVICE_REF service_ref, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier);
/* \XRPC_ON */
#endif
