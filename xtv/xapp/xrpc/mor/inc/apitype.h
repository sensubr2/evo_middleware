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

/* general event handler return codes */
#define ERROR                   0xFFFF
#define STATUS_DEFER_DEFAULT    0xFFFE
#define STATUS_CONTINUE         0xFFFD
#define STATUS_NOT_HANDLED      0xFFFC
#define ILLEGAL_FEATURE         0xFFFB
#define ILLEGAL_PARAMETER       0xFFFA
#define PROTOCOL_NOT_SUPPORTED  0xFFF8
#define INVALID_TAG             0xFFF9

/*invalid values for series id and ucrid*/
#define INVALID_SERIES_ID  			(0x0)
#define INVALID_UPID           		(0x0)
#define INVALID_PUSH_ID				(0x0)
#define INVALID_CRID				(0x0)
typedef USHORT STATUS;

#ifdef SERVICE_GROUP_DISCOVERY
#define STATUS_ASYNCHRONOUS                 (0xFFF0)
#define STATUS_NETWORK_CONNECTIVITY_LOST    (0xFFEF)
#define STATUS_GROUP_ID_NOT_ACQUIRED_YET    (0xFFEE)
#define STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS (0xFFED)   

typedef struct PL_VOD_GROUP_ID_ACQ_STATUS_
{   
    STATUS acq_status;
    ULONG group_id;
}PL_VOD_GROUP_ID_ACQ_STATUS; 


#endif  /*SERVICE_GROUP_DISCOVERY*/
typedef struct OSDAREA_
{
    USHORT x_start, y_start;
    USHORT width, height;
    const OSDYUVCOLOUR *palette;
    COLOUR_DEPTH c4_16;
} OSDAREA;

typedef struct OSDRGBCOLOUR_
{
    UBYTE r;
    UBYTE g;
    UBYTE b;
  UBYTE transp;
} OSDRGBCOLOUR;

/*
** _SIZE_T_DEFINED  = 68K
** _SIZE_T_DEF      = MIPS
** __size_t         = ST20
** _SIZE_T          = EMMA2 Green Hills
*/
/* *****************************************************************************************/
/* HDTV EVENTS ARE DEFINED IN THE FILE APIHDTV.H - THE NUMBERS 10500 TO 10599 ARE RESERVED */
#define HDTV_EVENT_START            0x00010500UL
/* ----------------------- HDTV EVENTS USE THESE NUMBERS --------------------------------- */
#define HDTV_EVENT_END              0x00010599UL
/* *****************************************************************************************/
#if !defined _SIZE_T_DEFINED && !defined _SIZE_T_DEF && !defined __size_t && !defined _SIZE_T
#ifdef BCM7454
typedef __typeof(sizeof(int)) size_t;
#else
typedef unsigned int size_t;
#endif
#define _SIZE_T_DEFINED
#define _SIZE_T_DEF
#define __size_t
#define _SIZE_T
#endif

typedef struct ISO639_
{
    UBYTE lang[3];
} ISO639;

/* Country Code Structure - moved from apisienq.h */
typedef struct COUNTRY_CODE_
{
    UBYTE country[3];
} COUNTRY_CODE;


typedef struct EVENTHDL_
{
    ULONG event;
    ULONG event_mask;
      STATUS (*Handler) (ULONG event, void *payload);
} EVENTHDL;

/* psi/si table types */
typedef enum TABLE_TYPE_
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
    TOTAL_NUMBER_OF_TABLE_TYPES /* Add new table type before TOTAL_NUMBER_OF_PIDS, also change special_pids array in table.c */
} TABLE_TYPE;

/* table_id extensions */
typedef struct tid_extensions
{
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
    TABLE_ID_COMBINATIONS sub_table_id_mask;
} TID_EXTENSIONS;

typedef struct SERVICE_REF_
{
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} SERVICE_REF;

typedef struct DVB_EVENT_REF_
{
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} DVB_EVENT_REF;

/* If we are using the generic CA, don't redefine this type! */
#define GCA_DVB_EVENT_REF_DEFINED

/* delivery descriptor */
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

typedef struct cable_delivery
{
    ULONG frequency;
    ULONG symbol_rate;
    UBYTE modulation;
    UBYTE FEC_inner;
    UBYTE FEC_outer;
} CABLE_DELIVERY;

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


typedef struct analogue_cable_delivery
{
    USHORT channel_number;
    USHORT service_id;
} ANALOGUE_CABLE_DELIVERY;



typedef struct DELIVERY_DESC_
{
    UBYTE tag;
    union network_
    {
        SATELLITE_DELIVERY satellite;
        CABLE_DELIVERY cable;
        TERRESTRIAL_DELIVERY terrestrial;
        ANALOGUE_CABLE_DELIVERY analogue_cable;
    } network;
} DELIVERY_DESC;


/* LNB Config - originally defined in apisvm.h*/
typedef struct LNB_CONFIG_
{
    USHORT lo1;                 /* in MHz */
    USHORT lo2;                 /* higher frequency when tone enabled */
    USHORT sw_point;            /* frequency to enable tone switching */
    BOOLEAN invert;
    POLARISATION_MODES polarisation_mode;       /* changed name from pol_mode - struct defined in type.h */
} LNB_CONFIG;


/* LNB Config - originally defined in apisvm.h*/
typedef struct LNB_CONFIG_EX_
{
    USHORT lo1;                 /* in MHz */
    USHORT lo2;                 /* higher frequency when tone enabled */
    USHORT sw_point;            /* frequency to enable tone switching */
    BOOLEAN invert;
    POLARISATION_MODES polarisation_mode;       /* changed name from pol_mode - struct defined in type.h */
    USHORT orbital_position;	/* if orbital position is 28.0 then give the value as 0x0280 */
    UBYTE west_east_flag;		/* 0 - west 1 - East */
	UBYTE diseqc_port_mapped;
} LNB_CONFIG_EX;


/* transport stream reference */
typedef struct transport_ref
{
    USHORT transport_stream_id;
    USHORT original_network_id;
    BOOLEAN valid;
} TRANSPORT_REF;


typedef struct _CRID_INFO
{
	USHORT series_id;
	USHORT series_exp_date;
	ULONG upid;
	USHORT upid_exp_date;
}CRID_INFO;

typedef struct DATA_IN_EX_INFO
{
	UBYTE *data;
	USHORT length;
}DATA_IN_EX_INFO;


/* -----------  */
/* -----------  */
/*Content indentifiers*/
typedef enum CONTENT_IDENTIFIER_TYPE_
{
	OPPV_CONTENT_IDENTIFIER=0x00
/*on including more identifiers in Content identifier descriptor..it should be added here*/
}CONTENT_IDENTIFIER_TYPE;

typedef union CONTENT_IDENTIFIER_
{
 	UBYTE oppv_content_identifier[5];
 /*other identifiers needs to be added when other identifiers come Content identifier descriptor*/
}CONTENT_IDENTIFIER;

/* OOB global region ID */
#define OOB_SI_GLOBAL_REGION_ID    (0)

/* DVB prefix and special character codes */
#define DVB_CYRILLIC_PRE    0x01
#define DVB_ARABIC_PRE      0x02
#define DVB_GREEK_PRE       0x03
#define DVB_HEBREW_PRE      0x04
#define DVB_LATIN5_PRE      0x05
#define DVB_8859_EXT_PRE    0x10
#define DVB_UNICODE_PRE     0x11
#define DVB_GB2312_PRE      0x13        /* Subject to confirmation from DVB */
#define NDS_REVERSED_HEBREW 0x9F
/* single byte special characters */
#define DVB_EMPHASIS_ON_SB  0x86
#define DVB_EMPHASIS_OFF_SB 0x87
#define DVB_NEW_LINE_SB     0x8A
/* double byte special characters */
#define DVB_EMPHASIS_ON_DB  0xE086
#define DVB_EMPHASIS_OFF_DB 0xE087
#define DVB_NEW_LINE_DB     0xE08A
#define DVB_SPECIAL_UNI_PRE 0xE0

#endif /* #ifndef APITYPE_H */
