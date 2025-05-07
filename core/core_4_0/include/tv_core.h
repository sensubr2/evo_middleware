/* tv_core.h is maintained by core for XTV6 projects, but for XTV4 projects XTV is maintaing
 * this file, and also some minor differences are there between XTV6 tv_core.h and XTV4 tv_core.h
 * so XTV4 tv_core.h content is added on the bottom and seperated by ENABLE_XTV6_SUPPORT
 * define.
 * NOTE: when ever XTV 4 tv_core.h is changing we have to update this file.
 */

#ifdef ENABLE_XTV6_SUPPORT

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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MW_MAX_NODE_NAME_LEN        128
#define MW_MAX_ACTIVITY_NAME_LEN    256
#define MW_MAX_DEVICE_NAME_LEN      128
#define MW_CONFIG_INFO_SIZE         64

#define DECODER_DEFAULT_ID          (0)

/* definitions related to number of H/W resources */
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
/* 2 decoders and 4 tuners in DD platform */
   #define MW_MAX_DECODERS      4 /* max decoders supported */
   #define MW_MAX_TUNERS        4 /* max connected tuners */
#else
/* 1 decoder and 2 tuners in all other platforms */
#ifndef MW_MAX_DECODERS
   #define MW_MAX_DECODERS      4 /* max decoders supported */
#endif/*MW_MAX_DECODERS*/
#ifndef MW_MAX_TUNERS
   #define MW_MAX_TUNERS        2 /* max connected tuners */
#endif/*MW_MAX_TUNERS*/
#endif

#define MW_DECODER_ID_ILLEGAL	(0xFFFFFFFF)
#define MW_TUNER_ID_ILLEGAL		(0xFFFFFFFF)
#define NO_UCRID				(0)

#define GROUP_PROGRAMME_ID_ILLEGAL   (0xFFFF)

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define IP_PROGRAM_CATALOGUE_ID_ILLEGAL  (0xFFFF)
#define IP_PROGRAM_PROGRAMME_ID_ILLEGAL  (0)
#else
#define IP_VOD_CATALOGUE_ID_ILLEGAL  (0xFFFF)
#define IP_VOD_PROGRAMME_ID_ILLEGAL  (0)
#endif

#define MW_MAX_PENDING_XCONNECTIONS 1 /* max pending xconnection configure requests on a resource */


/***************************************************************
 Structure Sizes
 ***************************************************************/

#ifdef XTVSER_CHAR_SET_UNICODE
#define MAX_DVB_TITLE           (61)
#else
#define MAX_DVB_TITLE           (30)
#endif
#define MAX_DVB_SYNOPSIS        (250) /*(MAX_TEXT_NAME+1)*/
#define MAX_DVB_SERVICE_NAME    (40+1)  /*(MAX_DVB_TEXT+1)*/
#define MAX_EVENT_FILE_NAME     (256)
#define MAX_URI_LEN             (512)
#define MAX_CONTENT_INSTANCE_ID_LEN (128)

#ifndef MAX_DVB_EXTENDED_EVENT_INFO_LENGTH
#define MAX_EVENT_EXTENDED_SYNOPSIS   (1024)
#else
#define MAX_EVENT_EXTENDED_SYNOPSIS   (MAX_DVB_EXTENDED_EVENT_INFO_LENGTH)
#endif /* MAX_DVB_EXTENDED_EVENT_INFO_LENGTH */

/* List of languages maximum length + null terminator, used by Core, EPG */
#define MAX_LANGUAGES_LEN (XLANGUAGES_MAX_LEN + 1)

/* generic names for stream data sizes */
#define MW_MAX_EVENT_NAME	MAX_DVB_TITLE
#define MW_MAX_EVENT_SYNOPSIS	MAX_DVB_SYNOPSIS
#define MW_MAX_EVENT_EXTENDED_SYNOPSIS  MAX_EVENT_EXTENDED_SYNOPSIS

#define MW_MAX_PURCHASE_DATA_SIZE   (300)
#define MW_MAX_MARKETING_MSG_SIZE   (201)
#define MW_MAX_BRAND_NAME			(41)

#define MW_DRM_LICENSE_INFO_LEN         (100*1024)
#define MW_DRM_SUB_LICENSE_INDEX_LEN    (32)

#define MW_MAX_STREAM_ENCODING_TYPE_SIZE (1)

#define SIZEOF_PRICE_STR			(12)  /* daos this define rely needed ??? */

typedef XULONG    MW_ALARM_TAG;

#define MAX_PURCHASE_BUNDLE_SIZE (1024)
/* Should be same as XCATALOG_MAX_VFILE_LOCATOR_LENGTH */
#define FUSION_VFILE_LOCATOR_LEN    (100)

typedef struct BRAND_NAME_
{
	int length;
	XUCHAR data[MW_MAX_BRAND_NAME];
} BRAND_NAME;

typedef struct MARKETING_MESSAGE_
{
	int length;
	XUCHAR data[MW_MAX_MARKETING_MSG_SIZE];
} MARKETING_MESSAGE;

typedef enum XSERVICE_TYPE_
{
    XSERVICE_TYPE_DIGITAL_TV,         /* Digital TV */
    XSERVICE_TYPE_BDL                 /* BDL service */
}XSERVICE_TYPE;

 /***************************************************************
 CACHED_PRIVATE_DATA
     The following private data is cached in RAM for quick
  access and may be filtered and sorted on.
 ***************************************************************/
typedef struct MW_CACHED_PRIVATE_DATA_
{
   XUSHORT  pseudo_ch;                  /* Channel originally recorded on */
   XUCHAR   content_flags;              /* event content and PPV, FECM, flags etc... */
   XUCHAR   rating;                     /* event rating. */
   XUCHAR   genre;                      /* M.S.Nibble = genre  L.S.Nibble = flags */
   XUCHAR   title[MAX_DVB_TITLE];       /* name of programme */
   XULONG	series_id;					/* series id */
   XULONG   ucrid;						/* unique event identifier*/
   XULONG	series_exp_date;			/* series expiration date */
   XULONG	ucrid_exp_date;				/* ucrid  expiration date */

   /* Added for BDL support */
   XSERVICE_TYPE service_type;          /* BDL or Digital TV service */
   XULONG bdl_ce_position_in_te;        /* Content Event position in Transfer Event (from BDL_descriptor) */
   XULONG bdl_content_size_msword;      /* most significant word of 64bits content size */
   XULONG bdl_content_size_lsword;      /* least significant word of 64bits content size */
   XULONG bdl_content_last_transmission_time;  /* time in UTC till when the content can be transmitted */  
   XULONG bdl_asset_exp_time;  /* Asset Expiration date */  
} MW_CACHED_PRIVATE_DATA;


/***************************************************************
 EXTENDED_PRIVATE_DATA
     The following private data is stored on the hard drive
  and cannot be used for filtering or sorting.
 ***************************************************************/
#ifdef PURCHASE_DATA_WITH_BUNDLE
typedef struct MW_PURCHASE_INFO_
{
    XUCHAR purchase_data[MAX_PURCHASE_BUNDLE_SIZE];
} MW_PURCHASE_INFO;
#else
typedef struct MW_PURCHASE_INFO_
{
    XUCHAR  purchase_data[MW_MAX_PURCHASE_DATA_SIZE];
} MW_PURCHASE_INFO;
#endif /* PURCHASE_DATA_WITH_BUNDLE */

typedef struct MW_EXTENDED_PRIVATE_DATA_
{
   XUCHAR                   event_description[MAX_DVB_SYNOPSIS]; /* synopsis information */
   XUCHAR                   service_name[MAX_DVB_SERVICE_NAME];  /* Service name originally recorded from */
   XBOOL                    is_purchase_info_valid;
   MW_PURCHASE_INFO         purchase_info;
   XUCHAR                   event_extended_description[MAX_EVENT_EXTENDED_SYNOPSIS]; /* DVB Extended Event information */
} MW_EXTENDED_PRIVATE_DATA;


 /* struct MW_CACHED_PRIVATE_DATA is define in tv_core.h*/
 /* struct MW_EXTENDED_PRIVATE_DATA is define in tv_core.h*/
 /* NOTE: These are fixed size: sizeof(struct MW_CACHED_PRIVATE_DATA) */
 typedef struct
 {
     MW_CACHED_PRIVATE_DATA   *cached;
     MW_EXTENDED_PRIVATE_DATA *extended;
     XLONG           duration;
     XTIME           start_time;
 } XTRIGGER_INFO;

 typedef enum
 {
     XTRIGGER_STATUS_STARTED= 0,             /* the event is the present event */
     XTRIGGER_STATUS_STOPPED,                /* the event is no longer running */
     XTRIGGER_STATUS_ERROR_NO_PF_INFO,       /* there was a problem getting EIT PF information */
     XTRIGGER_STATUS_ERROR_EVENT_NOT_FOUND   /* the event_id was not found in the EIT PF */
 } XTRIGGER_STATUS;

 /***************************************************************
 MW_XCONN_INFO
     The following describes MW specific data regarding an xconnection.
 ***************************************************************/
typedef struct MW_XCONN_INFO_
{
	XULONG				pr_handle;		/* OpenTV program handle */
} MW_XCONN_INFO;

 /***************************************************************
 MW_STREAM_COMPONENT_REF
     The following describes MW specific stream reference.
 ***************************************************************/
typedef enum MW_XSTREAM_TYPE_
{
    MW_XSTREAM_VIDEO_T,
    MW_XSTREAM_AUDIO_T,
    MW_XSTREAM_SUBTITLE_T,	             /* for MPEG-2 transport */
    MW_XSTREAM_PCR_T,		             /* for MPEG-2 transport */
    MW_XSTREAM_DATA_T,		             /* for DSS transport */
    MW_XSTREAM_PRIMARY_T,	             /* for DSS transport */
    MW_XSTREAM_CNP_T                         /* BDL Chunk Notification Packet stream type*/
    /* TBD -- other types as required */
} MW_XSTREAM_TYPE;

typedef MW_XSTREAM_TYPE XSTREAM_TYPE;

typedef enum MW_XSUBSTREAM_TYPE
{
    MW_XSUBSTREAM_SAD,
    MW_XSUBSTREAM_SCTE_RULES,
    MW_XSUBSTREAM_SCTE_SPLICE
} MW_XSUBSTREAM_TYPE;

typedef struct MW_STREAM_COMPONENT_REF_
{
	XSTREAM_TYPE			stream_type;
        XULONG			stream_subtype;	/* TBD -- e.g., for multiple audio */		/* type of stream */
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
    XUSHORT			stream_pid;		/* PID or SCID */
    /* TBD -- other fields as required */
} MW_STREAM_COMPONENT_DATA;

 typedef enum _CONTENT_DELIVERY_TYPE_
 {
	 CONTENT_DELIVERY_TYPE_UNDEF		 = 0U,	  /*!<	Undefined value 			 */
	 CONTENT_DELIVERY_TYPE_DVB			 = 1U,	  /*! Delivery Type : DVB			*/
	 CONTENT_DELIVERY_TYPE_NDSABR		 = 2U,	  /*! Delivery Type : NDSABR	 */
	 CONTENT_DELIVERY_TYPE_PDL			 = 3U,	  /*! Delivery Type : PDL			 */
	 CONTENT_DELIVERY_TYPE_VODRTSP		 = 4U,	  /*! Delivery Type : VODRTSP	*/
	 CONTENT_DELIVERY_TYPE_HOME_NETWORK  = 5U,	  /*! Delivery Type : Home Network	 */
	 CONTENT_DELIVERY_TYPE_SMOOTHABR	 = 6U,	  /*! Delivery Type : SMOOTHABR 	  */
	 CONTENT_DELIVERY_TYPE_LAST_VALUE	 = 32U	  /*!<	Last value			 */
 }CONTENT_DELIVERY_TYPE;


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
typedef struct MW_EVENT_REF_ {
    XUSHORT service_id;
    XUSHORT transport_stream_id;
    XUSHORT original_network_id;
	XUSHORT event_id;
} MW_EVENT_REF;

/***************************************************************
 MW_IP_PROGRAM_REF
     The following describes MW specific ip vod reference.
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
    XUCHAR  content_instance_id[MAX_CONTENT_INSTANCE_ID_LEN + 1];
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
#pragma pack(1)
struct XLOCATOR_EVENT_
{
    XUCHAR  tag;
    XUCHAR  event_id[2];
    XUCHAR  service_id[2];
    XUCHAR  transport_stream_id[2];
    XUCHAR  original_network_id[2];
};
typedef struct XLOCATOR_EVENT_		XLOCATOR_EVENT;
#pragma pack()

/***************************************************************
 XLOCATOR_FILE
***************************************************************/
struct XLOCATOR_FILE_
{
    XUCHAR  tag;
    XUCHAR  file_name[MAX_EVENT_FILE_NAME];
};
typedef struct XLOCATOR_FILE_		XLOCATOR_FILE;

/***************************************************************
 XLOCATOR_DECODER
***************************************************************/
struct XLOCATOR_DECODER_
{
    XUCHAR  tag;
    XULONG  decoder_id;
};
typedef struct XLOCATOR_DECODER_		XLOCATOR_DECODER;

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
        XUCHAR content_instance_id[MAX_CONTENT_INSTANCE_ID_LEN + 1];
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
struct XLOCATOR_NULL_
{
    XUCHAR  tag;
};
typedef struct XLOCATOR_NULL_		XLOCATOR_NULL;

typedef struct XLOCATOR_CONTEXT_
{
    XUCHAR  tag;
    XULONG  context_id;
}XLOCATOR_CONTEXT;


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
		  XLOCATOR_EVENT		event;
		  XLOCATOR_FILE		file;
		  XLOCATOR_DECODER	decoder;
		  XLOCATOR_NULL		_null;
      XLOCATOR_IP_PROGRAM     ip_program;
		  XLOCATOR_CONTEXT   context;
    } type;
} XLOCATOR;
#else
struct XLOCATOR_
{
    union XLOCATOR_UNION_
    {
        struct XLOCATOR_EVENT_   event;
        struct XLOCATOR_FILE_    file;
        struct XLOCATOR_DECODER_ decoder;
        struct XLOCATOR_NULL_    _null;
		XLOCATOR_CONTEXT   context;
    } type;
};
typedef struct XLOCATOR_		XLOCATOR;
#endif
/***************************************************************
 MW PPV INFO Structure
     The following structure contains all information neededed
  by the EPG to display pricing information
 ***************************************************************/
typedef struct MW_PPV_INFO_
{
   XULONG           rental_duration;              /* optional eg duration of rental period */
   XULONG           purchase_tag;                 /* how the event was booked/purchased */
   XULONG           final_expiration_date;        /* optional eg time overall rental period runs out */
   XULONG           start_of_rental;              /* optional eg time limited started rental period runs out */
   XUCHAR           price_str[SIZEOF_PRICE_STR];  /* full price string with units and value eg "$12.55"*/
   XLOCATOR_EVENT   nvod_ref_locator;             /* the nvod reference event associated with an nvod showing */
} MW_PPV_INFO;


/***************************************************************
 APPLICATION_PRIVATE_DATA
     The following is private data that belongs to the application and
  should be cached in RAM for quick access.
 ***************************************************************/
typedef struct APPLICATION_PRIVATE_DATA_
{
   XULONG          conflict_id;            /* ID for a group of conflicting programmes */
   XLONG           last_played_position;   /* last watched position */
   MW_PPV_INFO     ppv_info;               /* price, rental dates etc */
} APPLICATION_PRIVATE_DATA;


/* Constant definitions for the types of XLOCATOR */
/* First half byte indicates common types */
/* If event type, second half indicates validity */
/* If file type, second half indicates open mode */
#if 0
#define XLOCATOR_TYPE_UNSPECIFIED				0x00  /*Defined in Xt_t048.h*/

#define XLOCATOR_TYPE_EVENT_DVB_SI				0x10  /*Defined in Xt_t048.h*/
#endif
#define XLOCATOR_TYPE_EVENT_DVB_SI_VALID		0x11
#define XLOCATOR_TYPE_EVENT_DVB_SI_INVALID		0x12
#if 0
#define XLOCATOR_TYPE_EVENT_XSI					0x20  /*Defined in Xt_t048.h*/
#endif
#define XLOCATOR_TYPE_EVENT_XSI_EPG_TX			0x21
#define XLOCATOR_TYPE_EVENT_XSI_SVLX			0x22
#define XLOCATOR_TYPE_EVENT_XSI_SI_REQUEST_             0x23
#define XLOCATOR_TYPE_EVENT_XSI_REQ_PLUS_TUNE_EPGDS     0x24
#if 0
#define XLOCATOR_TYPE_FILE						0x30  /*Defined in Xt_t048.h*/
#endif
#define XLOCATOR_TYPE_FILE_CIRCULAR_TRUNCATE	0x31
#define XLOCATOR_TYPE_FILE_CIRCULAR_APPEND		0x32
#define XLOCATOR_TYPE_FILE_LINEAR_TRUNCATE		0x33
#define XLOCATOR_TYPE_FILE_LINEAR_APPEND		0x34

#define XLOCATOR_TYPE_FILE_BDL                  0x35 /* Will be used for BDL Recording */

#if 0
#define XLOCATOR_TYPE_DECODER					0x40  /*Defined in Xt_t048.h*/

#define LOCATOR_TYPE_NULL                      0x50  /*Defined in Xt_t048.h*/
#endif

#if 0
/* File open modes - Read/Write are determined by how the file is to be used */
#define XFILE_OPEN_MODE_CIRCULAR_TRUNCATE   0x01  /*Defined in Xt_t048.h*/
#define XFILE_OPEN_MODE_CIRCULAR_APPEND     0x02
#define XFILE_OPEN_MODE_LINEAR_TRUNCATE     0x03
#define XFILE_OPEN_MODE_LINEAR_APPEND       0x04
#endif

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define XLOCATOR_TYPE_IP_PROGRAM_ID                     0x61
#define XLOCATOR_TYPE_IP_PROGRAM_URI                    0x62
#define XLOCATOR_TYPE_IP_PROGRAM_INSTANCE_ID            0x63
#else
#define XLOCATOR_TYPE_IP_VOD_ID				0x61
#define XLOCATOR_TYPE_IP_VOD_URI			0x62
#endif
/* Set the reserved field in the MW_EVENT_REF to indicate XSI Request */
#define XLOCATOR_FLAGS_NONE				0x00
#define XLOCATOR_FLAGS_XSI_SI_REQUEST	0x01
#define XLOCATOR_FLAGS_XSI_REQUEST_PLUS_TUNE_EPGDS	0x02

/* Subtitle playback needed defines */
#define TELETEXT_SUBTITLE_PAGE_TYPE 0x10
#define TELETEXT_SUBTITLE_FOR_HEARING_IMPAIRED_PAGE_TYPE 0x28
#define TELETEXT_SUBTITLE_PAGE_MAX_LENGTH	2048 /* 2KB */
#endif /* TV_CORE_H */

#else /* xtv4 tv_core.h */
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

/***************************************************************
 Structure Sizes
 ***************************************************************/
#if 0
#ifdef __ocod__
#include "opentv.h"
#else
#include "opentvx.h"
#endif
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MW_MAX_NODE_NAME_LEN        128
#define MW_MAX_ACTIVITY_NAME_LEN    256
#define MW_MAX_DEVICE_NAME_LEN      128


#define DECODER_DEFAULT_ID		(0)

/* definitions related to number of H/W resources */
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
/* 2 decoders and 4 tuners in DD platform */
   #define MW_MAX_DECODERS      4 /* max decoders supported */
   #define MW_MAX_TUNERS        4 /* max connected tuners */
#else
/* 1 decoder and 2 tuners in all other platforms */
/* 3SR feature is not supported in XTV4 but is
 * supported in XTV6 */
   #define MW_MAX_DECODERS      4 /* max decoders supported */
   #define MW_MAX_TUNERS        2 /* max connected tuners */
#endif

#define MW_DECODER_ID_ILLEGAL	(0xFFFFFFFF)
#define MW_TUNER_ID_ILLEGAL		(0xFFFFFFFF)
#define NO_UCRID				(0)

#define GROUP_PROGRAMME_ID_ILLEGAL   (0xFFFF)

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define IP_PROGRAM_CATALOGUE_ID_ILLEGAL  (0xFFFF)
#define IP_PROGRAM_PROGRAMME_ID_ILLEGAL  (0)
#else
#define IP_VOD_CATALOGUE_ID_ILLEGAL  (0xFFFF)
#define IP_VOD_PROGRAMME_ID_ILLEGAL  (0)
#endif

#define MW_MAX_PENDING_XCONNECTIONS 1 /* max pending xconnection configure requests on a resource */

/***************************************************************
 Structure Sizes
 ***************************************************************/

#ifdef XTVSER_CHAR_SET_UNICODE
#define MAX_DVB_TITLE           (61)
#else
#define MAX_DVB_TITLE           (30)
#endif
#define MAX_DVB_SYNOPSIS        (250) /*(MAX_TEXT_NAME+1)*/
#define MAX_DVB_SERVICE_NAME    (40+1)  /*(MAX_DVB_TEXT+1)*/
#define MAX_EVENT_FILE_NAME     (256)
#define MAX_URI_LEN             (512)

/* List of languages maximum length + null terminator, used by Core, EPG */
#define MAX_LANGUAGES_LEN (XLANGUAGES_MAX_LEN + 1)

/* generic names for stream data sizes */
#define MW_MAX_EVENT_NAME	MAX_DVB_TITLE
#define MW_MAX_EVENT_SYNOPSIS	MAX_DVB_SYNOPSIS
#define MAX_EVENT_EXTENDED_SYNOPSIS   (1024)

#define MW_MAX_PURCHASE_DATA_SIZE   (300)
#define MW_MAX_MARKETING_MSG_SIZE   (201)
#define MW_MAX_BRAND_NAME			(41)

#define SIZEOF_PRICE_STR			(12)  /* daos this define rely needed ??? */

typedef XULONG    MW_ALARM_TAG;

#define MW_MAX_SERIES_ID_SIZE (6)

#define MAX_PURCHASE_BUNDLE_SIZE (1024)

typedef struct BRAND_NAME_
{
	int length;
	XUCHAR data[MW_MAX_BRAND_NAME];
} BRAND_NAME;

typedef struct MARKETING_MESSAGE_
{
	int length;
	XUCHAR data[MW_MAX_MARKETING_MSG_SIZE];
} MARKETING_MESSAGE;

 /***************************************************************
 CACHED_PRIVATE_DATA
     The following private data is cached in RAM for quick
  access and may be filtered and sorted on.
 ***************************************************************/
typedef struct MW_CACHED_PRIVATE_DATA_
{
   XUSHORT  pseudo_ch;                  /* Channel originally recorded on */
   XUCHAR   content_flags;              /* event content and PPV, FECM, flags etc... */
   XUCHAR   rating;                     /* event rating. */
   XUCHAR   genre;                      /* M.S.Nibble = genre  L.S.Nibble = flags */
   XUCHAR   title[MAX_DVB_TITLE];       /* name of programme */
   XULONG	series_id;					/* series id */
   XULONG   ucrid;						/* unique event identifier*/
   XULONG	series_exp_date;			/* series expiration date */
   XULONG	ucrid_exp_date;				/* ucrid  expiration date */
} MW_CACHED_PRIVATE_DATA;


/***************************************************************
 EXTENDED_PRIVATE_DATA
     The following private data is stored on the hard drive
  and cannot be used for filtering or sorting.
 ***************************************************************/
#ifdef PURCHASE_DATA_WITH_BUNDLE
typedef struct MW_PURCHASE_INFO_
{
    XUCHAR purchase_data[MAX_PURCHASE_BUNDLE_SIZE];
} MW_PURCHASE_INFO;
#else
typedef struct MW_PURCHASE_INFO_
{
    XUCHAR  purchase_data[MW_MAX_PURCHASE_DATA_SIZE];
} MW_PURCHASE_INFO;
#endif /* PURCHASE_DATA_WITH_BUNDLE */

typedef struct MW_EXTENDED_PRIVATE_DATA_
{
   XUCHAR                   event_description[MAX_DVB_SYNOPSIS]; /* synopsis information */
   XUCHAR                   service_name[MAX_DVB_SERVICE_NAME];  /* Service name originally recorded from */
   XBOOL                    is_purchase_info_valid;
   MW_PURCHASE_INFO         purchase_info;
   XUCHAR                   event_extended_description[MAX_EVENT_EXTENDED_SYNOPSIS]; /* DVB Extended Event information */
} MW_EXTENDED_PRIVATE_DATA;

 /* struct MW_CACHED_PRIVATE_DATA is define in tv_core.h*/
 /* struct MW_EXTENDED_PRIVATE_DATA is define in tv_core.h*/
 /* NOTE: These are fixed size: sizeof(struct MW_CACHED_PRIVATE_DATA) */
 typedef struct
 {
     MW_CACHED_PRIVATE_DATA   *cached;
     MW_EXTENDED_PRIVATE_DATA *extended;
     XLONG           duration;
     XTIME           start_time;
 } XTRIGGER_INFO;

 typedef enum
 {
     XTRIGGER_STATUS_STARTED= 0,             /* the event is the present event */
     XTRIGGER_STATUS_STOPPED,                /* the event is no longer running */
     XTRIGGER_STATUS_ERROR_NO_PF_INFO,       /* there was a problem getting EIT PF information */
     XTRIGGER_STATUS_ERROR_EVENT_NOT_FOUND   /* the event_id was not found in the EIT PF */
 } XTRIGGER_STATUS;

 /***************************************************************
 MW_XCONN_INFO
     The following describes MW specific data regarding an xconnection.
 ***************************************************************/
typedef struct MW_XCONN_INFO_
{
	XULONG				pr_handle;		/* OpenTV program handle */
} MW_XCONN_INFO;

 /***************************************************************
 MW_STREAM_COMPONENT_REF
     The following describes MW specific stream reference.
 ***************************************************************/
typedef enum XSTREAM_TYPE_ {
    XVIDEO_T,
    XAUDIO_T,
    XSUBTITLE_T
} XSTREAM_TYPE;

typedef enum MW_XSTREAM_TYPE_
{
    MW_XSTREAM_VIDEO_T,
    MW_XSTREAM_AUDIO_T,
    MW_XSTREAM_SUBTITLE_T,	             /* for MPEG-2 transport */
    MW_XSTREAM_PCR_T,		             /* for MPEG-2 transport */
    MW_XSTREAM_DATA_T,		             /* for DSS transport */
    MW_XSTREAM_PRIMARY_T	             /* for DSS transport */
    /* TBD -- other types as required */
} MW_XSTREAM_TYPE;

typedef struct MW_STREAM_COMPONENT_REF_
{
	XSTREAM_TYPE			stream_type;
        XULONG			stream_subtype;	/* TBD -- e.g., for multiple audio */		/* type of stream */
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
    XUSHORT			stream_pid;		/* PID or SCID */
    /* TBD -- other fields as required */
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
typedef struct MW_EVENT_REF_ {
    XUSHORT service_id;
    XUSHORT transport_stream_id;
    XUSHORT original_network_id;
	XUSHORT event_id;
} MW_EVENT_REF;

/***************************************************************
 MW_IP_PROGRAM_REF
     The following describes MW specific ip vod reference.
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
#pragma pack(1)
struct XLOCATOR_EVENT_
{
    XUCHAR  tag;
    XUCHAR  event_id[2];
    XUCHAR  service_id[2];
    XUCHAR  transport_stream_id[2];
    XUCHAR  original_network_id[2];
};
typedef struct XLOCATOR_EVENT_		XLOCATOR_EVENT;
#pragma pack()

/***************************************************************
 XLOCATOR_FILE
***************************************************************/
struct XLOCATOR_FILE_
{
    XUCHAR  tag;
    XUCHAR  file_name[MAX_EVENT_FILE_NAME];
};
typedef struct XLOCATOR_FILE_		XLOCATOR_FILE;

/***************************************************************
 XLOCATOR_DECODER
***************************************************************/
struct XLOCATOR_DECODER_
{
    XUCHAR  tag;
    XULONG  decoder_id;
};
typedef struct XLOCATOR_DECODER_		XLOCATOR_DECODER;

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
struct XLOCATOR_NULL_
{
    XUCHAR  tag;
};
typedef struct XLOCATOR_NULL_		XLOCATOR_NULL;

typedef struct XLOCATOR_CONTEXT_
{
    XUCHAR  tag;
    XULONG  context_id;
}XLOCATOR_CONTEXT;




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
	  	  XLOCATOR_CONTEXT   context;
    } type;
	XUCHAR locator_type;
} XLOCATOR;
#else
typedef struct XLOCATOR_
{
    union XLOCATOR_UNION_
    {
		  XLOCATOR_EVENT		event;
		  XLOCATOR_FILE		file;
		  XLOCATOR_DECODER	decoder;
		  XLOCATOR_NULL		_null;
          XLOCATOR_IP_PROGRAM     ip_program;
		  XLOCATOR_CONTEXT   context;
    } type;
} XLOCATOR;
#endif
/***************************************************************
 MW PPV INFO Structure
     The following structure contains all information neededed
  by the EPG to display pricing information
 ***************************************************************/
typedef struct MW_PPV_INFO_
{
   XULONG           rental_duration;              /* optional eg duration of rental period */
   XULONG           purchase_tag;                 /* how the event was booked/purchased */
   XULONG           final_expiration_date;        /* optional eg time overall rental period runs out */
   XULONG           start_of_rental;              /* optional eg time limited started rental period runs out */
   XUCHAR           price_str[SIZEOF_PRICE_STR];  /* full price string with units and value eg "$12.55"*/
   XLOCATOR_EVENT   nvod_ref_locator;             /* the nvod reference event associated with an nvod showing */
} MW_PPV_INFO;


/***************************************************************
 APPLICATION_PRIVATE_DATA
     The following is private data that belongs to the application and
  should be cached in RAM for quick access.
 ***************************************************************/
typedef struct APPLICATION_PRIVATE_DATA_
{
   XULONG          conflict_id;            /* ID for a group of conflicting programmes */
   XLONG           last_played_position;   /* last watched position */
   MW_PPV_INFO     ppv_info;               /* price, rental dates etc */
} APPLICATION_PRIVATE_DATA;


/* Constant definitions for the types of XLOCATOR */
/* First half byte indicates common types */
/* If event type, second half indicates validity */
/* If file type, second half indicates open mode */

#define XLOCATOR_TYPE_UNSPECIFIED				0x00

#define XLOCATOR_TYPE_EVENT_DVB_SI				0x10
#define XLOCATOR_TYPE_EVENT_DVB_SI_VALID		0x11
#define XLOCATOR_TYPE_EVENT_DVB_SI_INVALID		0x12

#define XLOCATOR_TYPE_EVENT_XSI					0x20
#define XLOCATOR_TYPE_EVENT_XSI_EPG_TX			0x21
#define XLOCATOR_TYPE_EVENT_XSI_SVLX			0x22
#define XLOCATOR_TYPE_EVENT_XSI_SI_REQUEST_             0x23
#define XLOCATOR_TYPE_EVENT_XSI_REQ_PLUS_TUNE_EPGDS     0x24

#define XLOCATOR_TYPE_FILE						0x30
#define XLOCATOR_TYPE_FILE_CIRCULAR_TRUNCATE	0x31
#define XLOCATOR_TYPE_FILE_CIRCULAR_APPEND		0x32
#define XLOCATOR_TYPE_FILE_LINEAR_TRUNCATE		0x33
#define XLOCATOR_TYPE_FILE_LINEAR_APPEND		0x34

#define XLOCATOR_TYPE_DECODER					0x40

#define XLOCATOR_TYPE_NULL                      0x50

/*Currently XLOCATOR_TYPE_DECODER is maintained only for backward compatibility. Later  
XLOCATOR_TYPE_CONTEXT will exists and XLOCATOR_TYPE_DECODER will be removed after stability*/
#define XLOCATOR_TYPE_CONTEXT                   0x80



/* File open modes - Read/Write are determined by how the file is to be used */
#define XFILE_OPEN_MODE_CIRCULAR_TRUNCATE   0x01
#define XFILE_OPEN_MODE_CIRCULAR_APPEND     0x02
#define XFILE_OPEN_MODE_LINEAR_TRUNCATE     0x03
#define XFILE_OPEN_MODE_LINEAR_APPEND       0x04

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define XLOCATOR_TYPE_IP_PROGRAM				(0x60)

#define XLOCATOR_TYPE_IP_PROGRAM_ID				0x61
#define XLOCATOR_TYPE_IP_PROGRAM_URI			0x62
#else
#define XLOCATOR_TYPE_IP_VOD				(0x60)


#define XLOCATOR_TYPE_IP_VOD_ID				0x61
#define XLOCATOR_TYPE_IP_VOD_URI			0x62
#endif

/* Set the reserved field in the MW_EVENT_REF to indicate XSI Request */
#define XLOCATOR_FLAGS_NONE				0x00
#define XLOCATOR_FLAGS_XSI_SI_REQUEST	0x01
#define XLOCATOR_FLAGS_XSI_REQUEST_PLUS_TUNE_EPGDS	0x02

/* Subtitle playback needed defines */
#define TELETEXT_SUBTITLE_PAGE_TYPE 0x10
#define TELETEXT_SUBTITLE_FOR_HEARING_IMPAIRED_PAGE_TYPE 0x28
#define TELETEXT_SUBTITLE_PAGE_MAX_LENGTH	2048 /* 2KB */

#endif /* TV_CORE_H */


#endif /* !ENABLE_XTV6_SUPPORT */

