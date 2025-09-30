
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
#ifdef __ocod__
#include "opentv.h"
#else
#include "opentvx.h"
#endif

#define MAX_DVB_TITLE           (40+1)  /*(MAX_DVB_TEXT+1)*/
#define MAX_DVB_SYNOPSIS        (256+1) /*(MAX_TEXT_NAME+1)*/
#define MAX_DVB_SERVICE_NAME    (40+1)  /*(MAX_DVB_TEXT+1)*/
#define MAX_EVENT_FILE_NAME     (256)

/* generic names for stream data sizes */
#define MW_MAX_EVENT_NAME	MAX_DVB_TITLE
#define MW_MAX_EVENT_SYNOPSIS	MAX_DVB_SYNOPSIS

#define MW_MAX_PURCHASE_DATA_SIZE   (300)

#define SIZEOF_PRICE_STR        (12)

#define DECODER_DEFAULT_ID (0)

/* definitions related to number of H/W resources - 2 decoders and 4 tuners in DD platform */
#define MW_MAX_DECODERS         1 /* max connected decoders */
#define MW_DECODER_ID_ILLEGAL   0xFFFFFFFF
#define MW_MAX_TUNERS           2 /* max connected tuners */
#define MW_TUNER_ID_ILLEGAL     0xFFFFFFFF

#define MW_MAX_PENDING_XCONNECTIONS 1 /* max pending xconnection configure requests on a resource */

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
   XUCHAR   rating;                     /* event rating. */
   XUCHAR   genre;
   XUCHAR   title[MAX_DVB_TITLE];       /* name of programme */
   XUCHAR	ca_flags;
   XSTREAM_TRANSPORT_TYPE  transport_type; /* stream transport type */
   XSTREAM_SYSTEM_TYPE     system_type;  /* system type */
   XSTREAM_ENCODING_TYPE   encoding_type;  /* encoding type */
   XSTREAM_DEFINITION_TYPE definition_type;  /* definition type */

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
    XUCHAR              event_description[MAX_DVB_SYNOPSIS];
    XBOOL               is_formula_one_event;
    XBOOL               is_purchase_info_valid;
    MW_PURCHASE_INFO    event_purchase_info;
} MW_EXTENDED_PRIVATE_DATA;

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

typedef struct MW_STREAM_COMPONENT_REF_
{
	XSTREAM_TYPE			stream_type;		/* type of stream */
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
 MW_STREAM_COMPONENT_DATA
     The following describes MW specific stream component data.
 ***************************************************************/
typedef struct MW_STREAM_COMPONENT_DATA_
{
	XSTREAM_TYPE			stream_type; /* type of stream */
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
typedef struct MW_XLOCATOR_INFO_ {
	XULONG internal_type;
} MW_XLOCATOR_INFO;

 /***************************************************************
 MW_EVENT_REF
     The following describes MW specific event reference.
 ***************************************************************/
typedef struct MW_EVENT_REF_ {
	struct SERVICE_REF {
		XUSHORT channel_key;
		XUSHORT svl_id;
        XUSHORT reserved;
	} service_ref;
	XUSHORT event_id;
} MW_EVENT_REF;

/***************************************************************
 XLOCATOR_EVENT (D)
***************************************************************/
struct XLOCATOR_EVENT_
{
    XUCHAR  tag;
    XUCHAR  event_id[2];
    XUCHAR  channel_key[2];
    XUCHAR  service_list_id[2];
};
typedef struct XLOCATOR_EVENT_		XLOCATOR_EVENT;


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

/***************************************************************
 XLOCATOR_NULL
***************************************************************/
struct XLOCATOR_NULL_
{
    XUCHAR  tag;
};
typedef struct XLOCATOR_NULL_		XLOCATOR_NULL;

/***************************************************************
 XLOCATOR
    The Locator structure is stored by the PSC, but only
 interpreted by the TVCore and the EPG.
***************************************************************/
struct XLOCATOR_
{
    union XLOCATOR_UNION_
    {
        struct XLOCATOR_NULL_    _null;
        struct XLOCATOR_EVENT_   event;
        struct XLOCATOR_FILE_    file;
        struct XLOCATOR_DECODER_ decoder;
    } type;
};
typedef struct XLOCATOR_		XLOCATOR;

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

#define XLOCATOR_TYPE_FILE						0x30
#define XLOCATOR_TYPE_FILE_CIRCULAR_TRUNCATE	0x31
#define XLOCATOR_TYPE_FILE_CIRCULAR_APPEND		0x32
#define XLOCATOR_TYPE_FILE_LINEAR_TRUNCATE		0x33
#define XLOCATOR_TYPE_FILE_LINEAR_APPEND		0x34

#define XLOCATOR_TYPE_DECODER					0x40

#define XLOCATOR_TYPE_NULL                      0x50


/* File open modes - Read/Write are determined by how the file is to be used */
#define XFILE_OPEN_MODE_CIRCULAR_TRUNCATE   0x01
#define XFILE_OPEN_MODE_CIRCULAR_APPEND     0x02
#define XFILE_OPEN_MODE_LINEAR_TRUNCATE     0x03
#define XFILE_OPEN_MODE_LINEAR_APPEND       0x04


#endif /* TV_CORE_H */

