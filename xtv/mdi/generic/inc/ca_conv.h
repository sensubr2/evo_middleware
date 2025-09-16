/*============================================================================*/  
/** @mainpage ca_conv -- XTV Services (Metadata) public ca conversione file
 *
 * This file contains definitions for access to various functions provided by
 * the XTV Services (Metadata) component, for activating CA conversion.
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 * @author Oren Meiri
 *
 * @date 20-01-04
 *
 * @image html nds_color.jpg
 *
 */
/*============================================================================*/ 

#ifndef _INC_META_CA_CONV
#define _INC_META_CA_CONV

/*
  Define identification string for the Hello message.
 */
#define _INC_META_CA_CONV_HELLO	"$Workfile: ca_conv.h $"


/******************** TYPE DEFINITIONS ****************************************/

/*===========================================================================*/    
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	  @param[in] contextHandle				A handle for a metadata context
 *    @param[in] conversionStatus						
 *    
 */
/*============================================================================*/ 
typedef void (*META_FN_CONVERT_END)	(META_CONTEXT			contextHandle,
									 META_STATUS			conversionStatus);

/*=============================================================================*/  
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	  @param[in] contextHandle				A handle for a metadata context
 *    @param[in] convertedSoFar						
 *    @param[in] conversionStatus
 *     
 */
/*============================================================================*/ 
typedef void (*META_FN_CONVERT_PROG)	(META_CONTEXT			contextHandle,
										 META_TIME				convertedSoFar,
										 META_STATUS			conversionStatus);


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*=============================================================================*/  
/** @brief Start CA Conversion process
 *
 * This function initiates conversion of CA information for a recording.
 *
 *	 @param[in] directoryHandle			directory specification for the recording
 *
 *   @param[in] connectionHandle		Xconnection for the conversion
 *
 *   @param[in] resumeAllowed			True if we may resume from where a previous
 *											conversion left off, False if not
 *
 *	 @param[in] fnCaConvertEnd			function to report end of conversion process
 * 
 *	 @param[in] fnCaConvertProgress		function to report conversion status periodically
 *
 *	 @param[out] pContextHandle			-> handle of conversion Context, if META_SUCCESS
 * 
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*============================================================================*/ 
META_STATUS MetaStartCaConversion	(META_FILE_DIR			directoryHandle,
									 XCONNECTION			connectionHandle,
									 XBOOL					resumeAllowed,
									 META_FN_CONVERT_END	fnCaConvertEnd,
									 META_FN_CONVERT_PROG	fnCaConvertProgress,
									 META_CONTEXT			*pContextHandle);

/*============================================================================*/  
/** @brief Stop CA Conversion process
 *
 *   This function stops an ongoing CA conversion process, which was 
 *   started by a call to MetaStopCaConversion.
 *
 *	 @param[in] contextHandle			Metadata Context for the conversion process
 *
 *   @param[in] resumeLater				True if we may resume later from where we are
 *								        leaving off now, False if not
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/ 
META_STATUS MetaStopCaConversion	(META_CONTEXT			contextHandle,
									 XBOOL					resumeLater);


/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_CA_CONV */
