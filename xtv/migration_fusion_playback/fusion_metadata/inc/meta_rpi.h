/*===========================================================================*/ 
 /** @mainpage meta_rpi.h -- XTV Services (Metadata Indexer) public include file
 * 
 * This file contains definitions for access to the XTV Meta Data Record and Play 
 * internal API, from within the Meta Manager
 * 
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 * 
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 * @author Rivki Vizen
 *
 * @date 23-07-07
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#ifndef _INC_META_RPI
#define _INC_META_RPI
#include "meta_def.h"
/*
  Define identification string for the Hello message.
 */
#define _INC_META_RPI_HELLO	"$Workfile: Meta_rpi.h $"


/******************** TYPE DEFINITIONS ****************************************/




 /******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Record/Play initialization
  *
  *  This function is called internally by the MDI at initialization time, to
  *  perform all necessary initialization of this module.
  *
  *  @return META_SUCCESS if successful
  *
  *  @return failure status if an error occurred
  */
/*===========================================================================*/
META_STATUS MetaRecordPlayInit	(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRecordPlaySecondInit	(void);

/*===========================================================================*/
/** @brief Cut a Recording at the specified packet number
 *
 *  This function cuts a Recording currently in progress, removing all metadata
 *	from before a specified packet number.
 *
 *  This function is called internally by the MDI.
 *
 *	The Play Driver Cut notification function is called, if the program is 
 *  also being played back and a notification function has been registered.
 *
 *  @param[in]  contextHandle		Handle of the Recording Context
 *
 *  @param[in]	packetNumber		packet number at which to cut
 *
 *  @param[out] pTime				time of cut, if META_SUCCESS
 *
 *  @return META_SUCCESS if successful
 *
 *	@return	failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRecordCutByPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Divide a Recording at the specified packet number
 *
 *  This function Divides the MDI files when a Recording is split in two,
 *	with the beginning saved as a new recording (Chopped and Saved).  The
 *	function returns a Handle for the new Context, and the time (in the old
 *	Context) at which the Divide was done.
 *
 *  This function is called internally by the MDI.
 *
 *	The Play Driver Cut notification function is called, if the program is 
 *  also being played back and a notification function has been registered.
 *
 *  @param[in]  sourceContext		old recording Context Handle
 *
 *  @param[in]	destDirectory		new recording directory specification
 *
 *	@param[in]	sourcePacket		packet number, within the old recording,
 *									of the Divide point.
 *
 *	@param[out]	pDestContext		new Context Handle, if META_SUCCESS
 *
 *  @param[out] pSourceTime			time of cut, if META_SUCCESS
 *
 *  @return META_SUCCESS if successful
 *
 *	@return	failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRecordDivideByPacket	(META_CONTEXT			sourceContext,
										 META_FILE_DIR			destDirectory,
										 META_PACKET_NUM		sourcePacket,
										 META_CONTEXT		   *pDestContext,
										 META_TIME			   *pSourceTime);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Show status of XTV Services (Metadata) context
 *
 *  Show status of XTV Services (Metadata) context
 *
 *  This function is called, for test purposes, to show a context's status.  It
 *	first shows the status of the Meta Manager and Connection Management, and
 *	then that of data within this module.
 *
 *  This function is called internally by the MDI.
 *
 *  @param[in]  contextHandle	context to be shown
 *
 *  @param[in]  fullStat		indicates detail of status information requested
 *
 *  @return META_SUCCESS if successful
 *
 *	@return	failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaContextStat	(META_CONTEXT		contextHandle,
							 int				fullStat);
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Get record services group and variable names
 *
 *   This function gets the names of the record service group and variable.
 *  
 *	 @param[out] ppPmtVarName		PMT variable name
 *  
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaGetPmtVarName(const char      **ppPmtVarName);
#endif

 
/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_RPL */
