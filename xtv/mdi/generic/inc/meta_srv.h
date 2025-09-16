/*===========================================================================*/
/** @mainpage  meta_srv.h -- XTV Services (Metadata) general include file
 * 
 *   This file contains definitions for access to various functions provided by
 * the XTV Services (Metadata) component, for use within XTV Services.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 * 
 * @author Eric Goldstein
 *
 * @date 2-12-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#ifndef _INC_META_SRV
#define _INC_META_SRV

#include "meta_def_nds.h"
#ifdef META_SUPPORT_STORE_DRM_DATA
#include "meta_sublicense_index.h"
#endif


/*
  Define identification string for the Hello message.
 */
#define _INC_META_SRV_HELLO	"$Workfile: Meta_srv.h $"

/*	
	This define is used in MetaSrvFilesClosedNotify for notifying
	a client when MDI files are closed for a certain mode.
	Currently, record mode is the only supported mode 	
*/
#define META_SRV_RECORD_MODE    1

/******************** TYPE DEFINITIONS ****************************************/

/* Definition of requestType	*/
typedef enum _META_REQUEST_TYPE
{
	META_REQ_CONVERT_CP,
	META_REQ_CONVERTED_CP
} META_REQUEST_TYPE;

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	@param[in] contextHandle
 *  @param[in] connectionHandle
 *	@param[out] pDataBuffer     {SIZEPARAM(bufferLength) SIZECONST(UNDEFINED)}
 *  @param[in] bufferLength
 *	@param[out] pDataLength
 *
 */
/*===========================================================================*/
typedef void (*META_FN_GET_RS_DATA)	(META_CONTEXT			contextHandle,
									 XCONNECTION			connectionHandle,
									 char				   *pDataBuffer,
									 unsigned int			bufferLength,
									 unsigned int		   *pDataLength);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	@param[in] contextHandle
 *  @param[in] connectionHandle
 *	@param[in] dataBuffer     {SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
 *  @param[in] dataLength
 *  @param[in] dataTime
 *	@param[in] dataPacketNumber
 *
 */
/*===========================================================================*/
typedef void (*META_FN_NOTIFY_RS_DATA)	(META_CONTEXT			contextHandle,
										 XCONNECTION			connectionHandle,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_TIME				dataTime,
										 META_PACKET_NUM		dataPacketNumber);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *	@param[in] pNotifyData
 *
 *
 */
/*===========================================================================*/
typedef void (*META_FN_TERM_NOTIFY)	(void *pNotifyData);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	@param[in] contextHandle
 *  @param[in] conversionStatus
 *
 */
/*===========================================================================*/
typedef void (*META_FN_CONVERT_END)	(META_CONTEXT			contextHandle,
									 META_STATUS			conversionStatus);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *	@param[in] contextHandle
 *  @param[in] convertedSoFar
 *  @param[in] conversionStatus
 *
 */
/*===========================================================================*/
typedef void (*META_FN_CONVERT_PROG)	(META_CONTEXT			contextHandle,
										 META_TIME				convertedSoFar,
										 META_STATUS			conversionStatus);

typedef	XULONG					META_SESSION;		/*!< @brief META_SESSION define a session Handle		*/
#define META_SESSION_INVALID	0
#define META_BASE_SESSION		(META_SESSION_INVALID + 1)

/*===========================================================================*/
/**	@brief @brief Notifies that processing of the request is completed {ASYNC}
  *
  *  @param[in]	sessionHandle sessionHandle a handle identifying the session
  *  @param[in]	status   The status of the request
  *  @param[in]	cookie   The cookie given by the client
  *  @param[in]	requestType The request type
  *  @param[in]	requestParamsLen The length of pRequestParams
  *  @param[in]	pRequestParams The request parameters
  *				{SIZEPARAM(requestParamsLen) SIZECONST(UNDEFINED)}
  *  @param[in]	additionalDescriptorsLen The length of pAdditionalDescriptors
  *  @param[in]	pAdditionalDescriptors Additional data
  *				{SIZEPARAM(additionalDescriptorsLen) SIZECONST(UNDEFINED)}
  *
  *  @sa #MetaSrvRegControlFunctionNotify
 */
/*===========================================================================*/
typedef void (*META_FN_CONTROL_FUNC_NOTIFY)	(
							META_SESSION			sessionHandle,
							META_STATUS				status,
							META_USER_COOKIE		cookie,
							META_REQUEST_TYPE		requestType,
							XULONG					requestParamsLen,
							void				   *pRequestParams,
							XULONG					additionalDescriptorsLen,
							XUCHAR				   *pAdditionalDescriptors);

/*===========================================================================*/
/**	@brief Notifies that files are closed {ASYNC}
  *
  *  @param[in]	connectionHandle	XTV Connection handle
  *  @param[in]	contextMode		The context mode for which the client asked to be 
  *								notified when its files are close
  *
  *  @sa #MetaSrvFilesClosedNotify
 */
/*===========================================================================*/
typedef void (*META_FN_FILES_CLOSED_NOTIFY)(
							XCONNECTION           connectionHandle,
							unsigned int          contextMode);

/*===========================================================================*/
/**	@brief @brief Notifies that to get the recording type
*
*  @param[in]	xconHandle	record xconnection handle
*  @param[out]	pXconType	the type of the xConnection
*
*/
/*===========================================================================*/
typedef META_STATUS (*META_SRV_XCON_TYPE_LISTENER)(
							XCONNECTION				xconHandle,
							XCON_TYPE				*pXconType);


/** @defgroup enums Enumerations
 *
 * @{
 */

/** @brief Define META_STATUS codes for use with functions defined here. 
 */
enum
{
	META_STATUS_SRV_BASE = 0x200,	/*!< @brief start of range for these codes		*/
	META_FAIL_CONV_STOPPED,			/*!< @brief by call to MetaStopCaConversion		*/
	META_FAIL_CONV_VER_ABORT,		/*!< @brief Verifier can't convert further		*/
	META_FAIL_CONV_VER_TEMP,		/*!< @brief Verifier can't convert -- try later	*/
	META_WARN_CONV_UNCHANGED,		/*!< @brief conversion didn't change data		*/
	META_FAIL_CONV_VERIFIER,		/*!< @brief Verifier can't convert this item	*/
	META_FAIL_CONV_NOT_AVAIL,		/*!< @brief can't start Conversion now			*/
	META_FAIL_NO_RECORD_TIME,		/*!< @brief Record Time not available			*/
	META_FAIL_INVALID_SESSION,      /*!< @brief invalid session handle parameter    */
	META_FAIL_WRONG_SESSION,        /*!< @brief the session handle is not of correct
												type */
	META_IN_PROGRESS,				/*!< @brief status OK, conversion in progress	*/
	META_CP_CONVERTED,				/*!< @brief	status OK: xECM converted			*/
	META_FAIL_NO_CALLBACK_REG,      /*!< @brief Callback function must be registered
										        before this function can be called  */
	META_FAIL_CP_NOT_FOUND,			/*!< @brief For xECM conversion, could not find 
												the corresponding ECM. indicates
												STB/server is not consistent.		*/
	META_FAIL_INVALID_PARAM,		/*!< @brief Unrecognized parameter - Invalid 
												request structure					*/
	META_FAIL_NOT_ENOUGH_SPACE,		/*!< @brief Queue full for conversion - Too 
											    many conversions. Need to wait
												until at least one will finish.		*/
	META_FAIL_UNRECOG_REQ_TYPE,		/*!< @brief Invalid parameter - Request type
												doesn’t exist						*/
	META_FAIL_CONVERT_UNAVAIL,		/*!< @brief Can not convert packet				*/
	META_FAIL_BAD_CP,				/*!< @brief CA data file does not contain vaild
												control information					*/
	META_FAIL_CP_UNCHANGED,			/*!< @brief control packet received already
												ready for storage, original packet
												may be saved						*/
	META_FAIL_INVALID_INPUT_FORMAT 	/*!< @brief For xECM conversion, provided 
	                                                RECM is not valid               */
};

/* These values should be used when polarity should be given as part of the
   parameters to MetaSrvControlFunction	*/
enum 
{
    META_SRV_POL_EVEN = 0,		/*	polarity even	*/
    META_SRV_POL_ODD  = 1		/*	polarity odd	*/
};

/* META_SRV_POL can only have values of the enum above */
typedef char META_SRV_POL;

/** @} 
    * End of group belonging
    */

/** @defgroup structs Structs 
 *
 * @{
 */
typedef struct _META_XECM_DATA
{
	XULONG			requestId;
	XUSHORT			ecmPid; 
	META_SRV_POL	ecmPolarity; 
	int				controlPacketLength; /* max length is META_CONTROL_PACKET_MAX */
	char		   *pControlPacket; 
    int				tagLength;
    char			tag[META_TAG_MAX];
    int				indexInfoLength;
    char			indexInfo[META_INDEX_INFO_MAX];
} META_XECM_DATA;	

/** @brief A struct that contains ES PID information
 */
typedef struct _PID_ENTRY
{
	unsigned long		esPid;
	unsigned long		pidType; 	/*to be casted to MW_XSTREAM_TYPE*/
	unsigned long		encType;	/*to be casted to XSTREAM_ENCODING_TYPE*/
	unsigned long 		tsType;		/*to be casted to XSTREAM_TRANSPORT_TYPE*/
	unsigned long		systemType;	/*to be casted to XSTREAM_SYSTEM_TYPE*/

}PID_ENTRY;

		
/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief registration for callback that update the recording type
*
*  This function is called, as part of STB startup, to
*	initialize the callback function that will be called to update the action 
*	type of the recording.
*
*	 @param[in] xConTypeListener	listener that will be called for each recording
*
*  @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaSrvRegXConnTypeNotify (META_SRV_XCON_TYPE_LISTENER	listener);

/*===========================================================================*/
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
									 const char				   *idString);

/*===========================================================================*/
/** @brief Get a Context for Cut or Divide
 *
 *   This function is called from the File System, when a Review Buffer is to be
 *   Cut (Chop) or Divided (Save From Review Buffer).  It attaches to or opens a
 *   Metadata Context for recording.
 *
 *	 @param[in]  directoryHandle		Review Buffer directory specification
 *
 *   @param[out] pContextHandle			-> Master Context handle to be passed to 
 *											functions below 
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvOpenForCut	(META_FILE_DIR			directoryHandle,
								 META_CONTEXT		   *pContextHandle);

/*===========================================================================*/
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
										 META_PACKET_NUM		dataPacketNumber);

/*===========================================================================*/
/** @brief Get time duration of a file
 * 
 *   This function returns the time duration of a file regardless of whether or
 *   not it is currently being recorded or played.
 *  
 *	 @param[in] directoryHandle			directory specification
 *
 *	 @param[in] pDuration				duration of file in milliseconds
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pDuration);

/*===========================================================================*/
/** @brief Get transport packet size of a file
 *
 *   This function returns the transport packet size in bytes of a file 
 *   regardless of whether or not it is currently being recorded or played.
 *
 *	 @param[in] directoryHandle			directory specification
 *
 *	 @param[in] pLen					transport packet size in bytes
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen);

/*===========================================================================*/
/** @brief Get video encoding type of a file
 *
 *   This function returns the video encoding type of a file 
 *   regardless of whether or not it is currently being recorded or played.
 *
 *	 @param[in] directoryHandle			directory specification
 *
 *	 @param[in] pVideoEncodingType		video encoding type
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType);

#ifdef META_SUPPORT_STORE_DRM_DATA
/*===========================================================================*/
/** @brief Get sublicense index for recorded file
 *
 *   This function returns the sublicense index of a file
 *   regardless of whether or not it is currently being recorded or played.
 *
 *	 @param[in] directoryHandle		directory specification
 *
 *	 @param[in] playPosition		current play position
 *
 *	 @param[out] pAssignment		sublicense applicable to play position
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvGetSubLicenseByDir(META_FILE_DIR          directoryHandle,
                                      META_TIME              playPosition,
                                      SUBLICENSE_ASSIGNMENT *pAssignment);
#endif

/*===========================================================================*/
/** @brief Start CA Conversion process
 *
 *   This function initiates conversion of CA information for a recording.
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
/*===========================================================================*/
META_STATUS MetaStartCaConversion	(META_FILE_DIR			directoryHandle,
									 XCONNECTION			connectionHandle,
									 XBOOL					resumeAllowed,
									 META_FN_CONVERT_END	fnCaConvertEnd,
									 META_FN_CONVERT_PROG	fnCaConvertProgress,
									 META_CONTEXT			*pContextHandle);

/*===========================================================================*/
/** @brief Stop CA Conversion process
 *
 *   This function stops an ongoing CA conversion process, which was started by a
 *   call to MetaStopCaConversion.
 *
 *	 @param[in] contextHandle			Metadata Context for the conversion process
 *
 *   @param[in] resumeLater			True if we may resume later from where we are
 *								            leaving off now, False if not
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaStopCaConversion	(META_CONTEXT			contextHandle,
									 XBOOL					resumeLater);

/*===========================================================================*/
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
										 XULONG				   *pRecordTimeAnsiSec);

/*===========================================================================*/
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
											XULONG			*pEndAnsiTimeSec);

/*===========================================================================*/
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
									 META_TIME			   *pBaseOffset);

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
 *	 @param[in] directoryHandle			Review Buffer directory specification
 *
 *	 @param[in] timeOffset				time (in milliseconds) to be converted
 *
 *	 @param[in] fromStart				True if timeOffset is from the start of the
 *								            file/recording, False if from the end
 *
 *   @param[out] pPacketOffset			the packet number corresponding to timeOffset
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR			directoryHandle,
										 META_TIME				timeOffset,
										 int					fromStart,
										 META_PACKET_NUM	   *pPacketOffset);

/*===========================================================================*/
/** @brief Convert File Time Offset to Packet Offset
 *
 *   This function converts a time offset within a file to a packet offset.  It is
 *   called from the File System, to compute the position at which a Review Buffer
 *   is to be Cut or Divided.
 *
 *** Note that the meaning of the fromStart param depends on a compile-time
 *** definition.  A special macro definition indicates a non-standard meaning,
 *** which is used by OpenTV's Review Buffer Test Application.  If that
 *** application is changed to use the same definition as the EPG/PSC, this
 *** conditional code can be removed.
 *
 *
 *	 @param[in] contextHandle			Metadata Context for Review Buffer (Master context)
 *
 *	 @param[in] timeOffset				time (in milliseconds) to be converted
 *
 *	 @param[in] fromStart				True if timeOffset is from the start of the
 *								            file/recording, False if from the end
 *
 *   @param[out] pPacketOffset			the packet number corresponding to timeOffset
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvTimeToPacket	(META_CONTEXT			contextHandle,
								 META_TIME				timeOffset,
								 int					fromStart,
								 META_PACKET_NUM	   *pPacketOffset);

/*===========================================================================*/
/** @brief convert program packet
 *
 *	 @param[in] directoryHandle		directory specification	
 *
 *	 @param[in] packetNumber		new position
 *
 *   @param[out] pTime	  time (from start of recording) at new position,
 *						  if META_SUCCESS or META_WARN_AFTER_END
 *						  or META_WARN_BEFORE_BEGIN
 *
 *   @param[out] pNewPacketNumber  packet number at new position,
 *						  if META_SUCCESS or META_WARN_AFTER_END
 *						  or META_WARN_BEFORE_BEGIN
 *	 @return   META_SUCCESS if successful and a value for the given
 *			   packet has been returned
 *
 *	 @return   META_WARN_AFTER_END if the packet specified
 *			   passed the last packet
 *
 *	 @return   META_WARN_BEFORE_BEGIN if the packet specified is before
 *			   the first packet
 *
 *	 @return   failure status otherwise
 *
 ******************************************************************************/
META_STATUS MetaSrvConvertPacket	(META_FILE_DIR		 directoryHandle,
									 META_PACKET_NUM     packetNumber,
									 META_TIME          *pTime,
									 META_PACKET_NUM    *pNewPacketNumber);

/*===========================================================================*/
/** @brief Cut a Review Buffer
 *
 *   This function is called from the File System, when a Review Buffer is Cut
 *   (Chopped).  It Cuts the Metadata files accordingly, and also returns the time
 *   at which the Cut was done.
 *   Most of the work is done by MetaRecordCutByPacket, which would be called by
 *   the Record Driver to do the Cutting.  This might be more logical, but for
 *   Sky+ the File System does this.
 *
 *	 @param[in] directoryHandle			Review Buffer directory specification
 *
 *	 @param[in] packetOffset			position, within the recording, of the Cut
 *
 *   @param[out] pTimeOffset			time of packetOffset, if META_SUCCESS
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSrvCutRecordingFile	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		packetOffset,
									 META_TIME			   *pTimeOffset);

/*===========================================================================*/
/** @brief Cut a Review Buffer
 *
 *   This function is called from the File System, when a Review Buffer is Cut
 *  (Chopped).  It Cuts the Metadata files accordingly, and also returns the time
 *  at which the Cut was done.
 *
 *	 @param[in] contextHandle			Metadata Context for Review Buffer
 *
 *	 @param[in] packetOffset			position, within the recording, of the Cut
 *
 *   @param[out] pTimeOffset			time of packetOffset, if META_SUCCESS
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSrvCutStart	(META_CONTEXT			contextHandle,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset);

/*===========================================================================*/
/** @brief Divide a Review Buffer
 *
 *   This function is called from the File System, when a Review Buffer is split
 *   in two, with the beginning saved as a new recording (Chopped and Saved).  The
 *   function Divides the Metadata files accordingly, and also returns the time
 *   at which the Divide was done.
 *
 *   Most of the work is done by MetaRecordDivideByPacket, which could be called by
 *   the Record Driver to do the Dividing.  This might be more logical, but for
 *   Sky+ the File System does this.
 *
 *
 *	 @param[in]  sourceDirectory		Review Buffer directory specification
 *
 *	 @param[in]  destDirectory			new recording directory specification
 *
 *	 @param[in]  packetOffset			position, within the recording, of the Cut
 *
 *   @param[out] pTimeOffset			time of packetOffset, if META_SUCCESS
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvDivideFile	(META_FILE_DIR			sourceDirectory,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		packetOffset,
								 META_TIME			   *pTimeOffset);

/*===========================================================================*/
/** @brief Divide a Review Buffer
 *
 *   This function is called from the File System, when a Review Buffer is split
 *   in two, with the beginning saved as a new recording (Chopped and Saved).  The
 *   function Divides the Metadata files accordingly, and also returns the time
 *   at which the Divide was done.
 *
 *
 *	 @param[in] sourceContext			Metadata Context for Review Buffer (Master)
 *
 *	 @param[in] destDirectory			new recording directory specification
 *
 *	 @param[in] packetOffset			position, within the Review Buffer, of the Cut
 *
 *   @param[out] pTimeOffset			time of packetOffset, if META_SUCCESS
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSrvDivide	(META_CONTEXT			sourceContext,
							 META_FILE_DIR			destDirectory,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset);

/*===========================================================================*/
/** @brief Release Context after Cut or Divide
 *
 *   This function is called from the File System, after a Review Buffer has been
 *   Cut (Chop) or Divided (Save From Review Buffer).  It detaches from the
 *   Metadata Context for recording.
 *
 *	 @param[in] contextHandle			Metadata Context for Review Buffer
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvCloseAfterCut	(META_CONTEXT			contextHandle);

/*===========================================================================*/
/** @brief Terminate the MDI
 *
 * @param[in]fnTermNotify		function to be called when the MDI has shut down
 * @param[in]pNotifyData		data that will be returned to the caller of this
 *								function when fnTermNotify is called.
 *
 *  @return	META_ASYNCHRONOUS if successful, 
 *	@return	META_IN_USE if there is already a pending termination 
 *			request, failure status otherwise.
*/
/*===========================================================================*/
META_STATUS MetaSrvTerm	(META_FN_TERM_NOTIFY	fnTermNotify,
						 void				   *pNotifyData);


/*===========================================================================*/
/** @brief Opens a session corresponding to the given directory
 *
 *   The opened session can be used for both getting data of previously stored
 *	 recordings or for general purpose control function.
 *   
 *	 @param[in] directoryHandle			The directory handle, which allows
 *									    the Metadata Indexer to identify the
 *									    MDI session
 *
 *	 @param[out] pSessionHandle		    A handle identifying the MDI session
 *									    corresponding to the specified 
 *									    directory
 *
 *	 @return META_SUCCESS if this request was successfully processed
 *
 *	 @return failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvOpenSessionByDir(META_FILE_DIR     directoryHandle,
                                    META_SESSION	 *pSessionHandle);

/*===========================================================================*/
/**   @brief Opens a control session
  *
  *   The opened session is NOT used to read data or manipulate data from
  *   previously stored recordings
  *
  *   @param[out] pSessionHandle a handle identifying the control session;
  *				  This value will be used in any future reference to the
  *				  control session opened by this call
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_NO_AVAIL_CONTEXT If this request failed due to
  *           lack of available session handle IDs
  */
/*===========================================================================*/
META_STATUS MetaSrvOpenSession(META_SESSION	     *pSessionHandle);

/*===========================================================================*/
/** @brief Close a MDI session corresponding to the given handle
 *   
 *	 @param[in] sessionHandle			A handle identifying the MDI session
 *									    to close
 *
 *	 @return META_SUCCESS if this request was successfully processed
 *	 @return META_FAIL_INVALID_SESSION if this request failed due to invalid
 *									   session parameter
 *	 @return failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvCloseSession(META_SESSION    sessionHandle);

/*===========================================================================*/
/** @brief Requests from the Metadata Indexer the position [bytes] 
 *		   corresponding to a specified time in the program
 *   
 *	 @param[in] sessionHandle			A handle identifying the MDI session 
 *
 *	 @param[in] timeOffset				The time to be converted, measured 
 *										from the start of recording, without
 *										any cuts
 *
 *	 @param[out] pTime					The converted time, measured from the
 *										start of recording
 *
 *	 @param[out] pByte				    The position in bytes in the program 
 *										corresponding to the specified time
 *
 *	 @return META_SUCCESS if this request was successfully processed; 
 *						  position is the position corresponding to the 
 *						  specified time
 *
 *	 @return META_WARN_BEFORE_BEGIN if the specified time was before the first
 *									recorded entry; The time of that first 
 *									entry was returned
 *
 *	 @return META_WARN_AFTER_END if the specified time was after the last 
 *								 recorded entry; The time of that last entry
 *								 was returned
 *
 *	 @return META_FAIL_INVALID_SESSION if this request failed due to invalid
 *									   session parameter
 *
 *	 @return META_FAIL_WRONG_SESSION the session handle is not of correct
 *								     type, i.e. the session handle is of
 *									 a control session and thus conversion
 *									 cannot be calculated.
 *
 *	 @return failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvConvertTimeToBytes(META_SESSION    sessionHandle,
									  META_TIME       timeOffset,
									  META_TIME		  *pTime,
									  XI64            *pByte);

/*===========================================================================*/
/** @brief Requests from the Metadata Indexer the time corresponding to a 
 *		   specified position [bytes] in the program
 *   
 *	 @param[in] sessionHandle			A handle identifying the MDI session 
 *
 *	 @param[in] byteOffset				The position in bytes the program to be 
 *										converted
 *
 *	 @param[out] pTime					The converted time, measured from the
 *										start of recording, without any cuts
 *
 *	 @param[out] pByte	      			The position in bytes within the 
 *										program corresponding to the converted
 *									    time
 *
 *	 @return META_SUCCESS if this request was successfully processed; time is
 *						  the time corresponding to the specified position
 *
 *	 @return META_WARN_BEFORE_BEGIN if the specified position was before the
 *									first recorded entry; The position of that
 *									first entry was returned
 *
 *	 @return META_WARN_AFTER_END if the specified position was after the last
 *								 recorded entry; The position of that last 
 *								 entry was returned
 *
 * 	 @return META_FAILURE if this request failed due to general error
 *
 *	 @return META_FAIL_INVALID_SESSION if this request failed due to invalid
 *									   session parameter
 *
 *	 @return META_FAIL_WRONG_SESSION the session handle is not of correct
 *								     type, i.e. the session handle is of
 *									 a control session and thus conversion
 *									 cannot be calculated.
 *
 *	 @return failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvConvertBytesToTime(META_SESSION    sessionHandle,
									  XI64            byteOffset,
									  META_TIME		  *pTime,
									  XI64            *pByte);

/*===========================================================================*/
/** @brief Informs that the given session handle is binded to the given 
 *         PDL context handle
 *
 *	@param[in] sessionHandle A handle identifying the MDI session
 *  @param[in] contextHandle A context identifying a PDL context
 *
 *  @return META_SUCCESS if successful
 *	@return META_FAIL_INVALID_SESSION if this request failed due to invalid
 *									  session parameter
 *  @return failure status if an error occurred
 *
 *  @pre a control session is opened for the given session handle
 */
/*===========================================================================*/
META_STATUS MetaSrvBindPdlSession(META_SESSION	sessionHandle,
								  META_CONTEXT	contextHandle);

/*===========================================================================*/
/** @brief Registers a callback function to a control session
 *
 *  If a callback function is already registered, it will be overriden.
 *
 *	@param[in] sessionHandle A handle identifying the MDI session
 *  @param[in] fnControlNotify A callback function to be called when
 *	           processing is done
 *  @param[in] cookie A user cookie to be returned by the callback function
 *
 *  @return META_SUCCESS if successful
 *	@return META_FAIL_INVALID_SESSION if this request failed due to invalid
 *									  session parameter
 *  @return failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvRegControlFunctionNotify(
						META_SESSION					sessionHandle,
						META_FN_CONTROL_FUNC_NOTIFY		fnControlNotify,
						META_USER_COOKIE				cookie);

/*===========================================================================*/
/** @brief General purpose function used to send CA requests via the MDI
  *
  *   If an error status is returned, META_FN_CONTROL_FUNC_NOTIFY won't be
  *   called.
  *
  *  @param[in]	sessionHandle sessionHandle a handle identifying the session
  *  @param[in]	requestType The request type
  *  @param[in]	requestParamsLen The length of pRequestParams
  *  @param[in]	pRequestParams The request parameters
  *				{SIZEPARAM(requestParamsLen) SIZECONST(UNDEFINED)}
  *  @param[in]	additionalDescriptorsLen The length of pAdditionalDescriptors
  *  @param[in]	pAdditionalDescriptors Additional data
  *				{SIZEPARAM(additionalDescriptorsLen) SIZECONST(UNDEFINED)}
  *
  *	 @return META_SUCCESS If this request succeeded
  *	 @return META_FAIL_INVALID_SESSION if this request failed due to invalid
  *									   session parameter
  *  @return META_FAIL_NO_CALLBACK_REG Callback function must be registered
  *
  *	 @return failure status otherwise
  *
  *  @pre a control session is opened for the given session handle and
  *       a callback function is already registered.
  *
  *  @sa #META_FN_CONTROL_FUNC_NOTIFY
 */
/*===========================================================================*/
META_STATUS MetaSrvControlFunction (
							META_SESSION		sessionHandle,
							META_REQUEST_TYPE	requestType,
							XULONG				requestParamsLength,
							void			   *pRequestParams,
							XULONG				additionalDescriptorsLen,
							XUCHAR			   *pAdditionalDescriptors);

/*===========================================================================*/
/** @brief Get a recording's safe duration, in msec
 *
 * This function receives the recorded file url, and returns the “safe”
 * duration of the recording. It will return the actual duration if there’s only
 * one XMD file (i.e.: the recording was closed properly), or else – it will return
 * the actual duration minus two flush periods (i.e.: if the duration is 1 hour,
 * and flush timer is fired every 30 seconds, the function will return 59 minutes).
 * The MW should decide what to do with this information, and may request to perform
 * “divide” of the MDI files.
 * If the recording was divided, the DIVIDE function will only create XMD file, thus
 * after the recovery performed by the ULC, the MetaRecordDivideByPacket will return
 * the same value as MetaGetDuration.
 *
 * @param[in] directoryHandle		: The recording directory.
 *
 * @param[out] pLastTime The time of the last safe MDI index (in milliseconds
 *						 from the beginning of the recording)
 *
 * @param[out] pLastPacket	Packet corresponding the duration time. Packet
 *							number will be required for MetaSrvDivideFile.
 *
 *  @return	META_SUCCESS if successful, failure status otherwise
 */
 /*===========================================================================*/
META_STATUS MetaGetSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
										  META_TIME		   *pLastTime,
										  META_PACKET_NUM  *pLastPacket);

/*===========================================================================*/
/** @brief Truncate MDI files for an existing recording
 *
 * This function is called to truncate MDI information at a given offset.
 *
 * @param[in] directoryHandle	platform-specific handle, used to open all of
 *								the Metadata files
 *
 * @param[in] truncateOffset	packet at which to truncate the data. The MDI
 *								information	past that packet will no longer be
 *								used or provided during subsequent usage of
 *								the recording.
 * @param[out] pTime The time corresponds to the truncateOffset (in milliseconds
 *						 from the beginning of the recording)
 *
 *  @return	META_SUCCESS if successful, failure status otherwise
 *		
 */
/*===========================================================================*/
META_STATUS MetaTruncateByPacket	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		truncateOffset,
									 META_TIME			   *pTime);

/*===========================================================================*/
/** @brief Set the ES PIDs for this recording
 * 
 *   Set the ES PIDs for this recording
 *   
 *   This function is called before startRecord and requestCaComponent
 *	 If two successive recordings use the same Xconnection, 
 *	 MetaSrvUnSetEsPids for the first recording MUST be called before 
 *	 MetaSrvSetEsPids for the second.
 *
 *	 @param[in] connectionHandle		XConnection
 *
 *	 @param[in] pPidEntry				list (an array) of the ES PIDs that may 
 *										be/become scrambled during the recording
 *
 *	 @param[in] numberOfPids			number of pids in the list pPidEntry
 *
 *	 @param[in] isNewPMT				a boolean flag that indicates whether
 *										this is a new PMT 
 *										or a change of the current PMT
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvSetEsPids (	XCONNECTION		connectionHandle,
								PID_ENTRY		*pPidEntry,
								unsigned int 	numberOfPids,
								XBOOL			isNewPMT);	/*currently, it is always XTRUE*/

/*===========================================================================*/
/** @brief Unset the ES PIDs for this recording
 * 
 *   Unset the ES PIDs for this recording
 *   
 *   This function is called after stopRecord and removeCa.
 *	 If two successive recordings use the same Xconnection, 
 *	 MetaSrvUnSetEsPids for the first recording MUST be called before 
 *	 MetaSrvSetEsPids for the second.
 *
 *	 @param[in] connectionHandle		XConnection
 *
 *	 @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSrvUnSetEsPids(XCONNECTION		connectionHandle);

/*===========================================================================*/
/** @brief Register files close notificaiton
 *
 *  This function is called at initialization time, to save a pointer to the
 *  XTV close file's notification function. Note that the same function is
 *  used for all record contexts.
 *
 * @param[in  fnFilesClosedNotify	callback function to notify client 
 *									when files are closed
 *
 * @param[in] contextMode			Currently only META_SRV_RECORD_MODE
 *									is supported!
 *
 *
 *  @return	META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSrvRegFilesClosedNotify(
						META_FN_FILES_CLOSED_NOTIFY		fnFilesClosedNotify,
						unsigned int                    contextMode);

/*===========================================================================*/
/** @brief Enables/disables ES_PES_INDEXING feature
 *	If bSetEsPesIndexingMode == XTRUE sets the ES_PES_INDEXING to eanbled
 *	If bSetEsPesIndexingMode == XFALSE sets the ES_PES_INDEXING to disabled
 * 	In case is set to XTRUE while not supported by RASP, returns an error
 * 
 *  Called by FOSH
 *  Shouldn't be called while active recording exists
 *
 * @param[in] bSetEsPesIndexingMode		desired mode of the PES_INDEXING
 *
 *
 *  @return	META_SUCCESS if successful, failure status otherwise
 *			if META_FAILURE is returned -no change will take place
 */
/*===========================================================================*/
META_STATUS MetaSrvSetEsPesIndexingMode (XBOOL              bSetEsPesIndexingMode);


/*===========================================================================*/
/** 	@brief Gets the index assignments that are in effect at or after
*		  @brief the given packet number. 
*
*	Called by trascoding
*	
*	@param[in] playConHandle	context handle for this playback
*
*	@param[in] variableName	The variabl name of the wanted assignments
*
*	@param[in] packetNumber	The packet number from beginning of the recording from which the returned assignments must be in effect.
*
*	@param[in] requestedAssignmentsCount	The requested number of assignments
*
*	@param[out] pReturnedAssignmentsCount	The actual returned number of assignments, or 0 if no assignments were found.
*
*	@param[out] aAssignmentData An array, allocated by the caller, of
*				  assignments of the specified index handle. The order of the 
*				  assignments in the array is the same as the order in the recording.
*				  the assignment with the smallest packet number will be the
*				  first in the array, and the assignment with the biggest packet
*				  number will be the last in the array.
*
* 	 @return META_SUCCESS if successful, failure status otherwise
*/
/*===========================================================================*/

META_STATUS MetaSrvGetNextAssignmentsDataFromPacket(_in_ META_CONTEXT        	playConHandle,
													_in_ const char         	*variableName,
													_in_ META_PACKET_NUM    	packetNumber,
													_in_ XULONG             	requestedAssignmentsCount,
													_out_ XULONG             	*pReturnedAssignmentsCount,
													_out_ ASSIGNMENT_DATA		*aAssignmentData);


/*===========================================================================*/
/** @brief Store a new assignment during record
 *
 *
 *  Called by transcoding
 *  In case of append record the function adds the append packet to the packet number received from user
 *  
 *
 * @param[in] contextHandle		context handle for the recording.
 *
 * @param[in] variableName			The variable name the user want to save.
 *
 * @param[in] assignmentData		The assignment the user want to save.
 *
 *
 *  @return	META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/

META_STATUS MetaSrvStoreAssignemntData(	_in_ META_CONTEXT                        contextHandle,
										_in_ const char                          *variableName,
										_in_ ASSIGNMENT_DATA                     assignmentData);

/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_SRV */
