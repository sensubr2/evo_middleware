/*===========================================================================*/
/** @mainpage  meta_mw.h -- Middleware services include file
 *
 * This file contains the platform-independent API to Middleware (PSC, Core)
 * services for XTV Services (Metadata).
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 2-12-04
 *
 *
 * @image html nds_color.jpg
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 */
/*===========================================================================*/


#ifndef _INC_META_MW
#define _INC_META_MW

/******************** TYPE DEFINITIONS ****************************************/

/** @defgroup enums Enumerations
 *
 * @{
 */

typedef enum _META_PID_TYPE
{
	META_VIDEO_PID,
	META_AUDIO_PID,
	META_PCR_PID
} META_PID_TYPE;

typedef enum _META_TRANSPORT_STREAM_TYPE
{
	META_TRANSPORT_STREAM_UNDEF = 0,
	META_TRANSPORT_STREAM_DSS,
	META_TRANSPORT_STREAM_MPEG2
}META_TRANSPORT_STREAM_TYPE;

typedef enum _META_ENCODING_STREAM_TYPE
{
	META_ENCODING_STREAM_UNDEF = 0,
	META_ENCODING_STREAM_MPEG2,
    META_ENCODING_STREAM_AVC,
	META_ENCODING_STREAM_AUDIO
}META_ENCODING_STREAM_TYPE;



typedef enum _META_STREAM_PROPERTIES
{
	META_STREAM_PROPERTIES_NONE = 0x00,
	META_STREAM_PROPERTIES_AU_DESCRIPTOR = 0x01,
	META_STREAM_PROPERTIES_PVR_DESCRIPTOR = 0x02,
	META_STREAM_PROPERTIES_ALWAYS_CLEAR = 0x04,
	META_STREAM_PROPERTIES_TIME_CODE = 0x08
}META_STREAM_PROPERTIES;

typedef enum
{
	META_ANSI_TYPE_DATA_UNDEF = 0,
	META_ANSI_TYPE_DATA_LEGACY,
	META_ANSI_TYPE_DATA_FUSION
}META_ANSI_TYPE_DATA;

/** @}
    * End of group belonging
    */


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Module initialization
 *
 *   This function is called, as part of XTV Services (Metadata) startup, to
 *	 initialize this module.
 *
 *   We also initialize the TV Core interface functions, if we'll need them.
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMwInit	(void);

/*===========================================================================*/
/** @brief  Module initialization
 *
 *   init the memory pool and allocate the memory
 *
 *	 @param[in] poolLongs				length of pool, in longwords
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
#if 0
META_STATUS MetaMwInitMemPool (XULONG allocationSize);
#else
META_STATUS MetaMwInitMemPool (XULONG *memAllocPool, XULONG size);

#endif

/*===========================================================================*/
/** @brief  Module freeing
 *
 *   freeint the allocated memory
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwFreeMemPool (void);
/*===========================================================================*/
/** @brief  Continue module initialization
 *
 *   This function is called, as part of XTV Services (Metadata) startup, to
 *	 initialize this module.
 *
 *   We also initialize the TV Core interface functions, if we'll need them.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMwSecondInit	(void);

/*===========================================================================*/
/** @brief  Set Playback Position by Time
 *
 *   This function is called to jump forward or backward, to a specified position,
 *	 within the current playback.
 *
 *	 @param[in] connectionHandle		XConnection of the playback
 *
 *	 @param[in] timeMilli			jump position, in milliseconds from the start
 *
 *   @return META_SUCCESS if initialization successful,
 *						  failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMwSetPositionByTime	(XCONNECTION			connectionHandle,
									 META_TIME				timeMilli);

/*===========================================================================*/
/** @brief  Get a PID for an XConnection
 *
 *   This function is called to get the value of a particular PID in an active
 *   XConnection.
 *
 *   The standard XTV middleware does not support this function, so we call a TV
 *   Core interface function to do the work.  If no such function is available, we
 *   return an invalid value, indicating that the PID is unknown.
 *
 *
 *	 @param[in]  connectionHandle		XConnection for which to get the PID
 *
 *	 @param[in]  pidType				the type of PID to return
 *
 *	 @param[out] pPid					-> returned PID, if META_SUCCESS
 *								            -> invalid value, otherwise
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwGetPid	(XCONNECTION			connectionHandle,
							 META_PID_TYPE			pidType,
							 META_PID			   *pPid);

/*===========================================================================*/
/** @brief  set a PID for an XConnection
 *
 * This function is called to set the value of a particular PID in an active
 * XConnection.
 *
 *
 *	 @param[in]  connectionHandle		XConnection for which to get the PID
 *
 *	 @param[in]  pidType				the type of PID to return
 *
 *	 @param[in]  pid					pid value to set
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMwSetPid	(META_CONTEXT			masterConHandle,
							 META_PID_TYPE			pidType,
							 META_PID			    pid);


/*===========================================================================*/
/** @brief  Get time in ANSI time sec
 *
 *   This function is called to get the current time in seconds
 *	 since 1-Jan-1970 0:00, as XULONG  variable.
 *
 *   Because not every middleware configuration supports such a function, and not
 *   in the same way, we call a TV Core interface function to do the work.  If no
 *   such function is available, we return an error status.
 *
 *	 @param[out] pAnsiTime				-> returned time, if META_SUCCESS
 *											-> 0, otherwise
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwGetTimeSec	(XULONG 		*ptimeSec);

/*===========================================================================*/
/** @brief  Get time in ANSI format
 *
 *   This function is called to get the current time in ANSI format, i.e., seconds
 *   since 1-Jan-1970 0:00.
 *
 *   Because not every middleware configuration supports such a function, and not
 *   in the same way, we call a TV Core interface function to do the work.  If no
 *   such function is available, we return an error status.
 *
 *	 @param[out] pAnsiTime				-> returned time, if META_SUCCESS
 *											-> 0, otherwise
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwGetAnsiTime	(void				   *pAnsiTimeData,
								 XULONG                *pDataLen,
								 META_ANSI_TYPE_DATA   *pdataType);

/*===========================================================================*/
/** @brief  Allocate memory
 *
 *   This function is called to allocate a block of memory, for use by the
 *   Metadata.  This is classified as a Middleware service; at present, however,
 *   the allocation is done from a private Memory Allocation Pool.
 *
 *	 @param[in]  bytesToAlloc			number of bytes to allocate
 *
 *   @param[out] ppBuffer				-> location to store pointer to block
 *
 *   @return META_SUCCESS if memory allocated,
 *						  failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMwMemAlloc	(XULONG					bytesToAlloc,
							 void				  **ppBuffer);

/*===========================================================================*/
/** @brief  Print a string, for debug or error purposes
 *
 *   This function prints a string on the debug console, using an XTV Services
 * function defined for that purpose.
 *
 *	 @param[in]  printString		string to be printed, excluding new-line control
 *
 *   @return META_SUCCESS if string printed,
 *						  failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMwPrint	(char				   *printString);

#ifdef HR20

/*===========================================================================*/
/** @brief  Print a string, for debug or error purposes
 *
 *   This function prints a string on the debug console, using an XTV Services
 * function defined for that purpose.
 *
 *	 @param[in]  printString		string to be printed, excluding new-line control
 *
 *   @param[in]  sysLogLevel		syslog level
 *
 *   @return META_SUCCESS if string printed,
 *						  failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMwSysLog	(int		sysLogLevel,
							 char	   *printString);
#else
#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief  Print status for a Metadata Context
 *
 *   This function is called, for test purposes, to show the status of the module.
 *
 *	 @param[in]  contextHandle			Metadata Context for which to print status
 *
 *   @param[in]  fullStat				indicates how much status info to print
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat);
#endif
#endif

/*===========================================================================*/
/** @brief  Get the Transport Stream type for an XConnection
 *
 *   The standard XTV middleware does not support this function, so we call a TV
 *   Core interface function to do the work.  If no such function is available, we
 *   return an undefined value, indicating that the TS type is unknown.
 *
 *	 @param[in]  contextHandle			META_CONTEXT of the context.  May be record (master) or playback context.
 *
 *   @param[out] pTSType				-> returned TS type, if META_SUCCESS
 *								            -> undefined value, otherwise
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwGetTransportStreamType (META_CONTEXT			contextHandle,
    							          META_TRANSPORT_STREAM_TYPE		*pTSType);

/*===========================================================================*/
/** @brief Get the Encoding Stream type for an XConnection
 *
 *   The standard XTV middleware does not support this function, so we call a TV
 * Core interface function to do the work.  If no such function is available, we
 * return an undefined value, indicating that the encoding type is unknown.
 *
 *	 @param[in]  contextHandle			META_CONTEXT of the context.  May be record (master) or playback context.
 *
 *   @param[out] pEncType				-> returned Encoding type, if META_SUCCESS
 *											-> undefined value, otherwise
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwGetEncodingStreamType	(META_CONTEXT			contextHandle,
    							         META_ENCODING_STREAM_TYPE		*pEncType);

/*===========================================================================*/
/** @brief Set the Encoding Stream type for an XConnection
 *
 *   The standard XTV middleware does not support this function, so we call a TV
 * Core interface function to do the work.  If no such function is available, we
 * return an undefined value, indicating that the encoding type is unknown.
 *
 *	 @param[in]  masterConHandle		META_CONTEXT of the record (master) context.
 *
 *   @param[in]  encType				Encoding type to set
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwSetEncodingStreamType	(META_CONTEXT			masterConHandle,
    							         META_ENCODING_STREAM_TYPE		pEncType);

/*===========================================================================*/
/** @brief  Get Stream properties for an XConnection
 *
 *   The standard XTV middleware does not support this function, so we call a TV
 *   Core interface function to do the work.  If no such function is available
 *   or there isn't any property, we return an undefined value.
 *
 *	 @param[in]  contextHandle			META_CONTEXT of the context.  May be record (master) or playback context.
 *
 *   @param[out] pProperties			-> returned stream properties, if META_SUCCESS
 *											-> undefined value, otherwise
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMwGetStreamProperties   (META_CONTEXT			contextHandle,
    						             META_STREAM_PROPERTIES		*pProperties);


/** @}
    * End of group belonging
    */

#endif  /* _INC_META_MW */
