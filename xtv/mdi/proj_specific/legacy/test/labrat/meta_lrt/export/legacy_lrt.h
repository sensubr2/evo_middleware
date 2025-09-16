/*===========================================================================*/ 
/** @mainpage legacy_lrt.h 
*
* @note This file contain functions which we'll call  instead of the function
* of the mdi to solve the problem of accord with labarat
*/
/*===========================================================================*/ 

#ifndef LEGACY_LRT_H
#define LEGACY_LRT_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"


/******************** TYPE DEFINITIONS ****************************************/

/*===========================================================================*/ 
/** @brief PMT callback function {ASYNC}
 *	  
 *     
 *
 *	 @param[in] contextHandle		 A handle for a metadata context
 *
 *   @param[in] pPmtData			 A pointer to a bufferholding the PmtData. 
 * The buffer is allocated only for the duration of the call of fnPmtNotify.
 * The Play Driver must copy this information into its own buffer if it
 * intends to keep it for later use{SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
 *	
 *   @param[in] dataLength			lenght in bytes of the PmtData
 *
 *   @param[in] startPacketNumber	Number of the packet within the content
 *									from which the PmtData is in effect
 */
/*===========================================================================*/ 
typedef void(*META_FN_PMT_NOTIFY_LRT)(META_CONTEXT			contextHandle,
									  const char		   *pPmtData,
									  int					dataLength,
									  META_PACKET_NUM		startPacketNumber);




/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{

 */

/*===========================================================================*/ 


/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/ 
/** @brief This function is called to open a Context for the Record Driver to
 * Record a	new program's Metadata, or to Append to an existing program's.
 *
 *  @param[in]  number		platform-specific handle, used to open all of the
 *							Metadata files; NULL for memory-resident Metadata
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the
 *									source and destination of the recording
 *
 *  @param[in]  appendOffset		number of packets in existing program to
 *									be appended to, or 0 if a new program
 *
 *  @param[in]  cycleTime			milliseconds of data that must be held,
 *	if Metadata is to be stored in cyclic buffer; 0 if not cyclic
 *
 *	@param[out] pContextHandle      if META_SUCCESS, set to new
 *									Master Context Handle
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/ 
META_STATUS MetaStartRecord_Lrt	(int                    number,
								XCONNECTION			    connectionHandle,
								META_PACKET_NUM		    appendOffset,
								META_TIME				cycleTime,
								META_CONTEXT		   *pContextHandle);



/*===========================================================================*/ 
/** @brief This function is called to open a Context for the Record Driver to
 * Record a new program's Metadata, or to Append to an existing program's.
 *
 *  @param[in]  number		platform-specific handle, used to open all of the
 *							Metadata files; NULL for memory-resident Metadata
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the
 *									source and destination of the recording
 *
 *	@param[out] pContextHandle		if META_SUCCESS, set to new Master
 *									Context Handle
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/ 
META_STATUS MetaStartPlayback_Lrt	(int					number,
									 XCONNECTION			connectionHandle,
									 META_CONTEXT		   *pContextHandle);





/** @brief This function is called to open a Context for the Record Driver to Record a
 *	new program's Metadata, or to Append to an existing program's.
 *
 *  @param[in]  directory				platform-specific handle, used to open all of the
 *										Metadata files {SIZECONST(UNDEFINED)}
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the source and
 *										destination of the recording
 *
 *  @param[in]  appendOffset		number of packets in existing program to be appended
 *										to, or 0 if a new program
 *
 *  @param[in]  cycleTime			milliseconds of data that must be held, if Metadata
 *										is to be stored in cyclic buffer; 0 if not cyclic
 *
 *	@param[out] pContextHandle		if META_SUCCESS, set to new Master Context Handle
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*META_STATUS MetaStartRecord_Lrt	(const char *directory,
								XCONNECTION			connectionHandle,
								META_PACKET_NUM		appendOffset,
								META_TIME				cycleTime,
								META_CONTEXT		   *pContextHandle);*/


/******************************************************************************/
/** @brief This function is called to open a Context for the Record Driver to Record a
 *	new program's Metadata, or to Append to an existing program's.
 *
 *  @param[in]  directory				platform-specific handle, used to open all of the
 *										Metadata files {SIZECONST(UNDEFINED)}
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the source and
 *										destination of the playback
 *
 *	@param[out] pContextHandle		if META_SUCCESS, set to new Play Context Handle
 * 
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*META_STATUS MetaStartPlayback_Lrt	(const char			*directory,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle);*/


/*===========================================================================*/ 
/** @brief This function is called by the Record Driver, to save PMT data for
 *	use by the Play Driver when the program currently Recording is Played.
 *  The format of the data is not specified at this level.
 *
 *  @param[in]  contextHandle		Handle of the Recording Context
 *
 *  @param[in]  pPmtData			-> data to be saved
 *								{SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
 *
 *  @param[in]  dataLength			number of bytes of data
 *
 *  @param[in]  startPacketNumber	packet, within the content, from which the
 *									data is in effect
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/ 
META_STATUS MetaSavePmtData_Lrt	(META_CONTEXT			contextHandle,
								 const char			   *pPmtData,
								 int					dataLength,
								 META_PACKET_NUM		startPacketNumber);

/*===========================================================================*/ 
/** @brief This function is called at initialization time, to save a pointer
 * to the Play Driver's PMT notification function.  Note that the same
 * function is used for all Playing contexts.
 *
 *  @param[in]  fnPmtNotify notification function for changes to PMT data
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/ 
META_STATUS MetaRegPlayPmtNotify_Lrt(META_FN_PMT_NOTIFY_LRT		fnPmtNotify);


/*===========================================================================*/ 
/** @brief This function is called to open a Context for the Record Driver to
 * Record a	new program's Metadata, or to Append to an existing program's.
 *
 *  @param[in]directory_lrt	Directory specification
 *							
 *
 *	@param[out] pDuration       duration of file in milliseconds{SIZECONST(1)}
 *							
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/ 
META_STATUS MetaSrvGetDuration_Lrt	(int					directory_lrt,
									 META_TIME			   *pDuration);

/*===========================================================================*/ 
/** @brief Convert File Time Offset to Packet Offset
 *
 *   This function converts a time offset within a file to a packet offset.  It is
 *   called from the File System, to compute the position at which a Review Buffer
 *   is to be Cut (Chopped).
 *
 *** Note that the meaning of the fromStart param depends on a compile-time
 *** definition.  A special macro definition indicates a non-standard meaning,
 *** which is used by OpenTV's Review Buffer Test Application.  If that
 *** application is changed to use the same definition as the EPG/PSC, this
 *** conditional code can be removed.
 *
 *   @param[in]directory_lrt		Directory specification
 *	 
 *   @param[in] timeOffset		time (in milliseconds) to be converted
 *
 *	 @param[in] fromStart		True if timeOffset is from the start of the
 *								file/recording, False if from the end
 *
 *   @param[out] pPacketOffset	the packet number corresponding to
 *								timeOffset{SIZECONST(1)}
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/ 
META_STATUS MetaSrvConvertFileOffset_Lrt(int        	  directory_lrt,
										 META_TIME		  timeOffset,
										 int			  fromStart,
										 META_PACKET_NUM *pPacketOffset);



/** @} 
    * End of group belonging
    */
#endif /*H_LEGACY*/
