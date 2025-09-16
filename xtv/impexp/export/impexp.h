/* IMPEXP API FOR PDL ITERATION 4*/

#ifndef _IMPEXP_H_
#define _IMPEXP_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "ctm_common.h"

/* error codes */
#define IMPEXP_MODULE (100)
#define IMPEXP_ERROR_RANGE_START (0x00)
#define IMPEXP_ERROR_RANGE_END (IMPEXP_ERROR_RANGE_START+0x0F)

#define IMPEXP_ERR_INVALID_HANDLE	X_ERR_CREATE(IMPEXP_MODULE,IMPEXP_ERROR_RANGE_START+0,"") /*- If the handle is not found in the session table. */
#define IMPEXP_ERR_OUT_OF_HANDLES	X_ERR_CREATE(IMPEXP_MODULE,IMPEXP_ERROR_RANGE_START+1,"") /* If the session table if full.*/
#define IMPEXP_ERR_DUPLICATE_PROG_ID	X_ERR_CREATE(IMPEXP_MODULE,IMPEXP_ERROR_RANGE_START+2,"") /* if a second session tried to open on the same prog_id */
#define IMPEXP_ERR_NO_PROGRESS_HANDLE X_ERR_CREATE(IMPEXP_MODULE,IMPEXP_ERROR_RANGE_START+3,"") /* if there's no session on this progid or no STM handle */
#define IMPEXP_ERR_INVALID_PROG_ID X_ERR_CREATE(IMPEXP_MODULE,IMPEXP_ERROR_RANGE_START+4,"") /* if prog id wasn't found */

#define IMPEXP_MAX_FILE_PATH_LENGTH (50)

typedef XULONG IMPEXP_HANDLE;
#define IMPEXP_HANDLE_ILLEGAL  (0xFFFFFFFF)

typedef enum _IMPEXP_MD_STATE {
	E_IMPEXP_MD_STATE_INIT = 0,
	E_IMPEXP_MD_STATE_IMPORTING,
	E_IMPEXP_MD_STATE_IMPORT_DONE,
	E_IMPEXP_MD_STATE_POST_PROCESSING,
    E_IMPEXP_MD_STATE_STOPPING,
	E_IMPEXP_MD_STATE_STOPPING_PP,
	E_IMPEXP_MD_STATE_DONE,

	E_IMPEXP_MD_STATE_LAST
} IMPEXP_MD_STATE;

typedef enum _IMPEXP_CONT_STATE {
	E_IMPEXP_CONT_STATE_INIT = 0,
	E_IMPEXP_CONT_STATE_IMPORTING,
	E_IMPEXP_CONT_STATE_STOPPING,
	E_IMPEXP_CONT_STATE_STOPPED,
	E_IMPEXP_CONT_STATE_IMPORT_DONE, /* after finish import called */
	E_IMPEXP_CONT_STATE_IMPORT_COMPLETE, /* after last byte has arrived */

	E_IMPEXP_CONT_STATE_LAST
} IMPEXP_CONT_STATE;

PUBFUNC char* IEType2strMdState(IMPEXP_MD_STATE state);
PUBFUNC char* IEType2strContState(IMPEXP_CONT_STATE state);

typedef struct _IMPEXP_MD_INFO
{
	XCHAR fullPath[IMPEXP_MAX_FILE_PATH_LENGTH];
} IMPEXP_MD_INFO;

typedef struct _IMPEXP_CONT_INFO
{
	XCHAR fullPath[IMPEXP_MAX_FILE_PATH_LENGTH];
	XI64 appendPoint;
} IMPEXP_CONT_INFO;

/* shrink name because of Labrat */
#define IMPEXP_SESSION_CALLBACK_EVENT IMPEXP_CALLBACK_EVENT

typedef enum _IMPEXP_CALLBACK_EVENT {
	
	E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE,
	E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED,
	E_IMPEXP_SESSION_CALLBACK_EVENT_PP_ERROR,
	E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED,
	E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED,
	
	E_IMPEXP_SESSION_CALLBACK_EVENT_LAST
} IMPEXP_CALLBACK_EVENT;

PUBFUNC char* IEType2strCbEvent(IMPEXP_CALLBACK_EVENT event);

#define IMPEXP_SESSION_CALLBACK_ILLEGAL ((IMPEXP_SESSION_CALLBACK)0)
typedef void (* IMPEXP_SESSION_CALLBACK) (_in_ IMPEXP_HANDLE handle,  
										  _in_ IMPEXP_SESSION_CALLBACK_EVENT event,
										  _in_ XSTATUS stat, 										  
										  _in_ void* tag);


#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
/*
Description:
Assign the disk label as requested by MSP for DVRLite project.
Sets the Disk Label in Catalog.

Parameters:
       job: RCM Job handle provided by MSP
	progId - The booked program unique id supplied by the MSP

Returns:
	X_OK - If all went well.
*/

PUBFUNC XSTATUS IMPEXP_AssignDisklabel(_in_  XRCM_JOB_HANDLE  job,
									_in_ XPROGRAM_ID progId );

#endif


PUBFUNC XSTATUS IMPEXP_SessionStart(_in_ XPROGRAM_ID progId,
									_in_ IMPEXP_SESSION_CALLBACK callBack, _in_ void* tag,
									_out_  IMPEXP_HANDLE * handle );
/*
Description:
	Reserves an entry in the session table for the prodId. Creates a directory for the content and MD files.
	        
Parameters:
	progId - The booked program unique id supplied by the PCAT.
	callBack - The default callback for async returns. In case of any API that returns an async event
		that will not define a specific callback, this callback will be used.
	tag - client's private data. saved and returned in the callback function.
	handle - A unique handle comprised of the entry number of the table and the progId. If the call failes
			 the handle will be IMPEXP_HANDLE_ILLEGAL.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_OUT_OF_HANDLES - If the session table if full.
	IMPEXP_ERR_DUPLICATE_PROG_ID - If a second session tried to open on the same prog_id
	XCATALOG_WARN_DIDNT_FIND_BY_ID - If program id not found in the catalog.
    Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS IMPEXP_SessionSetPASUrl (_in_ IMPEXP_HANDLE handle, _in_ XUCHAR * PASUrl);
/*Description:
	Uses the specified Url as the Pas Url. Sets the PAS url to the verifier.

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	PASUrl - Url of the PAS server. To be set to verifier.
Returns:
	X_OK - If all went well.

*/	

PUBFUNC XSTATUS IMPEXP_SessionSetOECMInfo ( _in_ IMPEXP_HANDLE handle, _in_ XCDATA *pData);

/* Description:
MSP shall call IMPEXP_SessionSetOECMInfo() to set the OECM data andgiven below the API details. 

Parameters:
 handle - IN parameter - The handle returned to the MSP in SessionStart
pData - IN parameter - The OECM data. The length field of the XDATA* parameter that is passed in is the length of pData -> data
Returns: 
	XSTATUS_OK if successful. One of the X37 error code(non-zero value) in case of failure.
*/

PUBFUNC XSTATUS IMPEXP_SessionEnd(_in_ IMPEXP_HANDLE handle);
/*
Description:
	Frees an entry in the session table.

Parameters:
	handle - The handle returned to the MSP in SessionStart.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
*/

PUBFUNC XSTATUS IMPEXP_MD_GetState(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_MD_STATE * state)	;
/*
Description:
	Returns the MD state machine state associated with this handles progid

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	state - The MD state machine state associated with this handles progid

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_CONT_GetState(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_CONT_STATE * state)	;
/*
Description:
	Returns the CONTENT state machine state associated with this handles progid

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	state - The CONTENT state machine state associated with this handles progid

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/	

PUBFUNC XSTATUS IMPEXP_MD_StartingImport(_in_ IMPEXP_HANDLE handle,
										 _in_ XI64 contentFileSize);
/*
Description:
	Changes the MD state from START to IMPORTING

Parameters:
	handle - The handle returned to the MSP in SessionStart.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_MD_GetDownloadInfo(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_MD_INFO * info);
/*
Description:
	Return info related to the handles MD download. Currently: file full path

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	info - info related to the handles MD download. Currently: file full path

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_MD_FinishedImport(_in_ IMPEXP_HANDLE handle);
/*
Description:
	Changes the MD state from IMPORTING to IMPORT_DONE.

Parameters:
	handle - The handle returned to the MSP in SessionStart.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_MD_StartPostProcessing(_in_ IMPEXP_HANDLE handle, 
											  _in_ IMPEXP_SESSION_CALLBACK callBack,
											  _in_ void* tag,
											  _in_ XCONNECTION xconnection);

/*
Description:
	Calls PostProcessing module to start PP. Changes the MD state from IMPORT_DONE to POST_PROCESSING.
	Retruns an async message when done: E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE if successful.

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	callBack - E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE will be returned to this
		callback. If XNULL callback will be returned to the default callback,
		the one defined in session start
	tag - user data. this data will be returned in the callback call if a
		callback was defined.
	xconnection - The connectoin to be propegated down to the verifier

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_CONT_StartingImport(_in_ IMPEXP_HANDLE handle,
										   _in_ CTM_SESSION_HANDLE ctmHandle,
										   _in_ XI64 contentFileSize);
/*
Description:
	Changes the CONTENT state from START to IMPORTING

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	ctmHandle - CTM handle for this download, used to get progress reports.
	contentFileSize - The final size of the content that the CTM extracts from the NFF TOC (for the complete state)

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_GetProgressHandle(_in_ XPROGRAM_ID progId,
										 _out_ CTM_SESSION_HANDLE *ctmHandle);
/*
Description:
	Gets the CTM's handle in order to register for progress notifications

Parameters:
	progId - The booked program unique id supplied by the PCAT.
	ctmHandle - A handle to request progress notifications from CTM.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_NO_PROGRESS_HANDLE - No active content download CTM handle currently
	Other #XSTATUS value if an error occurred.
*/									 

PUBFUNC XSTATUS IMPEXP_CONT_FinishedImport(_in_ IMPEXP_HANDLE handle);
/*
Description:
	Changes the CONTENT state from IMPORTING to DONE

Parameters:
	handle - The handle returned to the MSP in SessionStart.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
*/

PUBFUNC XSTATUS IMPEXP_CONT_GetDownloadInfo(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_CONT_INFO * info );
/*
Description:
	Return info related to the handles CONTENT download. Currently: file full path, final size, append point (TBD)

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	info - info related to the handles CONTENT download. Currently: file full path, final size, append point (TBD)

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_NewProgram(_in_ XPROGRAM_ID progId);
/*
Description:
	A hook for the IMPEXP to be called during a the PDL booking sequence.

Parameters:
	progId - The booked program unique id supplied by the PCAT.

Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC	XSTATUS IMPEXP_MD_Stop(_in_ IMPEXP_HANDLE handle, 
					   _in_ IMPEXP_SESSION_CALLBACK callBack,
					   _in_ void* tag);
/*
Description:
	Request to stop MD. IMPEXP will delete any downloaded file and md files
	and return to Init state, and send a E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	callBack - E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED will be returned to this
		callback. If XNULL callback will be returned to the default callback,
		the one defined in session start
	tag - user data. this data will be returned in the callback call if a
		callback was defined.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_CONT_Stop(_in_ IMPEXP_HANDLE handle, 
					     _in_ IMPEXP_SESSION_CALLBACK callBack,
					     _in_ void* tag);
/*
Description:
	Request to stop CONT. Nothing to do. Return to Init state, and send a 
		E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	callBack - E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED will be returned to this
		callback. If XNULL callback will be returned to the default callback,
		the one defined in session start
	tag - user data. this data will be returned in the callback call if a
		callback was defined.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/


PUBFUNC XSTATUS IMPEXP_CONT_Suspended(_in_ IMPEXP_HANDLE handle);

/*
Description:
	Request to update the E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS prop to suspend
	when there is content failure
	
	MSP will retry if there is no N/W and content import fails, then for each retry
	if content import fails CTM will intimates to ImpExp about the same, ImpExp will 
	update the E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS to suspend.
	 
Parameters:
	handle - The handle returned to the MSP in SessionStart.
	
Returns:
	X_OK - If all went well.
*/

PUBFUNC XSTATUS IMPEXP_MD_StopPostProcessing(_in_ IMPEXP_HANDLE handle, 
									 _in_ IMPEXP_SESSION_CALLBACK callBack,
									 _in_ void* tag);
/*
Description:
	Request to stop Post Processing. IMPEXP will call INDEX_CONVERTER in order
		to stop the processing. Return to Init state, and send 
		E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	callBack - E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED will be returned to this
		callback. If XNULL callback will be returned to the default callback,
		the one defined in session start
	tag - user data. this data will be returned in the callback call if a
		callback was defined.

Returns:
	X_OK - If all went well.
	IMPEXP_ERR_INVALID_HANDLE - If the handle is not found in the session table.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_JobTransfer (_in_ IMPEXP_HANDLE handle,
									_in_ XRCM_JOB_HANDLE job,
									_in_ XRECORD_REASON reason,
									_in_ XDOWNLOAD_COMPLETION_STATUS completion);

/*
Description:
	Called by MSP in order to transfer the RCM job. IMPEXP will then transfer the job
		to the PVR on the same context.

Parameters:
	handle - The handle returned to the MSP in SessionStart.
	job - The RCM job for conflict handling that will be passed on the PVR.
	reason - The reason if the download failed, to be set in the Catalog.
	completion - NORMAL if all is well, to be set in the Catalog.

Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_JobTransferByProgId (_in_ XPROGRAM_ID progId,
									_in_ XRCM_JOB_HANDLE job,
									_in_ XRECORD_REASON reason,
									_in_ XDOWNLOAD_COMPLETION_STATUS completion);
/*
Description:
	Called by MSP in order to transfer the RCM job for download booking failed events. 
	IMPEXP will then transfer the job to the PVR on the same context.

Parameters:
	progId - The booked program unique id supplied by the PCAT.
	job - The RCM job for conflict handling that will be passed on the PVR.
	reason - The reason if the download failed, to be set in the Catalog.
	completion - NORMAL if all is well, to be set in the Catalog.

Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_Init(void);
/*
Description:
	The Init of the IMPEXP module.

Parameters:
	
Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_Term(void);
/*
Description:
	Termination of the IMPEXP module.

Parameters:
	
Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_ReceiveMessage (_in_ XMSG *msg);
/*
Description:
	Receives messages from the control task dispatcher

Parameters:
	msg - The message.

Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXP_GetFileSizeBytes(_in_ XCHAR *filePath, XI64 *size);
/*
Description:
	Get the file size for the given file.

Parameters:
	filePath : file name with ful path.
	size : size of the store file

Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/
PUBFUNC XBOOL IMPEXP_IsRegisteredFileDownloading(_in_ char * filename,_out_ CTM_SESSION_HANDLE* session_handle );

/*
Description:
		Get the impexp session handle from program id.

Parameters:
	handle : Impexp session hadle.
	progId : progaram id from impexp session.

Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS IMPEXP_GetProgramID( _in_ IMPEXP_HANDLE handle ,_out_ XPROGRAM_ID *progId);

PUBFUNC void IMPEXP_Test(void);


/*===========================================================================*/
/**
  @brief Start specific mode in ImpExp.

  @param[in] mode	The required mode to start
  @param[in] action	The required action
  @param[in] cb     A callback function to call at completetion, in case this EnterMode function is asynchronous.
  @param[in] tag	Should be sent as a parameter to the above cb. For the caller-use.

  @return  XSTATUS_OK  Upon successful completion.
  @return  Other XSTATUS value if an error occurred.
*/
XSTATUS IMPEXP_EnterMode(
	_in_	XSYSTEM_MODE_BITMASK	mode,
	_in_	XSYSTEM_MODE_ACTION 	action,
	_in_	XINIT_CHANGE_MODE_CALLBACK cb, 
	_in_	XULONG tag);
/*===========================================================================*/

/*===========================================================================*/
/**
  @brief Stop activity on a specific device

  @param[in] hDevice	The stopped device
  @param[in] reason		The reason for stopping the device
  @param[in] cb			A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
  @param[in] tag		Should be sent as a parameter to the above cb. For the caller-use.

  @return  XSTATUS_OK  Upon successful completion.
  @return  Other XSTATUS value if an error occurred.
*/
XSTATUS IMPEXP_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag);
/*===========================================================================*/

PUBFUNC void Impexp_StoreUCCSInfo(_in_ void* tag, _in_ XULONG payload);
PUBFUNC void IndexConverterInform(XULONG payload, XUSHORT sessionIndex);



#ifdef __cplusplus
}
#endif
#endif /* _IMPEXP_API_H_ */

