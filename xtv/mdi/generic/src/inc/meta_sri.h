/*===========================================================================*/
/** @mainpage meta_sri.h -- XTV Services (Metadata) internal include file
 *
 * This file contains various functions provided by
 * the XTV Services (Metadata) component, for internal use.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 2-12-04 14:26 $
 *					 $Revision: 32 $
 *
 */
/*===========================================================================*/


#ifndef _INC_META_SRI
#define _INC_META_SRI

#include "meta_mw.h"

/*
  Define identification string for the Hello message.
 */
#define _INC_META_SRI_HELLO	"$Workfile: Meta_sri.h $"

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Module initialization
 *
 *  This function is called, as part of XTV Services (Metadata) startup, to
 *	initialize these Services.  This involves any required initialization of
 *	static data within this module.
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaServicesInit	(void);

/*===========================================================================*/
 /** @brief  Get transport type of record context
 *
 *  This function returns the transport stream type of a context.
 *
 *  @param[in]  playConHandle	    	   Play Context number
 *
 *  @param[in]	pTransportStreamType       -> transport stream type if successful
 *
 *  @return 	META_SUCCESS
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvGetTransportType	(META_CONTEXT					playConHandle,
									 META_TRANSPORT_STREAM_TYPE    *pTransportStreamType);

/*===========================================================================*/
 /** @brief  Get the encoding type of record context
 *
 *  This function returns the encoding type of a context.
 *
 *  This is an INTERNAL function to the MDI
 *
 *  @param[in]  playConHandle	    	   Play Context number
 *
 *  @param[in]	pEncodingType       -> encoding stream type if successful
 *
 *  @return 	META_SUCCESS
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvGetEncodingType	(META_CONTEXT				 playConHandle,
									META_ENCODING_STREAM_TYPE	*pEncodingType);

#ifdef META_XDAT
/*===========================================================================*/
 /** @brief  Get SRV group name used for services variable
 *
 *  This function returns the SRV group name used for services variable.
 *
 *  This is an INTERNAL function to the MDI
 *
 *  @param[out]	ppRecStartGroupName       -> SRV group name
 *
 *  @return 	META_SUCCESS
 *
 */
 /*===========================================================================*/
META_STATUS MetaGetSrvGroupName	(const char		**ppRecStartGroupName);

#endif
/*===========================================================================*/
/** @brief Get PMT for a specific packet offset
 *
 *  @param[in]contextHandle		metadata play context
 *
 *  @param[in]packetOffset		requested packet number
 *
 *	@param[in] *PmtVarName      the name of the PMT variable {SIZECONST(20)}
 *
 *  @return META_SUCCESS if successful, failure status otherwise.
*/
/*===========================================================================*/
META_STATUS MetaSrvGetPmtByTime	(META_CONTEXT		contextHandle,
								 META_PACKET_NUM    packetOffset,
								 char				*PmtVarName);


/*===========================================================================*/
 /** @brief  Store transport type of record context
 *
 *  This function stores the transport stream type of a context.
 *
 *  @param[in]  masterConHandle	    	   master context handle
 *
 *  @param[in]	transportStreamType        transport stream type
 *
 *  @return 	META_SUCCESS if request was successfully processed, 
 *				other if error
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvStoreTransportType(META_CONTEXT				    masterConHandle,
									  META_TRANSPORT_STREAM_TYPE    transportStreamType);

/*===========================================================================*/
 /** @brief  Store video encoding type of record context
 *
 *  This function stores the video encoding type of a context.
 *
 *  @param[in]  masterConHandle	    	   master context handle
 *
 *  @param[in]	videoEncodingType          encoding stream type
 *
 *  @return 	META_SUCCESS if request was successfully processed, 
 *				other if error
 *
 */
 /*===========================================================================*/
META_STATUS MetaSrvStoreVideoEncodingType(META_CONTEXT				   masterConHandle,
										  META_ENCODING_STREAM_TYPE    videoEncodingType);

/*===========================================================================*/
/** @brief Get the ANSI time of the first packet and the last packet of a recording
*
* This function returns the ANSI time of the first packet and the last packet
* of a recording
*
* @param[in]	playConHandle			Metadata Play Context
* @param[in]	cutPacket				The cut packet
* 
* @param[out]	pBeginningAnsiTimeSec	ANSI time of the beginning of the recording
* @param[out]	pEndAnsiTimeSec			ANSI time of the end of the recording
*
* @return		META_SUCCESS if successful, failure status otherwise
*
*
*/
/*===========================================================================*/
META_STATUS MetaSrvGetBeginAndEndAnsiTime (
											META_CONTEXT	 playConHandle,
											META_PACKET_NUM	 cutPacket,
											XULONG			*pBeginningAnsiTimeSec,
											XULONG			*pEndAnsiTimeSec);

/*===========================================================================*/
/** @brief Get the recording type
*
* This function get the recording type according to a callback (META_SRV_XCON_TYPE_LISTENER)
*
* @param[in]	connectionHandle		recording xConnection
* 
* @param[out]	pActionType				the recording action type
*
* @return		META_SUCCESS if successful
*				META_FAILURE otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaSrvUpdateXconType(XCONNECTION			connectionHandle,
								  META_ACTION_TYPE		*pActionType);

/*===========================================================================*/
/** @brief Show status for a Metadata Recording Context
 *
 *   Show status for a Metadata Recording Context
 *
 *   This function is called, for test purposes, to show the status of the module.
 *
 *	 @param[in] masterConHandle			Metadata Master Context for which to print status
 *
 *	 @param[in] fullStat				indicates how much status info to print
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat);

/*===========================================================================*/
/** @brief Show status for a Metadata Playback Context
 * 
 *   Show status for a Metadata Playback Context
 *   
 *   This function is called, for test purposes, to show the status of the module.
 *
 *	 @param[in] playConHandle			Metadata Play Context for which to print status
 *
 *	 @param[in] fullStat				indicates how much status info to print
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvPrintPlayStatus	(META_CONTEXT		playConHandle,
								 int				fullStat);



/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_SRI */
