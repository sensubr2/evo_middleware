/*===========================================================================*/
/** @mainpage  meta_tvc.h -- XTV Services (Metadata) TV Core interface include file
 *
 * This file contains platform-independent definitions required for access to
 * TV Core specific functions required by XTV Services (Metadata).
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 5-12-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#include "meta_mw.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Get a PID for an XConnection
 *
 *   This function is called to get the value of a particular PID in an active
 *   XConnection.
 *  
 *	 @param[in]  connectionHandle		XConnection for which to get the PID
 *
 *	 @param[in]  pidType				the type of PID to return
 *
 *	 @param[out] pPid					-> returned PID, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreGetXconPid	(XCONNECTION			connectionHandle,
									 META_PID_TYPE			pidType,
									 META_PID			   *pPid);

/*===========================================================================*/
/** @brief brief  Get time in ANSI time sec
 *
 *   This function is called to get the current time in seconds
 *	 since 1-Jan-1970 0:00, as XULONG  variable.
 *  
 *	 @param[out] pAnsiTime				-> returned time, if META_SUCCESS
 *											-> 0, otherwise
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreGetTimeSec(XULONG 		*ptimeSec);

/*===========================================================================*/
/** @brief Get the time
 *
 *   This function is called to get the current time in ANSI format, i.e., seconds
 *	 since 1-Jan-1970 0:00.
 *  
 *	 @param[out] pAnsiTimeData	-> returned time, if META_SUCCESS
 *										-> 0, otherwise
 *	 @param[out] pDataLen		the data length
 *	 @param[out] pdataType
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreGetAnsiTime	(void				   *pAnsiTimeData,
									 XULONG                *pDataLen,
									 META_ANSI_TYPE_DATA   *pdataType);

/*===========================================================================*/
/** @brief  Show status for a Metadata Context
 *
 *   This function is called, for test purposes, to show the status of the module.
 *  
 *	 @param[in] contextHandle			Metadata Context for which to print status
 *  
 *	 @param[in] fullStat				indicates how much status info to print
 * 
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCorePrintStatus	(META_CONTEXT			contextHandle,
									 int					fullStat);

/*===========================================================================*/
/** @brief Get the transport stream type for an XConnection
 *  
 *	 @param[in]  connectionHandle		XConnection for which to get the transport 
 *										stream type
 *  
 *	 @param[out] pTSType				-> returned transport stream type, if META_SUCCESS
 * 
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreGetTransportStreamType (XCONNECTION			connectionHandle,
    							              META_TRANSPORT_STREAM_TYPE		*pTSType);

/*===========================================================================*/
/** @brief Get the transport stream type for an XConnection
 *
 *	 @param[in]  connectionHandle		XConnection for which to get the encoding 
 *										stream type
 *  
 *	 @param[out] pTSType				-> returned encoding stream type, if META_SUCCESS
 * 
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreGetEncodingStreamType	(XCONNECTION			connectionHandle,
    							             META_ENCODING_STREAM_TYPE		*pEncType);

/*===========================================================================*/
/** @brief  Get the stream properties for an XConnection
 *
 *   This function get the stream properties for an XConnection
 *  
 *	 @param[in]  connectionHandle		XConnection for which to get the 
 *										stream properties
 *  
 *	 @param[out] pTSType				-> returned stream properties, if META_SUCCESS
 * 
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreGetStreamProperties   (XCONNECTION			connectionHandle,
    						                 META_STREAM_PROPERTIES		*pProperties);
 
#ifdef HR20
/*===========================================================================*/
/** @brief  Translate META_MESSAGE_LEVEL to syslog level
 *
 *   This function translate META_MESSAGE_LEVEL to syslog level
 *  
 *	 @param[in]  messageLevel			message level
 *  
 *	 @param[out] pSysLogLevel			syslog level
 * 
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreGetSysLogLevel		(META_MESSAGE_LEVEL		messageLevel,
											 int				   *pSysLogLevel);
#endif

/*===========================================================================*/
/** @brief  Allocate memory of requested size
 *
 *	 @param[in]  allocationSize		The size of the buffer
 *  
 *	 @param[out] ppBuffer			-> chunk of buffer at the requested size
 * 
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaTvCoreAllocAllTheMemory( XULONG allocationSize, void **ppBuffer);

/*===========================================================================*/
/** @brief  Deallocate memory 
 * 
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaTvCoreDeallocMemory(void);

/** @} 
    * End of group belonging
    */
