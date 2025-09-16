/*
    Copyright (c) NDS Limited 2008
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/** 
 

<h2>PDL manager interface </h2>
 
*/

#ifndef PDL_H_
#define PDL_H_


/**
 @defgroup PDL_Func  PDL manager interface
 @{
*/


/** @brief PDLReqState state of the request 
*/
typedef enum _PDLReqState
{
		PDLReq_PAUSED,			/*!< @brief request is paused */
		PDLReq_ACTIVE,			/*!< @brief request is active */
		PDLReq_COMPLETE,		/*!< @brief request is completed */
		PDLReq_FAILED			/*!< @brief request has failed */
} PDLReqState;

/** @brief PDLReqProgressState progress state of the request 
*/
typedef enum _PDLReqProgressState
{
		PDLReq_EMPTY,			/*!< @brief nothing is received yet */
		PDLReq_TOC,				/*!< @brief NFF header file is received */
		PDLReq_INDEX_RECEIVED,	/*!< @brief index is received */
		PDLReq_INDEX_CONVERTED,	/*!< @brief index is converted */
		PDLReq_TS_RECEPTION,	/*!< @brief receiveing TS file */
		PDLReq_TS_COMLETE		/*!< @brief TS file reception is completed */
} PDLReqProgressState;

/** @brief PDL_ReqStatus Status of a download request 
*/
typedef struct _PDLReqStatus
{
	int					assetId;							/*!< @brief id of the asset */
	PDLReqState			reqState;							/*!< @brief state of the request */
	PDLReqProgressState	reqProgressState;					/*!< @brief progress state of the request */
	XI64				sizeLoaded;							/*!< @brief size, in byte, already loaded */
	XI64				totalSize;							/*!< @brief total size, in byte, of the asset */
	int					estimated_remainingDownloadtime;	/*!< @brief estimated remainin time, in seconds */
	boolean				assetPlayable;						/*!< @brief flag indicating if the asset is already playable */
	int					errorStatus;						/*!< @brief error status */
} PDL_ReqStatus;


/**  @brief Open a PDL session.
  *  @param[out] sessionId id of the session
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @post PDL_CloseSession has to be called to close the session
  *  @see @link PDL_CloseSession PDL_CloseSession @endlink 
  */
int PDL_OpenSession(int *sessionId);

/**  @brief Close a PDL session.
  *  @param[in] sessionId id of the session
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the session must have been created by the function PDL_OpenSession
  *  @post the session is closed
  *  @see @link PDL_OpenSession PDL_OpenSession @endlink 
  */
int PDL_CloseSession(int sessionId);

/**  @brief Initiate a download request.
  *  @param[in] sessionId id of the session
  *  @param[in] AssetId id of the asset to download
  *  @param[in] URI URI of the asset in the server
  *  @param[in] folderName name of the folder where the asset has to be stored in the xSB
  *  @param[out] requestHandle handle of the request 
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the session must have been created by the function PDL_OpenSession
  *  @post the request is created and a handle is associated to this request
  *  @see @link PDL_OpenSession PDL_OpenSession @endlink 
  */
int PDL_DownloadRequestInitiate(
				int sessionId, 
				long AssetId,
				char *URI, 
				char *folderName, 
				int *requestHandle);

/**  @brief Retrieve status information about a pending request.
  *  @param[in] sessionId id of the session
  *  @param[in] requestHandle handle of the request
  *  @param[out] aReqStatus status of the request. See @link PDL_Func PDL_ReqStatus @endlink for status structure
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the download request must have been initiated
  *  @see @link PDL_DownloadRequestInitiate PDL_DownloadRequestInitiate @endlink 
  */
int PDL_GetDownloadRequestStatus(
		int sessionId,
 		int requestHandle,
		PDL_ReqStatus *aReqStatus);



/**  @brief Cancel a download request. If the download request is completed, this operation has no effect
  *  @param[in] sessionId id of the session
  *  @param[in] requestHandle handle of the request
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the download request must have been initiated
  *  @see @link PDL_DownloadRequestInitiate PDL_DownloadRequestInitiate @endlink 
  */
int PDL_CancelDownloadRequest(
		int sessionId,
 		int requestHandle);


/**  @brief Cancel a download request. The download files are always deleted whatever the state of the download request
  *  @param[in] sessionId id of the session
  *  @param[in] requestHandle handle of the request
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the download request must have been initiated
  *  @see @link PDL_DownloadRequestInitiate PDL_DownloadRequestInitiate @endlink 
  */
int PDL_DeleteDownloadRequest(
		int sessionId,
 		int requestHandle);

/**  @brief Pause a download request
  *  @param[in] sessionId id of the session
  *  @param[in] requestHandle handle of the request
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the download request must have been initiated and the request must in state PDLReq_ACTIVE
  *  @post the download request is in state PDLReq_PAUSED
  *  @see @link PDL_DownloadRequestInitiate PDL_DownloadRequestInitiate @endlink 
  */
int PDL_PauseDownloadRequest(
		int sessionId,
 		int requestHandle);

/**  @brief Resume a download request
  *  @param[in] sessionId id of the session
  *  @param[in] requestHandle handle of the request
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the download request must have been initiated and the request must in state PDLReq_PAUSE
  *  @post the download request is in state PDLReq_ACTIVE
  *  @see @link PDL_PauseDownloadRequest PDL_PauseDownloadRequest @endlink 
  */
int PDL_ResumeDownloadRequest(
		int sessionId,
 		int requestHandle);

/**  @brief Retrieve the list of pending request
  *  @param[in] sessionId id of the session
  *  @param[out] nbRequest number of pending request
  *  @param[out] reqHandleArray array of handle of the pending request
  *  @return 0 if OK
  *  @return -1 if failed.
  *  @pre the download request must have been initiated and the request must in state PDLReq_PAUSE
  *  @post the download request is in state PDLReq_ACTIVE
  *  @see @link PDL_PauseDownloadRequest PDL_PauseDownloadRequest @endlink 
  */
int PDL_GetDownloadRequestList(	int sessionId, 
								int *nbRequest, 
								int *reqHandleArray);



/** @} */ 
/***************************************************************************************************/



#endif /* PDL_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
