/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    API Phase 2.5
*  Task/Module Name    :    API
*  File Name           :    apitype.h
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.15  $$Author:   prathimak  $$Date:   Jul 31 2007 15:22:30  $
*
******************************************************************************/
/* Phase 4.0 - Merged on top of 1.8.1.0 */

#ifndef APITYPE_H
#define APITYPE_H

/* ----------- The following used to be in TYPE.H in the CORE project but are not in TYPE.H in CORE1 project */

/*! \file apitype.h
 *
 * \brief API for Generic Type Definition Module.s
 */

/**************
 *  Defines         *
 **************/

/*! \ingroup apireturn_types
 * \brief   general event handler return codes
 * @{
 */
#define ERROR                   0xFFFF
                         /*!< Error during processing */
#define STATUS_DEFER_DEFAULT    0xFFFE
                         /*!< Default case */
#define STATUS_CONTINUE         0xFFFD
                      /*!< continue with the processing */
#define STATUS_NOT_HANDLED      0xFFFC
                            /*!< status is not handled */
#define ILLEGAL_FEATURE         0xFFFB
                            /*!< Feature not allowed */
#define ILLEGAL_PARAMETER       0xFFFA
                         /*!< Parameter not allowed */
#define PROTOCOL_NOT_SUPPORTED  0xFFF8
                         /*!< Protocol not supported */
#define INVALID_TAG             0xFFF9
                                 /*!< Tag is invalid */
/* Values 0xFFF8 and 0xFFF7 are used in Core3.1,
   For compatability with Core3.1 and Core4.0, NVM_TABLE_NOT_FOUND is set to 0xFFF6  */
#define NVM_TABLE_NOT_FOUND     0xFFF6
                        /*!< NVRAM table is not found */

#define NO_DELIVERY_DESC_FOR_REGION  0xFFF5
           /*!< Region does not have delivery description */
/*invalid values for series id and ucrid*/
#define INVALID_SERIES_ID           (0x0)
                          /*!< Series ID is not valid */
#define INVALID_UPID                (0x0)
         /*!< Unique Program identifier(PID) is not valid */
#define INVALID_PUSH_ID             (0x0)
                        /*!< Push identifier is not valid*/
#define INVALID_CRID                (0x0)
                                /*!< Crid is not valid*/
typedef USHORT STATUS;

#define STATUS_OOB_SERVER_NOT_AVAILABLE     (0xFFF1)
      /*!< OIG server not available,hence grid window query to be made with GRID_FLAG_IN_BAND*/

/* Service Group Discovery */
#define STATUS_ASYNCHRONOUS                 (0xFFF0)
                            /*!< asynchronous service group*/
#define STATUS_NETWORK_CONNECTIVITY_LOST    (0xFFEF)
/*!< Network connectivity not present */
#define STATUS_GROUP_ID_NOT_ACQUIRED    (0xFFEE)
/*!< Group IDentifier is not acquired */
#define STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS (0xFFED)
/*!< Group IDentifier acquisition is in progress*/

/*! \brief   Default Event Reference for VOD streams (SPTS) */
#define IP_VOD_DEFAULT_SERVICE_ID          (0xFFFF)
            /*!<Default sevice identifier for Internet protocol(IP) Voice on demand(VOD)*/
#define IP_VOD_DEFAULT_TRANSPORT_STREAM_ID (0xFFFF)
    /*!< Default transport stream Identifier forInternet protocol(IP) Voice on demand(VOD)*/
#define IP_VOD_DEFAULT_NETWORK_ID          (0xFFFF)
           /*!< Default network identifier for Internet protocol(IP) Voice on demand(VOD)*/

/*! \brief   Types of IP Address */
#define IPV4_ADDRESS_TYPE   (0) /*!< It is an IPv4 address type */
#define IPV6_ADDRESS_TYPE   (1) /*!< It is an IPv6 address type */

/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief  Payload for Video ondemand(VOD) group identifier acquisition */
typedef struct pl_vod_group_id_acq_status
{
    STATUS acq_status;
    ULONG group_id;
}PL_VOD_GROUP_ID_ACQ_STATUS;

/*! \brief  Area of On screen Display(OSD)  */
typedef struct
{
    USHORT x_start, y_start;
    USHORT width, height;
    const OSDYUVCOLOUR *palette;
    COLOUR_DEPTH c4_16;
} OSDAREA;

/*! \brief  On screen Display(OSD) colours in Red,blue,green   */
typedef struct
{
    UBYTE r;
    UBYTE g;
    UBYTE b;
  UBYTE transp;
} OSDRGBCOLOUR;

/*! \brief  is used to represent 64 bit unsigned data */
typedef struct tagmw_ulong64
{
    ULONG data[2];          /* [0]-> low (unsigned), [1]-> high (unsigned)*/
}MW_ULONG64;

/*! \brief  is used to represent 64 bit signed data */
typedef struct tagmw_long64
{
    LONG data[2];           /* [0]-> low (signed), [1]-> high (signed) */
}MW_LONG64;

/*! @} */

/*
** _SIZE_T_DEFINED  = 68K
** _SIZE_T_DEF      = MIPS
** __size_t         = ST20
** _SIZE_T          = EMMA2 Green Hills
*/

/*! \ingroup apitype_defines
 * @{
 */

/* *****************************************************************************************/
/* HDTV EVENTS ARE DEFINED IN THE FILE APIHDTV.H - THE NUMBERS 10500 TO 10599 ARE RESERVED */
#define HDTV_EVENT_START            0x00010500UL  /*!< Start of High Definition Television(HDTV) event */
/* ----------------------- HDTV EVENTS USE THESE NUMBERS --------------------------------- */
#define HDTV_EVENT_END              0x00010599UL /*!< End of High Definition Television(HDTV) event */
#define EV_HDMI_MSK                0xFFFFFF00UL /*!< EV_HMDI_MASK */
/* *****************************************************************************************/
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief   typedefs for Size variables.  */
#if !defined _SIZE_T_DEFINED && !defined _SIZE_T_DEF && !defined __size_t && !defined _SIZE_T
#if defined(BCM7454) || defined(BCM7324) || defined(BCM7400S_LE)
typedef __typeof(sizeof(int)) size_t;
#else
typedef unsigned int size_t;
#endif
#define _SIZE_T_DEFINED /*!< Define size */
#define _SIZE_T_DEF /*!< Size define */
#define __size_t
#define _SIZE_T
#endif
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief   Application PCR */
typedef struct app_pcr
{
    UBYTE value[5];
} APP_PCR;

/*! \brief    Application PTS  */
typedef struct app_pts
{
    UBYTE value[5];
} APP_PTS;

/*! \brief   Language reference : ISO 639 standard */
typedef struct
{
    UBYTE lang[3];
} ISO639;

/*! \brief   Country Code Structure */ /* moved from apisienq.h */
typedef struct
{
    UBYTE country[3];
} COUNTRY_CODE;

/*! \brief   Parameters for Event handler */
typedef struct
{
    ULONG event;
    ULONG event_mask;
      STATUS (*Handler) (ULONG event, void *payload);
} EVENTHDL;

/*! \brief    psi/si table types */
typedef enum
{
    PMT,
    PAT,
    CAT,
    NIT,
    SDT,
    BAT,
    EIT_SCHED,
    EIT_PF,
    TDT,
    CDT,
    PDT,
    TOT,
    EIT_REF,
    DSMCC,
    SDTA,
    DEA,
    LMT,
    SMT,
    EMT,
    OCT,
    MOE, /* Multi Offer event Table */
    MOO, /* Multi Offer offer Table */
    MOX, /* Multi Offer extended Info Table */
    MOC, /* Multi Offer Control Table */
    EIT_PFO,
    MHC,	/* MHCarousel */
    TOTAL_NUMBER_OF_TABLE_TYPES /* Add new table type before TOTAL_NUMBER_OF_PIDS, also change special_pids array in table.c */
} TABLE_TYPE;

/*! \brief   Information about types of audio components  */
typedef enum
{
    NO_AUDIO,
    MPEG_ONE_AUDIO,
    MPEG_TWO_AUDIO,
    MPEG_FOUR_AUDIO,
    AC3_AUDIO,
    AC3_PLUS_AUDIO,
    MPEG_TWO_AAC_AUDIO,
    MPEG_FOUR_AAC_AUDIO
} AUDIO_COMPONENT_TYPE;

/*! \brief subtitle type selection parameters */
typedef enum {
    SUB_TYPE_NONE = 0x00,
    SUB_TYPE_NORMAL_PREFERRED,
    SUB_TYPE_HARD_OF_HEARING_PREFERRED,
    SUB_TYPE_NORMAL_ONLY,
    SUB_TYPE_HARD_OF_HEARING_ONLY,
    SUB_TYPE_PREF_NOT_SET = 0xFF
} SUBTITLE_TYPE_PREF;

/*! \brief   table_id extensions  */
typedef struct tid_extensions
{
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
    TABLE_ID_COMBINATIONS sub_table_id_mask;
} TID_EXTENSIONS;

/*! \brief   References for service */
typedef struct
{
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} SERVICE_REF;

/*! \brief   Structure giving details about Digital video Broadcating(DVB) events */
typedef struct
{
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} DVB_EVENT_REF;

/*! \brief  Union giving network identifier, bouquet id and event reference  */
typedef union table_params_
{
    DVB_EVENT_REF *event_ref;
    USHORT network_id;
    USHORT bouquet_id;
} TABLE_PARAMS;

/*! \brief   If we are using the generic CA, don't redefine this type! */
#define GCA_DVB_EVENT_REF_DEFINED
            /*!< DVB event refernce is defined */
/*! \brief  Delivery descriptors for delivery through satellite  */
typedef struct satellite_delivery
{
    ULONG frequency;
    ULONG symbol_rate;
    USHORT orbital_position;
    UBYTE modulation;
    UBYTE FEC_inner;
    UBYTE west_east_flag;
    UBYTE polarisation;
} SATELLITE_DELIVERY;

/*! \brief  Delivery descriptors for deliverythrough cable  */
typedef struct cable_delivery
{
    ULONG frequency;
    ULONG symbol_rate;
    UBYTE modulation;
    UBYTE FEC_inner;
    UBYTE FEC_outer;
} CABLE_DELIVERY;

/*! \brief  delivery descriptors for delivery through terrestrial means  */
typedef struct terrestrial_delivery
{
    ULONG frequency;
    UBYTE bandwidth;
    UBYTE hierarchy_info;
    UBYTE code_rate_lo;
    UBYTE code_rate_hi;
    UBYTE constellation;
    UBYTE guard_interval;
    UBYTE transmission_mode;
    UBYTE other_frequency_flag;
} TERRESTRIAL_DELIVERY;

/*! \brief  Delivery descriptors for delivery through analog cable  */
typedef struct analogue_cable_delivery
{
    USHORT channel_number;
    USHORT service_id;
} ANALOGUE_CABLE_DELIVERY;

/*! \brief   alternate language code Structure */
typedef struct tag_alternate_language_codes
{
    ISO639 *actual_lang_code;    /*!< pointer to an array of structures containing actual language codes */
    ISO639 *alter_lang_code;     /*!< pointer to an array of structures containing alternate language codes */
    UBYTE no_of_lang_codes;      /*!< count of number of language codes */
    ULONG component_mask;        /*!< component code, currently this is not being used, a value 0 is passed */
}ALTERNATE_LANG_CODES;

/******************************************************************************
    The IP-Related changes required for IP-Tunning.
******************************************************************************/
#define IPV6_ADDRESS_LENGTH (16)   /*!< IP address length in case of  IPV6 */

#define MAX_IP_DELIVERY_NAME_LENGTH (48)

#define ADDRESS_TYPE_IP_ADDRESS (0)
#define ADDRESS_TYPE_DOMAIN_NAME (1)

#define IP_STREAM_TYPE_INVALID (0)
#define IP_STREAM_TYPE_AV (1)
#define IP_STREAM_TYPE_OCT_DATA (2)
#define IP_STREAM_TYPE_SI_DATA (3)
#define IP_STREAM_TYPE_CA_DATA (4)
#define IP_STREAM_TYPE_OIG_DATA (5)
#define IP_STREAM_TYPE_ECM (6)
#define IP_STREAM_TYPE_RESERVED (0xFE) /* stream type not used currently */
#define IP_STREAM_TYPE_ALL (0xFF)


/*! \brief IP(Internet Protocol) address for IPV4 and IPV6 */
typedef struct cIpAddress
{
    UBYTE   type;
    union
    {
        ULONG   IPv4_Address;
        UBYTE   IPv6_Address [IPV6_ADDRESS_LENGTH];
    }address;

}IPADDRESS;

typedef struct ip_address_and_port
{
    IPADDRESS ipaddr;
    USHORT port;
}IPADDRESS_AND_PORT;

/*! \brief  Delivery descriptor for delivery through IP  */
typedef struct ip_delivery
{
    USHORT port; /* Use 0 as the port, if not known */
    UBYTE stream_type; /* to identify is it AV stream or SI or OCT. */
    UBYTE address_type; /* 1 - Name; 0 - IP Address */

    union
    {
        UBYTE host_name[MAX_IP_DELIVERY_NAME_LENGTH];
        IPADDRESS ip_address;
    }address;
}IP_DELIVERY;

/*! \brief  Structure giving details about delivery descriptor */
typedef struct
{
    UBYTE tag;
    union
    {
        SATELLITE_DELIVERY satellite;
        CABLE_DELIVERY cable;
        TERRESTRIAL_DELIVERY terrestrial;
        ANALOGUE_CABLE_DELIVERY analogue_cable;
        IP_DELIVERY      ip;            /*IP Delivery decriptor*/
    } network;
} DELIVERY_DESC;

/*! \brief   LNB Config - originally defined in apisvm.h  */
typedef struct
{
    USHORT lo1;                 /* in MHz */
    USHORT lo2;                 /* higher frequency when tone enabled */
    USHORT sw_point;            /* frequency to enable tone switching */
    BOOLEAN invert;
    POLARISATION_MODES polarisation_mode;       /* changed name from pol_mode - struct defined in type.h */
} LNB_CONFIG;

/*! \brief    Extended LNB Config - originally defined in apisvm.h */
typedef struct
{
    USHORT lo1;                 /*!<  local oscillator freq1 in MHz */
    USHORT lo2;                 /*!< higher frequency when tone enabled */
    USHORT sw_point;            /*!< frequency to enable tone switching */
    BOOLEAN invert;
    POLARISATION_MODES polarisation_mode;       /* changed name from pol_mode - struct defined in type.h */
    USHORT orbital_position;    /*!< if orbital position is 28.0 then give the value as 0x0280 */
    UBYTE west_east_flag;       /*!< 0 - west 1 - East */
    UBYTE diseqc_port_mapped;
} LNB_CONFIG_EX;

/*! \brief   transport stream reference   */
typedef struct transport_ref
{
    USHORT transport_stream_id;
    USHORT original_network_id;
    BOOLEAN valid;
} TRANSPORT_REF;

/*! \brief   Parameters of CRID */
typedef struct _CRID_INFO
{
    USHORT series_id;
    USHORT series_exp_date;
    ULONG upid;
    USHORT upid_exp_date;
}CRID_INFO;

/*! \brief  Extended information on data  */
typedef struct DATA_IN_EX_INFO
{
    UBYTE *data;
    USHORT length;
}DATA_IN_EX_INFO;

/*! \brief  Content identifiers,specific type */
typedef enum
{
    OPPV_CONTENT_IDENTIFIER=0x00
/*on including more identifiers in Content identifier descriptor..it should be added here*/
}CONTENT_IDENTIFIER_TYPE;

/*! \brief  Identifier for cthe content */
typedef union
{
    UBYTE oppv_content_identifier[5];
 /*other identifiers needs to be added when other identifiers come Content identifier descriptor*/
}CONTENT_IDENTIFIER;

/*! @} */

/*! \ingroup apitype_defines
 * @{
 */
/*! \brief    PPV_MULTIOFFER_SUPPORT */
#define MAX_OFFER_NAME_LENGTH      (63)
                              /*!< Maximum length of offer name */
#define MAX_OFFER_REF_LENGTH       (22)
                           /*!< Maximum length of offer refernce  */
#define MAX_CA_OFFER_REF_LENGTH    (22)
      /*!< Maximum length of Conditional Access(CA) offer reference  */
#define MAX_OFFER_FECM_LENGTH      (61)
   /*!< Maximum length of FECM (Future Entitlement control Message) */
#define MAX_OFFER_PRICE_LENGTH     (48)
                            /*!< Maximum length of offer price */

#define PACKAGE_OFFER           0
                                       /*!< Package offer */
#define PROGRAM_OFFER           1
                                       /*!< Program offer */
#define PPV_ALL_GENRE           (0xFF)
                                 /*!< Pay per view all genre */
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief  Structure giving information on Pay per view(PPV) multioffer
                PPV_MULTIOFFER_SUPPORT*/
typedef struct PPV_Multioffer_Info
{
   USHORT  offer_id;
   USHORT  NumOfItemsInThisOffer; /*!< Total Number of event or offer id stored under this offer */

   USHORT  first_broadcast_day;
   USHORT  last_broadcast_day;

   ULONG   first_broadcast_time;
   ULONG   last_broadcast_time;

   UBYTE   program_package_flag;  /*!< 1 - Program Offer, 0-Package offer */
   UBYTE   copy_protection_flag;  /*!< 1 - Copy Protected, 0 - Not protected */
   UBYTE   genre_code;
   UBYTE   morality_code;

   USHORT  offer_price_length;
   USHORT  reserved;             /*!< Future use */

   UBYTE   offer_price[ MAX_OFFER_PRICE_LENGTH ];
   UBYTE   offer_name[ MAX_OFFER_NAME_LENGTH ];      /*!< length + data ( Max 61 character + Null terminator ) */
   UBYTE   offer_reference [MAX_OFFER_REF_LENGTH]; /*!< length + data (Max 20 character + Null terminator) */
   UBYTE   purchase_bundle[MAX_OFFER_FECM_LENGTH];  /*!< payload length + payload bytes */
   UBYTE   ca_offer_reference [MAX_CA_OFFER_REF_LENGTH]; /*!< length + data (Max 20 character + Null terminator) */
} PPV_MULTIOFFER_INFO;
/*! @} */

/*! \ingroup apitype_defines
 * @{
 */
/* Signed NIT support */
#define MAX_NUM_NIT_PASSPHRASES     2
                /*!< Maximum number of network Identification table(NIT) passphrases */
#define MAX_NIT_PASSPHRASE_LENGTH   255
                 /*!< Maximum length of network Identification table(NIT) passphrase */
#define INVALID_PASSPHRASE_LENGTH   (0xFFFF)
                /*!< Length of passphrase is not valid */
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief  Parameters of network Identification table passphrase */
typedef struct signed_nit_passphrase
{
   USHORT passphrase_length;
   UBYTE  reserved;
   UBYTE  passphrase[MAX_NIT_PASSPHRASE_LENGTH];
}NIT_PASSPHRASE;
/*! @} */

/*! \ingroup apitype_defines
 * @{
 */
#define OOB_SI_GLOBAL_REGION_ID    (0)
                    /*!< OOB global region ID */
/*! \brief  DVB prefix and special character codes */
#define DVB_CYRILLIC_PRE    0x01
                    /*!< Digital Video Broadcasting(DVB) cyrillic prefix*/
#define DVB_ARABIC_PRE      0x02
                    /*!<  Digital Video Broadcasting(DVB) arabic prefix */
#define DVB_GREEK_PRE       0x03
                    /*!<  Digital Video Broadcasting(DVB) greek prefix */
#define DVB_HEBREW_PRE      0x04
                    /*!<  Digital Video Broadcasting(DVB) hebrew prefix */
#define DVB_LATIN5_PRE      0x05
                    /*!<  Digital Video Broadcasting(DVB) latin5 prefix */
#define DVB_LATIN6_PRE      0x06
                    /*!<  Digital Video Broadcasting(DVB) latin6 prefix */
#define DVB_THAI_PRE        0x07
                    /*!<  Digital Video Broadcasting(DVB) Thai prefix */
#define DVB_INDIAN_PRE      0x08
                    /*!<  Digital Video Broadcasting(DVB) Indian prefix */
#define DVB_LATIN7_PRE      0x09
                    /*!< Digital Video Broadcasting(DVB) latin7 prefix */
#define DVB_CELTIC_PRE      0x0A
                    /*!< Digital Video Broadcasting(DVB) Celtic prefix */
#define DVB_LATIN9_PRE      0x0B
                    /*!< Digital Video Broadcasting(DVB) latin9 prefix */
#define DVB_8859_EXT_PRE    0x10
                    /*!<Digital Video Broadcasting(DVB) prefix extension.
                    Extended 8859 is used to get at the following tables:
               10 (Latin 6)
               11 (Thai)
               13 (Latin 7)
               14 (Latin 8)
               15 (Latin 9)
            Currently there is no use for these charsets.*/
#define DVB_UNICODE_PRE     0x11
                              /*!< Digital Video Broadcasting(DVB) Unicode Prefix*/
#define DVB_KOREAN_PRE      0x12
                    /*!< Digital Video Broadcasting(DVB) Korean prefix */
#define DVB_GB2312_PRE      0x13     /*!< Subject to confirmation from DVB */
                              /*!< Digital Video Broadcasting(DVB) GB2312 prefix*/
#define DVB_BIG5_TRADITIONAL_CHINESE_PRE      0x14
                    /*!< Digital Video Broadcasting(DVB) Big 5 Traditional chinese prefix */
#define DVB_UTF8_PRE      0x15
                    /*!< Digital Video Broadcasting(DVB) UTF8 prefix */

#define NDS_REVERSED_HEBREW 0x9F
                                                      /*!< Reversed hebrew */

/*! \brief   single byte special characters */
#define DVB_EMPHASIS_ON_SB  0x86
                  /*!< Digital Video Broadcasting(DVB) pays emphasis on single byte */
#define DVB_EMPHASIS_OFF_SB 0x87
              /*!< Digital Video Broadcasting(DVB) removes emphasis on single byte  */
#define DVB_NEW_LINE_SB     0x8A
                          /*!< Digital Video Broadcasting(DVB) single byte new line */
/*! \brief    double byte special characters */
#define DVB_EMPHASIS_ON_DB  0xE086
                 /*!< Digital Video Broadcasting(DVB) pays emphasis on double byte  */
#define DVB_EMPHASIS_OFF_DB 0xE087
               /*!< Digital Video Broadcasting(DVB) removes emphasis on single byte  */
#define DVB_NEW_LINE_DB     0xE08A
                          /*!< Digital Video Broadcasting(DVB) double byte new line */
#define DVB_SPECIAL_UNI_PRE 0xE0
                            /*!< Digital Video Broadcasting(DVB) special unit prefix*/

#define DVB_8859_EXT_LATIN2_PRE           0X02

/*!< Base for uniquely identifying “Extended character sets” defined by DVB */

#define NDS_DVB_EXTENDED_CHARSET_BASE     0XA0


/*! @} */



#endif /* #ifndef APITYPE_H */
