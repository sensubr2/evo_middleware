/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
  \Purpose: XTV services common types - for 3rd parties and internal
\*****************************************************************************/

#ifndef _INC_XTVTYPES
#define _INC_XTVTYPES

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdint.h>

/* project include files */

/* See end of file for include of xi64api.h */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*---------------------------------------------------
   General Definitions main page
   --------------------------------------------------*/
/** @defgroup xtv_general_defs General XTV Services Definitions */
/** @ingroup xtv_general_defs
 	@defgroup xtv_error_codes XTV error codes
*/
/** @ingroup xtv_general_defs
 	@defgroup xtv_64_api XTV 64-bit manipulation API
*/

/*****************************************************************************/
/** @addtogroup xtv_general_defs */
/* @{ */
/* public, package and private functions prefix */
#define PUBFUNC
/*!< @brief  public function */
#define PKGFUNC
/*!< @brief  package function - no way in standard C to specify "package only" visibility during compilation */
#define PRVFUNC static
/*!< @brief  private function */

/* function in and out parameters prefix */
#define _in_
/*!< @brief  in parameter to a function */
#define _out_
/*!< @brief  out parameter to a function */
#define _in_out_
/*!< @brief  in-out parameter to a function */

#define HOUR_PER_DAY    (24)    /*!< @brief   Number of hours per day. */
#define MIN_PER_HOUR    (60)    /*!< @brief   Number of minutes per hour. */
#define SEC_PER_MIN     (60)    /*!< @brief   Number of seconds per minute. */
#define MILI_PER_SEC    (1000)  /*!< @brief   Number of milliseconds per second. */

#define MILI_PER_DAY (MILI_PER_SEC * SEC_PER_MIN * MIN_PER_HOUR * HOUR_PER_DAY) /*!< @brief   Number of milliseconds per day. */
#define MILI_PER_HOUR (MILI_PER_SEC * SEC_PER_MIN * MIN_PER_HOUR)  /*!< @brief   Number of milliseconds per hour. */
#define MILI_PER_MIN (MILI_PER_SEC * SEC_PER_MIN)   /*!< @brief   Number of milliseconds per minute. */

#define SEC_PER_DAY (SEC_PER_MIN * MIN_PER_HOUR * HOUR_PER_DAY) /*!< @brief   Number of seconds per day. */
#define SEC_PER_HOUR (SEC_PER_MIN * MIN_PER_HOUR) /*!< @brief   Number of seconds per hour. */

#define BIT_PER_BYTE (8)   /*!< @brief   Number of bits per byte. */
#define BYTE_PER_KILO_BYTE (1024)  /*!< @brief   Number of bytes per kilobyte. */
#define KILO_BYTE_PER_MEGA (1024)  /*!< @brief   Number of kilobytes per megabyte. */

#define BYTE_PER_MEGA (BYTE_PER_KILO_BYTE * KILO_BYTE_PER_MEGA)   /*!< @brief   Number of bytes per megabyte. */
#define BIT_PER_KILO_BYTE (BIT_PER_BYTE*BYTE_PER_KILO_BYTE)  /*!< @brief   Number of bits per kilobyte. */
#define BIT_PER_MEGA (BIT_PER_BYTE * BYTE_PER_KILO_BYTE * KILO_BYTE_PER_MEGA)  /*!< @brief   Number of bits per megabyte. */

#define XTV_DISK_LABEL_LENGTH 13 /* size of disk label + null terminator */

/*****************************************************************************/
/* basic types */

#ifndef XNULL
#define XNULL ((void *)0)   /*!< @brief Null pointer value */
#endif

typedef   signed char    XCHAR;      /*!< @brief Signed    8 bit quantity  */
typedef unsigned char    XUCHAR;     /*!< @brief Unsigned  8 bit quantity  */
typedef   signed short   XSHORT;     /*!< @brief Signed   16 bit quantity  */
typedef unsigned short   XUSHORT;    /*!< @brief Unsigned 16 bit quantity  */
typedef   signed long    XLONG;      /*!< @brief Signed   32 bit quantity  */
typedef unsigned long    XULONG;     /*!< @brief Unsigned 32 bit quantity  */

/** @brief boolean type */
typedef enum xbool
{
    XFALSE = 0,    /*!< @brief FALSE */
    XTRUE  = 1     /*!< @brief TRUE */
} XBOOL;

/** @brief cast any "true" or "false" value into a valid XBOOL */
#define I2XBOOL(x) ((x) ? XTRUE : XFALSE)
/** @brief Return a string matching the XBOOL value. */
#define XBOOL_TO_STRING(x)    ((x)==XTRUE?"XTRUE":(x)==XFALSE?"XFALSE":"???")

/** @brief Null-terminated string {SIZENULL}*/
typedef XUCHAR*     XSTRING           /* \XRPC_T SIZENULL */ ;

/** @brief General handle */
typedef  XULONG             XHANDLE;

/** @brief Pointer to character information and the length of the character information. This structure enables transferring data
  which is not a null-terminated string between functions.  */
typedef struct XDATA_
{
    XUCHAR  *data              /* \XRPC IN OUT SIZECONST(15) SIZENULL */ ;  /*!< @brief The data buffer {SIZEPARAM(length) SIZECONST(64 * 1024)} */
    XUSHORT length; /*!< @brief The length of the data buffer */
} XDATA;

/** @brief Pointer to constant character information and the length of the character information. This structure enables transferring data
  which is not a null-terminated string between functions.  */
typedef struct XCDATA_
{
    const XUCHAR  *data       /* \XRPC IN OUT SIZECONST(15) SIZENULL */ ; /*!< @brief The data buffer  {SIZEPARAM(length) SIZECONST(64 * 1024)}*/
    XUSHORT length; /*!< @brief The length of the data buffer */
} XCDATA;

typedef struct XBIGDATA_
{
	XUCHAR  *data;
	XULONG length;
} XBIGDATA;


/** @brief Structure that defines the time in the system. */
typedef struct XTIME_
{
    XULONG time;    /*!< @brief The standard ANSI time in seconds (from Jan 1970) */
    XULONG milli;   /*!< @brief The number of milliseconds, if the TOD clock supports it, 0 otherwise.*/
} XTIME;

#define XTIME_NULL  {0,0} /*!< @brief Null value for #XTIME */
#define XTIME_ZERO	{0,0} /*!< @brief Zero value for #XTIME - should always be {0,0} */

/** @brief Duration of a specific time interval, in milliseconds */
typedef XLONG       XDURATION;

#define XDURATION_NULL  (0)         /*!< @brief Null value for #XDURATION*/

#define XDURATION_MAX   (0x7FFFFFFF) /*!< @brief Maximum duration value */



/** @brief File position that a given offset is relative to */
typedef enum XPOSITION_OFFSET_
{
    XPOSITION_OFFSET_START=0,   /*!< @brief Relative to file start */
    XPOSITION_OFFSET_END,   /*!< @brief Relative to file end */
    XPOSITION_OFFSET_CURRENT    /*!< @brief Relative to current position */
} XPOSITION_OFFSET;


/** @brief Playback file EOF types */
typedef enum XEOF_POSITION_
{
    XEOF_POSITION_BEGIN= 0,             /*!< @brief Playback has reached the beginning of the file. */
    XEOF_POSITION_END,                   /*!< @brief Playback has reached the end of the file. */
    XEOF_POSITION_SERVER_BUFFER_DEPTH_EXPIRED,	/*!< @brief introduced for OTT live pause expiry*/
    XEOF_POSITION_NETWORK_TIMEOUT,	/*!< @brief MR-DVR: Playback reached end of buffer due to network bandwidth issue at client side*/
    XEOF_POSITION_BUFFER_UNDERFLOW, /*!< @brief introduced for abr vod to indicate buffer underflow*/
    XEOF_POSITION_UNDERFLOW_RECOVERED  /*!< @brief introduced for abr vod to indicate recovery after buffer underflow*/
} XEOF_POSITION;


/** @brief Xconnection stop mode */
typedef enum XSTOP_MODE_
{
    XSTOP_MODE_DEFAULT=0, /*!< @brief The default stop mode, defined per project */
    XSTOP_MODE_FREEZE,   /*!< @brief Freeze the last frame */
    XSTOP_MODE_BLACK,     /*!< @brief Turn the screen to black */
    XSTOP_MODE_INVALID     /*!< @brief Invalid value (in the middle of the enum for b/w compatibility) */
} XSTOP_MODE;

typedef enum XDECODER_TYPE_
{
    XDECODER_TYPE_DEFAULT, /* default value for existing decoders */
    XDECODER_TYPE_4K,
 } XDECODER_TYPE;

/* languages data length */
#define XLANGUAGES_MAX_LEN  (15) /*!< @brief Maximum length of language list */

/** @brief resource type flags */
typedef enum _F_XRESOURCE_TYPE
{
	F_XRESOURCE_TYPE_NONE = 0x0,   	/*!< @brief   Dummy illegal value */
	F_XRESOURCE_TYPE_TUNER = 0x01, /*!< @brief Tuner-type resource */
	F_XRESOURCE_TYPE_DISK = 0x02, /*!< @brief Hard-disk type resource */
	F_XRESOURCE_TYPE_NETWORK = 0x04 /*!< @brief Network type resource */
} F_XRESOURCE_TYPE;

/** @brief Bitwise OR of the #F_XRESOURCE_TYPE values */
typedef XULONG XRESOURCE_TYPE_BITMASK;


/*****************************************************************************/
/* XCONNECTION */

/** @brief Uniquely identifies a stream path between a source and destination for broadcasting,
										   recording, and playback. For example, the xconnection streams from the tuner to the
										   disk when recording. */
typedef  XULONG             XCONNECTION;

#define XCONNECTION_INVALID     (0L) /*!< @brief Invalid #XCONNECTION value */

/** @brief Defines a hard-coded stream path in the STB. An #XCONNECTION is actually a specifc session of it. */
/* connection id */
/* If this enum has changed please correct type2str.c file */
typedef enum XCONNID_
{
    E_XCONNID_UNDEF=0, 	/*!< @brief   Dummy illegal value */
    E_XCONNID_T1_LIVE1=501, 	/*!< @brief  Live display from tuner 1 to decoder 1*/
    E_XCONNID_T2_LIVE1=502 ,      	/*!< @brief  Live display from tuner 2 to decoder 1*/
    E_XCONNID_T1_RECORD=503,    	/*!< @brief  Record from tuner 1 to disk */
    E_XCONNID_T2_RECORD=504,    	/*!< @brief  Record from tuner 2 to disk */
    E_XCONNID_PLAY1=505,          	/*!< @brief  Play from disk to decoder 1 */
    E_XCONNID_T3_LIVE1=506,    	/*!< @brief  Live display from tuner 3 to decoder 1*/
    E_XCONNID_T4_LIVE1=507,        	/*!< @brief  Live display from tuner 4 to decoder 1*/
    E_XCONNID_T1_LIVE2=508,    	/*!< @brief  Live display from tuner 1 to decoder 2*/
    E_XCONNID_T2_LIVE2=509,        	/*!< @brief  Live display from tuner 2 to decoder 2*/
    E_XCONNID_T3_LIVE2=510,    	/*!< @brief  Live display from tuner 3 to decoder 2*/
    E_XCONNID_T4_LIVE2=511,        	/*!< @brief  Live display from tuner 4 to decoder 2*/
    E_XCONNID_T3_RECORD=512,    	/*!< @brief  Record from tuner 3 to disk */
    E_XCONNID_T4_RECORD=513,    	/*!< @brief  Record from tuner 4 to disk */
    E_XCONNID_PLAY2 = 514,          	/*!< @brief  Play from disk to decoder 2 */
    E_XCONNID_VOD_PLAY1 = 515,        /*!<  @brief  Play from IP to decoder 1 */
	E_XCONNID_VOD_PLAY2 = 516,		/*!<  @brief  Play from IP to decoder 2 */
    E_XCONNID_T1_DTUNE = 517,    	/*!< @brief  Data tuning from tuner 1 */
    E_XCONNID_T2_DTUNE = 518,    	/*!< @brief  Data tuning from tuner 2 */
    E_XCONNID_T3_DTUNE = 519,    	/*!< @brief  Data tuning from tuner 3 */
    E_XCONNID_T4_DTUNE = 520,    	/*!< @brief  Data tuning from tuner 4 */
    E_XCONNID_OTT_ABR1_RECORD = 521, /*!< @brief  Record from ABR tuner 1 to disk */
    E_XCONNID_OTT_ABR1_LIVE1 = 522, /*!< @brief  Live display from ABR tuner 1 to decoder 1*/
    E_XCONNID_AD_PLAY1 = 523,
    E_XCONNID_ABR_VOD_PLAY=524,
    E_XCONNID_CONTENT_STREAMING=525,/*!< @brief for recorded content streaming*/

    E_XCONNID_T1_LIVE2_STREAMING, /* Live Streaming using tuner 1, decoder 2 */
    E_XCONNID_T2_LIVE2_STREAMING, /* Live Streaming using tuner 2, decoder 2 */
    E_XCONNID_T3_LIVE2_STREAMING, /* Live Streaming using tuner 3, decoder 2 */
    E_XCONNID_T4_LIVE2_STREAMING, /* Live Streaming using tuner 4, decoder 2 */
    E_XCONNID_T5_LIVE2_STREAMING, /* Live Streaming using tuner 5, decoder 2 */
    E_XCONNID_T6_LIVE2_STREAMING, /* Live Streaming using tuner 6, decoder 2 */
    E_XCONNID_T1_LIVE3_STREAMING, /* Live Streaming using tuner 1, decoder 3 */
    E_XCONNID_T2_LIVE3_STREAMING, /* Live Streaming using tuner 2, decoder 3 */
    E_XCONNID_T3_LIVE3_STREAMING, /* Live Streaming using tuner 3, decoder 3 */
    E_XCONNID_T4_LIVE3_STREAMING, /* Live Streaming using tuner 4, decoder 3 */
    E_XCONNID_T5_LIVE3_STREAMING, /* Live Streaming using tuner 5, decoder 3 */
    E_XCONNID_T6_LIVE3_STREAMING, /* Live Streaming using tuner 6, decoder 3 */
    E_XCONNID_TRANSCODING,/*!< @brief for transcoding*/
    E_XCONNID_TRANSFER,/*!< @brief for transfers*/
    E_XCONNID_HTTPPLAY, /* Stream from Media Gateway */
    E_XCONNID_LIVEHTTP, /* Live Streaming to IP Client */
    E_XCONNID_T1_LIVEHTTP = E_XCONNID_LIVEHTTP, /* Live Streaming using tuner 1 to IP Client */
    E_XCONNID_T2_LIVEHTTP, /* Live Streaming using tuner 2 to IP Client */
    E_XCONNID_T3_LIVEHTTP, /* Live Streaming using tuner 3 to IP Client */
    E_XCONNID_T4_LIVEHTTP, /* Live Streaming using tuner 4 to IP Client */
    E_XCONNID_T5_LIVEHTTP, /* Live Streaming using tuner 5 to IP Client */
    E_XCONNID_T6_LIVEHTTP, /* Live Streaming using tuner 6 to IP Client */
    E_XCONNID_T7_LIVEHTTP, /* Live Streaming using tuner 7 to IP Client */
    E_XCONNID_T8_LIVEHTTP, /* Live Streaming using tuner 8 to IP Client */
    E_XCONNID_T9_LIVEHTTP, /* Live Streaming using tuner 9 to IP Client */
    E_XCONNID_T10_LIVEHTTP, /* Live Streaming using tuner 10 to IP Client */
    E_XCONNID_T11_LIVEHTTP, /* Live Streaming using tuner 11 to IP Client */
    E_XCONNID_T12_LIVEHTTP, /* Live Streaming using tuner 12 to IP Client */
    E_XCONNID_T13_LIVEHTTP, /* Live Streaming using tuner 13 to IP Client */
    E_XCONNID_T14_LIVEHTTP, /* Live Streaming using tuner 14 to IP Client */
    E_XCONNID_T15_LIVEHTTP, /* Live Streaming using tuner 15 to IP Client */
    E_XCONNID_T16_LIVEHTTP, /* Live Streaming using tuner 16 to IP Client */
    E_XCONNID_ABR_CONT_PLAY,
    E_XCONNID_LIVE_TO_HORIZONTAL, /* Live Streaming to Horizontal Device (Companion Device) */
    E_XCONNID_PLAY_TO_HORIZONTAL, /* Recorded Content Streaming to Horizontal Device (Companion Device) */
    E_XCONNID_PLAY_TO_VERTICAL, /* Recorded Content Streaming to Vertical Device (IPC) */
    E_XCONNID_LDAI_SCD,           /* Smart Content Delivery for Linear Dynamic Ad Insertion */
    E_XCONNID_USB_CAM,
    E_XCONNID_LAST
} XCONNID;

/* Backwards Compatibility: */
#define XCONNID_T1_LIVE  	E_XCONNID_T1_LIVE1
#define XCONNID_T2_LIVE  	E_XCONNID_T2_LIVE1
#define XCONNID_T1_RECORD  E_XCONNID_T1_RECORD
#define XCONNID_T2_RECORD  E_XCONNID_T2_RECORD
#define XCONNID_PLAY1	E_XCONNID_PLAY1
#define XCONND_ID_T1_USBCAM_LIVE  E_XCONNID_USB_CAM

typedef enum XCON_TYPE {
 XCON_TYPE_UNDEFINED = 0,
 XCON_TYPE_LOCAL_RECORD,   /* regular record */
 XCON_TYPE_LOCAL_BDL_RECORD, /* BDL record */

 XCON_TYPE_LAST
} XCON_TYPE;

/*****************************************************************************/
/* XSTREAM - broadcast system type, transport type, encoding type ...         */

/** @brief Stream transport type */
typedef enum XSTREAM_TRANSPORT_TYPE_
{
    XSTREAM_TRANSPORT_TYPE_UNDEF = 0,  	/*!< @brief   Dummy illegal value */

    XSTREAM_TRANSPORT_TYPE_MPEG2,  /*!< @brief MPEG-2 ISO-13818-1 aka ITU-T H.222.0 */
    XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY,  /*!< @brief DIRECTV legacy systems (DSS) */
    XSTREAM_TRANSPORT_TYPE_LAST /* dummy - last enum value */
} XSTREAM_TRANSPORT_TYPE;

/** @brief Stream broadcast system type */
typedef enum XSTREAM_SYSTEM_TYPE_
{
    XSTREAM_SYSTEM_TYPE_UNDEF = 0,  	/*!< @brief   Dummy illegal value */

    XSTREAM_SYSTEM_TYPE_ATSC,  /*!< @brief ATSC */
    XSTREAM_SYSTEM_TYPE_DVB,  /*!< @brief Pure DVB System (modulation, tables, encoding) */
    XSTREAM_SYSTEM_TYPE_DTV_LEGACY,  /*!< @brief DIRECTV legacy system (DSS) */
    XSTREAM_SYSTEM_TYPE_DTV_A3,  /*!< @brief DIRECTV A3 */

    XSTREAM_SYSTEM_TYPE_LAST /* dummy - last enum value */
} XSTREAM_SYSTEM_TYPE;

/** @brief Stream component (elementary stream) encoding type */
typedef enum XSTREAM_ENCODING_TYPE_
{
    XSTREAM_ENCODING_TYPE_UNDEF = 0,    	/*!< @brief   Dummy illegal value */

    /* video encoding types */
    XSTREAM_ENCODING_TYPE_VIDEO_ISO_11172_2 = 1,  /*!< @brief MPEG-1 ISO-11172-2 video */
    XSTREAM_ENCODING_TYPE_VIDEO_H262 = 2,  /*!< @brief MPEG-2 ISO-13818-2 aka ITU-T H.262 video */
    XSTREAM_ENCODING_TYPE_VIDEO_H264 = 3,  /*!< @brief MPEG-4 ISO/IEC 14496-10 part 10 AVC aka ITU-T H.264 video */
    XSTREAM_ENCODING_TYPE_VIDEO_H265 = 4,  /*!< @brief  ISO/IEC 23008-2 MPEG-H Part 2 and ITU-T H.265 */
    /* audio encoding types */
    XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3 = 64,  /*!< @brief MPEG-1 ISO-11172-3 audio */
    XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3 = 65,  /*!< @brief MPEG-2 ISO-13818-3 audio */
    XSTREAM_ENCODING_TYPE_AUDIO_AAC = 66,  /*!< @brief MPEG-2 ISO-13818-7 Advanced Audio Coding audio */
    XSTREAM_ENCODING_TYPE_AUDIO_AC3 = 67,  /*!< @brief ATSC Standard Digital Audio Compression Rev. A aka AC3 */
    XSTREAM_ENCODING_TYPE_AUDIO_EAC3 = 68,  /*!< @brief ATSC Enhanced Standard Digital Audio Compression Rev. B aka E-AC3 */

        /* subtitle encoding types */
    XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_743 = 129,  /*!< @brief DVB Subtitles */
    XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_706 = 130,  /*!< @brief DVB TELETEXT */

    XSTREAM_ENCODING_TYPE_LAST /* dummy - last enum value */
} XSTREAM_ENCODING_TYPE;

/** @brief Stream component (elementary stream) definition type */
typedef enum XSTREAM_DEFINITION_TYPE_
{
    XSTREAM_DEFINITION_TYPE_UNDEF = 0,  	/*!< @brief   Dummy illegal value */

    XSTREAM_DEFINITION_TYPE_VIDEO_SD, /*!< @brief "Standard" definition video */
    XSTREAM_DEFINITION_TYPE_VIDEO_HD, /*!< @brief "High" definition video */
    XSTREAM_DEFINITION_TYPE_VIDEO_3D,
    XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K,         /*!< @brief "HEVC" 4K definition video  */
    XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10,      /*!< @brief "HEVC" HDR10 definition video  */
    XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS, /*!< @brief "HEVC" HDR10+ definition video  */
    XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG,        /*!< @brief "HEVC" HLG definition video  */

    /* TBD define other stream definitions - e.g. audio ? */
    /* XSTREAM_DEFINITION_TYPE_AUDIO_xxx,  X definition audio */

    XSTREAM_DEFINITION_TYPE_LAST /* dummy - last enum value */
} XSTREAM_DEFINITION_TYPE;

typedef enum _XPARTITION_TYPE {
    E_XPARTITION_TYPE_UNDEF = 0,
    E_XPARTITION_TYPE_DATA_ONLY,
    E_XPARTITION_TYPE_STREAM_AND_DATA,
    E_XPARTITION_TYPE_LAST
} XPARTITON_TYPE;

/*Front end type enum introduced during Viasat_OTT*/
typedef enum _XFRONTEND_TYPE {
    XCABLE_FRONTEND = 0,
    XSATELLITE_FRONTEND,
    XIP_FRONTEND,
    XHTTP_FRONTEND,  /* used for ABR xconnections*/
    XTERRESTRIAL_FRONTEND,
    XISDBT_FRONTEND, /* used for ISDB-T frontend type*/
    XMEMORY_FRONTEND, /*Mediashare & HTTP TS & non-TS xconnections*/
    XLAST_FRONTEND,
    XINVALID_FRONTEND = 0xFF
}XFRONTEND_TYPE;

/*Front end type Pref Level enum introduced during Astro*/
typedef enum _XFRONTEND_TYPE_PREF_LEVEL {
    XFRONTEND_TYPE_PREF_LEVEL_PRIMARY = 0,
    XFRONTEND_TYPE_PREF_LEVEL_SECONDARY,
    XFRONTEND_TYPE_INVALID = 0xFF
}XFRONTEND_TYPE_PREF_LEVEL;


typedef struct _HFECM_TYPE
{
	XUCHAR *data;
	XUSHORT length;
}HFECM_TYPE;

typedef struct _physical_content_id_
{
	XUCHAR  *physical_content_identifier;
	XUSHORT length;
}PHYSICAL_CONTENT_ID;

/** @brief content encryption definition type */
typedef enum _XCONTENT_ENCRYPTION_TYPE_
{
    XCONTENT_ENCRYPTION_TYPE_UNDEF = 0,  	/*!< @brief   Dummy illegal value */

    XCONTENT_ENCRYPTION_TYPE_CA, /*!< @brief "CA encryption type" */
    XCONTENT_ENCRYPTION_TYPE_DRM, /*"DRM encryption type"*/
    XCONTENT_ENCRYPTION_TYPE_LAST /* dummy - last enum value */
} XCONTENT_ENCRYPTION_TYPE;

/** @brief content CA decoding status*/
typedef enum _XDECODING_CA_STATUS_
{
    XDECODING_CA_STATUS_UNDEF = 0,       /*Dummy illegal value */
    XDECODING_CA_STATUS_NOT_AUTHORISED,  /*CA Decoding status Unauthorised */
    XDECODING_CA_STATUS_AUTHORISED,      /*CA Decoding status authorised */
    XDECODING_CA_STATUS_LAST             /*Dummy last enum value */
} XDECODING_CA_STATUS;

/* @} */

/** @addtogroup xtv_error_codes */
/* @{ */

/*****************************************************************************/
/* Pls update function TYPE2STR_XStatus( ... ) if this section changed! */

typedef XUSHORT				XSTATUS;   /*!< @brief XSTATUS - Standard return status. Value can be either #XSTATUS_OK upon success or other values in case of failure. */


typedef XULONG              XLSTATUS; /*!< @brief Long return status */


/*! General purpose XSTATUS values */

#define XSTATUS_OK          ((XSTATUS)(0))      /*!< @brief Success */
#define XSTATUS_ERROR       ((XSTATUS)(1))      /*!< @brief The function failed. */
#define XSTATUS_PARAM_ERROR     ((XSTATUS)(2))      /*!< @brief The function failed due to a parameter error. */
#define XSTATUS_IN_USE          ((XSTATUS)(3))      /*!< @brief The required resources for running this function are in use (e.g., the
													XConnection that has been requested for configuration is pending). */
#define XSTATUS_NOT_AVAILABLE   ((XSTATUS)(4))      /*!< @brief The function failed since some required resources are not yet available in the STB. */
#define XSTATUS_DISK_FULL       ((XSTATUS)(5))      /*!< @brief The function failed since the disk was full. */
#define XSTATUS_ASYNCHRONOUS    ((XSTATUS)(6))      /*!< @brief The function execution is asynchronous; its status is currently unknown,
													since a corresponding notify function has not been called yet. When the
												  	status is known, the notification will be called to report the result of the
												  	function.  */
#define XSTATUS_ALREADY_EXIST    ((XSTATUS)(7))      /*!< @brief The function failed to create an entity because this entity already exists. */
#define XSTATUS_NOT_INITIALIZED  ((XSTATUS)(10))        /*!< @brief The function failed because data requested was not yet initialized. */
#define XSTATUS_POWER_STATE_NOT_READY  ((XSTATUS)(11))  /*!< @brief The function failed because a device is not in power-on mode.*/


/* X_OK is defined in unistd.h also. So removed the #ifndef check for this. MSCQ 1260911.*/
#ifdef X_OK
#undef X_OK
#endif
#define X_OK		XSTATUS_OK
#define X_ERROR		XSTATUS_ERROR


/* DEPRECATED - do not use the WARN macro - only the error one. */
#define X_WARN_CREATE(mod,num,txt)      ((XSTATUS) (((XSTATUS) (((XSTATUS) (((XSTATUS) mod) & 0x007fu)) << 8)) | (((XSTATUS) num) & 0x00ffu) ) )
/*!< @brief XSTATUS warning/error creation
  																							parameters:
																							mod - ID of component generating Warning/Error
																							num - Specific error code.
																							txt - Error description
																							*/
#define X_ERR_CREATE(mod,num,txt)       ((XSTATUS) (0x8000u | X_WARN_CREATE(mod,num,txt)) )
/*!< @brief XSTATUS warning/error creation
  																							parameters:
																							mod - ID of component generating Warning/Error
																							num - Specific error code.
																							txt - Error description
																							*/


/* XSTATUS warning/error and module information retrieving macros */
#define X_GET_MODULE(s)					((s>>8) & 0x7f)  /*!< @brief Obtain the module code from an #XSTATUS code. */


/* @} */

/** @addtogroup xtv_general_defs */
/* @{ */

/*****************************************************************************/
/* General bit set macros */

#define  X_IS_BIT_SET(val,off)   (((val)&(1U<<(off)))!=0)  /*!< @brief Check bit at offset within a bitmask value. */

#define  X_SET_BIT(val,off)     {(val)|=(1U<<(off));}       /*!< @brief Set bit at offset within a bitmask value. */

#define  X_CLR_BIT(val,off)     {(val)&=~(1U<<(off));}    /*!< @brief Clear bit at offset within a bitmask value. */


/* @} */

/** @addtogroup xtv_64_api */
/* @{ */

/* For backwards compatibility. Included at the end because it depends on xtvtypes definitions. */
#include "xi64api.h"

/* @} */

#ifdef __cplusplus
}
#endif

#endif /* _INC_XTVTYPES */

