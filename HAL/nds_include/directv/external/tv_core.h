/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DirecTV Core
*  Task/Module Name    :  XTV Support (Core) (XtvSupt)
*  File Name           :  tv_core.h
*  Author              :  Peter Gibbs
*  Originated          :  02-02-04
*
*  Description         :  This file contains the structures used by the TV-Core
*                      :  vendor for storing Private Data.
*
*                      :  Note. Common XTV types are defined in xtvtypes.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.34  $$Author:   cerqueia  $$Date:   May 04 2007 11:06:14  $
******************************************************************************/

#ifndef TV_CORE_H
#define TV_CORE_H

#define NO_UCRID            (0xFFFFFFFD)    /* UCRID used for EPSN series */

#define MW_XPUSH_MAX_TODO_PROGRAMS       (100)
#define MW_XPUSH_MAX_PUSH_PROGRAMS       (50)
#define MW_XPUSH_CRID_EXPIRE_DATE_NEVER  (0)
#define MW_CRID_BUF_SIZE                 (256 + 1)
#define MW_MAX_PRIORITIZER_PROGRAMS      (50) 

/***************************************************************
 Array sizes and offsets etc
 ***************************************************************/

#define MW_CAT_VERSION_VALUE          (1)
#define MW_CAT_VERSION_OFFSET         (0)
#define MW_CAT_LENGTH_OFFSET          (1)
#define MW_CAT_DATA_OFFSET            (2)

#define MW_CREDIT_NAME_VERSION_VALUE        (1)
#define MW_CREDIT_NAME_VERSION_OFFSET       (0)
#define MW_CREDIT_NAME_LENGTH_OFFSET        (1)
#define MW_CREDIT_NAME_DATA_OFFSET          (2)


/* string lengths include C string null terminator */
#define MW_MAX_EVENT_NAME             (64)    
#define MW_MAX_EVENT_SYNOPSIS         (256)
#define MW_MAX_SERVICE_NAME           (32)
#define MW_MAX_EVENT_FILE_NAME        (256)


#define MW_MAX_SERIES_ID_SIZE         (6)


#define MW_MAX_CATEGORIES             (16)

#define MW_CATEGORY_SIZE              (2)     /* size -> uimsbf
                                                 each pair of bytes contains a
                                                 category_label_index.
                                                 The indices are stored big-endian,
                                                 the first byte of each pair contains
                                                 the high order of the category_label_index */

#define MW_MAX_CATEGORY_DATA          (MW_CAT_DATA_OFFSET+(MW_CATEGORY_SIZE*MW_MAX_CATEGORIES))
#define MW_MAX_CREDIT_NAMES           (32)

#define MW_CREDIT_NAME_SIZE           (4)    /* size -> uimsbf
                                                each quadruple of bytes contain 2 bytes
                                                of name_system_entry, followed by a 2 byte
                                                reference into the Credit Name Database.
                                                The values are stored big-endian,
                                                the first byte of each pair contains
                                                the high order byte of the data */


#define MW_MAX_CREDIT_NAME_DATA       (MW_CREDIT_NAME_DATA_OFFSET+(MW_CREDIT_NAME_SIZE*MW_MAX_CREDIT_NAMES))


/* PIPs storage */
#define MW_PIP_VERSION_SIZE	          (1)
#define MW_PURCHASE_INFO_VERSION_0    (0x00)  /* Current version of pips, in case we change they way it's stored */
#define MW_PIP_NUMB_PIPS_SIZE	      (1)
#define MW_PIP_ID_SIZE		          (4)     /* uimsbf */
#define MW_PIP_PACKET_SIZE            (127)
#define MW_MAX_PIP_PACKETS       	  (8)
#define MW_MAX_PIPS_DATA		      (MW_PIP_VERSION_SIZE + MW_PIP_NUMB_PIPS_SIZE + ((MW_PIP_ID_SIZE + MW_PIP_PACKET_SIZE) * MW_MAX_PIP_PACKETS))


#define MW_SIZEOF_PRICE_STR           (12)

/* ratings flags */
#define MW_RATING_FANTASY_VIOLENCE         (0x00000001) /* Fantasy  - applies to children rating */
#define MW_RATING_SEXUALLY_SUGGESTIVE      (0x00000002) /* Dialog   - applies to tv rating       */
#define MW_RATING_ADULT_LANGUAGE           (0x00000004) /* Language - applies to tv rating       */
#define MW_RATING_SEXUAL_SITUATIONS        (0x00000008) /* Sex      - applies to tv rating       */
#define MW_RATING_VIOLENCE                 (0x00000010) /* Violence - applies to tv rating       */

/* interactive application flags */
#define MW_IAPP_AVAILABLE             (0x0001)  /* Application available for this program */ 
#define MW_IAPP_AV_PRIOR              (0x0002)  /* AV components have priority */
#define MW_IAPP_APP_PRIOR             (0x0004)  /* App priority over AV (c.f. PURE_INTERACTIVE) */
#define MW_IAPP_APP_INDEP             (0x0008)  /* App indeppendent of AV - launch even if CA prob with AV */
#define MW_IAPP_NORMAL_ONLY           (0x0010)  /* App should only load (or display invite) if normal installation (check bit set in NVRAM) */
#define MW_IAPP_REC                   (0x0020)  /* App can be recorded or accessed live */
#define MW_IAPP_REC_ONLY              (0x0040)  /* App can be accessed only if fully recorded */
#define MW_IAPP_NON_REC               (0x0080)  /* App cannot be recorded, only accessed live */  


/***************************************************************
 XLOCATOR_EVENT
***************************************************************/
struct XLOCATOR_EVENT
{
    XUCHAR  tag;
    XUCHAR  frequency_index;
    XUSHORT network;
    XULONG  prog_object_id;
    XULONG  channel_object_id;
    XULONG  start_time;        /* bits 31:30 are start_time version. 00 initially.
                                  bits 29:16 are minutes in the day.
                                  bits 15:0 are the date (version 0: mjd) */
};
typedef struct XLOCATOR_EVENT XLOCATOR_EVENT;

/* Invalid Prog Obj Id to be used in manual recordings */
#define MW_MANUAL_RECORDING_PROG_OBJ_ID        0x00000000


/***************************************************************
 XLOCATOR_FILE
***************************************************************/
struct XLOCATOR_FILE
{
    XUCHAR  tag;
    XUCHAR  file_name[MW_MAX_EVENT_FILE_NAME];
};
typedef struct XLOCATOR_FILE XLOCATOR_FILE;

/***************************************************************
 XLOCATOR_DECODER
***************************************************************/
struct XLOCATOR_DECODER
{
    XUCHAR  tag;
    XULONG  decoder_id;
};
typedef struct XLOCATOR_DECODER XLOCATOR_DECODER;

/***************************************************************
 XLOCATOR_NULL
***************************************************************/
struct XLOCATOR_NULL
{
    XUCHAR  tag;
};
typedef struct XLOCATOR_NULL XLOCATOR_NULL;

/***************************************************************
 XLOCATOR
    The Locator structure is stored by the PSC, but only 
  interpreted by the TVCore and the EPG.
***************************************************************/
struct XLOCATOR
{
    union XLOCATOR_UNION
    {
        struct XLOCATOR_EVENT   event;
        struct XLOCATOR_FILE    file;
        struct XLOCATOR_DECODER decoder;
        struct XLOCATOR_NULL    null_locator;
    } type;
};
typedef struct XLOCATOR XLOCATOR;


/* Constant definitions for the types of XLOCATOR */
/* First half byte indicates common types */
/* If event type, second half indicates validity */
/* If file type, second half indicates open mode */

/* #define XLOCATOR_TYPE_UNSPECIFIED            0x00 in xt_t048.h */

/* #define XLOCATOR_TYPE_EVENT_DVB_SI           0x10 in xt_t048.h */
#define XLOCATOR_TYPE_EVENT_DVB_SI_VALID        0x11
#define XLOCATOR_TYPE_EVENT_DVB_SI_INVALID      0x12

/* #define XLOCATOR_TYPE_EVENT_XSI              0x20 in xt_t048.h */

/* #define XLOCATOR_TYPE_FILE                   0x30 in xt_t048.h */
#define XLOCATOR_TYPE_FILE_CIRCULAR_TRUNCATE    0x31
#define XLOCATOR_TYPE_FILE_CIRCULAR_APPEND      0x32
#define XLOCATOR_TYPE_FILE_LINEAR_TRUNCATE      0x33
#define XLOCATOR_TYPE_FILE_LINEAR_APPEND        0x34

/* #define XLOCATOR_TYPE_DECODER                0x40 in xt_t048.h */



/***************************************************************
 MW PPV INFO Structure
     The following structure contains all information needed
  by the EPG to display pricing information
  IMPORTANT.- Java EPG uses only purchase_tag. Rest of information
  is here because it's the only way for the legacy EPG to 
  store that information.
 ***************************************************************/
typedef struct MW_PPV_INFO_
{
   XULONG          rental_duration;                 /* optional eg duration of rental period */
   XULONG          purchase_tag;                    /* purchase identifier */
   XULONG          slot_number;                     /* slot number that purchase is associated with */
   XULONG          start_of_rental;                 /* optional eg time limited started rental period runs out */
   XUCHAR          price_str[MW_SIZEOF_PRICE_STR];  /* full price string with units and value eg "$12.55"*/
   XLOCATOR_EVENT  nvod_ref_locator;                /* the nvod reference event associated with an nvod showing */
} MW_PPV_INFO; 


/***************************************************************
 APPLICATION_PRIVATE_DATA
     The following is private data that belongs to the application and
  should be cached in RAM for quick access.
 ***************************************************************/
typedef struct APPLICATION_PRIVATE_DATA_
{
   XULONG      booking_flags;          /* reminder auto-tune, etc */
   XLONG       last_played_position;   /* last watched position */
   MW_PPV_INFO ppv_info;               /* price, rental dates etc */
} APPLICATION_PRIVATE_DATA;


/***************************************************************
 CACHED_PRIVATE_DATA
     The following private data is cached in RAM for quick
  access and may be filtered and sorted on.
 ***************************************************************/
typedef struct MW_CONTENT_ID_
{
   XULONG id_format;
   XULONG id_type;
   XULONG primary_id_high;
   XULONG primary_id_low;
   XULONG secondary_id_high;
   XULONG secondary_id_low;
} MW_CONTENT_ID;

typedef struct MW_CACHED_PRIVATE_DATA_
{
   XULONG   pseudo_ch;                             /* Channel originally recorded on */
   XULONG   rating;                                /* event rating. */
   XUCHAR   credit_names[MW_MAX_CREDIT_NAME_DATA]; /* Credit Name System entries */
   XUCHAR   categories[MW_MAX_CATEGORY_DATA];      /* Categories  */
   XUCHAR   title[MW_MAX_EVENT_NAME];              /* Showing title - PO/BEO title */
   XULONG   UCRID;                                 /* Root Id of program object */
   XUCHAR   series_id[MW_MAX_SERIES_ID_SIZE];      /* Derived from APG "Content identifier" name label */
   XUCHAR   episode_title[MW_MAX_EVENT_NAME];      /* Episode NSO or NULL string */
   XUSHORT  iapp_flags;                            /* Interactive application flags */ 
   XULONG   pre_roll;                              /* Time to be added at the beginning of the event */
   XULONG   post_roll;                             /* Time to be added at the end of event */
   XBOOL    is_ppv;                                /* ppv indicator in APG program info */
   XBOOL    is_adult;                              /* the event has adult content */
   MW_CONTENT_ID    content_id;                    /* Content ID */
} MW_CACHED_PRIVATE_DATA;         


/***************************************************************
 PURCHASE_INFO
     Structure with Purchase from Disk information.
     PIPs stored in packetized mode. Labels available to unpack them.
 ***************************************************************/
typedef struct MW_PURCHASE_INFO_
{
   XULONG FED;                      /* FED of non-purchased PPV content for purchase from disk */
   XULONG MED;                      /* MED of non-purchased PPV content for purchase from disk */
   XULONG PED;                      /* PIPs exp. date = MED if MED valid
                                                 else = Time Blackout time + [1 day] (if TBO valid)
                                                 else = broadcast time + [1 days] */
   XBOOL is_multi_part;             /* XFALSE if the content is flagged as a singular showing, XTRUE, otherwise */
   XUCHAR pips[MW_MAX_PIPS_DATA];   /* purchase information packets */
} MW_PURCHASE_INFO;


/***************************************************************
 EXTENDED_PRIVATE_DATA
     The following private data is stored on the hard drive
  and cannot be used for filtering or sorting.
 ***************************************************************/

#define MW_MAX_TIER_TABLE_LEN                         88

typedef struct MW_EXTENDED_PRIVATE_DATA_
{
   XUCHAR event_description[MW_MAX_EVENT_SYNOPSIS];          /* synopsis information */
   XUCHAR short_event_description[MW_MAX_EVENT_SYNOPSIS];    /* Shorter synopsis information */
   XUCHAR service_name[MW_MAX_SERVICE_NAME];                 /* Service name originally recorded from */
   XUCHAR cgms;                                              /* Copy Generation Management System */
   XBOOL is_purchase_info_valid;                             /* PSC will overwrite purchase info in Catalog only if this is TRUE */
   MW_PURCHASE_INFO event_purchase_info;                     /* purchase information */
   XUCHAR tier_row[MW_MAX_TIER_TABLE_LEN];                   /* tier table */
   XULONG tier_table_length;                                 /* tier table length */ 
   XULONG tier_table_status;                                 /* tier table status: valid, undefined, etc */
} MW_EXTENDED_PRIVATE_DATA;

#define MW_TIER_TABLE_STATUS_INVALID                  0
#define MW_TIER_TABLE_STATUS_VALID                    1
#define MW_TIER_TABLE_STATUS_UNDEF                    2
#define MW_TIER_TABLE_STATUS_NOT_APPLICABLE           3




/***************************************************************
 MW_EVENT_REF
     Event Reference. 
     Used to create event XLOCATORs.
***************************************************************/
typedef struct MW_EVENT_REF_
{
    XULONG  prog_object_id;
    XULONG  channel_object_id;
    XUCHAR  frequency_index;
    XUSHORT network;
    XTIME   start_time;
} MW_EVENT_REF;


/***************************************************************
 ELEMENTARY STREAM INFORMATION
  Structures to handle elementary stream specific information (pids, etc)
***************************************************************/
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
    MW_XSTREAM_TYPE	stream_type;	/* type of stream */
    XULONG			stream_subtype;	/* TBD -- e.g., for multiple audio */
} MW_STREAM_COMPONENT_REF;

typedef struct MW_STREAM_COMPONENT_DATA_
{
    XUSHORT			stream_pid;		/* PID or SCID */
    /* TBD -- other fields as required */
} MW_STREAM_COMPONENT_DATA;


/***************************************************************
 SEMS handle
***************************************************************/
typedef XULONG MW_SEMS_HANDLE;

#define MW_SEMS_HANDLE_INVALID 0

/***************************************************************
 ALARMS tag
***************************************************************/
typedef void* MW_ALARM_TAG;

#define MW_ALARM_TAG_INVALID 0



/***************************************************************
 UNUSED in Core4.2 based platforms
  This definitions are here just to allow common code in XTV Package
  to be compiled.
***************************************************************/
typedef struct MW_XCONN_INFO_
{
    XULONG unused;
} MW_XCONN_INFO;

typedef struct MW_APPLICATION_DESC_
{
    XULONG unused;
} MW_APPLICATION_DESC;

typedef struct MW_XLOCATOR_INFO_
{
    XULONG unused;
} MW_XLOCATOR_INFO;

typedef struct MW_STREAM_DATA_
{
    XULONG unused;
} MW_STREAM_DATA;

typedef XULONG    MW_IP_VOD_REF;

typedef XULONG    XLOCATOR_IP_VOD;



#endif /* TV_CORE_H */

