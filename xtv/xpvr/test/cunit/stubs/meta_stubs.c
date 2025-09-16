/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#include "meta_srv.h"
#include "xtvfsapi.h"


/** @brief Get the ANSI time of the first packet and the last packet of a recording
 *
 * This function returns the ANSI time of the first packet and the last packet
 * of a recording
 *
 * @param[in]	directoryHandle			directory specification
 * @param[out]	pBeginningAnsiTimeSec	ANSI time of the beginning of the recording
 * @param[out]	pEndAnsiTimeSec			ANSI time of the end of the recording
 *
 *
 * @return	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvGetBeginAndEndAnsiTimeByDir (
											META_FILE_DIR	 directoryHandle,
											XULONG			*pBeginningAnsiTimeSec,
											XULONG			*pEndAnsiTimeSec){
return 0;
}

/** @brief Add a new Record Start Data Component
 *
 *   This function registers a new Component for storage and notification of
 *	 Record Start Data.
 *  
 *	 @param[in] fnGetRecStartData		function to get Record Start Data for storage
 *
 *	 @param[in] fnNotifyRecStartData	function to notify of Record Start Data
 *
 *	 @param[in] idString				component ID string {SIZECONST(20)}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvRegRecStartData	(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 const char				   *idString){
return 0;
}


/** @brief Get Record Time of current Playback position
 *
 *   This function returns the time at which the current Playback position was
 *   recorded, based on the current Record Time Descriptor.
 *
 *	 @param[in]  contextHandle			Metadata Context for playback
 *
 *   @param[out] pTimeOffsetMsec		-> current position offset from start of recording
 *
 *   @param[out] pRecordTimeAnsiSec		-> time at which current position was recorded
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaGetPlaybackRecordTime	(META_CONTEXT			contextHandle,
										 META_TIME			   *pTimeOffsetMsec,
										 XULONG				   *pRecordTimeAnsiSec){

pTimeOffsetMsec->DontUseIt[0] = 10000;
*pRecordTimeAnsiSec = 10;


return 0;
}
										 
/** @brief Returns if files are open in a given directory for a given mode.
 *	In case files are still open for that mode, it will register a notify 
 *  function that will be called once the files are closed				
 *
 * @param[in  fnFilesClosedNotify	callback function to notify client 
 *									when files are closed
 *
 * @param[in] directoryHandle		directoryHandle
 *
 * @param[in] contextMode			Currently only META_SRV_RECORD_MODE
 *									is supported!
 *
 * @param[in] cookie				A user cookie to be returned by 
 *									the callback function
 *
 * @param[out] pbFilesAreClosed		XTRUE - In case files are closed
 *									for the given context and mode, when 
 *									MetaSrvFilesClosedNotify is called.
 *									NO notification will be called.
 *							!!! important note:
 *									XTRUE - doesn't necessarily mean 
 *									that the directory exists!!
 *									
 *									XFALSE - In case files are open
 *									for the given context and mode, when 
 *									MetaSrvFilesClosedNotify is called.
 *									Notification will be called once files 
 *									are closed
 *
 *  @return	META_SUCCESS if successful, failure status otherwise
 *			if META_FAILURE is returned - the notify will NOT be called and
 *			pbFilesAreClosed will NOT be initialized!!
 */
/*===========================================================================*/
META_STATUS MetaSrvFilesClosedNotify(
						META_FN_FILES_CLOSED_NOTIFY		fnFilesClosedNotify,
						META_FILE_DIR                   directoryHandle,
						unsigned int                    contextMode,
						META_USER_COOKIE				cookie,
						XBOOL                           *pbFilesAreClosed){
return 0;
}

/** @brief Assign Recording Start Data
 *
 *   This function is called by a Component that wants to store its Record Start
 *   Data directly, rather than via the fnGetRecStartData function.
 *  
 *	 @param[in] contextHandle			Metadata Master Context
 *
 *	 @param[in] idString				component ID string {SIZECONST(20)}
 *
 *	 @param[in] dataBuffer				the Recording Start Data {SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
 *
 *	 @param[in] dataLength				the length of the Recording Start Data 
 *
 *   @param[in] dataPacketNumber		the packet at which the Data is set
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvStoreRecStartData	(META_CONTEXT			contextHandle,
										 const char			   *idString,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_PACKET_NUM		dataPacketNumber){
return 0;
}

/** @brief Reset Time Base for a recording
 *
 *   This function sets a recording's Time Base, the point at which its time is 0,
 *   to the current start of the recording.  Any portion that has been Cut is
 *   considered to have happened before then.
 *
 *	 @param[in] directoryHandle			directory specification
 *
 *   @param[out] pBaseOffset			 change in Time Base from previous value
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvResetTimeBase	(META_FILE_DIR			directoryHandle,
									 META_TIME			   *pBaseOffset){
return 0;
}

META_STATUS MetaSrvRegFilesClosedNotify( META_FN_FILES_CLOSED_NOTIFY  fnFilesClosedNotify,unsigned int contextMode){
return 0;
}

META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR			directoryHandle,
										 META_TIME				timeOffset,
										 int					fromStart,
										 META_PACKET_NUM	   *pPacketOffset)
{
return 0;
}

META_STATUS MetaSrvConvertPacket	(META_FILE_DIR		 directoryHandle,
									 META_PACKET_NUM     packetNumber,
									 META_TIME          *pTime,
									 META_PACKET_NUM    *pNewPacketNumber)
{
return 0;
}

XTVFSSTATUS XTVFS_stat(char *path, XTVFSFileStatus *pinfo)
{
	return 0;

}

/*===========================================================================*/

/*!<
  \Description: get the streaming position on this connection. This is same as XMW_CONN_GetPosition() Except offset_type
  \Parameters:
      \- connection : connection
      \- request_tag : tag identifying the request, to be used when returning the response in a notification
     \- offset_type: offset type from where position is required.
      \- position_milli : current position relative to the offset type requested in milliseconds.
         Zero if status == XSTATUS_ASYNCHRONOUS
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

XSTATUS XMW_CONN_GetPositionEx(_in_ XCONNECTION xconnection,
                                                _in_ XULONG request_tag,
                                                _in_ XPOSITION_OFFSET offset_type,
                                                _out_ XDURATION *position_milli)
 {

	  return 0;
 }


