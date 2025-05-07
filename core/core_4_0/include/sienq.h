/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : API Phase One
*  Task/Module Name    : SI Enquiry
*  File Name           : sienq.h
*  Author              : Ian Parsons
*  Originated          : 29 Jan 96
*
*  Description         : SI Enquiry functions headers to rest of core
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.28  $$Author:   rameshbabup  $$Date:   Jul 11 2007 19:36:52  $
*
******************************************************************************/

#ifndef SIENQ_INCLUDED
#define SIENQ_INCLUDED


#define NOT_PRESENT                     (USHORT)0xFFFF
#define MAX_NUM_OF_HOME_TS_REGISTERED   (1)
#define INVALID_NETWORK_ID              (0x00)
#define INVALID_TS_ID                   (0)
#define INVALID_LANGUAGE_INDEX          (0xFF)
#define OVERRIDE_LANG_BY_INDEX          (0x05)
#define OVERRIDE_LANG_BY_TYPE           (0x06)
#define MAXIMUM_AUDIO_IN_SINGLE_PMT     (20)
#define MAXIMUM_VIDEO_IN_SINGLE_PMT     (10)
#define NUM_OF_LANGUAGE_IN_SINGLE_AUDIO ( 5 )
#define MAX_DELIVERY_DESC_PER_TS        ( 8 )

/* A new macro is added just for clarity purpose - to indicate invalid index,
 * but at the same time the value must be equal to the maximum index in the
 * PMT parsed array of structures. Hence below method is followed */
#define INVALID_INDEX_TO_SELECT MAXIMUM_AUDIO_IN_SINGLE_PMT

#if !defined (LOGICAL_CH_NUMBER_LENGTH_IN_BITS)                      /*Project specfic Logical channel length in bits can be defined  FFFF indicates 16 bit*/
#define LOGICAL_CH_NUMBER_LENGTH_IN_BITS       ((USHORT)0xFFFF)
#endif

#ifdef ENABLE_ROSA_SI_SUPPORT
#define LOGICAL_CHANNEL_NUMBER_1K_MASK (0x2000)
#define LOGICAL_CHANNEL_NUMBER_OFFSET  (1000)
#endif

typedef struct
{
  USHORT    composition_page_id;
  USHORT    ancillary_page_id;
  ISO639    *language;
  UBYTE     subtitle_type;
}SUBTITLE_DESC;


typedef struct
{
  USHORT composition_page_id;
  USHORT ancillary_page_id;
}EXTRA_DVB_SUBTITLES_STREAM_DATA;


typedef struct
{
    USHORT magazine_no ;
    USHORT page_no;
}EXTRA_TELETEXT_SUBTITLES_STREAM_DATA;

typedef enum
{
    CLOSED_CAPTION_SERVICE_608 =0,
    CLOSED_CAPTION_SERVICE_708,
    CLOSED_CAPTION_SERVICE_608LA,
    CLOSED_CAPTION_SERVICE_DISABLED
} CLOSED_CAPTION_SERVICE_TYPE;

typedef enum
{
    CLOSED_CAPTION_EASY_READ_OFF,
    CLOSED_CAPTION_EASY_READ_ON,
    CLOSED_CAPTION_EASY_READ_UNKNOWN
}   CLOSED_CAPTION_EASY_READ;

typedef enum
{
    CLOSED_CAPTION_ASPECT_4_3,
    CLOSED_CAPTION_ASPECT_16_9,
    CLOSED_CAPTION_ASPECT_UNKNOWN
}   CLOSED_CAPTION_ASPECT_RATIO;

typedef struct
{
    UBYTE cc_service_id;
    ULONG cc_lang;
    CLOSED_CAPTION_SERVICE_TYPE cc_service_type;
    CLOSED_CAPTION_EASY_READ easy_read;
    CLOSED_CAPTION_ASPECT_RATIO aspect_ratio;
} EXTRA_CLOSED_CAPTION_STREAM_DATA;

typedef struct closed_caption_service_desc
 {
    ISO639          language; /* Need to be removed */
    ULONG           cc_lang;
    UBYTE           service_ID;
    CLOSED_CAPTION_SERVICE_TYPE service_type;
    CLOSED_CAPTION_EASY_READ    easy_read;
    CLOSED_CAPTION_ASPECT_RATIO aspect_ratio;
 } CLOSED_CAPTION_SERVICE_DESC;

typedef struct _EXTRA_SCTE_SUBTITLES_STREAM_DATA_
{
    ULONG reserved;
} EXTRA_SCTE_SUBTITLES_STREAM_DATA;

typedef struct
{
    UBYTE   Type;
    UBYTE subtitle_type; /*stores sub type, either Normal or HOH*/
    union
    {
        EXTRA_DVB_SUBTITLES_STREAM_DATA     dvb;
        EXTRA_TELETEXT_SUBTITLES_STREAM_DATA    ttxt;
        EXTRA_SCTE_SUBTITLES_STREAM_DATA     scte;
        EXTRA_CLOSED_CAPTION_STREAM_DATA closed_caption;
    }stream_data;
}EXTRA_SUBTITLES_STREAM_DATA;


typedef struct es_loop_header
{
    UBYTE stream_type;
    USHORT elementary_pid;
    USHORT es_info_length;
    USHORT end_of_es_loop;
    USHORT size_of_es_loop;
}ES_LOOP_HEADER;

typedef struct
{
    USHORT  end_of_section;
    USHORT  service_id;
    USHORT  transport_stream_id;
    USHORT  original_network_id;
    UBYTE   section_number;
}EIT_HEADER;

typedef struct
{
    USHORT  event_id;
    USHORT  start_day;
    ULONG   start_time;
    ULONG   duration;
    UBYTE   running_status;
    UBYTE   free_ca_mode;
    USHORT  end_of_event;
}EVENT_HEADER;

typedef struct
{
    UBYTE tag;
    UBYTE length;
    USHORT end_of_descriptor;
}DESCRIPTOR_HEAD;

typedef struct
{
    USHORT  service_id;
    UBYTE   eit_schedule_flag;
    UBYTE   eit_present_following_flag;
    UBYTE   running_status;
    UBYTE   free_ca_mode;
    USHORT  end_of_service;
}SERVICE_HEADER;

typedef struct
{
    USHORT  end_of_section;
    USHORT  transport_stream_id;
    USHORT  original_network_id;
}SDT_HEADER;

/* SCTE-35 Descriptor */
typedef struct
{
    UBYTE tag;
    UBYTE length;
    UBYTE cue_stream_type;
    USHORT end_of_descriptor;
}CUE_DESCRIPTOR_HEAD;

/* Match type used in selecting the DVB and Teletext subtitles.
   The Match is determined for a given subtitle on the following basis:
  - For Teletext subtitle : a) whether it matchs the User subtitle type Preference Setting
  - For DVB subtitle : a) whether it matches the User subtitle type Preference Setting and
                       b) whether it matches the current video Aspect Ratio */
typedef enum
{
    NO_MATCH,               /* (DVB/TTXT) subtitle type does not match either user preference or aspect ratio*/
    AR_MATCH,               /* (DVB) subtitle type matches only aspect ratio*/
    TYPE_MATCH,             /* (DVB/TTXT) subtitle type matches only user preference but not exactly. E.g: If user pref= NORMAL_PREF and sub_type is HOH.*/
    TYPE_AR_MATCH,          /* (DVB) subtitle type matches aspect ratio and user preference but not exactly. E.g: If user pref= NORMAL_PREF and sub_type is HOH.*/
    PREFERRED_TYPE_MATCH,   /* (DVB/TTXT) subtitle type matches user preference exactly*/
    PREFERRED_TYPE_AR_MATCH /* (DVB) subtitle type matches user preference exactly and aspect ratio.*/
} SUBTITLE_TYPE_MATCH;

typedef enum
{
    PMT_COMPONENT_SUBTITLE,
    PMT_COMPONENT_CAPTIONS
    /*other components can be added in future*/
} PMT_COMPONENT;

typedef enum
{
    SUBTITLE_NONE,
    SUBTITLE_DVB,
    SUBTITLE_TTXT,
    SUBTITLE_SCTE,
    SUBTITLE_TTML
} SUBTITLE_COMP_TYPE;

typedef struct
{
    USHORT pid;
    ULONG language;
    SUBTITLE_COMP_TYPE sub_comp_type;
    UBYTE  subtitle_type;
    union
    {
        EXTRA_DVB_SUBTITLES_STREAM_DATA dvb;
        EXTRA_TELETEXT_SUBTITLES_STREAM_DATA ttxt;
        EXTRA_SCTE_SUBTITLES_STREAM_DATA scte;
    }subtitle_detail;

}PMT_SUBTITLE_DATA;


typedef struct
{
  CLOSED_CAPTION_SERVICE_DESC cc_details;
}PMT_CLOSED_CAPTION_DATA;

typedef struct
{
  PMT_COMPONENT comp_type;
  union
  {
    PMT_SUBTITLE_DATA sub_data;
  }comp_data;

}PMT_COMPONENT_DATA;

typedef struct
{
    USHORT index;
    AUDIO_COMPONENT_TYPE type;
} CURRENT_AUDIO_INFO;

typedef struct
{
    ISO639 language;
    AUDIO_COMPONENT_TYPE type;
    USHORT pid;
    UBYTE routing;
    UBYTE component_tag;
} AUDIO_COMPONENT_IN_PMT;

typedef struct _VIDEO_COMPONENT_IN_PMT_
{
    VIDEO_TYPE type;
    USHORT pid;
    UBYTE component_tag;
} VIDEO_COMPONENT_IN_PMT;

typedef enum
{
    AUDIO_SELECTED_NONE = 0x00,        /* Add any value below this line. */
    AUDIO_SELECTED_DOLBY_ONLY = 0x01,
    AUDIO_SELECTED_MPEG_ONLY = 0x02,
    AUDIO_SELECTED_BOTH_DOLBY_MPEG = 0x03,
    AUDIO_SELECTED_INVALID         /* Add any value above this line. */
} AUDIO_SELECTED;

/* 1. The boolean variables are used to indicate whether dolby/mpeg
 *    is available in any language other than the current one.
 * 2. The pids will contain the pid for dolby/mpeg for the current requested
 *    language if available
 */
typedef struct
{
    BOOLEAN any_dolby_available;
    BOOLEAN any_mpeg_available;
    AUDIO_COMPONENT_TYPE mpeg_type;
    AUDIO_COMPONENT_TYPE dolby_type;
    AUDIO_COMPONENT_TYPE highest_dolby_type;
    UBYTE mpeg_index;
    UBYTE dolby_index;
} AUDIO_AVAILABILTIY;

typedef enum _AUX_PID_PARSE_TYPE
{
    AUX_PARSE_BY_INDEX = 0x01,
    AUX_PARSE_BY_LANG = 0x02,
    AUX_PARSE_BY_DEFAULT = 0x03
}AUX_PID_PARSE_TYPE;

typedef struct _AUX_PDT_PARSE_INFO
{
    AUX_PID_PARSE_TYPE AuxDataParseTag;
    ULONG Reserved;
}AUX_PDT_PARSE_INFO;

#define SERVICE_PROVIDER    0
#define SERVICE_NAME        1

/* Generic functions to access PSI-SI tables */
void ExtractDescriptorHeader(UBYTE *section, USHORT *bits_processed, DESCRIPTOR_HEAD *desc);

/* DB Manager PAT Enquiry */
STATUS ExtractServicePmtPID(USHORT service_id, USHORT *pid, XCONNECTION xconnection);

/*DB Manager to Service Monitor update functions */
STATUS NotifyMismatchedTS(XCONNECTION xconnection);

/* DB Manager NIT Enquiry */
STATUS NumberOfTransportReferences(USHORT *transport_count, TABLE_TYPE table);
STATUS GetTransportReference(USHORT transport_number, TRANSPORT_REF *transport_ref, TABLE_TYPE table);
STATUS ValidTransportRef(TRANSPORT_REF *transport_ref, TABLE_TYPE table);


#ifdef ENABLE_SARFT_SUPPORT
#ifdef CORE_SARFT_DBG
void Dump_SI_Tables(void);
#endif
STATUS SITablesOpenDB(BOOLEAN create_flag);
STATUS UpdateTSRefAndServicesFromNIT(UBYTE *section);
STATUS UpdateNetworkTable(USHORT NetworkID, UBYTE *network_name, UBYTE network_name_len);
STATUS UpdateNetworkTSTable(USHORT network_id, USHORT TS_ID, USHORT Orig_NetID, ULONG network_ts_hashkey,
                            ULONG frequency, UBYTE modulation, ULONG symbol_rate );
STATUS DeleteNetworkTable(USHORT NetworkID);
STATUS UpdateNetworkSQLTable(USHORT network_id);
STATUS UpdateServicesFromBAT(UBYTE *section);
STATUS UpdateBouquetTable(USHORT bouquet_id, UBYTE *bouquet_name, UBYTE bouquet_name_len);
STATUS UpdateBouquetTSServiceTable (USHORT bouquet_id, ULONG Servhash_key, USHORT ServiceID, USHORT TS_ID, USHORT Orig_NetID);
STATUS UpdateLCNInBouquetTSService (USHORT bouquet_id, ULONG Servhash_key, USHORT LogicalChNo);
STATUS UpdateServiceOrderInBouquetTSService(USHORT bouquet_id, ULONG Servhash_key, USHORT general_order,USHORT order_by_type);
void DeleteBouquetTable(USHORT bouquet_id);
STATUS UpdateBouquetSQLTable(USHORT bouquet_id);
STATUS UpdateServiceSQLTable (USHORT TS_ID, USHORT Orig_NetID);
void DeleteServiceTable(USHORT TSID, USHORT ONID);
STATUS UpdateServiceTable( SDT_HEADER sdthead, SERVICE_HEADER service_head, ULONG Servhash_key,
                           UBYTE *serv_name, UBYTE serv_name_len,
                           UBYTE *serv_prov_name, UBYTE serv_prov_name_len, UBYTE serv_type,
                           UBYTE* epg_info_bits, UBYTE epg_info_length );
STATUS ExtractDescriptorForNameAndLength(UBYTE *section, USHORT *bits_processed, UBYTE *name, UBYTE *max_size, DESCRIPTOR_HEAD *desc);
STATUS ExtractBatNitNameAndLength(UBYTE *section, UBYTE *name, UBYTE *size, TABLE_TYPE bat_nit);
#endif /* ENABLE_SARFT_SUPPORT */

void updateSDTtable(TID_EXTENSIONS *sdt_tid_extn);
void UpdateStorageBitInServiceIndexTable(USHORT sindx, UBYTE subtable_no, UBYTE storagebit);
void DeleteEITSCServiceInServiceIndexTable(SERVICE_REF *service_ref);
void DeleteAllEITSCServicesInServiceIndexTable(void);
#ifdef ENABLE_EMD_SUPPORT
void AddEITSCServiceInServiceIndexTable(SERVICE_REF *service_ref, UBYTE num_of_subtables, ULONG srv_index);
#else
void AddEITSCServiceInServiceIndexTable(SERVICE_REF *service_ref, UBYTE num_of_subtables);
#endif

/* DVBSI Call to retreive Versions of the table */
STATUS GetTableVersion (const TABLE_TYPE table_type,TABLE_PARAMS *table_params, UBYTE *version_number,XCONNECTION xconn);


/* DB Manager SDT Enquiry */
STATUS GetActualTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref);

/* SVM SDT Enquiry */
STATUS GetServiceType(SERVICE_REF *service_reference, UBYTE *service_type);

/* DSM SDT Enquiry */
STATUS GetObjCarouselDetails(SERVICE_REF *p_service_reference, ULONG *p_dsi_trans_id, UBYTE *obj_name, UBYTE *p_obj_name_len, UBYTE max_name_len);

/* SVM NIT Enquiry */
STATUS GetDeliveryDescriptor(SERVICE_REF *transport_ref, DELIVERY_DESC *delivery);
STATUS GetDeliveryDescriptorTag(TRANSPORT_REF  *transport_ref, UBYTE *desc_tag_list, UBYTE *desc_taglist_len);
STATUS GetAllDeliveryDescriptors(USHORT network_id, DELIVERY_DESC *delivery_desc, UBYTE *num_of_delivery_desc);
BOOLEAN MatchDeliveryDescriptor(DELIVERY_DESC *delivery, SERVICE_REF *transport_ref);
STATUS GetNumberOfDeliveryDescriptors(USHORT network_id, UBYTE delivery_tag, ULONG *num_of_delivery_desc);
STATUS GetFreqListForCurrentDelivery(SERVICE_REF *transport_ref,
                                           DELIVERY_DESC *delivery,
                                           USHORT *num_of_freq,
                                           ULONG *freq_list);
STATUS GetDeliveryDescriptorTagsByServiceRef(const SERVICE_REF *service_ref, UBYTE *desc_tag_list, UBYTE *desc_taglist_len);
STATUS ProcessGetDeliveryDescriptor(SERVICE_REF *transport_ref, UBYTE *section, DELIVERY_DESC *delivery);
/* DSM PMT Enquiry */
STATUS ExtractDsmPidFromAssocTag(USHORT service_id, USHORT assoc_tag, USHORT *p_es_pid, XCONNECTION xconnection);
#ifdef ENABLE_SARFT_SUPPORT
STATUS ExtractDSIPidFromPMT(USHORT service_id, UBYTE component_tag, USHORT *p_es_pid, XCONNECTION xconnection);
#endif /* ENABLE_SARFT_SUPPORT */
STATUS ExtractDsmStartupParams(USHORT service_id, USHORT es_pid, ULONG *p_trans_id, ULONG *p_timeout, XCONNECTION xconnection);

/* SVM PMT Enqiry */
STATUS ExtractPcrPid(USHORT service_id, USHORT *pcr_pid, XCONNECTION xconnection);
STATUS ExtractEsPid(USHORT service_id, UBYTE stream_type, USHORT *es_pid, UBYTE *component_tag, XCONNECTION xconnection);

STATUS GetSubtitlePidList(USHORT service_id,
                          XCONNECTION xconnection,
                          UBYTE *num_pmt_elem,
                          UBYTE *num_pmt_elem_available,
                          UBYTE *no_of_cc_pmt_element,
                          PMT_COMPONENT_DATA *subtitle_data,
                          PMT_CLOSED_CAPTION_DATA *cc_data);

STATUS SearchPmtForCurrentAudioInfo( XCONNECTION xconnection, USHORT current_es_pid,
                                     ISO639 current_lang,
                                     CURRENT_AUDIO_INFO *audio_info, USHORT service_id );
void ParsePMTForAudioComponents( UBYTE *section_data, AUDIO_COMPONENT_IN_PMT *audio_info_in_pmt,
                                 UBYTE* total_num_audio_in_pmt, UBYTE max_num_audios );
void ParsePMTForVideoComponents( UBYTE *section_data, VIDEO_COMPONENT_IN_PMT *video_info,
                                 UBYTE *num_video, UBYTE max_num_video );
void ParsePMTForESComponents( UBYTE *section_data, MODULE_ES_INFO *component_info,
                              UBYTE *num_components, UBYTE max_num_components);
/* Teletext Subtitle */
STATUS ExtractLogoPid(USHORT service_id, USHORT *es_pid, XCONNECTION xconnection);
STATUS ExtractTeletextPid(USHORT service_id, USHORT *es_pid, XCONNECTION xconnection);
STATUS ExtractNdsPrivateTriggerPid(USHORT service_id, USHORT *es_pid, XCONNECTION xconnection);
STATUS ExtractComponentInfo(UBYTE *section,
                         PMT_COMPONENT component,
                         UBYTE *num_elements,
                         UBYTE *num_pmt_elem_available,
                         UBYTE *no_of_cc_pmt_element,
                         PMT_COMPONENT_DATA *data,
                         PMT_CLOSED_CAPTION_DATA *cc_data);

STATUS ExtractStreamTypeFromPid(USHORT service_id, UBYTE *stream_type, UBYTE *aac_type_byte, UBYTE *ac3_type_byte, USHORT es_pid, XCONNECTION xconnection);

/* SVM BAT or NIT */
STATUS PseudoChToServiceRef (USHORT ch_no, SERVICE_REF *service, TABLE_TYPE table);

/* EIT Enquiry */
STATUS ExtractEitHeader(UBYTE *section, USHORT *bits_processed, EIT_HEADER *eithead);
STATUS ExtractEventHeader(UBYTE *section, USHORT *bits_processed, EVENT_HEADER *eventhead);

/* For DBM to extract Time & Date from TDT */
STATUS GetTimeDate(ULONG *tm_time, USHORT *date);
#ifdef TIME_DATE_FROM_TOT
/* For DBM to extract Time & Date from TOT */
STATUS GetTimeDatefromTOT(ULONG *tm_time, USHORT *date);
#endif
/* Functions used to create the partial PMT when recording */
XSTATUS CopyPmtToBuffer(XCONNECTION xconnection, UBYTE *p_buffer, USHORT max_buffer_size);
void CopyPmtDataBeforeDescriptors(UBYTE *p_buffer, UBYTE *section, USHORT *p_bytes_processed, USHORT *outer_loop_length);
void ExtractEsLoopHeader(UBYTE *p_buffer, ES_LOOP_HEADER *es_info_header, USHORT *p_bits_processed);
USHORT ExtractPmtSectionSize(UBYTE *p_section);
STATUS FindLangMatchToRecord(UBYTE *p_full_pmt, USHORT full_pmt_bits_processed, USHORT *desc_size_in_bytes, XDATA *p_fav_langs, BOOLEAN *found);
void UnlockPmtSection(DB_ACCESS_CONTROL *pmt_access_control);
STATUS LockPmtSection(XCONNECTION xconnection, UBYTE ** p_pmt, DB_ACCESS_CONTROL *p_pmt_access_control, USHORT service_id);
void CorrectNewSectionLength(UBYTE *section, USHORT new_total_length);
void CorrectEsLoopHeader(UBYTE *p_section, USHORT offset_to_loop, USHORT new_length);
USHORT ExtractRecordingPcrPid(UBYTE *p_section);

BOOLEAN ValidComponentInNewPmt( XCONNECTION xconn_value, USHORT service_id );

STATUS UnlockPlaybackEitPf( XCONNECTION xconnection );
STATUS LockPlaybackEitPf( XCONNECTION xconnection, UBYTE **section_data );

/* Functions used to read the partial PMT when playback */
STATUS ExtractPlaybackServiceId(USHORT * service_id, XCONNECTION xconnection);

/* utility functions */
STATUS ServiceRefToPseudoCh(SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table);
STATUS ExtractPFEventId(SERVICE_REF *service_ref, USHORT *event_id, XCONNECTION xconnection);

/* used in triggers to extract event information */
STATUS ExtractEventInfoFromTables (DVB_EVENT_REF *dvb_event_ref, XTRIGGER_INFO *xc_info, XCONNECTION xconnection);

/* used to find whether service reference is there in BAT or not */
STATUS ProcessValidServiceRef(UBYTE *section, SERVICE_REF *service_reference);

USHORT ExtractNetworkIdFromNitTable(void);

STATUS SdtServiceRefToPseudoCh(UBYTE *section, SERVICE_REF *service_ref, USHORT *ch_no);
STATUS SdtPseudoChToServiceRef(UBYTE *section, USHORT ch_no, SERVICE_REF *service);

STATUS ProcessServiceTitles(UBYTE *section, SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size, BOOLEAN title);

STATUS GetTsIdFromXconnection(XCONNECTION xconnection,ULONG *ts_id);
BOOLEAN CheckTSIDMismatch(XCONNECTION xconnection, SERVICE_REF*  service_ref);

#ifdef  PPV_MULTIOFFER_SUPPORT
STATUS MOOffer_GetNumberOfOffers( const DVB_EVENT_REF  *event_reference, USHORT  *num_of_offers );
STATUS MOOffer_GetOffers ( const DVB_EVENT_REF *event_reference, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list);
STATUS MOOffer_GetProgramOffersInPackage ( const USHORT offer_index, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list );
STATUS MOOffer_GetProgramOffers(USHORT page_size, USHORT page_num,  UBYTE genre, USHORT *num_offers_retrieved,PPV_MULTIOFFER_INFO *offer_info_list);
STATUS MOOffer_GetPackageOffers (const USHORT program_offer_id,USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list);
STATUS MOOffer_GetOffersByCAReferenceCode(UBYTE *ca_reference,  UBYTE ca_ref_length,
                     USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_MHC_SUPPORT
STATUS  ExtractPmtSectionData(
                                XCONNECTION xconnection,
                                UBYTE * section_buffer,
                                USHORT *section_length,
                                USHORT service_id);
#endif
STATUS GetBatVolumeAdjust(USHORT bouquet_id, const SERVICE_REF *service_reference, BYTE *volume_adjust);
#ifdef VOLUME_COMPENSATION_SDT
STATUS GetSDTVolumeAdjust(const SERVICE_REF *service_reference, BYTE *volume_adjust);
#endif

STATUS GetNextLinkageDeliveryDesc(DELIVERY_DESC *delivery, SERVICE_REF *service_ref);

USHORT GetRegionID(void);
/*To find the total number of LNB's present*/
extern STATUS GetNumOfValidLNBs(UBYTE *total_lnb_present);

/* Used to check if an alternate language is available for the set preferred language */
BOOLEAN isAlternateLanguageMatched(ULONG preflang, ULONG isolang);

STATUS DVBSI_GetServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info);
void StartSIMonitoringOnHomeTS(void);
void StopSIMonitoringOnHomeTS(void);
#ifdef EITSC_FLASH_STORAGE
ULONG GetPreferredStorageLanguage( void );
#endif

STATUS DVBSI_RegisterRegion(USHORT region);


STATUS FrameDiseqc10SwitchCmdDataByte( UBYTE *data_byte,
                                        ULONG polarisation,
                                        BOOLEAN activate_22khz,
                                        ULONG diseqc10_switch);
STATUS UpdateLNBAndDiseqcParamsInFDCAFromNewNIT(DELIVERY_DESC *delivery);
STATUS UpdateLNBAndDiseqcParamsInFDCAFromSSU(DELIVERY_DESC *delivery_desc);

#ifdef ENABLE_SATCR_SUPPORT
BOOLEAN IsSwitchModeSATCR(void);
STATUS RetrySATCRRequest(XCONNECTION xconn);
#endif /* #ifdef ENABLE_SATCR_SUPPORT */

#if defined (STORE_EITPF_DURING_RECORD) || defined (ENABLE_MEDIA_GATEWAY)
STATUS ActionNewEitPf( void* pld );
#endif
STATUS GetSDTRecordReplayAccessInfo(SERVICE_REF *service_ref, UBYTE *access_info);
STATUS GetSDTEpgInformation (SERVICE_REF *service_ref, EPG_INFO_FROM_SDT *epg_information);
STATUS GetAllTranspoders(USHORT network_id, UBYTE *num_of_transponder_ids, USHORT *transponder_ids);


/****************************************************************************
 *
 *  Function Name : ExtractNdsPrivateDataPid
 *
 ******************************************************************************/
/*!
 *  \brief                  To extract the user privated data PID from PMT
 *
 *  \param[]             none
 *  \return             STATUS
 *                      ERROR                    ACCESS TO PDT TYPE SUBTABLE VIA
 *                                  OpenTable () is restricted.
 *                      OK                       Successful, no errors
 *
 ******************************************************************************/
STATUS ExtractNdsPrivateDataPid(USHORT service_id,
                                USHORT *es_pid,
                                XCONNECTION xconnection,
                                AUX_PDT_PARSE_INFO *ParseInfo);


/****************************************************************************
 *
 *  Function Name : GetAuxillaryData
 *
 ******************************************************************************/
/*!
 *  \brief               To Get the auxillary data in the given buffer for the
                             component type passed as input parameter.
 *
 *  \param[]             AUX_DATA_COMP_TYPE Comp_Type
 *                       UBYTE *info_buffer
 *                       USHORT *info_buf_len,
 *                       XCONNECTION xconnection

 *  \return              STATUS
 *                       ERROR               Auxillary Private data retreieval failure
 *                       INVALID_PARAMETER
 *                       OK                  Successful, no errors
 *
 ******************************************************************************/
    STATUS GetAuxillaryData(AUX_DATA_COMP_TYPE Comp_Type,
                            UBYTE *info_buffer,
                            USHORT *info_buf_len,
                            XCONNECTION xconnection);


BOOLEAN IsSCTESubtitlesEnabled( void );
/*CQ01254096 : To determine if a network is home or 3rd party*/
BOOLEAN IsHomeNetwork(USHORT ts_network_id);

#ifdef CORE_ES_INFO_DBG
void Test_APIGetComponentEsInfo( void );    /* For test purpose only */
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
STATUS GetTableSize (TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* size, XCONNECTION xconn);
STATUS GetTableData (TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* length, UBYTE* data, XCONNECTION xconn);
#endif /*ENABLE_SECTION_FILTER_SUPPORT*/
/*******************************************************************************
 *
 *  Function Name : GetEsPidFromSectionData
 *  Description   : Extracts the ES PID for the given pmt section based on the stream type
 *
 *
 *  Parameters    : section - PMT table section
 *                : stream_type - Stream type.
 *  Changes       :
 *  Returns       : returns ES PID on success, oxffff otherwise.
 *
 ******************************************************************************/

STATUS GetEsPidFromSectionData(UBYTE *section, UBYTE stream_type, USHORT *es_pid, UBYTE *comp_tag);

#endif

