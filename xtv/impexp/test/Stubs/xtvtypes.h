/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV services common types - for 3rd parties

  ===========================================================================
  VSS file:    $Workfile: XtvTypes.h $    $Revision: 20 $
  VSS last change:    $Author: Snovogro $    $Date: 1/07/04 15:09 $    $Modtime: 1/07/04 15:07 $

\*****************************************************************************/

#ifndef _INC_XTVTYPES
#define _INC_XTVTYPES

/*****************************************************************************/
/*! \addtogroup general_defs */
/* @{ */
/* public, package and private functions prefix */
#define PUBFUNC /* public function */
#define PKGFUNC /* package function - no way in standard C to specify "package only" visibility during compilation */
#define PRVFUNC static /* private function */

/* function in and out parameters prefix */
#define _in_
#define _out_
#define _in_out_


/*****************************************************************************/
/* basic types */

#ifndef XNULL
#define XNULL ((void *)0)   /*!< Null pointer value */
#endif

typedef   signed char    XCHAR;      /*!< Signed    8 bit quantity  */
typedef unsigned char    XUCHAR;     /*!< Unsigned  8 bit quantity  */
typedef   signed short   XSHORT;     /*!< Signed   16 bit quantity  */
typedef unsigned short   XUSHORT;    /*!< Unsigned 16 bit quantity  */
typedef   signed long    XLONG;      /*!< Signed   32 bit quantity  */
typedef unsigned long    XULONG;     /*!< Unsigned 32 bit quantity  */

/*! boolean type */
typedef enum xbool
{
    XFALSE = 0,    /*!< FALSE */
    XTRUE  = 1     /*!< TRUE */
} XBOOL;

typedef XUCHAR*     XSTRING           /* \XRPC_T SIZENULL */ ; /*!< Null-terminated string */

typedef  XULONG             XHANDLE; /*!< General handle */

/*! Pointer to character information and the length of the character information. This structure enables transferring data
  which is not a null-terminated string between functions.  */
typedef struct XDATA_
{
    XUCHAR  *data              /* \XRPC IN OUT SIZECONST(15) SIZENULL */ ;  /*!< The data buffer */
    XUSHORT length; /*!< The length of the data buffer */
} XDATA;

/*! Pointer to constant character information and the length of the character information. This structure enables transferring data
  which is not a null-terminated string between functions.  */
typedef struct XCDATA_
{
    const XUCHAR  *data       /* \XRPC IN OUT SIZECONST(15) SIZENULL */ ; /*!< The data buffer */
    XUSHORT length; /*!< The length of the data buffer */
} XCDATA;

/*! Structure that defines the time in the system. */
typedef struct XTIME_
{
    XULONG time;    /*!< The standard ANSI time in seconds (from Jan 1970) */
    XULONG milli;   /*!< The number of milliseconds, if the TOD clock supports it, 0 otherwise.*/
} XTIME;

#define XTIME_NULL  {0,0} /*!< Null value for #XTIME */
#define XTIME_ZERO	{0,0} /*!< Zero value for #XTIME - should always be {0,0} */

typedef XLONG       XDURATION;      /*!< Duration of a specific time interval, in milliseconds */

#define XDURATION_NULL  (0)         /*!< Null value for #XDURATION*/

#define XDURATION_MAX   (0x7FFFFFFF)/*!< Maximum duration value */



/*! File position that a given offset is relative to */
typedef enum XPOSITION_OFFSET_
{
    XPOSITION_OFFSET_START=0,   /*!< Relative to file start */
    XPOSITION_OFFSET_END,   /*!< Relative to file end */
    XPOSITION_OFFSET_CURRENT    /*!< Relative to current position */
} XPOSITION_OFFSET;


/*! Playback file EOF types */
typedef enum XEOF_POSITION_
{
    XEOF_POSITION_BEGIN= 0,             /*!< Playback has reached the beginning of the file. */
    XEOF_POSITION_END                   /*!< Playback has reached the end of the file. */
} XEOF_POSITION;


/*! Xconnection stop mode */
typedef enum XSTOP_MODE_
{
    XSTOP_MODE_DEFAULT=0, /*!< The default stop mode, defined per project */
    XSTOP_MODE_FREEZE,   /*!< Freeze the last frame */
    XSTOP_MODE_BLACK     /*!< Turn the screen to black */
} XSTOP_MODE;


/* languages data length */
#define XLANGUAGES_MAX_LEN  (15) /*!< Maximum length of language list */

/*! resource type flags */
typedef enum _F_XRESOURCE_TYPE
{
	F_XRESOURCE_TYPE_NONE = 0x0,
	F_XRESOURCE_TYPE_TUNER = 0x01, /*!< Tuner-type resource */
	F_XRESOURCE_TYPE_DISK = 0x02, /*!< Hard-disk type resource */
	F_XRESOURCE_TYPE_NETWORK = 0x04 /*!< Network type resource */
} F_XRESOURCE_TYPE;

typedef XULONG XRESOURCE_TYPE_BITMASK; /*!< Bitwise OR of the #F_XRESOURCE_TYPE values */


/*****************************************************************************/
/* XCONNECTION */

typedef  XULONG             XCONNECTION; /*!< Uniquely identifies a stream path between a source and destination for broadcasting,
										   recording, and playback. For example, the xconnection streams from the tuner to the
										   disk when recording. */

#define XCONNECTION_INVALID     (0L) /*!< Invalid #XCONNECTION value */

/*! Defines a hard-coded stream path in the STB. An #XCONNECTION is actually a specifc session of it. */
/* connection id */
/* If this enum has changed please correct type2str.c file */
typedef enum XCONNID_
{
    E_XCONNID_UNDEF=0, 	/* Dummy illegal value */
    E_XCONNID_T1_LIVE1=501, 	/*!<  Live display from tuner 1 to decoder 1*/
    E_XCONNID_T2_LIVE1=502 ,      	/*!<  Live display from tuner 2 to decoder 1*/
    E_XCONNID_T1_RECORD=503,    	/*!<  Record from tuner 1 to disk */
    E_XCONNID_T2_RECORD=504,    	/*!<  Record from tuner 2 to disk */
    E_XCONNID_PLAY1=505,          	/*!<  Play from disk to decoder 1 */
    E_XCONNID_T3_LIVE1=506,    	/*!<  Live display from tuner 3 to decoder 1*/
    E_XCONNID_T4_LIVE1,        	/*!<  Live display from tuner 4 to decoder 1*/
    E_XCONNID_T1_LIVE2,    	/*!<  Live display from tuner 1 to decoder 2*/
    E_XCONNID_T2_LIVE2,        	/*!<  Live display from tuner 2 to decoder 2*/
    E_XCONNID_T3_LIVE2,    	/*!<  Live display from tuner 3 to decoder 2*/
    E_XCONNID_T4_LIVE2,        	/*!<  Live display from tuner 4 to decoder 2*/
    E_XCONNID_T3_RECORD,    	/*!<  Record from tuner 3 to disk */
    E_XCONNID_T4_RECORD,    	/*!<  Record from tuner 4 to disk */
    E_XCONNID_PLAY2,          	/*!<  Play from disk to decoder 2 */
    E_XCONNID_LAST
} XCONNID;

/* Backwards Compatibility: */
#define XCONNID_T1_LIVE  	E_XCONNID_T1_LIVE1
#define XCONNID_T2_LIVE  	E_XCONNID_T2_LIVE1
#define XCONNID_T1_RECORD  E_XCONNID_T1_RECORD
#define XCONNID_T2_RECORD  E_XCONNID_T2_RECORD
#define XCONNID_PLAY1	E_XCONNID_PLAY1

/*****************************************************************************/
/* XSTREAM - broadcast system type, transport type, encoding type ...         */

/*! Stream transport type */
typedef enum XSTREAM_TRANSPORT_TYPE_
{
    XSTREAM_TRANSPORT_TYPE_UNDEF = 0,

    XSTREAM_TRANSPORT_TYPE_MPEG2,  /*!< MPEG-2 ISO-13818-1 aka ITU-T H.222.0 */
    XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY,  /*!< DIRECTV legacy systems (DSS) */
    XSTREAM_TRANSPORT_TYPE_LAST /* dummy - last enum value */
} XSTREAM_TRANSPORT_TYPE;

/*! Stream broadcast system type */
typedef enum XSTREAM_SYSTEM_TYPE_
{
    XSTREAM_SYSTEM_TYPE_UNDEF = 0,

    XSTREAM_SYSTEM_TYPE_ATSC,  /*!< ATSC */
    XSTREAM_SYSTEM_TYPE_DVB,  /*!< Pure DVB System (modulation, tables, encoding) */ 
    XSTREAM_SYSTEM_TYPE_DTV_LEGACY,  /*!< DIRECTV legacy system (DSS) */
    XSTREAM_SYSTEM_TYPE_DTV_A3,  /*!< DIRECTV A3 */

    XSTREAM_SYSTEM_TYPE_LAST /* dummy - last enum value */
} XSTREAM_SYSTEM_TYPE;

/*! Stream component (elementary stream) encoding type */
typedef enum XSTREAM_ENCODING_TYPE_
{
    XSTREAM_ENCODING_TYPE_UNDEF = 0,

    /* video encoding types */
    XSTREAM_ENCODING_TYPE_VIDEO_ISO_11172_2,  /*!< MPEG-1 ISO-11172-2 video */
    XSTREAM_ENCODING_TYPE_VIDEO_H262,  /*!< MPEG-2 ISO-13818-2 aka ITU-T H.262 video */
    XSTREAM_ENCODING_TYPE_VIDEO_H264,  /*!< MPEG-4 ISO/IEC 14496-10 part 10 AVC aka ITU-T H.264 video */

    /* audio encoding types */
    XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3 = 64,  /*!< MPEG-1 ISO-11172-3 audio */
    XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3,  /*!< MPEG-2 ISO-13818-3 audio */
    XSTREAM_ENCODING_TYPE_AUDIO_AAC,  /*!< MPEG-2 ISO-13818-7 Advanced Audio Coding audio */
    XSTREAM_ENCODING_TYPE_AUDIO_AC3,  /*!< ATSC Standard Digital Audio Compression Rev. A aka AC3 */

    /* TBD subtitles encoding types */
    XSTREAM_ENCODING_TYPE_LAST /* dummy - last enum value */
} XSTREAM_ENCODING_TYPE;

/*! Stream component (elementary stream) definition type */
typedef enum XSTREAM_DEFINITION_TYPE_
{
    XSTREAM_DEFINITION_TYPE_UNDEF = 0,

    XSTREAM_DEFINITION_TYPE_VIDEO_SD, /*!< "Standard" definition video */
    XSTREAM_DEFINITION_TYPE_VIDEO_HD, /*!< "High" definition video */

    /* TBD define other stream definitions - e.g. audio ? */
    /* XSTREAM_DEFINITION_TYPE_AUDIO_xxx,  X definition audio */

    XSTREAM_DEFINITION_TYPE_LAST /* dummy - last enum value */
} XSTREAM_DEFINITION_TYPE;



/*****************************************************************************/
/*! XSTATUS - Standard return status. Value can be either #XSTATUS_OK upon success or other values in case of failure. */
/* Pls update function TYPE2STR_XStatus( ... ) if this section changed! */

typedef XUSHORT				XSTATUS;

typedef XULONG              XLSTATUS; /*!< Long return status */


/*! General purpose XSTATUS values */

#define XSTATUS_OK          (XSTATUS)0      /*!< Success */
#define XSTATUS_ERROR       (XSTATUS)1      /*!< The function failed. */
#define XSTATUS_PARAM_ERROR     (XSTATUS)2      /*!< The function failed due to a parameter error. */
#define XSTATUS_IN_USE          (XSTATUS)3      /*!< The required resources for running this function are in use (e.g., the
													XConnection that has been requested for configuration is pending). */
#define XSTATUS_NOT_AVAILABLE   (XSTATUS)4      /*!< The function failed since some required resources are not yet available in the STB. */
#define XSTATUS_DISK_FULL       (XSTATUS)5      /*!< The function failed since the disk was full. */
#define XSTATUS_ASYNCHRONOUS    (XSTATUS)6      /*!< The function execution is asynchronous; its status is currently unknown,
													since a corresponding notify function has not been called yet. When the
												  	status is known, the notification will be called to report the result of the
												  	function.  */
#define XSTATUS_TUNER_CONFLICT  (XSTATUS)7      /*!< The request cannot be handled, due to lack of available tuners. */
#define XSTATUS_OK_TUNER_CHANGED (XSTATUS)8     /*!< The live viewing has switched tuners due to a live viewing request for the
														same service as the current live viewing with different strategy.  */
#define XSTATUS_OK_NO_RETUNE     (XSTATUS)9     /*!< A live viewing request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be
														executed using the current live viewing tuner. */
#define XSTATUS_NOT_INITIALIZED  (XSTATUS)10        /*!< The function failed because data requested was not yet initialized. */
#define XSTATUS_OK_TUNER_DEFERRED  (XSTATUS)11  /*!< A live viewing request with the strategy #F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE
														could not be executed immediately due to lack of available tuners. The request
												 		remains in a "waiting" state until it can be fulfilled. */
#define XSTATUS_OK_NO_SUCH_JOB (XSTATUS)12	/*!< The function failed because the requested job could not be found. */

#define X_OK		XSTATUS_OK
#define X_ERROR		XSTATUS_ERROR


/* XSTATUS warning/error creation
  parameters:
	mod - Name of module generating Warning/Error
	num - Number of error
	txt - Error description
*/
#define X_WARN_CREATE(mod,num,txt)		((XSTATUS)(((mod & 0x7f)<< 8) | (num & 0xff)))
#define X_ERR_CREATE(mod,num,txt)		((XSTATUS)(0x8000 | X_WARN_CREATE(mod,num,txt)))


/* XSTATUS warning/error and module information retrieving macros */
#define X_IS_ERR(s)						((s & 0x8000) != 0)
#define X_IS_WARN(s)					(!X_IS_ERR(s))
#define X_GET_MODULE(s)					((s>>8) & 0x7f)


/*****************************************************************************/
/* General bit set macros */

/* Check bit at offset */
#define  X_IS_BIT_SET(val,off)   (((val)&(1U<<(off)))!=0)

/* Set bit at offset */
#define  X_SET_BIT(val,off)     {(val)|=(1U<<(off));}

/* Clear bit at offset */
#define  X_CLR_BIT(val,off)     {(val)&=~(1U<<(off));}




                                                                                                                   /* \XRPC_ON*/

#endif /* _INC_XTVTYPES */
/* @} */
