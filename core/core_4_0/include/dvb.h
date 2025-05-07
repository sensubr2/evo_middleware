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
*  Project Name     : API Phase One
*  Task/Module Name : SI Enquiry
*  File Name        : dvb.h
*  Author           : Ian Parsons
*  Originated       : 29 Feb 96
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.25  $$Author:   dharmendrap  $$Date:   Jun 29 2007 11:20:26  $
*
******************************************************************************/


#ifndef DVB_INCLUDED
#define DVB_INCLUDED


/* Some MPEG definitions */

/* Section definitions */
#define LEN_CRC            (4)
#define LEN_SEC_START      (3)
#define MAX_VERSION_NUMBER (32)
#define LEN_DVB_PREFIX     (1)


/* Parental rating definitions */
#define RATING_NONE         (0)

/* Country Code Groups */
#define ALL_COUNTRIES    (('9' * 65536) + ('0' * 256) + '2')

/* TS packet size */
#define TS_PACKET_SIZE  (188)

/* Valid codes for the Descriptors from EN 300 468 V1.3.1 (1998-02) sec 6.1 */
/*   and ISO/IEC 13818-1:DIS */
typedef enum DESCRIPTOR_TAGS
{
            /* ISO13818-1 defined */
            DT_RESERVED_0 = 0x00,
/*0x01*/    DT_RESERVED_1,
/*0x02*/    DT_VIDEO_STREAM,
/*0x03*/    DT_AUDIO_STREAM,
/*0x04*/    DT_HIERARCHY,
/*0x05*/    DT_REGISTRATION,
/*0x06*/    DT_DATA_STREAM_ALIGNMENT,
/*0x07*/    DT_TARGET_BACKGROUND_GRID,
/*0x08*/    DT_VIDEO_WINDOW,
/*0x09*/    DT_CA,
/*0x0a*/    DT_ISO_639_LANGUAGE,
/*0x0b*/    DT_SYSTEM_CLOCK,
/*0x0c*/    DT_MULTIPLEX_BUFFER_UTILIZATION,
/*0x0d*/    DT_COPYRIGHT,
/*0x0e*/    DT_MAXIMUM_BITRATE,
/*0x0f*/    DT_PRIVATE_DATA_INDICATOR,
            DT_CAROUSEL_IDENTIFIER = 0x13,
/*0x14*/    DT_ASSOCIATION_TAG,
/*0x26*/    DT_METADATA_TAG = 0x26,
            /* 0x10 - 0x3F ITU-T Rec H.222.0 ISO/IEC 13818-1 Reserved */
            /* DVB Defined */
/*0x40*/    DT_NETWORK_NAME = 0x40,
/*0x41*/    DT_SERVICE_LIST,
/*0x42*/    DT_STUFFING,
/*0x43*/    DT_SAT_DELIVERY_SYSTEM,
/*0x44*/    DT_CABLE_DELIVERY_SYSTEM,
/*0x45*/    DT_RESERVED_FOR_FUTURE1,
/*0x46*/    DT_RESERVED_FOR_FUTURE2,
/*0x47*/    DT_BOUQUET_NAME,
/*0x48*/    DT_SERVICE,
/*0x49*/    DT_COUNTRY_AVALABILITY,
/*0x4a*/    DT_LINKAGE,
/*0x4b*/    DT_NVOD_REF,
/*0x4c*/    DT_TIME_SHIFTED_SERVICE,
/*0x4d*/    DT_SHORT_EVENT,
/*0x4e*/    DT_EXTENDED_EVENT,
/*0x4f*/    DT_TIME_SHIFTED_EVENT,
/*0x50*/    DT_COMPONENT,
/*0x51*/    DT_MOSAIC,
/*0x52*/    DT_STREAM_IDENTIFIER,
/*0x53*/    DT_CA_IDENTIFIER,
/*0x54*/    DT_CONTENT,
/*0x55*/    DT_PARENTAL_RATING,
/*0x56*/    DT_TELETEXT,
/*0x57*/    DT_TELEPHONE,
/*0x58*/    DT_LOCAL_TIME_OFFSET,
/*0x59*/    DT_SUBTITLES,
/*0x5a*/    DT_TERRESTRIAL_DELIVERY_SYSTEM,
/*0x5b*/    DT_MULTILINGUAL_NETWORK_NAME,
/*0x5c*/    DT_MULTILINGUAL_BOUQUET_NAME,
/*0x5d*/    DT_MULTILINGUAL_SERVICE_NAME,
/*0x5e*/    DT_MULTILINGUAL_COMPONENT_NAME,
/*0x5f*/    DT_PRIVATE_DATA_SPECIFIER,
/*0x60*/    DT_SERVICE_MOVE,
/*0x61*/    DT_SHORT_SMOTHING_BUFFER,
/*0x62*/    DT_FREQUENCY_LIST,
/*0x63*/    DT_PARTIAL_TRANSPORT_STREAM,
/*0x64*/    DT_DATA_BROADCAST,
/*0x65*/    DT_CA_SYSTEM,
/*0x66*/    DT_DATA_BROADCAST_ID,

            /* RESERVED FOR FUTURE USE  0x67 to 0x7F */
/*0x67*/    DT_SC_SAT_DELIVERY_SYSTEM,                  /* defined hers for DVB_SC ease of use in core */
/*0x68*/    DT_SC_CABLE_DELIVERY_SYSTEM,                /* defined hers for DVB_SC ease of use in core */
/*0x69*/    DT_IP_STREAM,                               /* Defined to support IP Streaming */
/*0x6a*/    DT_AC3_DVB_AUDIO_STREAM = 0x6A,             /*DVB defined AC3 descriptor*/

#ifdef HBBTV_AIT_SUPPORT
/*0x6F*/    DT_APPLICATION_SIGNALLING = 0x6F,           /* AIT Application Signalling descriptor */
#endif /* HBBTV_AIT_SUPPORT */

/*0x7a*/    DT_AC3_PLUS_DVB_AUDIO_STREAM = 0x7A,        /*DVB defined AC3+ descriptor*/
            /* USER DEFINED  0x80 to 0xFE */
/*0x79*/    DT_AAC_DVB_AUDIO_STREAM = 0x79,             /*DVB defined AAC descriptor*/
/*0x7F*/    DT_EXTENSION_DESCRIPTOR = 0x7F,
/*0x81*/    DT_AC3_ATSC_AUDIO_STREAM = 0x81,            /*ATSC defined AC3 descriptor*/
/*0x83*/    DT_T2_TERRESTRIAL_DELIVERY_SYSTEM = 0x83, 		 /*Used for DVBT2 terrestrial delivery system 
															The value chosen as sum of (DT_EXTENSION_DESCRIPTOR + DT_T2_DELIVERY_EXTENDED_TAG)*/
/*0x85*/    DT_SCTV_MOSAIC_IDENTIFIER = 0x85,           /*Used for SCTV Sumavision Mosaic protocal*/   															
/*0x86*/    DT_CLOSED_CAPTION = 0x86,                   /* Closed Caption Service Descriptor*/
/*0x8a*/    DT_CUE_IDENTIFIER = 0x8A,                   /* SCTE CUE Identifier Descriptor (NDS Dynamic) */
/*0x90*/    DT_SCN_CHANNEL_NUMBER_DESCRIPTOR = 0x90,    /*Pseudo Channel Number Descriptor in SDT (DOXTV_OCN) */

/*0x94*/    DT_IRDETO_SERIAL_LINK_DESCRIPTOR = 0x94,    /*Serial Link descriptor which contains the episode no */

/*0xB0*/    DT_IP_ABR_DELIVERY_SYSTEM = 0xB0,          /*Used for ABR Live streaming*/
/*0xB1*/    DT_IP_NTW_TS_STREAMING = 0xB1,             /*Used for streaming Transport stream over Network*/
/*0xB1*/    DT_PRIVATE_SUB_BOUQUET_LIST= 0xB1,                 /*Used for Sub Bouquet List in Sky*/

/*0xB2*/    DT_IP_NTW_NON_TS_STREAMING = 0xB2,         /*Used for streaming NON Transport stream over Network*/
/*0xB2*/    DT_PRIVATE_SERVICE_DESCRIPTOR= 0xB2,                 /*Used for Genre in Sky*/

/*0xB3*/    DT_IP_NTW_UDP_PLAYBACK = 0xB3,             /*Used for IP UDP VOD playback */
/*0xB5*/    DT_SKY_BASIC_EVENT_DESCRIPTOR= 0xB5,	/* for getting basic event info for SKEVT-B schedlue for BDL */
/*0xce*/    DT_CRID_IDENTIFIER = 0xCE,
/*0xe0*/    DT_EVENT_REPEAT = 0xE0,
/*0xe9*/    DT_IP_DELIVERY_SYSTEM = 0XE9,                   /* Added for Get IP-Zapper project. */
/*0xee*/    DT_BDL_DESCRIPTOR = 0xEE,                       /* BDL Descriptor coming in EIT */
/*0xf2*/    DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM = 0xF2,     /*Added for CJH : (CQ771834)*/
/*0xfa*/    DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM = 0xFA,   /*Added for ISDBT */
/*0xfb*/    DT_DATA_SIGNATURE_DESC = 0xFB,                  /* NIT BAT signature descriptor*/
/*0xff*/    DT_FORBIDDEN = 0xFF
}DESCRIPTOR_TAGS;

/* user defined descriptors defined outside DESCRIPTOR_TAGS
 * to allow multiple definitions with the same value
 */

/* Extended Descriptor tag values from en_300468v011101p */
typedef enum extended_descriptor_tags
{
    DT_IMAGE_ICON_EXTENDED_TAG = 0x00,
    DT_CPMC_DELIVERY_EXTENDED_TAG = 0x01,
    DT_CP_EXTENDED_TAG = 0x02,
    DT_CP_IDENTIFIER_EXTENDED_TAG = 0x03,
    DT_T2_DELIVERY_EXTENDED_TAG = 0x04,
    DT_SUBTITLE_TTML_EXT = 0x20
}EXTENDED_DESCRIPTOR_TAGS;

/* Delivery tag format */
typedef enum delivery_tag_format
{
    DELIVERY_TAG_INVALID_FORMAT = 0x00,
    DELIVERY_TAG_API_FORMAT = 0x01,
    DELIVERY_TAG_CORE_FORMAT = 0x02
}DELIVERY_TAG_FORMAT;


#ifdef PROJECT_LOGICAL_CHANNEL_NUMBER
#define DT_LOGICAL_CHANNEL             PROJECT_LOGICAL_CHANNEL_NUMBER
#else
#define DT_LOGICAL_CHANNEL             (0xE2)
#endif

#define DT_DMV_SAT_DELIVERY_SYSTEM     (0xE3)
#define DT_DMV_S2_SAT_DELIVERY_SYSTEM  (0xED)
#define DT_SERVICE_ORDER_LIST          (0xE4)
#define    DT_CA_PRIVATE               (0xE5)
#define DT_LOGO_INSERTION              (0xFC)

#define DT_ANALOGUE_CABLE_DELIVERY_SYSTEM   (0xE6)
#define DT_PRIVATE_CABLE_DELIVERY_SYSTEM    (0xE7)
#define DT_PRIVATE_TRIGGER                  (0xE8)

#define DT_PRIVATE_IP_DELIVERY_SYSTEM       (0xEC) /* Currently used only for Astro IPMDU project */

#define NDS_SERVER_NAME_DESCRIPTOR      (0xc4)
#define NDS_CA_DOCSIS_GROUP_DESCRIPTOR  (0xc5)
#define NDS_SI_DOCSIS_GROUP_DESCRIPTOR  (0xc6)
#define NDS_CA_DSG_GROUP_DESCRIPTOR     (0xc8)
#define NDS_CA_DAVIC_GROUP_DESCRIPTOR   (0xc9)
#define NDS_SI_DSG_GROUP_DESCRIPTOR     (0xca)
#define NDS_SI_DAVIC_GROUP_DESCRIPTOR   (0xcb)

/* ULive01505101 - Supporting IP multicast software download through OCT */
#define NDS_IP_SW_DWNLD_GRP_DESC        (0xEA)

#ifndef DT_SDT_VOLUME_ADJUST
#define DT_SDT_VOLUME_ADJUST (0x83)
#endif

/* Field in Frequency List Descriptor */
typedef enum
{
    CODING_TYPE_UNKNWON = 0,
    CODING_TYPE_SATELLITE,
    CODING_TYPE_CABLE,
    CODING_TYPE_TERRESTRIAL
}DVB_DELIVERY_CODING_TYPE;

/* Stream definitions */
#define MPEG_1_VIDEO        0x01
#define MPEG_2_VIDEO        0x02
#define MPEG_1_AUDIO        0x03
#define MPEG_2_AUDIO        0x04
#define PRIVATE_SECTIONS    0x05
#define STREAM_PRIVATE_DATA 0x06
#define MPEG_4_PART2_VIDEO  0x10
#define MPEG_4_VIDEO        0x1B
#define HEVC_VIDEO          0x24 /* Need to check stream type */

#define MPEG_4_AUDIO        0x1C
#define MPEG_4_AAC_AUDIO    0x11
#define MPEG_2_AAC_AUDIO    0x0F

#define STREAM_SCTE_SUB     0x82

#define STREAM_SPLICE_INFO  (0x86)

/* The below two Stream types are specific to SCTE standard
 * This will not come in Es loop. This Stream types can be found in CUE Descriptors*/
#define CUE_STREAM_TYPE_SPLICE (0x00)
#define CUE_STREAM_TYPE_RULES (0x80)

#define SAD_SUB_STREAM_TYPE     (0xFF) /* This is a dummy define which core uses */


#define BDL_STREAM_PRIVATE_DATA (0x90)

/* Component type of Component Descriptor */

#define HE_AAC_AUDIO_SINGLE_MONO		0x01
#define HE_AAC_AUDIO_STEREO			    0x03
#define HE_AAC_AUDIO_SURROUND			0x05
#define HE_AAC_VISUAL_IMPAIRED			0x40
#define HE_AAC_HARD_OF_HEARING			0x41
#define HE_AAC_MIXED_SUPPLEMENTARY		0x42

#define HE_AAC_V2_STEREO			    0x43
#define HE_AAC_V2_VISUAL_IMPAIRED		0x44
#define HE_AAC_V2_HARD_OF_HEARING		0x45
#define HE_AAC_V2_MIXED_SUPPLEMENTARY	0x46




/* Only DSMCC_sections with table_id 0x3B and 0x3C shall
be contained within Transport Stream packets of
stream_type 0x0B. see ISO/IEC 13818 Part 6 */

#define DSMCC_DATA          0x0B

/*
 * Added to support the Motorola HITS streams used in Passage testing.
 */
#define DIGICIPHER_II_VIDEO 0x80

/* Proprietary defined stream types */
#define SYNC_DATA_422       0xF0
#define ASYNC_DATA_232      0xF1

/* ATSC AC3 stream desc */
#define STREAM_ATSC_AC3     0x81

/* ATSC AC3+ stream desc */
#define STREAM_ATSC_AC3_PLUS 0x87

/* Linkage Related Defintions */
/* Linkage Type Coding */
/* 0x00 Reseved for future use */
#define LT_INFORMATION_SERVICE           (0x01)
#define LT_EPG_SERVICE                   (0x02)
#define LT_CA_REPLACEMENT_SERVICE        (0x03)
#define LT_TS_FOR_COMPLETE_NIT_BAT_SI    (0x04)
#define LT_SERVICE_REPLACEMENT_SERVICE   (0x05)
#define LT_DATA_BROADCAST_SERVICE        (0x06)
/* 0x07 & 0x08 are reserved for future use */
#define LT_SYSTEM_SOFTWARE_UPDATE        (0x09)
/* 0x0A to 0x7F Reseved for future use */
/* 0x80 to 0xFE User Defined */
/* 0xFF Reseved for future use */
/* This linkage type is used to get the Vod barker Ts id
   from the Linkage Descriptor*/
#ifndef LT_VOD_BARKER
#define LT_VOD_BARKER         (0xA2)
#endif

#define SSU_BAT_ID      (0xFF00)

#define LT_LINKAGE_TYPE_91    (0x91)
#define LT_LINKAGE_TYPE_92    (0x92)

/* Mosaic Related definitions */

/* Coding of cell_linkage_info */
/* 0x00 Undefined */
#define CLI_UNDEFINED           (0x00)
#define CLI_BOUQUET_RELATED     (0x01)
#define CLI_SERVICE_RELATED     (0x02)
#define CLI_MOSAIC_RELATED      (0x03)
#define CLI_EVENT_RELATED       (0x04)
/* 0x05 to 0xFF Reseved for future use */



/* Coding of logical_cell_presentation_info */
/* 0x00 Undefined */
#define LCPI_VIDEO              (0x01)
#define LCPI_STILL_PICTURE      (0x02)
#define LCPI_GRAPHICS_TEXT      (0x03)
/* 0x04 to 0x07 Reseved for future use */


/* Coding of Text Characters */

#define HIGHEST_DVB_PREFIX      (0x1F)

/* Descriptors defined in private data areas */
#define PRIV_TAG_SI_EVENT_ID    (0xD0)
#define PRIV_TAG_RELATIVE_TIME  (0xD1)


/* Private descriptor to support BAT volume control */
#define DT_PRIVATE_VOLUME_ADJUST (0x83)

/* Private Data Specifier for the NDS Private Data Specifier Descriptor*/
#ifndef NDS_PRIVATE_DATA_SPECIFIER
#define NDS_PRIVATE_DATA_SPECIFIER  (0x00006001)
#endif

/* As specified by Sony */
#define DT_PASSAGE_AUX_PAT_TAG 0xA3

/* EPG Information descriptor */
#define DT_EPG_INFORMATION    (0xCC)

/* Content Identifier Descriptor*/
#define DT_CONTENT_IDENTIFIER (0xF1)

/*
For NewCo current requirement ,it has been agreed that a new descriptor tag can be 
allocated to this extended descriptor(instead of overloading the existing one,0xCC).
The new tag value is 0xF6.A new descriptor name has also been allocated - 
EPG_SERVICE_INFORMATION_DESCRIPTOR.
Therefore descriptor becomes as follows (retaining basic structure previously defined).

epg_service_information_descriptor(){
     descriptor_tag     8       	Uimsbf
     descriptor_length  8       	Uimsbf
     for (i=0;i<n;i++) {
          epg_info_bits     8   	Bslbf
     }
}

epg_info_bits(){
     push_service       1   	bslbf
     allow_surfing      1   	bslbf
     allow_searchscan   1   	bslbf
     allow_listing      1   	bslbf
     num_genres         4   	uimsbf
     for (i=0;i<n;i++) {
          service_genre	    8   	uimsbf
          reserved          4   	uimsbf
          genre_order       12  	uimsbf
     } 
     for (i=0;i<n;i++) { 
          spare_epg_info_bits   8   bslbf
     }     
}
*/
#define DT_EPG_SERVICE_INFORMATION_DESCRIPTOR    (0xF6)


/*XTV record replay access descriptor*/
#define DT_XTV_RECORD_REPLAY    (0xCF)

/* Modulation system */
#define DVB_SYSTEM_DVB_S     (0)
#define DVB_SYSTEM_DVB_S2    (1)

/* Roll Off Factor for DVB-S2 */
#define DVB_ROLL_OFF_0_35    (0)
#define DVB_ROLL_OFF_0_25    (1)
#define DVB_ROLL_OFF_0_20    (2)
#define DVB_ROLL_OFF_AUTO    (3)

/* To add support for DVB-S2 as per ET300486v1.7.1.
** The modulation field which 5 bit value is divided in to
**    2 bits -Roll Off factor in case of DVB-S2 otherwise '0'.
**    1 bit  -Modulation system, 0-DVB-S and 1-DVB-S2.
**    2 bits -Modulation type, 00-Auto, 01-QPSK, 10-8PSK, 11-16QAM.
**
** thus to access this values from modulation we have following macros.
*/
#define GET_MODULATION_TYPE(mod)    (mod & 0x03)
#define GET_MODULATION_SYSTEM(mod)  ((mod >> 2) & 0x01)
#define GET_ROLL_OFF_FACTOR(mod)    ((mod >> 3) & 0x03)

#define NDS_DATA_BROADCASTER_ID        (0x010B)

/* broadcaster id setion type 0x0 is reserved */
#define DATA_BROADCASTER_ID_SECTION_TYPE_CNP      (0x01)
#define DATA_BROADCASTER_ID_SECTION_TYPE_MHC      (0x02)

/*DVB and Teletext subtitle types. Refer DVB doc: ETSI EN 300 468, page 34*/
#define TTXT_SUBTITLE_TYPE_NOR      (0x02) /*Normal Teletext Subtitles*/
#define TTXT_SUBTITLE_TYPE_HOH      (0x05) /*Teletext Subtitles for the Hard of Hearing*/

#define DVB_SUBTITLE_TYPE_NOR           (0x10) /*Normal DVB Subtitles with no monitor aspect ratio criticality*/
#define DVB_SUBTITLE_TYPE_NOR_4_3       (0x11) /*Normal DVB Subtitles for display on 4:3 aspect ratio monitor*/
#define DVB_SUBTITLE_TYPE_NOR_16_9      (0x12) /*Normal DVB Subtitles for display on 16:9 aspect ratio monitor*/
#define DVB_SUBTITLE_TYPE_NOR_2_21_1    (0x13) /*Normal DVB Subtitles for display on 2.21:1 aspect ratio monitor*/
#define DVB_SUBTITLE_TYPE_NOR_HD        (0x14) /*Normal DVB Subtitles for display with high defination*/
#define DVB_SUBTITLE_TYPE_HOH           (0x20) /*Hard of Hearing DVB Subtitles with no monitor aspect ratio criticality*/
#define DVB_SUBTITLE_TYPE_HOH_4_3       (0x21) /*Hard of Hearing DVB Subtitles for display on 4:3 aspect ratio monitor */
#define DVB_SUBTITLE_TYPE_HOH_16_9      (0x22) /*Hard of Hearing DVB Subtitles for display on 16:9 aspect ratio monitor */
#define DVB_SUBTITLE_TYPE_HOH_2_21_1    (0x23) /*Hard of Hearing DVB Subtitles for display on 2.21:1 aspect ratio monitor*/
#define DVB_SUBTITLE_TYPE_HOH_HD        (0x24) /*Hard of Hearing DVB Subtitles for display with high defination*/

#define SCTE_SUBTITLE_NORMAL            ( 0x01 )

/* As per document DVB TTML Subtitling systems A174 July 2017 */
#define TTML_SUBTITLE_NORMAL_1            ( 0x00 )  
#define TTML_SUBTITLE_NORMAL_2           ( 0x01 )
#define TTML_SUBTITLE_NORMAL_3            ( 0x0A )
#define TTML_SUBTITLE_HOH_1           ( 0x40 )
#define TTML_SUBTITLE_HOH_2           ( 0x41 )
#define TTML_SUBTITLE_HOH_3           ( 0x4A )

#endif

