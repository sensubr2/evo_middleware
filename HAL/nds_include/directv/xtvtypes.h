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
    XFALSE = 0U,    /*!< @brief FALSE */
    XTRUE  = 1U     /*!< @brief TRUE */
} XBOOL;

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

/** @brief Structure that defines the time in the system. */
typedef struct XTIME_
{
    XULONG time;    /*!< @brief The standard ANSI time in seconds (from Jan 1970) */
    XULONG milli;   /*!< @brief The number of milliseconds, if the TOD clock supports it, 0 otherwise.*/
} XTIME;

#define XTIME_NULL  {0U,0U} /*!< @brief Null value for #XTIME */
#define XTIME_ZERO	{0U,0U} /*!< @brief Zero value for #XTIME - should always be {0,0} */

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
    XEOF_POSITION_END                   /*!< @brief Playback has reached the end of the file. */
} XEOF_POSITION;


/** @brief Xconnection stop mode */
typedef enum XSTOP_MODE_
{
    XSTOP_MODE_DEFAULT=0, /*!< @brief The default stop mode, defined per project */
    XSTOP_MODE_FREEZE,   /*!< @brief Freeze the last frame */
    XSTOP_MODE_BLACK     /*!< @brief Turn the screen to black */
} XSTOP_MODE;


/* languages data length */
#define XLANGUAGES_MAX_LEN  (15U) /*!< @brief Maximum length of language list */

/** @brief resource type flags */
typedef enum _F_XRESOURCE_TYPE
{
	F_XRESOURCE_TYPE_NONE = 0x0U,   	/*!< @brief   Dummy illegal value */
	F_XRESOURCE_TYPE_TUNER = 0x01U, /*!< @brief Tuner-type resource */
	F_XRESOURCE_TYPE_DISK = 0x02U, /*!< @brief Hard-disk type resource */
	F_XRESOURCE_TYPE_NETWORK = 0x04U /*!< @brief Network type resource */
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
    E_XCONNID_UNDEF=0U, 	/*!< @brief   Dummy illegal value */
    E_XCONNID_T1_LIVE1=501U, 	/*!< @brief  Live display from tuner 1 to decoder 1*/
    E_XCONNID_T2_LIVE1=502U ,      	/*!< @brief  Live display from tuner 2 to decoder 1*/
    E_XCONNID_T1_RECORD=503U,    	/*!< @brief  Record from tuner 1 to disk */
    E_XCONNID_T2_RECORD=504U,    	/*!< @brief  Record from tuner 2 to disk */
    E_XCONNID_PLAY1=505U,          	/*!< @brief  Play from disk to decoder 1 */
    E_XCONNID_T3_LIVE1=506U,    	/*!< @brief  Live display from tuner 3 to decoder 1*/
    E_XCONNID_T4_LIVE1=507U,        	/*!< @brief  Live display from tuner 4 to decoder 1*/
    E_XCONNID_T1_LIVE2=508U,    	/*!< @brief  Live display from tuner 1 to decoder 2*/
    E_XCONNID_T2_LIVE2=509U,        	/*!< @brief  Live display from tuner 2 to decoder 2*/
    E_XCONNID_T3_LIVE2=510U,    	/*!< @brief  Live display from tuner 3 to decoder 2*/
    E_XCONNID_T4_LIVE2=511U,        	/*!< @brief  Live display from tuner 4 to decoder 2*/
    E_XCONNID_T3_RECORD=512U,    	/*!< @brief  Record from tuner 3 to disk */
    E_XCONNID_T4_RECORD=513U,    	/*!< @brief  Record from tuner 4 to disk */
    E_XCONNID_PLAY2,          	/*!< @brief  Play from disk to decoder 2 */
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
    XSTREAM_ENCODING_TYPE_UNDEF = 0U,    	/*!< @brief   Dummy illegal value */

    /* video encoding types */
    XSTREAM_ENCODING_TYPE_VIDEO_ISO_11172_2 = 1U,  /*!< @brief MPEG-1 ISO-11172-2 video */
    XSTREAM_ENCODING_TYPE_VIDEO_H262 = 2U,  /*!< @brief MPEG-2 ISO-13818-2 aka ITU-T H.262 video */
    XSTREAM_ENCODING_TYPE_VIDEO_H264 = 3U,  /*!< @brief MPEG-4 ISO/IEC 14496-10 part 10 AVC aka ITU-T H.264 video */

    /* audio encoding types */
    XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3 = 64U,  /*!< @brief MPEG-1 ISO-11172-3 audio */
    XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3 = 65U,  /*!< @brief MPEG-2 ISO-13818-3 audio */
    XSTREAM_ENCODING_TYPE_AUDIO_AAC = 66U,  /*!< @brief MPEG-2 ISO-13818-7 Advanced Audio Coding audio */
    XSTREAM_ENCODING_TYPE_AUDIO_AC3 = 67U,  /*!< @brief ATSC Standard Digital Audio Compression Rev. A aka AC3 */

    /* TBD subtitles encoding types */
    XSTREAM_ENCODING_TYPE_LAST /* dummy - last enum value */
} XSTREAM_ENCODING_TYPE;

/** @brief Stream component (elementary stream) definition type */
typedef enum XSTREAM_DEFINITION_TYPE_
{
    XSTREAM_DEFINITION_TYPE_UNDEF = 0,  	/*!< @brief   Dummy illegal value */

    XSTREAM_DEFINITION_TYPE_VIDEO_SD, /*!< @brief "Standard" definition video */
    XSTREAM_DEFINITION_TYPE_VIDEO_HD, /*!< @brief "High" definition video */

    /* TBD define other stream definitions - e.g. audio ? */
    /* XSTREAM_DEFINITION_TYPE_AUDIO_xxx,  X definition audio */

    XSTREAM_DEFINITION_TYPE_LAST /* dummy - last enum value */
} XSTREAM_DEFINITION_TYPE;


/* @} */

/** @addtogroup xtv_error_codes */
/* @{ */

/*****************************************************************************/
/* Pls update function TYPE2STR_XStatus( ... ) if this section changed! */

typedef XUSHORT				XSTATUS;   /*!< @brief XSTATUS - Standard return status. Value can be either #XSTATUS_OK upon success or other values in case of failure. */


typedef XULONG              XLSTATUS; /*!< @brief Long return status */


/*! General purpose XSTATUS values */

#define XSTATUS_OK          (XSTATUS)(0U)      /*!< @brief Success */
#define XSTATUS_ERROR       (XSTATUS)(1U)      /*!< @brief The function failed. */
#define XSTATUS_PARAM_ERROR     (XSTATUS)(2U)      /*!< @brief The function failed due to a parameter error. */
#define XSTATUS_IN_USE          (XSTATUS)(3U)      /*!< @brief The required resources for running this function are in use (e.g., the
													XConnection that has been requested for configuration is pending). */
#define XSTATUS_NOT_AVAILABLE   (XSTATUS)(4U)      /*!< @brief The function failed since some required resources are not yet available in the STB. */
#define XSTATUS_DISK_FULL       (XSTATUS)(5U)      /*!< @brief The function failed since the disk was full. */
#define XSTATUS_ASYNCHRONOUS    (XSTATUS)(6U)      /*!< @brief The function execution is asynchronous; its status is currently unknown,
													since a corresponding notify function has not been called yet. When the
												  	status is known, the notification will be called to report the result of the
												  	function.  */
#define XSTATUS_NOT_INITIALIZED  (XSTATUS)(10U)        /*!< @brief The function failed because data requested was not yet initialized. */

#define X_OK		XSTATUS_OK
#define X_ERROR		XSTATUS_ERROR



#define X_WARN_CREATE(mod,num,txt)		((XSTATUS)(((XSTATUS)((mod & 0x7fU)<< 8U)) | (num & 0xffU))) /*!< @brief XSTATUS warning/error creation
  																							parameters:
																							mod - Name of module generating Warning/Error
																							num - Number of error
																							txt - Error description
																							*/
#define X_ERR_CREATE(mod,num,txt)		((XSTATUS)(0x8000U | X_WARN_CREATE(mod,num,txt))) /*!< @brief XSTATUS warning/error creation
  																							parameters:
																							mod - Name of module generating Warning/Error
																							num - Number of error
																							txt - Error description
																							*/


/* XSTATUS warning/error and module information retrieving macros */
#define X_IS_ERR(s)						((s & 0x8000U) != 0U) /*!< @brief Check whether an #XSTATUS code is an error. */
#define X_IS_WARN(s)					(!X_IS_ERR(s))   /*!< @brief Check whether an #XSTATUS code is a warning. */
#define X_GET_MODULE(s)					((s>>8) & 0x7fU)  /*!< @brief Obtain the module code from an #XSTATUS code. */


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

/*****************************************************************************/
/* 64 bit API
Poor men OO 64 bit long platform independent interface.
Implementation is platform dependent.
*/

/*  Private Implementation. Don't build on it !!! */
/** @brief Defines a 64-bit integer type. Implementation is platform-specific and should not be relied on. */
typedef struct _XI64{
	long DontUseIt[2U];
} XI64;

#ifdef XBOOL64INT
#define XBOOL64 int /*!< @brief A boolean value returned by the 64-bit comparison functions. */
#else
#define XBOOL64 XBOOL  /*!< @brief A boolean value returned by the 64-bit comparison functions. */
#endif


#define XI64GR(X,Y) !(XI64GE(Y,X))   /*!< @brief returns the opposite of XI64GE() */
                                                                                                                   /* \XRPC_OFF */

/*  Public: Use it */
/*===========================================================================*/
/** @brief Assigns a new value to a 64-bit variable.
    @param[out] ptarget  Pointer to the 64-bit variable that receives a new value.
    @param[in] porigin  Pointer to the value to be placed in the 64-bit variable.
    @return void.
*/
void	XI64Set(XI64* ptarget, XI64* porigin);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Compares two 64-bit variables.
    @param[in] ptarget  Pointer to one of the 64-bit variables to be compared.
    @param[in] porigin  Pointer to the other 64-bit variable to be compared.
    @return TRUE        if the two variables are equal.
    @return FALSE       if the two variables are not equal.
*/
XBOOL64	XI64Equal(XI64* ptarget, XI64* porigin);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the value of a 64-bit variable is greater than or equal to
 			the value of another 64-bit variable.
    @param[in] ptarget  Pointer to one of the 64-bit variables to be compared.
    @param[in] porigin  Pointer to the other 64-bit variable to be compared.
    @return TRUE        if ptarget is greater than or equal to porigin.
    @return FALSE       if ptarget is less than porigin.
*/
XBOOL64	XI64GE(XI64* ptarget, XI64* porigin);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if a 64-bit variable is equal to 0.
    @param[in] ptarget  Pointer to the 64-bit variable being checked.
    @return TRUE        if ptarget is equal to 0.
    @return FALSE       if ptarget is not equal to 0.
*/
XBOOL64	XI64Equal0(XI64* ptarget);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if a 64-bit variable is negative.
    @param[in] ptarget  Pointer to the 64-bit variable being checked.
    @return TRUE        if ptarget is negative.
    @return FALSE       if if ptarget is not negative.
*/
XBOOL64	XI64Negative(XI64* ptarget);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Converts two 32-bit variables into one 64-bit variable.
    @param[out] ptarget  Pointer to the converted 64-bit variable.
    @param[in] high  A high order signed value.
    @param[in] low  A low order unsigned value.
    @return void.
*/
void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Converts a 64-bit variable into two 32-bit variables.
    @param[in] ptarget  Pointer to the 64-bit variable to be converted.
    @param[out] phigh  Pointer to a high order signed value.
    @param[out] plow  Pointer to a low order unsigned value.
    @return void.
*/
void	XI64GetLong(XI64* ptarget, XLONG* phigh, XULONG* plow);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Computes the sum of two 64-bit variables: *presult = *porigin + *poffset
    @param[out] presult  Pointer to the sum of porigin and poffset.
    @param[in] porigin  Pointer to one of the 64-bit variable to be added.
    @param[in] poffset  Pointer to the other 64-bit variable to be added.
    @return void.
*/
void	XI64Add(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin + *poffset */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Subtracts the value of one 64-bit variable from the value of another
 			64-bit variable: *presult = *porigin - *poffset
    @param[out] presult  Pointer to a 64-bit variable that is the difference
 							between porigin and poffset .
    @param[in] porigin  Pointer to a 64-bit variable from which poffset is subtracted.
    @param[in] poffset  Pointer to a 64-bit variable that is subtracted from porigin.
    @return void.
*/
void	XI64Sub(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin - *poffset */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a division of two 64-bit variables: *presult = *porigin / *poffset
    @param[out] presult  Pointer to a 64-bit variable that is the result of the division.
    @param[in] porigin  Pointer to 64-bit dividend.
    @param[in] poffset  Pointer to 64-bit divisor.
    @return void.
*/
void	XI64Div(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin / *poffset */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a multiplication of two 64-bit variables: *presult = *porigin * *poffset
    @param[out] presult  Pointer to a 64-bit variable that is the result of the multiplication.
    @param[in] porigin  Pointer to one of the 64-bit variable to be multiplied.
    @param[in] poffset  Pointer to one of the 64-bit variable to be multiplied.
    @return void.
*/
void	XI64Mul(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin * (*poffset) */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a left bit-shift on a 64-bit variable according to the
 			number of bits received in the numbits parameter: *presult = *porigin << *numBits
    @param[out] presult  Pointer to a 64-bit variable that is the result of the left bit-shift.
    @param[in] porigin  Pointer to a 64-bit variable whose value is shifted.
    @param[in] numBits  The number of bits to shift left.
    @return void.
*/
void	XI64ShiftL(XI64* presult, XI64* porigin, int numBits); /* *presult = *porigin << *numBits */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a right bit-shift on a 64-bit variable according to the
 			number of bits received in the numbits parameter: *presult = *porigin >> *numBits
    @param[out] presult  Pointer to a 64-bit variable that is the result of the right bit-shift.
    @param[in] porigin  Pointer to a 64-bit variable whose value is shifted.
    @param[in] numBits  The number of bits to shift right.
    @return void.
*/
void	XI64ShiftR(XI64* presult, XI64* porigin, int numBits); /* *presult = *porigin >> *numBits */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Creates a string representation of a 64-bit variable.
    @param[in] ptarget  The 64-bit variable to represent as a string.
    @return 10-based character representation.

	@note Please check implementation of the function to ensure there are no memory leaks!!!!
*/
char*	XI64ToChar(XI64* ptarget);								/* character representation, 10 based */
/*==========================================================================*/

                                                                                                                   /* \XRPC_ON*/
/* @} */

#endif /* _INC_XTVTYPES */

