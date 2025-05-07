/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :
*  File Name           :  tv_core.h
*  Author              :
*  Originated          :
*
*  Description         :  This file contains the structures used by the TV-Core
*                      :  vendor for storing Private Data.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************/

#ifndef TV_CORE_H
#define TV_CORE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"

#ifndef __cplusplus    /* For C++ code no need to include OpenTV headers */

#if defined  __ocod__ || defined __RC__
#include "opentv.h"
#else
#include "opentvx.h"
#endif

#ifdef XTVSER_CONFIG_OPENTV_CORE11
#include "otxdvbsi.h"
#include "otxxsi.h"
#endif

#endif  // __cplusplus

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifndef ASTRA_SVL_ID
#define ASTRA_SVL_ID			(2)  /* sky SVL */
#endif

#ifndef DTT_SVL_ID
#define DTT_SVL_ID			(444)  /* DTT SVL */
#endif


#define DECODER_DEFAULT_ID		(0)

/* definitions related to number of H/W resources */
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
/* 2 decoders and 4 tuners in DD platform */
   #define MW_MAX_DECODERS      2 /* max connected decoders */
   #define MW_MAX_TUNERS        4 /* max connected tuners */
#else
/* 1 decoder and 2 tuners in all other platforms */
   #define MW_MAX_DECODERS      1 /* max connected decoders */
   #define MW_MAX_TUNERS        2 /* max connected tuners */
#endif


#define MW_DECODER_ID_ILLEGAL	(0xFFFFFFFF)
#define MW_TUNER_ID_ILLEGAL		(0xFFFFFFFF)
#define NO_UCRID				(0)
#ifndef ILLEGAL_CHANNEL_KEY
#define ILLEGAL_CHANNEL_KEY   (0xFFFF)
#endif
#define ILLEGAL_EVENT_ID      (0xFFFF)
#define ILLEGAL_SVL_ID_VALUE  (0)
#define GROUP_PROGRAMME_ID_ILLEGAL   (0xFFFF)

#define CHANNEL_KEY_ILLEGAL (0xFFFF)
#define ORIGINAL_NETWORK_ID_ILLEGAL (0)
#define TRANSPORT_STREAM_ID_ILLEGAL (0)
#define SERVICE_ID_ILLEGAL (0)

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define IP_PROGRAM_CATALOGUE_ID_ILLEGAL  (0xFFFF)
#define IP_PROGRAM_PROGRAMME_ID_ILLEGAL  (0)
#else
#define IP_VOD_CATALOGUE_ID_ILLEGAL  (0xFFFF)
#define IP_VOD_PROGRAMME_ID_ILLEGAL  (0)
#endif

#define MW_MAX_PENDING_XCONNECTIONS 	1 /* max pending xconnection configure requests on a resource */


#define MW_MAX_DEVICE_NAME_LEN		1
#define MW_MAX_ACTIVITY_NAME_LEN	1
#define MW_MAX_NODE_NAME_LEN		1


/***************************************************************
 Structure Sizes
 ***************************************************************/

#define MAX_DVB_TITLE           (40+1)  /*(MAX_DVB_TEXT+1)*/
#define MAX_DVB_SYNOPSIS        (256+1) /*(MAX_TEXT_NAME+1)*/
#define MAX_DVB_SERVICE_NAME    (40+1)  /*(MAX_DVB_TEXT+1)*/
#define MAX_EVENT_FILE_NAME     (256)
#define MAX_URI_LEN             (128) 
#define MAX_DVB_EXT_SYNOPSIS	(512+1)	/* (MAX_EXTENDED_INFO+1) */

/* generic names for stream data sizes */
#define MW_MAX_EVENT_NAME		MAX_DVB_TITLE
#define MW_MAX_EVENT_SYNOPSIS	MAX_DVB_SYNOPSIS
#define MW_MAX_EVENT_EXT_SYNOPSIS	MAX_DVB_EXT_SYNOPSIS

#define MW_CONFIG_INFO_SIZE     15
#define SETUP_FAV_AUDIO_TRACK_TYPE_TAG  2

#define MW_MAX_PURCHASE_DATA_SIZE	(300)
#define MW_MAX_MARKETING_MSG_SIZE	(201)
#define MW_MAX_BRAND_NAME			(41)


#define SIZEOF_PRICE_STR			(12)  /* daos this define rely needed ??? */

typedef XULONG    MW_ALARM_TAG;

/***************************************************************
 APPLICATION_PRIVATE_DATA
     The following is private data that belongs to the application and
  should be cached in RAM for quick access.
 ***************************************************************/
typedef struct APPLICATION_PRIVATE_DATA_
{
   XULONG       place_holder;
} APPLICATION_PRIVATE_DATA;

typedef struct BRAND_NAME_
{
	int		length;
	XUCHAR	data[MW_MAX_BRAND_NAME];
} BRAND_NAME;

typedef struct MARKETING_MESSAGE_
{
	int		length;
	XUCHAR	data[MW_MAX_MARKETING_MSG_SIZE];
} MARKETING_MESSAGE;

 /***************************************************************
 CACHED_PRIVATE_DATA
     The following private data is cached in RAM for quick
  access and may be filtered and sorted on.
 ***************************************************************/
typedef struct MW_CACHED_PRIVATE_DATA_
{
	XCHAR	channel_name [MAX_DVB_SERVICE_NAME];
	XUSHORT	logical_channel_id;
	XULONG	flags;
	XUCHAR	subgenre;
	XTIME  	buying_window_start;
	XTIME  	buying_window_end;
	XUSHORT	dth_window_price;
	XUSHORT	telephone_code;
	XUSHORT	fecm_bundle_id;
	XUSHORT	video_inset_svc_key;
	XUCHAR	rating;									/* event rating. */
	XUCHAR	genre;
	XUCHAR	title[MAX_DVB_TITLE];					/* name of programme */
	XUCHAR	ca_flags;
	XSTREAM_TRANSPORT_TYPE  transport_type;			/* stream transport type */
	XSTREAM_SYSTEM_TYPE     system_type;			/* system type */
	XSTREAM_ENCODING_TYPE   encoding_type;			/* Video encoding type */
	XSTREAM_ENCODING_TYPE	audio_encoding_type;	/* Audio encoding type */
	XSTREAM_DEFINITION_TYPE definition_type;		/* definition type */
	BRAND_NAME				brand_name;				/* name of the brand */
	XULONG	series_id;
	XUCHAR	cgmsa_data;                         /* 2 bits of copy genseration managmant system analouge  */
	XBOOL is_service_info_valid;
	XBOOL is_skevt_info_valid;
	/* TBD - parent event ref */
} MW_CACHED_PRIVATE_DATA;

/***************************************************************
 EXTENDED_PRIVATE_DATA
     The following private data is stored on the hard drive
  and cannot be used for filtering or sorting.
 ***************************************************************/
typedef struct MW_PURCHASE_INFO_
{
    XUCHAR  purchase_data[MW_MAX_PURCHASE_DATA_SIZE];
} MW_PURCHASE_INFO;

typedef struct MW_EXTENDED_PRIVATE_DATA_
{
    XUCHAR              event_description[MAX_DVB_EXT_SYNOPSIS]; /* MAX_DVB_EXT_SYNOPSIS */
    XBOOL               is_formula_one_event;
    XBOOL               is_purchase_info_valid;
    MW_PURCHASE_INFO    event_purchase_info;
	MARKETING_MESSAGE   marketing_message;
	XUCHAR				dvb_parental_rating;
	XBOOL				is_dvb_parental_rating_valid;
} MW_EXTENDED_PRIVATE_DATA;

 /***************************************************************
 MW_SETUP_INFO
     The following setup info is MW specific data.
 ***************************************************************/
typedef struct MW_SETUP_INFO_ {
	XDATA mw_setup_data;
} MW_SETUP_INFO;
 
 /***************************************************************
 MW_XCONN_INFO
     The following describes MW specific data regarding an xconnection.
 ***************************************************************/
typedef struct MW_XCONN_INFO_
{
	XULONG				pr_handle;		/* OpenTV program handle */
    XULONG              conn_tag;       /* OpenTV connection tag (pipe id) */
} MW_XCONN_INFO;

 /***************************************************************
 MW_STREAM_COMPONENT_REF
     The following describes MW specific stream reference.
 ***************************************************************/
typedef enum MW_XSTREAM_TYPE_ 
{
    XVIDEO_T,
    XAUDIO_T,
    XSUBTITLE_T
} MW_XSTREAM_TYPE;

typedef MW_XSTREAM_TYPE XSTREAM_TYPE;

typedef struct MW_STREAM_COMPONENT_REF_
{
    MW_XSTREAM_TYPE         stream_type;        /* type of stream */
} MW_STREAM_COMPONENT_REF;

  /***************************************************************
 MW_STREAM_DATA
     The following describes MW specific stream data.
 ***************************************************************/
/* MW-specific stream data */
typedef struct MW_STREAM_DATA_
{
    XULONG reserved;
} MW_STREAM_DATA;

 /***************************************************************
     The following describes MW specific stream data.
 ***************************************************************/
/***************************************************************
 MW_STREAM_COMPONENT_DATA
     The following describes MW specific stream component data.
 ***************************************************************/
typedef struct MW_STREAM_COMPONENT_DATA_
{
    MW_XSTREAM_TYPE         stream_type; /* type of stream */
	XULONG					stream_tag;  /* OpenTV stream tag */
} MW_STREAM_COMPONENT_DATA;

 /***************************************************************
 MW_APPLICATION_DESC
     The following describes MW specific application descriptor.
 ***************************************************************/
typedef struct MW_APPLICATION_DESC_
{
	XUSHORT app_id;
} MW_APPLICATION_DESC;

 /***************************************************************
 MW_SEMS_HANDLE
     The following describes MW handle to the SEMS mechanism.
 ***************************************************************/
typedef XLONG MW_SEMS_HANDLE;

#define MW_SEMS_HANDLE_INVALID (-1)

 /***************************************************************
 MW_XLOCATOR_INFO
     The following describes MW specific information regarding locator.
 ***************************************************************/
typedef struct MW_XLOCATOR_INFO_ 
{
	XULONG internal_type;
} MW_XLOCATOR_INFO;

 /***************************************************************
 MW_EVENT_REF
     The following describes MW specific event reference.
 ***************************************************************/
typedef struct MW_EVENT_REF_ 
{
	struct SERVICE_REF 
	{
		XUSHORT channel_key;
		XUSHORT svl_id;
        XUSHORT flags;
		XUCHAR	locator_event_config_flags; /* additional flags defined in XLOCATOR_EVENT_CONFIG_FLAGS */
		XUSHORT	original_network_id;
		XUSHORT	transport_stream_id;
		XUSHORT	service_id;
	} service_ref;
	XUSHORT event_id;
} MW_EVENT_REF;

/***************************************************************
 MW_IP_PROGRAM_REF
     The following describes MW specific ip program reference.
 ***************************************************************/
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
typedef struct MW_IP_PROGRAM_ID_ 
{
    XUSHORT catalogue_id;
	XULONG  programme_id ;
    XULONG  group_programme_id;
} MW_IP_PROGRAM_ID;

typedef struct MW_IP_PROGRAM_REF_ 
{
  XUCHAR tag;
  union MW_IP_PROGRAM_REF_UNION_
  {
    MW_IP_PROGRAM_ID    ip_program_id;
    XUCHAR          uri[MAX_URI_LEN];
  } data;
} MW_IP_PROGRAM_REF;
#else
typedef struct MW_IP_VOD_ID_ 
{
  XUSHORT catalogue_id;
  XULONG  programme_id ;
  XULONG  group_programme_id;
} MW_IP_VOD_ID;

typedef struct MW_IP_VOD_REF_ 
{
  XUCHAR tag;
  union MW_IP_VOD_REF_UNION_
  {
    MW_IP_VOD_ID    ip_vod_id;
    XUCHAR          uri[MAX_URI_LEN];
  } data;
} MW_IP_VOD_REF;
#endif

/***************************************************************
 XLOCATOR_EVENT (D)
***************************************************************/
typedef struct XLOCATOR_EVENT_
{
    XUCHAR  tag;
    XUCHAR  event_id[2];
    XUCHAR  channel_key[2];
    XUCHAR  service_list_id[2];
	XUCHAR  reserved;
	XUCHAR	locator_event_config_flags; /* additional flags defined in XLOCATOR_EVENT_CONFIG_FLAGS */
	XUCHAR	original_network_id[2];
	XUCHAR	transport_stream_id[2];
	XUCHAR	service_id[2];
} XLOCATOR_EVENT;


/***************************************************************
 XLOCATOR_FILE
***************************************************************/
typedef struct XLOCATOR_FILE_
{
    XUCHAR  tag;
    XUCHAR  file_name[MAX_EVENT_FILE_NAME];
} XLOCATOR_FILE;


/***************************************************************
 XLOCATOR_DECODER
***************************************************************/
typedef struct XLOCATOR_DECODER_
{
    XUCHAR  tag;
    XULONG  decoder_id;
} XLOCATOR_DECODER;


#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
/***************************************************************
 XLOCATOR_IP_PROGRAM
***************************************************************/
typedef struct XLOCATOR_IP_PROGRAM_ID_
{
    XUCHAR  catalogue_id[2];
    XUCHAR  programme_id[4];
    XUCHAR  group_programme_id[4];
} XLOCATOR_IP_PROGRAM_ID;

typedef struct XLOCATOR_IP_PROGRAM_
{
    XUCHAR tag;
    union XLOCATOR_IP_PROGRAM_UNION_
    {
        XLOCATOR_IP_PROGRAM_ID    ip_program_id;
        XUCHAR  uri[MAX_URI_LEN];
    } data;
} XLOCATOR_IP_PROGRAM;
#else
/***************************************************************
 XLOCATOR_IP_VOD
***************************************************************/
typedef struct XLOCATOR_IP_VOD_ID_
{
    XUCHAR  catalogue_id[2];
    XUCHAR  programme_id[4];
    XUCHAR  group_programme_id[4];
} XLOCATOR_IP_VOD_ID;

typedef struct XLOCATOR_IP_VOD_
{
    XUCHAR tag;
    union XLOCATOR_IP_VOD_UNION_
    {
        XLOCATOR_IP_VOD_ID    ip_vod_id;
        XUCHAR  uri[MAX_URI_LEN];
    } data;
} XLOCATOR_IP_VOD;
#endif

/***************************************************************
 XLOCATOR_NULL
***************************************************************/
typedef struct XLOCATOR_NULL_
{
    XUCHAR  tag;
} XLOCATOR_NULL;


/***************************************************************
 XLOCATOR
    The Locator structure is stored by the PSC, but only
 interpreted by the TVCore and the EPG.
***************************************************************/
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
typedef struct XLOCATOR_
{
    union XLOCATOR_UNION_
    {
		  XLOCATOR_NULL		_null;
		  XLOCATOR_EVENT		event;
		  XLOCATOR_FILE		file;
		  XLOCATOR_DECODER	decoder;
      XLOCATOR_IP_PROGRAM     ip_program;
    } type;
	XUCHAR locator_type;
} XLOCATOR;
#else
typedef struct XLOCATOR_
{
    union XLOCATOR_UNION_
    {
		  XLOCATOR_NULL		_null;
		  XLOCATOR_EVENT		event;
		  XLOCATOR_FILE		file;
		  XLOCATOR_DECODER	decoder;
      XLOCATOR_IP_VOD     ip_vod;
    } type;
	XUCHAR locator_type;
} XLOCATOR;
#endif

/* Constant definitions for the types of XLOCATOR */
/* First half byte indicates common types */
/* If event type, second half indicates validity */
/* If file type, second half indicates open mode */

#define XLOCATOR_TYPE_EVENT_DVB_SI_VALID		0x11
#define XLOCATOR_TYPE_EVENT_DVB_SI_INVALID		0x12


#define XLOCATOR_TYPE_EVENT_XSI_EPG_TX			0x21
#define XLOCATOR_TYPE_EVENT_XSI_SVLX			0x22
#define XLOCATOR_TYPE_EVENT_XSI_SI_REQUEST_             0x23
#define XLOCATOR_TYPE_EVENT_XSI_REQ_PLUS_TUNE_EPGDS     0x24


#define XLOCATOR_TYPE_FILE_CIRCULAR_TRUNCATE	0x31
#define XLOCATOR_TYPE_FILE_CIRCULAR_APPEND		0x32
#define XLOCATOR_TYPE_FILE_LINEAR_TRUNCATE		0x33
#define XLOCATOR_TYPE_FILE_LINEAR_APPEND		0x34

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define XLOCATOR_TYPE_IP_PROGRAM_ID				0x61
#define XLOCATOR_TYPE_IP_PROGRAM_URI			0x62
#else
#define XLOCATOR_TYPE_IP_VOD_ID           0x61
#define XLOCATOR_TYPE_IP_VOD_URI          0x62
#endif

#define XLOCATOR_TYPE_LOCK                      0xE0
/* Set the reserved field in the MW_EVENT_REF to indicate XSI Request */
#define XLOCATOR_FLAGS_NONE				0x00
#define XLOCATOR_FLAGS_XSI_SI_REQUEST	                0x01
#define XLOCATOR_FLAGS_XSI_REQUEST_PLUS_TUNE_EPGDS	0x02

/* Flags that can be set in the MW_EVENT_REF to pass additional info to OCP about xlocator_event */
typedef enum _XLOCATOR_EVENT_CONFIG_FLAGS
{
	XLOCATOR_EVENT_CONFIG_FLAGS_NONE = 0,
		XLOCATOR_EVENT_CONFIG_FLAGS_IS_DVB_TRIPLET_USED        = 0x0001,   /* This is DVB triplet based locator event */
		XLOCATOR_EVENT_CONFIG_FLAGS_IS_XPUSH_EVENT       = 0x0002,   /* This is XPUSH event */
} XLOCATOR_EVENT_CONFIG_FLAGS;

/* Subtitle playback needed defines */
#define TELETEXT_SUBTITLE_PAGE_TYPE 0x10
#define TELETEXT_SUBTITLE_FOR_HEARING_IMPAIRED_PAGE_TYPE 0x28
#define TELETEXT_SUBTITLE_PAGE_MAX_LENGTH	2048 /* 2KB */

#endif /* TV_CORE_H */

