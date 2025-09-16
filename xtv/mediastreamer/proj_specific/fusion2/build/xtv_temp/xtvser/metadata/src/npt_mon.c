/******************************************************************************
 *
 * npt_mon.c -- XTV Services (Metadata) NPT Monitor
 *
 * This file contains functions that provide the NPT Monitor, which is part of
 * XTV Services (Metadata).
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 14-11-04 16:43 $
 *					 $Revision: 12 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Npt_mon.c $"

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include <string.h>

#include "porting.h"

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_sup.h"
#include "meta_rsp.h"
#include "meta_npt.h"
#include "npt_mon.h"


/*
  Define the maximum number of Metadata Contexts that may be active at a time:
  2 recordings and 1 playback.
 */
#define MAX_CONTEXTS	3

/*
  Define the maximum number of simultaneous Clients that may be active at a time.
 */
#define MAX_CLIENTS		8

/******************** TYPE DEFINITIONS ****************************************/

typedef struct
{
	META_NPT_TIMECODE_ASGN		nptAssignment;
	META_TIME					time;
	META_PACKET_NUM				packet;
	META_ASSIGNMENT				assignHandle;
} NPT_DESC;

typedef struct
{
	NPT_CLIENT					clientId;
	META_CONTEXT				playConHandle;
	META_VARIABLE				contentVar;
	NPT_FN_NOTIFY				fnNptNotify;
	META_NPT_TIMECODE_ASGN		notifyNpt;
	META_PACKET_NUM				notifyPacket;
	NPT_REQ_HANDLE				requestHandle;
	XBOOL						active;
	NPT_DESC					currentNptDesc;
	NPT_DESC					firstNptDesc;
	NPT_DESC					lastNptDesc;
	NPT_DESC					termNptDesc;
} CLIENT_DESC;

typedef struct
{
	META_CONTEXT				playConHandle;
	XCONNECTION					playConnection;
	META_GROUP					contentGroup;
	META_PACKET_NUM				currentPlayPacket;
	int							currentPlaySpeed;
} NPT_MON_PLAY_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS translateNpt2RecordTime
 						(CLIENT_DESC		   *pClient,
 						 NPT_TIMECODE_PTR     	pTimeCode,
 						 NPT_TIME_MSEC		   *pRecTime);

static META_STATUS getTimeCodeFromAssign	(CLIENT_DESC			   *pClient,
											 META_ASSIGNMENT			assignHandle,
											 NPT_TIMECODE_PTR			pTimeCode);

static META_STATUS getNptStcDesc	(META_CONTEXT				playConHandle,
									 NPT_DESC				   *pNptDesc);

static META_STATUS getClientAcquireSem	(NPT_CLIENT				clientId,
										 CLIENT_DESC		  **ppClient);

static META_STATUS getContextByMeta	(META_CONTEXT				playConHandle,
									 NPT_MON_PLAY_CONTEXT			  **ppPlayContext);

static META_STATUS getContextByXcon	(XCONNECTION				connectionHandle,
									 NPT_MON_PLAY_CONTEXT			  **ppPlayContext);

static META_STATUS acquireNptMonitorSem	(void);

static META_STATUS releaseNptMonitorSem	(void);

static void startNotify	(META_CONTEXT				playConHandle,
						 XCONNECTION				connectionHandle,
						 META_FILE_DIR				directoryHandle,
						 const char				   *dest_url);

static void stopNotify	(META_CONTEXT				playConHandle);

static void reportPlaybackSpeed	(META_CONTEXT			playConHandle,
								 int					playbackSpeed);

static void reportPlaybackPacket	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		currentPlayPacket);

static void fnMappingAssignNotify	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle);

static void fnAssignNotifyCallback	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle);

static META_STATUS notifyClient	(CLIENT_DESC		   *pClient,
								 NPT_EVENT				eventId,
								 NPT_TIMECODE_PTR		nptReference,
								 int					playSpeedDirection,
								 XBOOL					contentActive);

static META_STATUS getCurrentValues(CLIENT_DESC		*pClient,
							 NPT_TIME_MSEC		*msCurrent,
							 NPT_TIMECODE_PTR   pTimeCode);

static META_STATUS getContentActiveStatus(CLIENT_DESC		*pClient);

static META_STATUS getClient1stLastAssign(CLIENT_DESC 	  * pClient,
										  META_VARIABLE 	varHandle,
										  META_ASSIGNMENT * pAssignHandle,
										  META_ASSIGNMENT * pLastAssignHandle);

static META_STATUS getContextRecordMidPoint(META_CONTEXT 	 playConHandle,
									 		META_TIME		*midPoint);

static META_STATUS calcTermTimecode(CLIENT_DESC		*pClient);

static void printClientData(CLIENT_DESC	*pClient);

/******************** MODULE-LEVEL DATA ***************************************/

/*** ---------------------------------------- ***
 ***                                          ***
 ***                Constants                 ***
 ***                                          ***
 *** ---------------------------------------- ***/

#define	MAX_ASSIGNMENT_BUF_LENGTH	64

/*** ---------------------------------------- ***
 ***                                          ***
 ***             Global Variables             ***
 ***                                          ***
 *** ---------------------------------------- ***/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;

static void						   *nptMonitorSem;

/*
  This variable contains the next Client Id that we will generate.
 */
static NPT_CLIENT					nextClientId = 1;

static META_PLAY_NOTIFY_FUNCS		playNotifyFuncs	= {
													   NULL,
														NULL,
														NULL,
													   reportPlaybackSpeed,
													   reportPlaybackPacket
													   };

static CLIENT_DESC					ClientDescriptors[MAX_CLIENTS];

static NPT_MON_PLAY_CONTEXT					ContextDescriptors[MAX_CONTEXTS];

/* Time code length (Platform Specific) as retrieved by init  */
static unsigned int		initTimeCodeLength;

/* Content ID length (Platform Specific) as retrieved by init  */
static unsigned int		initContentIdLength;

/* The maximal allowed deviation time from notification point */
static META_TIME		MaxTimeDeviationFromNotifyPoint;

/*** ----------------------------------------------------- ***
 ***                                                       ***
 ***            		 Global Functions    	           ***
 ***                                                       ***
 *** ----------------------------------------------------- ***/

/******************************************************************************
 *
 * NptMonInit -- module initialization
 *
 * This function is called, as part of XTV Services (Metadata) startup, to
 * initialize the NPT Monitor.  This involves any required initialization of
 * static data within this module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

XSTATUS NptMonInit	(void)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					metaStatus;
	int							osStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	CLIENT_DESC				   *pClient;

	/* Say Hello & Welcome to the world ... 								*/
	MetaUtlPrintf(moduleDebug, helloString);

	/* Initialize the Context, and Client Descriptors. 	 				 */
	for (pPlayContext = &ContextDescriptors[0];
		 pPlayContext < &ContextDescriptors[MAX_CONTEXTS];
		 pPlayContext++)
	{
		pPlayContext->playConHandle	= META_NULL_HANDLE;
	}
	for (pClient = &ClientDescriptors[0];
		 pClient < &ClientDescriptors[MAX_CLIENTS];
		 pClient++)
	{
		pClient->playConHandle	= META_NULL_HANDLE;
	}

	/* Now create a semaphore to protect access to this modules's data 		*
	 * structures.	 														*/
	if ((osStatus = NDS_OS_CreateSemaphore(&nptMonitorSem, 1)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNptInit: NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	/* Retrieve Timecode length and ContentID length (compare to values on  *
 	 * addClient in the future as a simple validity check 					*/
	if ((metaStatus = MetaNptInit(&initTimeCodeLength, &initContentIdLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNptInit: Could not init platform dependent utilities ...");
		return(metaStatus);
	}

	/* Now register for notification of Start and Stop of Playback	*/
	if ((metaStatus = MetaRegAppPlayNotify(startNotify, stopNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = MetaRegPlayNotify(&playNotifyFuncs)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Setting the maximal deviation time to 1 second.
	 */
	XI64SetLong(&MaxTimeDeviationFromNotifyPoint, 0, 1000);

	return(META_SUCCESS);
#endif
}


/******************************************************************************
 *
 * NptMonAddClient - Adds a client for a set of content currently being played,
 * returning an event notification.
 *
 * In Parameters
 *      connectionHandle    - Identifies the XConnection of the playback.
 *      pContentId          - Identifies a set of content within the playback.
 *      contentIdLen        - Length, in bytes, of the content identifier.
 *      timeCodeLen         - Length, in bytes, of time codes for the content.
 *      fnNptNotify         - Specifies the notification function for this
 *                            client.
 *
 * Out Parameters
 *      pClientId           - Identifies the client in subsequent calls to the
 *                            NPT Monitor.
 *
 * Return Values
 *      X_OK                -
 *      NPT_FAIL_INVALID_XCONNECTION   - connectionHandle is not the
 *                                       XConnection of a current playback.
 *      NPT_FAIL_INVALID_CONTENTID     - pContentId is not a valid content for
 *                                       the specified playback.
 *      NPT_FAIL_INVALID_CONTENTID_LEN - contentIdLen is not a valid length
 *                                       for a content identifier for the
 *                                       specified playback.
 *      NPT_FAIL_INVALID_TIMECODE_LEN  - timeCodeLen is not a valid length for
 *                                       time codes for the specified content.
 *      NPT_FAIL_TOOMANY_CLIENTS       - The NPT Monitor already has the
 *                                       maximum number of clients that it can
 *                                       support.
 *      Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonAddClient (XCONNECTION            connectionHandle,
                         NPT_CONTENT_ID_PTR     pContentId,
                         unsigned int           contentIdLen,
                         unsigned int           timeCodeLen,
                         NPT_FN_NOTIFY          fnNptNotify,
                         NPT_CLIENT           * pClientId)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					metaStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	CLIENT_DESC				   *pClient;
	NPT_TIMECODE_PTR			currentNpt;
	char					   *groupName;
	META_NPT_CONT_NAME_BUF		varName;
	META_GROUP			   		groupHandle;
	META_VARIABLE				varHandle;
	NPT_TIME_MSEC  				msCurrent;
	META_NPT_TIMECODE_BUF		CurNptBuff;

	/* Say Hello & Welcome to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonAddClient(xcon=%u) ...",
				  connectionHandle);

	memset(CurNptBuff, 0, sizeof(META_NPT_TIMECODE_BUF));
	
	currentNpt = (NPT_TIMECODE_PTR)CurNptBuff;

	/* Compare Timecode length to that received at init. If its not equal, 	*
	 * return fail 															*/
 	if(timeCodeLen != initTimeCodeLength)
 	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient(xcon=%u) wrong timecode length: expected %u, got %u",
					  connectionHandle,
					  initTimeCodeLength,
					  timeCodeLen);
		return(NPT_FAIL_INVALID_TIMECODE_LEN);
 	}

	/* Compare ContentID length to that received at init. If its not equal, *
	 * return fail 															*/
 	if(contentIdLen != initContentIdLength)
 	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient(xcon=%u) wrong ContentID length: expected %u, got %u",
					  connectionHandle,
					  initContentIdLength,
					  contentIdLen);
		return(NPT_FAIL_INVALID_CONTENTID_LEN);
 	}

 	/* Check the received ContentId										    */
 	if (contentIdLen && (pContentId == NULL))
 	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient(xcon=%u) wrong ContentID, got NULL pointer while having %u length ...",
					  connectionHandle,
					  contentIdLen);
		return(NPT_FAIL_INVALID_CONTENTID);
 	}

 	if ((metaStatus = acquireNptMonitorSem()) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* Get the Descriptor for the XConnection's Context. 				 	*/
	if ((metaStatus = getContextByXcon(connectionHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't find Descriptor for XConnection %u!",
					  connectionHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INVALID_XCONNECTION);
	}

	/* Find an available Client Descriptor, returning error if none. 	 	*/
	for (pClient = &ClientDescriptors[0];
		 pClient->playConHandle	!= META_NULL_HANDLE;
		 pClient++)
	{
		if (pClient >= &ClientDescriptors[MAX_CLIENTS-1])
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't find available Client Descriptor!" );
			releaseNptMonitorSem();
			return(NPT_FAIL_TOOMANY_CLIENTS);
		}
	}

	/* Now generate a Client Id and load up the Client Descriptor. 			 */
	pClient->clientId		= nextClientId++;
	pClient->playConHandle	= pPlayContext->playConHandle;
	pClient->fnNptNotify	= fnNptNotify;
	MetaUtlSetInvalidUI64(&pClient->notifyPacket);
	pClient->requestHandle = INVALID_REQUEST_HANDLE;

	/** Get the Metadata Variable Handle for the Content. 				 	**/

	memset(varName, 0, sizeof(META_NPT_CONT_NAME_BUF));

	/* Get Variable Group Name												 */
	if ((metaStatus = MetaNptContentGroupName(&groupName)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't find Group Name for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Get Variable Name													 */
	if ((metaStatus = MetaNptContentVarName(pContentId , varName)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't find Content Variable Name for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Get Variable Group Handle 											 */
	if ((metaStatus = MetaGetGroupHandle(pClient->playConHandle,
										 strlen(groupName),
										 groupName,
										 META_NULL_HANDLE,
										 &groupHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't get GroupHandle  for Context %u, GroupName %s !",
					  pClient->playConHandle,
					  groupName);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Get Variable Handle													 */
	if ((metaStatus = MetaGetVariableHandle(pClient->playConHandle,
										    strlen(varName),
										    varName,
										    groupHandle,
										    &varHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't get VarHandle  for Context %u, VarName %s !",
					  pClient->playConHandle,
					  varName);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	pClient->contentVar = varHandle;

	/* Get Client's first Assignment										 */
	if ((metaStatus = getClient1stLastAssign(pClient,
											 varHandle,
										     &pClient->firstNptDesc.assignHandle,
										     &pClient->lastNptDesc.assignHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't get 1st Assignment Handle  for Context %u !",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}
	if (pClient->firstNptDesc.assignHandle == META_NULL_HANDLE)	/* Take care of NULL option. */
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient 1st Assignment Handle  for Context %u is META_NULL_HANDLE !",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Set currentNptDesc using the Variable's current Assignment, if any 	 */
	if ((metaStatus = MetaVariableCurrentAssign(pPlayContext->playConHandle,
												pClient->contentVar,
												&pClient->currentNptDesc.assignHandle)) != META_SUCCESS)
	{
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}
#if 0	/* Seemed that no treatment needed if NULL handle */
	if (pClient->currentNptDesc.assignHandle == META_NULL_HANDLE)	/* Take care of NULL option. */
	{
/*** Is this what should be done in case of NULL Handle ??? ***/		
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}
#endif

	if (pClient->currentNptDesc.assignHandle < pClient->firstNptDesc.assignHandle)
		pClient->currentNptDesc.assignHandle = pClient->firstNptDesc.assignHandle;
	
	/* Get NPT  descriptor from its variable assignment						 */
	if ((metaStatus = getNptStcDesc(pPlayContext->playConHandle,
									&pClient->currentNptDesc)) != META_SUCCESS)
	{
		releaseNptMonitorSem();
		return(metaStatus);
	}

	/* Calculate the terminate Timecode of this Client.						 */
	if ((metaStatus = calcTermTimecode(pClient)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient can't get terminate Timecode for Context %u !",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}
	
	if ((metaStatus = MetaSupGetPlaybackPosition(pClient->playConHandle, 
												 &pPlayContext->currentPlayPacket,
												 NULL)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonAddClient: Could not get current packet for Client %u!",
					  pClient->clientId);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}
	getContentActiveStatus(pClient);
		
	/* 	  Get the Client's current NPT, if it exists.						 */
	if (pClient->active)
	{
	if ((metaStatus = getCurrentValues(pClient, &msCurrent, currentNpt)) != META_SUCCESS)
	{
		currentNpt = NULL;
	}
	}
	else
	{
		currentNpt = NULL;
	}
	
	/* Finally, return the Client ID and send an event for the new Client. 	 */
	*pClientId = pClient->clientId;
	notifyClient(pClient, NPT_EVENT_CLIENT_ADDED, currentNpt, pPlayContext->currentPlaySpeed, pClient->active);

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonAddClient(xcon=%u) Client (clid=%u) Added successfully.",
				  connectionHandle,
				  *pClientId);

	return(releaseNptMonitorSem());
#endif
}


/******************************************************************************
 *
 * NptMonRequestNotification - Requests that the NPT Monitor calls the client's
 * notification function when the content reaches a specified time code.
 *
 * In Parameters
 *      clientId        - Identifies the client making the request.
 *      pTimeCode       - Specifies the time code at which the notification
 *                        function should be called.
 *		requestHandle	- unique identifier of the request.
 *
 * Out Parameters
 *      (None)
 *
 * Return Values
 *      X_OK
 *      NPT_FAIL_INVALID_CLIENT    - clientId is not a current NPT Monitor
 *                                   client.
 *      NPT_FAIL_INVALID_TIMECODE  - pTimeCode is not a valid time code value.
 *      NPT_FAIL_REQUEST_PENDING   - Another notification request already is
 *                                   pending.
 *      NPT_FAIL_PASSED_TIMECODE   - Based on the current playback position
 *                                   and direction, it already has passed the
 *                                   specified time code.
 *      Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonRequestNotification (NPT_CLIENT           clientId,
                                   NPT_TIMECODE_PTR     pTimeCode,
								   NPT_REQ_HANDLE		requestHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	CLIENT_DESC				   *pClient;
	META_HEX64					hex64Buffer;
	NPT_TIME_MSEC				msRequestNotify;
	NPT_TIME_MSEC				msCurrent;
	META_NPT_CODE_STRING		reqTime;

	/* Say Hello & Welcome to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonRequestNotification (clid=%u) request notification at %s...",
				  clientId,
				  MetaNptTimeCodeString(pTimeCode, reqTime));
	if (reqTime[0] == '\0')
	{
		return(NPT_FAIL_INVALID_TIMECODE);
	}

	/* Get the Client's Descriptor and Context Descriptor. 					 */
	if ((metaStatus = getClientAcquireSem(clientId, &pClient)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = getContextByMeta(pClient->playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonRequestNotification can't find Descriptor for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(metaStatus);
	}

	/* Check that there isn't another request  pending for this Client. 	 */
	if (pClient->requestHandle != INVALID_REQUEST_HANDLE)	/* previous request exists */
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonRequestNotification: Notification already pending for Client %u!",
					  pClient->clientId);
		return(NPT_FAIL_REQUEST_PENDING);
	}

	/* Find the Record time of this notification.							 */
	if ((metaStatus = translateNpt2RecordTime
							(pClient, 
							 pTimeCode, 
							 &msRequestNotify)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonRequestNotification: Could not translate NPT to record time for Client %u!",
					  pClient->clientId);
		releaseNptMonitorSem();
		return(metaStatus);
	}

	/* Find current time of the playback.									 */
	if ((metaStatus = MetaSupGetPlaybackPosition(pClient->playConHandle, 
												 NULL, 
												 &msCurrent)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonRequestNotification: Could not get current time for Client %u!",
					  pClient->clientId);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Check that we haven't already passed that point. 					 */
	if (((pPlayContext->currentPlaySpeed > 0) &&			/* forward */
		 XI64GE(&msCurrent, &msRequestNotify)) ||		/* already passed */
		((pPlayContext->currentPlaySpeed < 0) &&			/* backward */
		 XI64GE(&msRequestNotify, &msCurrent)))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonRequestNotification speed=%d, currentPacket=%s, notify in wrong direction!",
					  pPlayContext->currentPlaySpeed,
					  MetaUtlXi64ToHex(pPlayContext->currentPlayPacket, hex64Buffer));
		releaseNptMonitorSem();
		return(NPT_FAIL_PASSED_TIMECODE);
	}

	/* Translate the time of notification to packet number (will be stored   *
	 * in pClient->notifyPacket)
	 */
	
	metaStatus = MetaIndexGetOffset(pClient->playConHandle,msRequestNotify, &pClient->notifyPacket);
	
	if (( metaStatus != META_SUCCESS) 
		&& (metaStatus != META_WARN_AFTER_END) 
		&& (metaStatus != META_WARN_BEFORE_BEGIN))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonRequestNotification: Could not translate time to packet !");
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Set request handle in client's field.						 		 */
	pClient->requestHandle = requestHandle;

	/* Set Timecode in client's field.								 		 */
	memcpy(&pClient->notifyNpt, pTimeCode, sizeof(META_NPT_TIMECODE_ASGN));

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonRequestNotification(clid=%u) Successfully Booked Notification at %s.",
				  clientId,
				  MetaNptTimeCodeString(pTimeCode, reqTime));
	
	return(releaseNptMonitorSem());
#endif
}


/******************************************************************************
 *
 * NptMonCancelNotification - Cancels a previous request that the NPT Monitor
 * call the client's notification function when the content reaches a specified
 * time code.
 *
 * In Parameters
 *      clientId        - Identifies the client making the request.
 *      requestHandle   - unique identifier of the request.
 *
 * Out Parameters
 *      (None)
 *
 * Return Values
 *      X_OK
 *      NPT_FAIL_INVALID_CLIENT     - clientId is not a current NPT Monitor
 *                                    client.
 *		NPT_FAIL_INVALID_REQ_HANDLE - requestHandle is invalid.
 *      NPT_FAIL_NO_REQUEST         - No notification request was found for the
 *                                    specified time code.
 *    Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonCancelNotification (NPT_CLIENT        clientId,
                                  NPT_REQ_HANDLE	requestHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "NptMonCancelNotification (clid=%u) cancel notification of request %ul",
				  clientId,
				  requestHandle);
	if (requestHandle == INVALID_REQUEST_HANDLE)
	{
		return(NPT_FAIL_INVALID_REQ_HANDLE);
	}

	/* Get the Client's Descriptor. 										 */
	if ((metaStatus = getClientAcquireSem(clientId, &pClient)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* Check if there is a request pending for this client at all.			 */
	if (MetaUtlTestInvalidUI64(&pClient->notifyPacket))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonCancelNotification: Notification not pending for Client %u!",
					  clientId);
		releaseNptMonitorSem();
		return(NPT_FAIL_NO_REQUEST);
	}
		
	/* Check that this request is pending for this Client. 					 */
	if (requestHandle != pClient->requestHandle)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonCancelNotification: Notification not pending for Client %u!",
					  clientId);
		releaseNptMonitorSem();
		return(NPT_FAIL_NO_REQUEST);
	}

	/* Clear the NPT reference and packet Number 							 */
	MetaUtlSetInvalidUI64(&pClient->notifyPacket);
	pClient->requestHandle = INVALID_REQUEST_HANDLE;

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonCancelNotification(clid=%u) Successfully Canceled Notification  of request %ul.",
				  clientId,
				  pClient->requestHandle);

	return(releaseNptMonitorSem());
#endif
}


/******************************************************************************
 *
 * NptMonSetPosition - Requests that playback skip to a specified point, and
 * that the NPT Monitor call the client's notification function when it reaches
 * there.
 *
 * In Parameters
 *      clientId    - Identifies the client making the request.
 *      pTimeCode   - Specifies the time code of the point to skip to.
 *		requestHandle	- unique identifier of the request
 *
 * Out Parameters
 *      (None)
 *
 * Return Values
 *      X_OK
 *      NPT_FAIL_INVALID_CLIENT         - clientId is not a current NPT Monitor
 *                                        client.
 *      NPT_FAIL_INVALID_TIMECODE       - pTimeCode is not a valid time code
 *                                        value.
 *      NPT_FAIL_TIMECODE_OUT_OF_RANGE  - pTimeCode is not a position within
 *                                        the content being played.
 *      NPT_FAIL_REQUEST_PENDING        - Another notification request already
 *                                        is pending.
 *      Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonSetPosition (NPT_CLIENT           clientId,
                           NPT_TIMECODE_PTR     pTimeCode,
						   NPT_REQ_HANDLE		requestHandle)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	META_TIME					newPosition;
#if 0
	XI64						oneThousand;
#endif
	META_NPT_CODE_STRING		positionTime;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "NptMonSetPosition (clid=%u) set position to %s...",
				  clientId,
				  MetaNptTimeCodeString(pTimeCode, positionTime));
	if (positionTime[0] == '\0')
	{
		return(NPT_FAIL_INVALID_TIMECODE);
	}

	/* Get the Client's Descriptor. 										 */
	if ((metaStatus = getClientAcquireSem(clientId, &pClient)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* Get its context descriptor.											 */
	if ((metaStatus = getContextByMeta(pClient->playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonSetPosition can't find Descriptor for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(metaStatus);
	}

	/* Check there is no previous pending Notification Request				 */
	if (pClient->requestHandle != INVALID_REQUEST_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonSetPosition: Notification already pending for Client %u!",
					  pClient->clientId);
		releaseNptMonitorSem();
		return(NPT_FAIL_REQUEST_PENDING);
	}

	/* Need to translate NPT_TIMECODE_PTR to milliseconds + validation check */
	if ((metaStatus = translateNpt2RecordTime(
							pClient,
							pTimeCode,
							&newPosition)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonSetPosition can't translate New NPT to milliseconds for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(metaStatus);
	}
#if 0
	/* In order to estimate the beginning of the window where the I-Frame 	 *
	 * is located, we subtract one second from the skipToTime				 */
    XI64SetLong(&oneThousand, 0, 1000);
    if (XI64GR(&newPosition, &oneThousand))
	{
		XI64Sub(&newPosition, &newPosition, &oneThousand);
	}
	else
	{
        XI64SetLong(&newPosition, 0, 0);
	}
#endif

	/* Update notifyPacket field.											 */
	
	metaStatus = MetaIndexGetOffset(pClient->playConHandle, newPosition, &pClient->notifyPacket);
	
	if (( metaStatus != META_SUCCESS) 
		&& (metaStatus != META_WARN_AFTER_END) 
		&& (metaStatus != META_WARN_BEFORE_BEGIN))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonSetPosition: Could not translate time to packet !");
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Set request handle in client's field.						 		 */
	pClient->requestHandle = requestHandle;

	/* Update notifyPacket field.											 */
	memcpy(&pClient->notifyNpt.timeCode,pTimeCode,sizeof(META_NPT_TIMECODE_BUF));
	
	/* Set position according to time.										 */
	if ((metaStatus = MetaMwSetPositionByTime(pPlayContext->playConnection, newPosition)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonSetPosition can't set position in %u millisec for Context %u !",
					  newPosition,
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonSetPosition(clid=%u) Successfully Set Position at %s.",
				  clientId,
				  MetaNptTimeCodeString(pTimeCode, positionTime));

	return(releaseNptMonitorSem());
#endif
}


/******************************************************************************
 *
 * NptMonGetPosition - Requests the time code at the current point of playback.
 *
 * In Parameters
 *      clientId - Identifies the client making the request.
 *
 * Out Parameters
 *      pTimeCode   - The time code at the current playback position, if X_OK
 *                    returned.
 *
 * Return Values
 *      X_OK
 *      NPT_FAIL_INVALID_CLIENT     - clientId is not a current NPT Monitor
 *                                    client.
 *      NPT_FAIL_NO_TIMECODE        - No time code is defined at clientId's
 *                                    current position.
 *      Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonGetPosition (NPT_CLIENT         clientId,
                           NPT_TIMECODE_PTR   pTimeCode)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;
	NPT_TIME_MSEC				msCurrent;
	META_NPT_CODE_STRING		positionTime;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "NptMonGetPosition (clid=%u) ...",
				  clientId);

	/* Get the Client's Descriptor. 										 */
	if ((metaStatus = getClientAcquireSem(clientId, &pClient)) != META_SUCCESS)
	{
		return(NPT_FAIL_INVALID_CLIENT);
	}

	/* Find current values of the playback.									 */
	if ((metaStatus = getCurrentValues(pClient, &msCurrent, pTimeCode)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonGetPosition: Could not get current values for Client %u!",
					  pClient->clientId);
		releaseNptMonitorSem();
		return(NPT_FAIL_NO_TIMECODE);
	}

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonGetPosition(clid=%u) Successfully Got Position (%s).",
				  clientId,
				  MetaNptTimeCodeString(pTimeCode, positionTime));

	return(releaseNptMonitorSem());
#endif
}


/******************************************************************************
 *
 * NptMonConvertFromCode Converts the time code to a time offset within the
 * playback.
 *
 * In Parameters
 *      clientId    - Identifies the client making the request.
 *      pTimeCode   - Specifies the time code to convert.
 *
 * Out Parameters
 *      pTimeMsec   - The time, within the playback, at the time code's
 *                    position.
 *
 * Return Values
 *      X_OK
 *      NPT_FAIL_INVALID_CLIENT         - clientId is not a current NPT Monitor
 *                                        client.
 *      NPT_FAIL_INVALID_TIMECODE       - pTimeCode is not a valid time code
 *                                        value.
 *      NPT_FAIL_TIMECODE_OUT_OF_RANGE  - pTimeCode is not a position within
 *                                        the content being played.
 *      Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonConvertFromCode (NPT_CLIENT           clientId,
                               NPT_TIMECODE_PTR     pTimeCode,
                               NPT_TIME_MSEC       *pTimeMsec)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	META_NPT_CODE_STRING		time;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "NptMonConvertFromCode (clid=%u), time %s. ",
				  clientId,
				  MetaNptTimeCodeString(pTimeCode, time));
	if (time[0] == '\0')
	{
		return(NPT_FAIL_INVALID_TIMECODE);
	}

	/* Get the Client's Descriptor. 										 */
	if ((metaStatus = getClientAcquireSem(clientId, &pClient)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* Get its context descriptor.											 */
	if ((metaStatus = getContextByMeta(pClient->playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertFromCode can't find Descriptor for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(metaStatus);
	}

	if ((metaStatus = 	translateNpt2RecordTime(
								pClient, 
		 						pTimeCode, 
		 						pTimeMsec)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertFromCode can't convert NPT to Time for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(metaStatus);
	}

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonConvertFromCode .");

	return(releaseNptMonitorSem());
#endif
}


/******************************************************************************
 *
 * NptMonConvertToCode - Converts a time offset within the playback to a time
 * code.
 *
 * In Parameters
 *      clientId    - Identifies the client making the request.
 *      timeMsec    - Specifies the time to convert.
 *
 * Out Parameters
 *      pTimeCode   - The time code at the specified time in the playback.
 *
 * Return Values
 *      X_OK
 *      NPT_FAIL_INVALID_CLIENT     - clientId is not a current NPT Monitor
 *                                    client.
 *      NPT_FAIL_NO_TIMECODE        - No time code is defined at the specified
 *                                    position.
 *      Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonConvertToCode (NPT_CLIENT           clientId,
                             NPT_TIME_MSEC        timeMsec,
                             NPT_TIMECODE_PTR     pTimeCode)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;
	META_ASSIGNMENT				assignHandle;
	XUCHAR						assignBuff[MAX_ASSIGNMENT_BUF_LENGTH];
	META_VALUE_LENGTH			assignBuffLength;
	NPT_TIME_MSEC				msBaseTime;
	META_ASSIGNMENT				nextAssignHandle;
	NPT_TIME_MSEC				msNextTime;
	META_NPT_CODE_STRING		time;
	META_NPT_TIMECODE_ASGN		timecodeAssign;
	META_HEX64					hex64Buffer;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "NptMonConvertToCode (clid=%u) time = %s...",
				  clientId,
				  MetaUtlXi64ToHex(timeMsec, hex64Buffer));

	/* Get the Client's Descriptor. 										 */
	if ((metaStatus = getClientAcquireSem(clientId, &pClient)) != META_SUCCESS)
	{
		return(NPT_FAIL_INVALID_CLIENT);
	}

	/* Get Handle for the 1st assignment of Content. (found in CLIENT_DESC)	 */
		assignHandle = pClient->firstNptDesc.assignHandle;

	/* Get the time of this assignment.										 */
	XI64Set(&msBaseTime, &pClient->firstNptDesc.time);

	/* Check whether input time is after that of the 1st assignment.		 */
	if (!XI64GE(&timeMsec, &msBaseTime))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertToCode: con=%u Requested time before 1st Assignment's time =%s!",
					  pClient->playConHandle,
					  MetaUtlXi64ToHex(msBaseTime, hex64Buffer));
		pTimeCode = NULL;
		releaseNptMonitorSem();
		return(NPT_FAIL_NO_TIMECODE);
	}

	/* Check whether input time is after that of the last assignment.		 */
	if (!XI64GE(&pClient->termNptDesc.time, &timeMsec))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertToCode: Requested time after last Assignment's time for Context %u!",
					  pClient->playConHandle);
		pTimeCode = NULL;
		releaseNptMonitorSem();
		return(NPT_FAIL_NO_TIMECODE);
	}

	/** Walk through the assignments to find the last before the requested  **
	 ** time.																**/
	XI64Set(&msNextTime, &msBaseTime);
	nextAssignHandle = assignHandle;

	while (!XI64GE(&msNextTime, &timeMsec))
	{
		XI64Set(&msBaseTime, &msNextTime);
		assignHandle = nextAssignHandle;
		
		/* Get the next Assignment Handle.									 */
		if ((metaStatus = MetaVariableNextAssign(pClient->playConHandle,
												 assignHandle,
												 &nextAssignHandle)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertToCode: Can't find next Assignment Handle, uses the previous one. ");
			releaseNptMonitorSem();
			break;
		}

		/* Get the next Assignmen't time.									 */
		if (nextAssignHandle == META_NULL_HANDLE)
			break;
		else
			if ((metaStatus = MetaGetAssignTime(pClient->playConHandle,
												nextAssignHandle,
												&msNextTime)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertFromCode: Can't find Assignment's time !");
				releaseNptMonitorSem();
				break;
			}
	}

	/* Currently assignHandle & msBaseTime holds the requested data.		 */

	/* Get the Assignment's data.											 */
	if ((metaStatus = MetaGetAssignValue(pClient->playConHandle,
										 assignHandle,
										 MAX_ASSIGNMENT_BUF_LENGTH,
										 assignBuff,
										 &assignBuffLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertToCode: Can't find Assignment Value for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Translate Assignment to TIMECODE structure							 */
	if ((metaStatus = MetaNptValueToStruct(assignBuff,
										   &timecodeAssign)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertToCode: Cannot translate assignment to structure !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Calculate the requested NPT.											 */
	if ((metaStatus = MetaNptMsecToCode(&timecodeAssign, 
										 msBaseTime, 
										 timeMsec, 
										 pTimeCode)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonConvertToCode: Can't find NPT for Context %u!",
					  pClient->playConHandle);
		releaseNptMonitorSem();
		return(NPT_FAIL_NO_TIMECODE);
	}

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonConvertToCode(clid=%u) Successfully converted time %s to timecode %s.",
				  clientId,
				  MetaUtlXi64ToHex(timeMsec, hex64Buffer),
				  MetaNptTimeCodeString(pTimeCode, time));

	return(releaseNptMonitorSem());
#endif
}


/******************************************************************************
 *
 * NptMonRemoveClient - Removes a client for a set of content currently being
 * played, canceling any outstanding requests for notification.
 *
 * In Parameters
 *      clientId    - Identifies the client being removed.
 *
 * Out Parameters
 *      (None)
 *
 * Return Values
 *      X_OK
 *      NPT_FAIL_INVALID_CLIENT     - clientId is not a current NPT Monitor
 *                                    client.
 *      Other failure status
 *
 ******************************************************************************/

XSTATUS NptMonRemoveClient (NPT_CLIENT      clientId)
{
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;

	/* Say Hello & Welcome to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "NptMonRemoveClient (clid=%u) ...",
				  clientId);

	/* 	  Get the Client's Descriptor. 										 */
	if ((metaStatus = getClientAcquireSem(clientId, &pClient)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	pClient->playConHandle = META_NULL_HANDLE;

	return(releaseNptMonitorSem());
#endif
}


/*** ---------------------------------------- ***
 ***                                          ***
 ***             Local Functions              ***
 ***                                          ***
 *** ---------------------------------------- ***/

/******************************************************************************
 *
 * translateNpt2RecordTime -- Translate the NPT time as
 * appear in a platform specific structures to milliseconds in the recorded
 * stream
 *
 * In Parameters
 *		playConHandle			Metadata Context of the NPT to be translated.
 *		pTimeCode				-> A platform structure in which the NPT resides.
 * Out Parameters
 *		pRecTime				-> Time (millisec) in the record stream
 *
 * Return Values
 *		META_SUCCESS			if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS translateNpt2RecordTime
 							(CLIENT_DESC		   *pClient,
 							 NPT_TIMECODE_PTR     	pTimeCode,
 							 NPT_TIME_MSEC		   *pRecTime)
{

	META_STATUS					metaStatus;
	META_ASSIGNMENT	   			assignHandle;
	int							compareResult;
	META_ASSIGNMENT	   			nextAssignHandle;
	META_TIME					baseTime;
	META_NPT_CODE_STRING		time;
	META_HEX64 					hex64;
	META_PACKET_NUM				invalidOffset;
	META_TIME				    endTime;
	META_NPT_TIMECODE_BUF		curTCBuff;
	NPT_TIMECODE_PTR     		pCurTimeCode;
	META_NPT_TIMECODE_BUF		nextTCBuff;
	NPT_TIMECODE_PTR     		pNextTimeCode;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "translateNpt2RecordTime, translate %s ...", MetaNptTimeCodeString(pTimeCode, time));

	/* Need to translate NPT_TIMECODE_PTR to milliseconds + validation check *
	 * 1. Find the Base Asignment for the requested TimeCode (if any ...)	 *
	 * 2. Find the new position in milliseconds.							 */

	/** Find the Base Asignment for the requested TimeCode (if any ...)		**/

	/* Get Handle for the 1st assignment of Content.						 */
	/* Get Handle for the 1st assignment of Content. (found in CLIENT_DESC)	 */
	assignHandle = pClient->firstNptDesc.assignHandle;

	/* Check that the new position is not after end of content.				 */
	if (!MetaUtlTestInvalidUI64(&pClient->termNptDesc.time))
	{
	if ((metaStatus = MetaNptCompareCodes(pTimeCode,
										 &pClient->termNptDesc.nptAssignment.timeCode,
										 &compareResult)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime Context %u Could not compare new position and 1st Assignment values !",
					  pClient->playConHandle);
		return(NPT_FAIL_INVALID_TIMECODE);
	}

	if (compareResult > 0)
	{
			MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime new Position Value for Context %u is after allowed range)!",
					  pClient->playConHandle);
		return(NPT_FAIL_TIMECODE_OUT_OF_RANGE);
		}
	}

	/* Check that the new position is not before the 1st assignment.		 */
	if ((metaStatus = MetaNptCompareCodes(pTimeCode,
										 &pClient->firstNptDesc.nptAssignment.timeCode,
										 &compareResult)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime Context %u Could not compare new position and 1st Assignment values !",
					  pClient->playConHandle);
		return(NPT_FAIL_INVALID_TIMECODE);
	}

	if (compareResult < 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime new Position Value for Context %u is before allowed range!",
					  pClient->playConHandle);
		return(NPT_FAIL_TIMECODE_OUT_OF_RANGE);
	}

	/* New Position is valid, check if there are more TimeCodes assignment 	 *
	 * before the new position.												 */

	memset(curTCBuff, 0, sizeof(META_NPT_TIMECODE_BUF));
	pCurTimeCode = (NPT_TIMECODE_PTR)curTCBuff;
	memset(nextTCBuff, 0, sizeof(META_NPT_TIMECODE_BUF));
	pNextTimeCode = (NPT_TIMECODE_PTR)nextTCBuff;

	/*
	  curTimeCode will be the time code that is before the given timecode. It 
	  is initialized with the first assignment.
	 */
	if((metaStatus = getTimeCodeFromAssign	(pClient, assignHandle,	pCurTimeCode)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	nextAssignHandle = assignHandle;
	while (nextAssignHandle < pClient->lastNptDesc.assignHandle)
	{
		/* Get the next Assignment Handle.									 */
		if ((metaStatus = MetaVariableNextAssign(pClient->playConHandle,
												 assignHandle,
												 &nextAssignHandle)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime can't find next Assignment Handle, uses the previous one. ");
			break;
		}
		if (nextAssignHandle == META_NULL_HANDLE)
		{	
			pNextTimeCode = NULL;
			break;
	}

		/* Get the next Assignment's data.											 */
		if((metaStatus = getTimeCodeFromAssign	(pClient, nextAssignHandle,	pNextTimeCode)) != META_SUCCESS)
	{
			return(metaStatus);
	}

		/* Check if the next assignment time code is after the requested time code.	 */
		if ((metaStatus = MetaNptCompareCodes(pTimeCode,
											  pNextTimeCode,
											  &compareResult)) != META_SUCCESS)
	{
			MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime Context %u Could not compare new position and 1st Assignment values !",
						  pClient->playConHandle);
			return(NPT_FAIL_INVALID_TIMECODE);
	}

		/* if the next assignment is after the requested time code stop the search	*/
		if (compareResult < 0)
	{
			break;
		}

		/* Advancing one assignment forward											 */
		assignHandle = nextAssignHandle;
		memcpy(pCurTimeCode, pNextTimeCode, sizeof(META_NPT_TIMECODE_BUF));
	}

	/* Now assignHandle is the assignment before the requested time code.
	   assignHandle and pCurTimeCode are used as a base for further calculation.
	   In addition we need to find base time msec.													 
	 */
	if ((metaStatus = MetaGetAssignTime(pClient->playConHandle,
										assignHandle,
										&baseTime)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime can't find Assignment's time !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Find the new position in record's time-scale.						 */
	if ((metaStatus = MetaNptCodeToMsec(pCurTimeCode,
										baseTime,
										pTimeCode,
										pRecTime)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime can't calculate New Position's time !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* 
	   If the next assignment is different from the current assignment and it 
	   is valid, i.e. the next assignment is the next assignment in the content, 
	   check if the next assignment time is after the calculated time.	
	   This situation may happen if there are gaps and the previous calculation
	   has not taken them into consideration so the returned time should be the
	   next assignment time.
	 */
	if (   assignHandle != nextAssignHandle
		&& nextAssignHandle != META_NULL_HANDLE)
	{
		if ((metaStatus = MetaGetAssignTime(pClient->playConHandle,
											nextAssignHandle,
											&baseTime)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime can't find Assignment's time !");
			return(NPT_FAIL_INTERNAL_ERROR);
		}
	
		if(XI64GE(pRecTime, &baseTime))
		{
			XI64Set(pRecTime, &baseTime); 
		}
	}
	

	/*
	  Check that the new position is not after end of content only in case 				 
	  there is no assignment of the time code variable passed the content, i.e. the content 
	  extends untill the end of the recording (That is why pClient->termNptDesc.time is invalid.
	  The check in case pClient->termNptDesc.time is valid was already done.)
	  It may still happen that the calculated time is passed the recording. So by the following 
	  check we ensure that the returned time is not beyond the recording.
	 */
	if (MetaUtlTestInvalidUI64(&pClient->termNptDesc.time))
	{
		/*
		  Getting the time of the last entry in the recording.
		 */
		MetaUtlSetInvalidUI64(&invalidOffset);
		
		metaStatus = MetaIndexGetTime(pClient->playConHandle, invalidOffset, &endTime);
		
		if ( (metaStatus != META_SUCCESS) 
				&& (metaStatus != META_WARN_AFTER_END)	
				&& (metaStatus != META_WARN_BEFORE_BEGIN))
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime MetaIndexGetTime failed for Context %u!",
						  pClient->playConHandle);
			return(metaStatus);
		}

		/* 
		  If the converted time is bigger than the end time then it is beyond the recording.
		 */
		if(!XI64GE(&endTime, pRecTime))
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "translateNpt2RecordTime new Position Value for Context %u is after allowed range (case2)!",
						  pClient->playConHandle);
			return(NPT_FAIL_TIMECODE_OUT_OF_RANGE);
		}
	}

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "translateNpt2RecordTime(Context=%x) Successfully converted Timecode %s to %s msec.",
				  pClient->playConHandle,
				  MetaNptTimeCodeString(pTimeCode, time),
				  MetaUtlXi64ToHex(*pRecTime, hex64));

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getTimeCodeFromAssign -- get a time code from a given assignment
 *
 * In Parameters
 *		pClient					Client Descriptor
 *		assignHandle			assignment handle to be translated.
 * Out Parameters
 *		pTimeCode				-> the time code that corresponds to the 
 *								given assignment handle.
 *
 * Return Values
 *		META_SUCCESS			if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS getTimeCodeFromAssign	(CLIENT_DESC			   *pClient,
											 META_ASSIGNMENT			assignHandle,
											 NPT_TIMECODE_PTR			pTimeCode)
{
	META_STATUS					metaStatus;
	XUCHAR						assignBuff[MAX_ASSIGNMENT_BUF_LENGTH];
	META_NPT_TIMECODE_ASGN		timecodeAssign;
	META_VALUE_LENGTH			assignBuffLength;
	NPT_TIME_MSEC				timeMsec;
	NPT_TIME_MSEC				time0;

	XI64SetLong(&time0, 0, 0);

	/* Get the Assignment's data.											 */
	if ((metaStatus = MetaGetAssignValue(pClient->playConHandle,
										 assignHandle,
										 MAX_ASSIGNMENT_BUF_LENGTH,
										 assignBuff,
										 &assignBuffLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getTimeCodeFromAssign: Can't find Assignment Value for Context %u!",
					  pClient->playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Translate Assignment to TIMECODE structure							 */
	if ((metaStatus = MetaNptValueToStruct(assignBuff,
										   &timecodeAssign)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getTimeCodeFromAssign: Cannot translate assignment to structure !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	if ((metaStatus = MetaGetAssignTime(pClient->playConHandle,
										assignHandle,
										&timeMsec)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getTimeCodeFromAssign: Can't find Assignment's time !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	if ((metaStatus = MetaNptMsecToCode(&timecodeAssign, 
										 timeMsec, 
										 time0, 
										 pTimeCode)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getTimeCodeFromAssign: Can't find NPT for Context %u!",
					  pClient->playConHandle);
		return(NPT_FAIL_NO_TIMECODE);
	}
	return(META_SUCCESS);
}



/******************************************************************************
 *
 * getNptStcDesc -- get an NPT-STC Mapping Entry
 *
 * This function reads an NPT-STC Mapping Entry from its Variable Assignment.
 *
 * INPUTS
 *		playConHandle			the Metadata Context Handle
 *		pNptDesc				-> NPT-STC Descriptor to be loaded
 *			assignHandle			handle of Assignment to read from
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pNptDesc				has been loaded with the Entry data
 *
 ******************************************************************************/

static META_STATUS getNptStcDesc	(META_CONTEXT				playConHandle,
									 NPT_DESC				   *pNptDesc)
{
	META_STATUS					metaStatus;
	XUCHAR						msbBuffer[100];
	META_VALUE_LENGTH			valueLength;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "getNptStcDesc ...");

	MetaUtlSetInvalidUI64(&pNptDesc->time);
	pNptDesc->nptAssignment.active = 0;

	if (pNptDesc->assignHandle == META_NULL_HANDLE)
	{
		return(META_SUCCESS);
	}

	if ((metaStatus = MetaGetAssignValue(playConHandle, 
										 pNptDesc->assignHandle, 
										 sizeof(msbBuffer), 
										 msbBuffer, 
										 &valueLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getNptStcDesc: Can't get Value for Assignment %u!",
					  pNptDesc->assignHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/*
	  Now convert the NPT Descriptor from MSB format, using the header included.
	 */
	if ((metaStatus = MetaNptValueToStruct(msbBuffer,
										   &(pNptDesc->nptAssignment))) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getNptStcDesc: NPT Descriptor error!");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Get Assignment's time. (ignore errors)									 */
	MetaUtlSetInvalidUI64(&(pNptDesc->time));
	MetaGetAssignTime(playConHandle, pNptDesc->assignHandle, &(pNptDesc->time));

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "getNptStcDesc (Context=%x).",
				  playConHandle);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getClientAcquireSem -- get Client's Descriptor and acquire semaphore
 *
 * This function returns a pointer to a Client Descriptor, using a Client ID to
 * find it in the Descriptor Array, after acquiring the module semaphore.
 *
 * INPUTS
 *		clientId				Client whose Descriptor should be returned
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppClient				-> Client Descriptor if successful
 *		nptMonitorSem			acquired if META_SUCCESS,
 *								otherwise not
 *
 ******************************************************************************/

static META_STATUS getClientAcquireSem	(NPT_CLIENT				clientId,
										 CLIENT_DESC		  **ppClient)
{
	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;

	/* Say Hello & Welcome to the world ... 								 
	MetaUtlPrintf(moduleDebug, "getClientAcquireSem (clid=%u)...",
				  clientId);												 */

	if ((metaStatus = acquireNptMonitorSem()) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Look for a Context with the specified Client ID and a valid Metadata
	  Context Handle.  If found, return it.
	 */
	for (pClient = &ClientDescriptors[0];
		 pClient < &ClientDescriptors[MAX_CLIENTS];
		 pClient++)
	{
		if ((pClient->clientId == clientId) &&
			(pClient->playConHandle != META_NULL_HANDLE))
		{
			*ppClient = pClient;
			return(META_SUCCESS);
		}
	}

	/*
	  The requested Context was not found, so return an error.
	 */
	*ppClient = NULL;
	MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon - getClientAcquireSem: Can't find Descriptor for Client %u!",
				  clientId);
	releaseNptMonitorSem();
	return(NPT_FAIL_INVALID_CLIENT);
}


/******************************************************************************
 *
 * getContextByMeta -- get Metadata's Context
 *
 * This function returns a pointer to a Context Descriptor, using a Metadata
 * Context Handle to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned -- but no message is printed, as this might not be
 * an error condition!
 *
 * INPUTS
 *		playConHandle			the Metadata Context Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getContextByMeta	(META_CONTEXT				playConHandle,
									 NPT_MON_PLAY_CONTEXT			  **ppPlayContext)
{
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;

	/* Say Hello & Welcome to the world ... 								 
	MetaUtlPrintf(moduleDebug, "getContextByMeta (Context=%x)...",
				  playConHandle);											 */

	/*
	  Look for a Context with the specified Metadata Context Handle.
	  If found, return it.
	 */
	for (pPlayContext = &ContextDescriptors[0];
		 pPlayContext < &ContextDescriptors[MAX_CONTEXTS];
		 pPlayContext++)
	{
		if (pPlayContext->playConHandle == playConHandle)
		{
			*ppPlayContext = pPlayContext;
			return(META_SUCCESS);
		}
	}

	/*
	  The requested Context was not found, so return an error.
	 */
	*ppPlayContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}


/******************************************************************************
 *
 * getContextByXcon -- get XConnection's Context
 *
 * This function returns a pointer to a Context Descriptor, using an XConnection
 * to find it in the Descriptor Array.  If it isn't found, an error status is
 * returned -- but no message is printed, as this might not be an error
 * condition!
 *
 * INPUTS
 *		connectionHandle		Xconnection for the Context
 *		contextMode				indicates whether for Record or Playback
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getContextByXcon	(XCONNECTION				connectionHandle,
									 NPT_MON_PLAY_CONTEXT			  **ppPlayContext)
{
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;

	/* Say Hello & Welcome to the world ... 
	MetaUtlPrintf(moduleDebug, "getContextByXcon (Xconnection=%u)...",
				  connectionHandle);										 */

	/*
	  Look for a Context with a valid Metadata Context Handle and the specified
	  XConnection for the specified mode.  If found, return it.
	 */
	for (pPlayContext = &ContextDescriptors[0];
		 pPlayContext < &ContextDescriptors[MAX_CONTEXTS];
		 pPlayContext++)
	{
		if ((pPlayContext->playConHandle != META_NULL_HANDLE) &&
			(pPlayContext->playConnection == connectionHandle))
		{
			*ppPlayContext = pPlayContext;
			return(META_SUCCESS);
		}
	}

	/*
	  The requested Context was not found, so return an error.
	 */
	*ppPlayContext = NULL;
	return(META_FAIL_INVALID_CONNECTION);
}


/******************************************************************************
 *
 * acquireNptMonitorSem -- acquire the NPT Monitor Semaphore
 *
 * This function acquires the semaphore controlling access to this module's data
 * structures.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/

static META_STATUS acquireNptMonitorSem	(void)
{
	int						osStatus;

	/* Say Hello & Welcome to the world ... 			
	MetaUtlPrintf(moduleDebug, "acquireNptMonitorSem ...");					 */

	if ((osStatus = NDS_OS_RequestSemaphore(nptMonitorSem)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "acquireNptMonitorSem: NDS_OS_RequestSemaphore returned status %d!",
					  osStatus);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * releaseNptMonitorSem -- release the NPT Monitor Semaphore
 *
 * This function releases the semaphore controlling access to this module's data
 * structures.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/

static META_STATUS releaseNptMonitorSem	(void)
{
	int						osStatus;

	if ((osStatus = NDS_OS_ReleaseSemaphore(nptMonitorSem)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "releaseNptMonitorSem: NDS_OS_ReleaseSemaphore returned status %d!",
					  osStatus);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * startNotify -- start processing for a playback
 *
 * This function is called at the start of Playback.  If there
 * wasn't a Descriptor for this Context, one is initialized.  If there was one,
 * the new mode is added.
 *
 * INPUTS
 *		playConHandle			Metadata Context
 *		connectionHandle		Xconnection for the Record/Play
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void startNotify	(META_CONTEXT				playConHandle,
						 XCONNECTION				connectionHandle,
						 META_FILE_DIR				directoryHandle,
						 const char				   *dest_url)
{
	META_STATUS					metaStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	char					   *groupName;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "npt_mon startNotify (con=%x, xcon=%u) ...",
				  playConHandle,
				  connectionHandle);

	if ((metaStatus = acquireNptMonitorSem()) != META_SUCCESS)
	{
		return;
	}

	/*
	  Get this Context's Descriptor, if there already is one.  If not, allocate
	  a new one.
	 */
	if ((metaStatus = getContextByMeta(playConHandle, &pPlayContext)) == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "npt_mon startNotify found Descriptor for Context %u.",
					  playConHandle);
	}
	else
	{
		if ((metaStatus = getContextByMeta(META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon startNotify can't allocate Context %u!",
						  playConHandle);
			releaseNptMonitorSem();
			return;
		}
		MetaUtlPrintf(moduleDebug, "npt_mon startNotify allocating Descriptor for Context %u.",
					  playConHandle);
		pPlayContext->playConHandle	= playConHandle;
		pPlayContext->contentGroup	= META_NULL_HANDLE;
	}

	/*
	  Now set the new mode and save its Xconnection.
	 */

	pPlayContext->playConnection = connectionHandle;
	XI64SetLong(&pPlayContext->currentPlayPacket, 0, 0);
	pPlayContext->currentPlaySpeed = 0;
	/*
	  If we don't yet have the Group, try to get it.
	 */
	if (pPlayContext->contentGroup == META_NULL_HANDLE)
	{
		/* Get Variable Group Name												 */
		if ((metaStatus = MetaNptContentGroupName(&groupName)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon startNotify can't find Group Name for Context %u!",
						  playConHandle);
			releaseNptMonitorSem();
			return;
		}

		if ((metaStatus = MetaGetGroupHandle(pPlayContext->playConHandle,
											 strlen(groupName),
											 groupName,
											 META_NULL_HANDLE,
											 &pPlayContext->contentGroup)) == META_SUCCESS)
		{
			MetaUtlPrintf(moduleDebug, "npt_mon startNotify got Content Group.");
		}
		else
		{
			MetaUtlPrintf(moduleDebug, "npt_mon startNotify failed to get Content Group.");
		}
	}
	/*
	  If a Group exists for this Context, register for notifications.
	 */
	if (pPlayContext->contentGroup != META_NULL_HANDLE)
	{
		if ((metaStatus = MetaRegGroupAssignNotify(pPlayContext->playConHandle, pPlayContext->contentGroup, fnMappingAssignNotify)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon startNotify failed to register notification for Group %u; status %u!",
						  pPlayContext->contentGroup,
						  metaStatus);
			releaseNptMonitorSem();
			return;
		}
		MetaUtlPrintf(moduleDebug, "npt_mon startNotify registered notification for Group %u.",
					  pPlayContext->contentGroup);
	}

	releaseNptMonitorSem();

}


/******************************************************************************
 *
 * stopNotify -- stop processing for a recording or playback
 *
 * This function is called at the end of Recording or Playback.  It stops the
 * corresponding processing for this Context.  If no other processing for the
 * Context is active, the Descriptor is deallocated.
 *
 * INPUTS
 *		playConHandle			Metadata Context
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void stopNotify	(META_CONTEXT				playConHandle)
{
	META_STATUS					metaStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	CLIENT_DESC				   *pClient;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "npt_mon stopNotify (con=%x) ...",
				  playConHandle);

	if ((metaStatus = acquireNptMonitorSem()) != META_SUCCESS)
	{
		return;
	}

	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon stopNotify can't find Descriptor for Context %u!",
					  playConHandle);
		releaseNptMonitorSem();
		return;
	}

	for (pClient = &ClientDescriptors[0];
		 pClient < &ClientDescriptors[MAX_CLIENTS];
		 pClient++)
	{
		if (pClient->playConHandle == playConHandle)
		{
			pClient->playConHandle = META_NULL_HANDLE;
			notifyClient(pClient, NPT_EVENT_PLAY_TERMINATED, NULL, 0, 0);
		}
	}

	/*
	  Stop the specified processing for this Context and deallocate the Descriptor.
	 */
	pPlayContext->playConHandle = META_NULL_HANDLE;
	MetaUtlPrintf(moduleDebug, "npt_mon stopNotify deallocating Descriptor for Context %u.",
				  playConHandle);

	releaseNptMonitorSem();
	return;
}


/******************************************************************************
 *
 * reportPlaybackSpeed -- ...
 *
 * This function is called at Playback time, as a result of a call by the Play
 * Driver to MetaReportPlaybackSpeed.
 *
 * INPUTS
 *		playConHandle			Metadata Context for the Playback
 *		playbackSpeed			the new Playback speed and direction
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void reportPlaybackSpeed	(META_CONTEXT			playConHandle,
								 int					playbackSpeed)
{
	META_STATUS					metaStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	CLIENT_DESC				   *pClient;
	NPT_TIMECODE_PTR			currentNpt;
	NPT_TIME_MSEC				msCurrent;
	META_NPT_TIMECODE_BUF		CurNptBuff;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "npt_mon reportPlaybackSpeed (Context=%x) speed = %d...",
				  playConHandle, 
				  playbackSpeed);

	memset(CurNptBuff, 0, sizeof(META_NPT_TIMECODE_BUF));
	
	currentNpt = (NPT_TIMECODE_PTR)CurNptBuff;

	if ((metaStatus = acquireNptMonitorSem()) != META_SUCCESS)
	{
		return;
	}

	/*
	  Get the Descriptor for the Context and save the new speed.
	 */
	if ((metaStatus = getContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon reportPlaybackSpeed can't find Descriptor for Context %u!",
					  playConHandle);
		releaseNptMonitorSem();
		return;
	}
	pPlayContext->currentPlaySpeed = playbackSpeed;

	/*
	  Get each Client's current position as an NPT, and notify it.
	 */
	for (pClient = &ClientDescriptors[0];
		 pClient < &ClientDescriptors[MAX_CLIENTS];
		 pClient++)
	{
		if (pClient->playConHandle == playConHandle)
		{
			getContentActiveStatus(pClient);
			if (pClient->active)
		{
			/** Find Timecode according to last reported packet.				**/

			/* Find record time of last reported packet.						 */
			metaStatus = MetaIndexGetTime(playConHandle, pPlayContext->currentPlayPacket, &msCurrent);

			if ( (metaStatus != META_SUCCESS) 
				&& (metaStatus != META_WARN_AFTER_END)	
				&& (metaStatus != META_WARN_BEFORE_BEGIN))
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon reportPlaybackSpeed can't find last reported packet's time for Context %u!",
							  playConHandle);
				break;
			}

			/* Calculate timecode based on currentNpt and this time.			 */
			if ((metaStatus = MetaNptMsecToCode(&pClient->currentNptDesc.nptAssignment, 
												pClient->currentNptDesc.time, 
												msCurrent, 
												currentNpt)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon reportPlaybackSpeed can't calculate timecode for Context %u!",
							  playConHandle);
				break;
			}
			}
			else
			{
				currentNpt = NULL;
			}
			notifyClient(pClient, NPT_EVENT_PLAY_SPEED_DIR, currentNpt, playbackSpeed, pClient->active);
		}
	}

	releaseNptMonitorSem();
	return;
}


/******************************************************************************
 *
 * reportPlaybackPacket -- ...
 *
 * This function is called at Playback time, as a result of a call by the Play
 * Driver to MetaSetPlaybackPacketNumber or MetaSetPlaybackTime.
 *
 * INPUTS
 *		playConHandle			Metadata Context for the Playback
 *		currentPlayPacket		the new Playback position
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void reportPlaybackPacket	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		currentPlayPacket)
{
	META_STATUS					metaStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	CLIENT_DESC				   *pClient;
	NPT_TIMECODE_PTR			notifyNpt;
	int							notifyNow;
	META_NPT_TIMECODE_BUF		notNptBuff;
	META_HEX64 					hex64;
	META_TIME					distanceCPtoNP;
	META_TIME					currentTime;
	META_TIME					notifyTime;

	/* Say Hello & Welcome to the world ... 								 
	MetaUtlPrintf(moduleDebug, "npt_mon reportPlaybackPacket (Context=%x) currentPlayPacket = %s ...",
				  playConHandle,
				  MetaUtlXi64ToHex(currentPlayPacket, hex64));				 */

	memset(notNptBuff, 0, sizeof(META_NPT_TIMECODE_BUF));

	notifyNpt = (NPT_TIMECODE_PTR)notNptBuff;

	if ((metaStatus = acquireNptMonitorSem()) != META_SUCCESS)
	{
		return;
	}

	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon reportPlaybackPacket can't find Descriptor for Context %u!",
					  playConHandle);
		releaseNptMonitorSem();
		return;
	}

	/*
	  For every Client of this Context that has requested an NPT Notification
	  that is within the range of this Mapping Entry, check whether it's time.
	 */
	for (pClient = &ClientDescriptors[0];
		 pClient < &ClientDescriptors[MAX_CLIENTS];
		 pClient++)
	{
		if (pClient->playConHandle == playConHandle) 
		{
			notifyNow = 0;

			/* If Client was active, and this packet number is after the	 *
			 * extrapulated one or before start - need to notify.			 */
			if (pClient->active == XTRUE)
			{
				if ((XI64GE(&currentPlayPacket, &pClient->termNptDesc.packet)) ||
					(!XI64GE(&currentPlayPacket, &pClient->firstNptDesc.packet)))
				{
					pClient->active = XFALSE;
					notifyClient(pClient, NPT_EVENT_CONTENT_STATUS, NULL, pPlayContext->currentPlaySpeed, 0);
				}
			}

			/* If Client was in-active and this packet number is in			 *
			 * the content - need to notify.								 */
			else if (pClient->active == XFALSE)
			{
				if ((!XI64GE(&currentPlayPacket, &pClient->termNptDesc.packet)) &&
					(XI64GE(&currentPlayPacket, &pClient->firstNptDesc.packet)))
				{
					pClient->active = XTRUE;
					notifyClient(pClient, NPT_EVENT_CONTENT_STATUS, pClient->firstNptDesc.nptAssignment.timeCode, pPlayContext->currentPlaySpeed, 1);
				}
			}

			/* client requested NPT notification. */
			if (pClient->requestHandle != INVALID_REQUEST_HANDLE)	
				{
					/*
				  Notation:
				  PP = pContext->currentPlayPacket is the previous position known to 
				  MDI. 
				  NP = pClient->notifyPacket is the notification point.
				  CP = currentPlayPacket is the current position.
					 */
				if (pPlayContext->currentPlaySpeed >= 0)
					{
					/* Calculate distanceCPtoNP */
					metaStatus = MetaIndexGetTime(playConHandle, pClient->notifyPacket, &notifyTime);
					
					if ( (metaStatus != META_SUCCESS) 
						&& (metaStatus != META_WARN_AFTER_END)	
						&& (metaStatus != META_WARN_BEFORE_BEGIN))
					{
						MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon reportPlaybackPacket can't get notify time for Context %x!",
									  playConHandle);
						releaseNptMonitorSem();
						return;
					}
					metaStatus = MetaIndexGetTime(playConHandle, currentPlayPacket, &currentTime);

					if ( (metaStatus != META_SUCCESS) 
						&& (metaStatus != META_WARN_AFTER_END)	
						&& (metaStatus != META_WARN_BEFORE_BEGIN))
					{
						MetaUtlPrintf(META_MESSAGE_ERROR, "npt_mon reportPlaybackPacket can't get current time for Context %x!",
									  playConHandle);
						releaseNptMonitorSem();
						return;
					}

					if (XI64GE(&currentTime, &notifyTime))
					{
						XI64Sub(&distanceCPtoNP, &currentTime, &notifyTime);
				}
				else
				{
						XI64Sub(&distanceCPtoNP, &notifyTime, &currentTime);
					}

					/*
					  We're playing forward (or not playing).
					  We notify in case PP <= NP <= CP or NP <= CP < PP.
					  The first case is usual forward play.
					  The second case happens when playing forwards but set position was 
					  called to a position before the current position. In this scenario, 
					  when we pass the NP point	again, we notify the client.
					  So the condifion is:
					  if(   NP <= CP
					     && (   PP <= NP
						     || CP < PP))
					  then notify.
					 */
					if (   XI64GE(&currentPlayPacket, &pClient->notifyPacket)
						&& (   XI64GE(&pClient->notifyPacket, &pPlayContext->currentPlayPacket)
							|| !XI64GE(&currentPlayPacket, &pPlayContext->currentPlayPacket)))
					{
						notifyNow = 1;
					}

					/* 
					  One more case we may notify. This is a coverup for the play driver. 
					  This is the behaviour of the driver: if the driver should have 
					  jumped to packet x it jumps to packet x - ~2000.
					  If PP <= CP < NP or CP < NP < PP, but CP is near enough to NP to be 
					  considered having jumped *to* it, then notify. 
					  Don't notify if speed is not 0 since we will cross it soon anyway. 
					  So the condifion is:
					  if(   speed = 0
					     && (   CP < NP
						     && CP and NP are close enough)
					     && (   PP <= CP
						     || NP < PP))
					  then notify.
					 */
					if (   (pPlayContext->currentPlaySpeed == 0) 
						&& (   !XI64GE(&currentPlayPacket, &pClient->notifyPacket) 
						    && XI64GE(&MaxTimeDeviationFromNotifyPoint, &distanceCPtoNP))
                        && (   XI64GE(&currentPlayPacket, &pPlayContext->currentPlayPacket)
							|| !XI64GE(&pClient->notifyPacket, &pPlayContext->currentPlayPacket)) 
						)
					{
						notifyNow = 1;
					}
				}
				else
				{
					/*
					  We're playing backward.
					  We notify in case CP <= NP <= PP or PP < CP <= NP.
					  The first case is usual reverse play.
					  The second case happens when playing backwards but set position was 
					  called to a position after the current position. In this scenario, 
					  when we pass the NP point	again, we notify the client.
					  So the condifion is:
					  if(   CP <= NP
					     && (   NP <= PP
						     || PP < CP))
					  then notify.
					 */
					if (   XI64GE(&pClient->notifyPacket, &currentPlayPacket)
						&& (   XI64GE(&pPlayContext->currentPlayPacket, &pClient->notifyPacket)
						    || !XI64GE(&pPlayContext->currentPlayPacket, &currentPlayPacket)))
					{
						notifyNow = 1;
					}
				}
				/*
				  If it's time to notify the Client, do so and clear the request.
				  Set pPlayContext->currentPlayPacket before calling
				  getContentActiveStatus.
				 */
				if (notifyNow)
				{
					memcpy(notifyNpt, &pClient->notifyNpt.timeCode, sizeof(META_NPT_TIMECODE_BUF));
					MetaUtlSetInvalidUI64(&pClient->notifyPacket);
					pPlayContext->currentPlayPacket = currentPlayPacket;
					MetaUtlPrintf(moduleDebug, "npt_mon reportPlaybackPacket(con=%u) currentPlayPacket = %s",
								  playConHandle,
								  MetaUtlXi64ToHex(pPlayContext->currentPlayPacket, hex64));
					getContentActiveStatus(pClient);
					notifyClient(pClient, NPT_EVENT_PLAY_TIMECODE, notifyNpt, pPlayContext->currentPlaySpeed, pClient->active);
				}
			}
		}
	}

	/*
	  Save the new position and return.
	 */
	pPlayContext->currentPlayPacket = currentPlayPacket;
	releaseNptMonitorSem();
	return;
}


/******************************************************************************
 *
 * fnMappingAssignNotify -- Mapping Entry Assigment Notification
 *
 * This function is called at Playback time, by the Meta Manager, whenever a new
 * Assignment to a Mapping Entry Variable goes into effect.  The function
 * responds by updating the mapping information of every Client of the
 * corresponding Content, if any.
 *
 * For the time being, an Assignment Notification Function cannot retrieve
 * information about the Assignment in the same task context.  To work around
 * this restriction, we call a function that schedules a call to
 * fnAssignNotifyCallback (below) in a separate task context.  When that
 * restriction is removed, this function will pass the data to the Component
 * directly.
 *
 * INPUTS
 *		playConHandle		Context number
 *		variableHandle		the Mapping Entry Variable
 *		assignHandle		the Variable's new Assignment
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void fnMappingAssignNotify	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle)
{
	/*
	  The function to be called is not included in the .h file, as it
	  will be removed once we have removed the restriction described above.
	  Function is from meta_sup.c.
	 */
	extern void MetaSchedAssignNotify	(META_CONTEXT			playConHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify);

	MetaSchedAssignNotify(playConHandle, variableHandle, assignHandle, fnAssignNotifyCallback);
	return;
}


/******************************************************************************
 *
 * fnAssignNotifyCallback -- Mapping Entry Assigment Notification callback
 *
 * This function is called at Playback time, following notification of an
 * Assignment to a Mapping Entry Variable.
 *
 * The function updates the current NPT Descriptor of every Client of the
 * content that corresponds to this Variable.  If the change in Assignment
 * causes a transition between content active and inactive, the Clients will be
 * notified by a subsequent call to reportPlaybackPacket.
 *
 * INPUTS
 *		playConHandle		Context number
 *		variableHandle		the Mapping Entry Variable
 *		assignHandle		the Variable's new Assignment
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void fnAssignNotifyCallback	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle)
{
	META_STATUS					metaStatus;
	CLIENT_DESC				   *pClient;
	NPT_DESC					nptDesc;
	
	MetaUtlPrintf(moduleDebug, "fnMappingAssignNotify(con=%x, var=%u, assign=%u) ...",
				  playConHandle,
				  variableHandle,
				  assignHandle);

	if ((metaStatus = acquireNptMonitorSem()) != META_SUCCESS)
	{
		return;
	}

	/*
	  Get the new NPT-STC Mapping Entry.
	 */
	nptDesc.assignHandle = assignHandle;
	if ((metaStatus = getNptStcDesc(playConHandle, &nptDesc)) != META_SUCCESS)
	{
		releaseNptMonitorSem();
		return;
	}

	/*
	  For every Client of this Context, check whether this is its Variable.
	  If so, update its current NPT Descriptor.
	 */
	for (pClient = &ClientDescriptors[0];
		 pClient < &ClientDescriptors[MAX_CLIENTS];
		 pClient++)
	{
		if ((pClient->playConHandle == playConHandle) &&
			(pClient->contentVar == variableHandle))
		{
			pClient->currentNptDesc = nptDesc;
		}
	}
	releaseNptMonitorSem();
}


/******************************************************************************
 *
 * notifyClient -- call a Client's notification function
 *
 * This function ...
 *
 * INPUTS
 *		pClient					Client Descriptor
 *		eventId					notification event
 *		nptReference			NPT at which to call the function
 *		playbackSpeed			the new Playback speed and direction
 *		contentActive			True if playback is within the content
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 * Remark
 *		Since this function always called after the semaphore was acquired, it
 *		release it before calling to the callback function and re-acquiring it
 * 		after the callback function.
 *
 ******************************************************************************/

static META_STATUS notifyClient	(CLIENT_DESC		   *pClient,
								 NPT_EVENT				eventId,
								 NPT_TIMECODE_PTR		nptReference,
								 int					playSpeedDirection,
								 XBOOL					contentActive)
{
	char					   *eventName;
	META_NPT_CODE_STRING		mString;
	NPT_REQ_HANDLE				requestHandle;

	/* requestHandle is only relevant for events of type NPT_EVENT_PLAY_TIMECODE */
	requestHandle = INVALID_REQUEST_HANDLE;

	switch (eventId)
	{
	case NPT_EVENT_CLIENT_ADDED:
		eventName = "CLIENT_ADDED";
		break;
	case NPT_EVENT_PLAY_TIMECODE:
		eventName = "PLAY_TIMECODE";
		requestHandle = pClient->requestHandle;
		pClient->requestHandle = INVALID_REQUEST_HANDLE;
		break;
	case NPT_EVENT_PLAY_SPEED_DIR:
		eventName = "PLAY_SPEED_DIR";
		break;
	case NPT_EVENT_CONTENT_STATUS:
		eventName = "CONTENT_STATUS";
		break;
	case NPT_EVENT_PLAY_TERMINATED:
		eventName = "PLAY_TERMINATED";
		break;
	default:
		eventName = "???";
		break;
	}

	MetaUtlPrintf(moduleDebug, "npt_mon notifyClient(clid=%u, event=%s) at %s...",
				  pClient->clientId,
				  eventName,
				  ((nptReference==NULL)?("??Unknown??"):(MetaNptTimeCodeString(nptReference, mString))));

	if (pClient->fnNptNotify)
	{
		printClientData(pClient);
		releaseNptMonitorSem();
		(*pClient->fnNptNotify) (pClient->clientId, eventId, nptReference, playSpeedDirection, contentActive, requestHandle);
		acquireNptMonitorSem();
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getCurrentValues - Requests the time code at the current point of playback.
 *
 * In Parameters
 *      pClient		- Identifies the client making the request.
 *
 * Out Parameters
 *		msCurrent	- -> current time in the playback, 0 if content inactive
 *      pTimeCode   - The time code at the current playback position, if META_SUCCESS
 *                    returned.
 *
 * Return Values
 *      META_SUCCESS
 *      NPT_FAIL_INVALID_CLIENT     - clientId is not a current NPT Monitor
 *                                    client.
 *      NPT_FAIL_NO_TIMECODE        - No time code is defined at clientId's
 *                                    current position.
 *      Other failure status
 *
 ******************************************************************************/

static META_STATUS getCurrentValues(CLIENT_DESC		*pClient,
							 NPT_TIME_MSEC		*msCurrent,
							 NPT_TIMECODE_PTR   pTimeCode)
{

	META_STATUS					metaStatus;
	META_ASSIGNMENT				assignHandle;
	XUCHAR						assignBuff[MAX_ASSIGNMENT_BUF_LENGTH];
	META_VALUE_LENGTH			assignBuffLength;
	NPT_TIME_MSEC				msBaseTime;
	META_NPT_TIMECODE_ASGN		timecodeAssign;
	META_HEX64					hex64Buffer;
	META_NPT_CODE_STRING		positionTime;
	
	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "getCurrentValues (clid=%u) ...",
				  pClient->clientId);

	/* Find current time of the playback.									 */
	if ((metaStatus = MetaSupGetPlaybackPosition(pClient->playConHandle, 
										NULL, msCurrent)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getCurrentValues: Could not get current time for Client %u!",
					  pClient->clientId);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Get Current Assignment.												 */
	assignHandle = pClient->currentNptDesc.assignHandle;

	/* Beware of assignments prior to our content.								 */
	if (assignHandle < pClient->firstNptDesc.assignHandle)
		assignHandle = pClient->firstNptDesc.assignHandle;
	
	/* Find Assignment's value.												 */
	if ((metaStatus = MetaGetAssignValue(pClient->playConHandle, 
										 assignHandle, 
										 MAX_ASSIGNMENT_BUF_LENGTH, 
										 assignBuff, 
										 &assignBuffLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getCurrentValues: Could not get current Assignment's Value for Client %u!",
					  pClient->clientId);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Find Assignment's time.												 */
	if ((metaStatus = MetaGetAssignTime(pClient->playConHandle, 
										assignHandle, 
										&msBaseTime)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getCurrentValues: Could not get current Assignment's Time for Client %u!",
					  pClient->clientId);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* In case the content is inactive, return error.						*/
	if (!pClient->active)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getCurrentValues: Client %u inactive!",
					  pClient->clientId);
		XI64SetLong(msCurrent, 0, 0);
		return(NPT_FAIL_NO_TIMECODE);
	}

	/* Translate Assignment to TIMECODE structure							 */
	if ((metaStatus = MetaNptValueToStruct(assignBuff,
										   &timecodeAssign)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getCurrentValues: Cannot translate assignment to structure !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Calculate new NPT for current time.									 */
	if ((metaStatus = MetaNptMsecToCode(&timecodeAssign, 
										msBaseTime, 
										*msCurrent, 
										pTimeCode)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getCurrentValues: Could not Calculate NPT for Client %u!",
					  pClient->clientId);
		XI64SetLong(msCurrent, 0, 0);
		return(NPT_FAIL_NO_TIMECODE);
	}

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "getCurrentValues: currentTime=%s, Timecode=%s.",
				  MetaUtlXi64ToHex(*msCurrent, hex64Buffer), 
				  MetaNptTimeCodeString(pTimeCode, positionTime));

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getContentActiveStatus - Gets Content Active Status.
 *
 * In Parameters
 *      pClient		- Identifies the client making the request.
 *
 * Out Parameters
 *		status		- -> Content Active Status.
 *
 * Return Values
 *      META_SUCCESS
 *      Other failure status
 *
 ******************************************************************************/

static META_STATUS getContentActiveStatus(CLIENT_DESC		*pClient)
{
	META_STATUS					metaStatus;
	NPT_MON_PLAY_CONTEXT			   *pPlayContext;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "getContentActiveStatus (clid=%u) ...",
				  pClient->clientId);

	/* Set default value for Content										 */
	pClient->active = 0;

	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(pClient->playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getContentActiveStatus can't find Descriptor for Context %u!",
					  pClient->playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Check whether currently between firstNptDesc and termNptDesc.		 */
	if ((XI64GE(&pPlayContext->currentPlayPacket, &pClient->firstNptDesc.packet)) && 
		(!XI64GE(&pPlayContext->currentPlayPacket, &pClient->termNptDesc.packet)))
	{
		pClient->active = 1;
	}

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "getContentActiveStatus: status=%d.",
				  pClient->active);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getClient1stLastAssign - Find the "real" 1st assignment of the client. Start
 *							from the midpoint of the record and go back to find 
 *							the first assignment.
 *
 * In Parameters
 *		pClient				- Identifies the client
 *		varHandle			- Timecode's variable handle.
 *
 * Out Parameters
 *		pAssignHandle		- First assignment handle of Timecode variable.
 *		pLastAssignHandle	- Last assignment handle of Timecode variable.
 *
 * Return Values
 *      META_SUCCESS
 *      Other failure status
 *
 ******************************************************************************/

static META_STATUS getClient1stLastAssign(CLIENT_DESC 	  * pClient,
										  META_VARIABLE 	varHandle,
										  META_ASSIGNMENT * pAssignHandle,
										  META_ASSIGNMENT * pLastAssignHandle)
{
	META_CONTEXT			playConHandle;
	META_STATUS				metaStatus;
	META_TIME				midPoint;
	META_TIME				baseTime;
	META_TIME				keepTime;
	META_ASSIGNMENT			assignHandle;
	META_ASSIGNMENT			nextAssignHandle;
	META_NPT_TIMECODE_ASGN	currAssign;
	META_NPT_TIMECODE_ASGN	prevAssign;
	XUCHAR					assignBuff[MAX_ASSIGNMENT_BUF_LENGTH];
	META_VALUE_LENGTH		assignBuffLength;
	int						compareResult;
	META_ASSIGNMENT			preMidpointAssignHandle;
	META_TIME				preMidpointTime;
	META_NPT_TIMECODE_ASGN	preMidpointAssignVal;
	XBOOL					found;

	playConHandle = pClient->playConHandle;
	
	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "getClient1stLastAssign (context=%u, varHandle=%u) ...",
				  playConHandle,
				  varHandle);

	found = XFALSE;

	/* Get midpoint of the record.											 */
	if ((metaStatus = getContextRecordMidPoint(playConHandle, 
											   &midPoint)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find Record midpoint for Context %u!",
					  playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/** Find the Assignment just before midpoint.							 */
	/* Get 1st Assignment of this variable.									 */
	if ((metaStatus = MetaVariableFirstAssign(playConHandle, 
											  varHandle,
											  &preMidpointAssignHandle)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find 1st assignment for Context %u!",
					  playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}
	if (preMidpointAssignHandle == META_NULL_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: NULL Assignment Handle for Context %u!",
					  playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Get 1st assignment's time.											 */
	if ((metaStatus = MetaGetAssignTime(playConHandle,
										preMidpointAssignHandle,
										&preMidpointTime)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find Assignment's time  for Context %u!",
					  playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	nextAssignHandle = preMidpointAssignHandle;
	keepTime = preMidpointTime;
	
	while (!XI64GE(&keepTime, &midPoint))
	{
		/* Keep old values													 */
		preMidpointAssignHandle = nextAssignHandle;
		preMidpointTime = keepTime;

		/* Get the next Assignment Handle.									 */
		if ((metaStatus = MetaVariableNextAssign(playConHandle,
												 preMidpointAssignHandle,
												 &nextAssignHandle)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find next Assignment Handle, uses the previous one. ");
			break;
		}

		/* Get the next Assignmen't time.									 */
		if (nextAssignHandle == META_NULL_HANDLE)
			break;
		else
		{
			if ((metaStatus = MetaGetAssignTime(playConHandle,
												nextAssignHandle,
												&keepTime)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find Assignment's time, uses the previous one.");
				break;
			}
		}
	}

	/* If got here, preMidpointAssignHandle & preMidpointTime are of the 	 *
	 * assignment just before midpoint.										 */

	/* Find Assignment's value.												 */
	if ((metaStatus = MetaGetAssignValue(playConHandle, 
										 preMidpointAssignHandle, 
										 MAX_ASSIGNMENT_BUF_LENGTH, 
										 assignBuff, 
										 &assignBuffLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Could not get current Assignment's Value for Context %u, uses previous assignment.",
					  playConHandle);
		*pAssignHandle = preMidpointAssignHandle;
		*pLastAssignHandle = *pAssignHandle;
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Translate this assignment value.										 */
	if ((metaStatus = MetaNptValueToStruct(assignBuff,
										   &preMidpointAssignVal)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Cannot translate assignment to structure, uses previous assignment.");
		*pAssignHandle = preMidpointAssignHandle;
		*pLastAssignHandle = *pAssignHandle;
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* If got here, preMidpointAssignVal is the value of the pre-midpoint 	 *
	 * assignment															 */

	/* If 1st assignment is AFTER midpoint - thats it.						 */
	if (XI64GE(&preMidpointTime, &midPoint))
	{
		*pAssignHandle = preMidpointAssignHandle;
	}
	else
	{
		assignHandle = preMidpointAssignHandle;
		memcpy(&currAssign, &preMidpointAssignVal, sizeof(META_NPT_TIMECODE_ASGN));
		
		/*	Go backwards until we get to the 1st assignment of the content		*/
		while (1)
		{
		/* Get previous assignment											 */
		if((metaStatus = MetaVariablePreviousAssign(playConHandle, 
														 assignHandle, 
														 &nextAssignHandle)) != META_SUCCESS)
		{
				MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Could not get previous Assignment for Context %u.",
							  playConHandle);
				break;
			}

			/* If none - current assignment is the "real" 1st.				 */
			if (nextAssignHandle == META_NULL_HANDLE)
				break;		/* Use the "previous" one.	*/
			
			/*  Partial fix for DirecTV CQ 65379 until the cause is found for the self-referencing link.
				Shai: Avoid endless loop by checking that 
				nextAssignHandle is not identical to assignHandle 
			*/
			if (nextAssignHandle == assignHandle)
				break;		/* Use the "previous" one (either one will work...)	*/
			
			/* Get previous assignment's value.								 */
			if ((metaStatus = MetaGetAssignValue(playConHandle, 
												 nextAssignHandle, 
												 MAX_ASSIGNMENT_BUF_LENGTH, 
												 assignBuff, 
												 &assignBuffLength)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Could not get current Assignment's Value for Context %u, uses previous assignment.",
							  playConHandle);
				break;		/* Use the "previous" one.	*/
			}
			if ((metaStatus = MetaNptValueToStruct(assignBuff,
												   &prevAssign)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Cannot translate assignment to structure, uses previous assignment.");
				break;		/* Use the "previous" one.	*/
			}

			/* Compare to current's.										 */
			if ((metaStatus = MetaNptCompareCodes(&prevAssign.timeCode, 
												  &currAssign.timeCode, 
												  &compareResult)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Cannot compare assignments values, uses previous assignment.");
				break;		/* Use the "previous" one.	*/
			}

			/* If its bigger - current assignment is the "real" 1st.		 */
			if (compareResult > 0)
				break;

			/* current assignment <- prev assignment.						 */
			assignHandle = nextAssignHandle;
			memcpy(&currAssign, &prevAssign, sizeof(META_NPT_TIMECODE_ASGN));
		}		/* previous assign */
		*pAssignHandle = assignHandle;

		/* Store 1st assignment properties.									 */
		if ((metaStatus = MetaGetAssignTime(playConHandle,
											assignHandle,
											&pClient->firstNptDesc.time)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find 1st Assignment's time !");
		}
		/* 
		  Calling MetaConvertTime instead of MetaGetAssignPacket in otder to be
		  consistent with the play driver since the play driver calls 
		  MetaConvertTime. MDI and play driver will think the same whether 
		  the current position is in the content or not though it may be diverted
		  from the position of the real content. This comes to solve the problem of
		  conversion inaccuracies.
		 */
		if ((metaStatus = MetaConvertTime(playConHandle,
										  META_ORIGIN_FILE_BEGIN,
										  pClient->firstNptDesc.time,
										  NULL,
											  &pClient->firstNptDesc.packet)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find 1st Assignment's packet !");
		}

		if ((metaStatus = MetaGetAssignValue(playConHandle, 
											 assignHandle, 
											 MAX_ASSIGNMENT_BUF_LENGTH, 
											 assignBuff, 
											 &assignBuffLength)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Could not get 1st Assignment's Value !");
		}
		/* Find this assignment value.									 */
		if ((metaStatus = MetaNptValueToStruct(assignBuff,
											   &pClient->firstNptDesc.nptAssignment)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Cannot translate 1st Assignment to structure !");
		}
		
	}

	/** Now need to find the last assignment, starting with 				**
	 ** pre-midpoint's values.												**/
	XI64SetLong(&baseTime, 0, 1000);		/* needed later. */

	while (found != XTRUE)
	{
		/* Get next assignment handle. If non - exit.						 */
		if ((metaStatus = MetaVariableNextAssign(playConHandle,
												 preMidpointAssignHandle,
												 &nextAssignHandle)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find Assignment Handle after midpoint ! ");
			break;
		}
		if (nextAssignHandle == META_NULL_HANDLE)
			break;

		/** Get next assignment value. if its not bigger than current, 		**
		 ** thats the requested assignment.									**/
		if ((metaStatus = MetaGetAssignValue(playConHandle, 
											 nextAssignHandle, 
											 MAX_ASSIGNMENT_BUF_LENGTH, 
											 assignBuff, 
											 &assignBuffLength)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Could not get Assignment's Value for Context %u.",
						  playConHandle);
			break;
		}
		/* Find this assignment value.									 */
		if ((metaStatus = MetaNptValueToStruct(assignBuff,
											   &currAssign)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Cannot translate assignment to structure.");
			break;
		}

		/* Compare to current's.										 */
		if ((metaStatus = MetaNptCompareCodes(&currAssign.timeCode, 
											  &preMidpointAssignVal.timeCode, 
											  &compareResult)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Cannot compare assignments values.");
			break;		
		}

		/* If its smaller - previous assignment is the  last.			 */
		if (compareResult <= 0)
			break;

		/** Get next assignment time, calculate estimated timecode. If its 	**
		 ** value is less than the calculated one, this is it.				**/
		if ((metaStatus = MetaGetAssignTime(playConHandle,
											nextAssignHandle,
											&keepTime)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't find Assignment's time.");
			break;
		}
		/* For tolerance, substract 1 second.								 */
		XI64Sub(&keepTime, &keepTime, &baseTime);
		if (XI64GE(&keepTime, &preMidpointTime))		/* still forward ... */
		{
			/*
			  prevAssign holds the calculated timecode of the next assignment. 
			  This timecode is the timecode that should have been the timecode
			  of the next assignment if the next assignment was in the same content.
			 */
			if ((metaStatus = MetaNptMsecToCode(&preMidpointAssignVal, 
												preMidpointTime, 
												keepTime, 
												&prevAssign.timeCode)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Can't calculate next Timecode.");
				break;
			}
			/* Compare the calculated timecode to the real timecode of the next assignment		 */
			if ((metaStatus = MetaNptCompareCodes(&prevAssign, 
												  &currAssign, 
												  &compareResult)) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "getClient1stLastAssign: Cannot compare assignments values.");
				break;		
			}

			/* If the calculated timecode is bigger - previous assignment is the last.			 */
			if (compareResult > 0)
				break;
		}
		else
			break;

		/* Otherwise - keep going.											 */
		preMidpointTime = keepTime;
		preMidpointAssignHandle = nextAssignHandle;
		memcpy(&preMidpointAssignVal, &currAssign, sizeof(META_NPT_TIMECODE_BUF));
	}

	*pLastAssignHandle = preMidpointAssignHandle;

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "getClient1stLastAssign: assignHandle=%x.",
				  assignHandle);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getContextRecordMidPoint - Find the time at the middle of the record.
 *
 * In Parameters
 *		playConHandle		- Context number
 *
 * Out Parameters
 *		midPoint			- -> time at the middle of the record.
 *
 * Return Values
 *      META_SUCCESS
 *      Other failure status
 *
 ******************************************************************************/

static META_STATUS getContextRecordMidPoint(META_CONTEXT 	 playConHandle,
									 		META_TIME		*midPoint)
{
	META_STATUS			metaStatus;
	META_PACKET_NUM 	packetNum;
	META_TIME			endTime;
	XI64 				divider;
	META_HEX64					hex64Buffer;

	/* Say Hello & Welcome to the world ... 								 */
	MetaUtlPrintf(moduleDebug, "getContextRecordMidPoint (Context=%x) ...",
				  playConHandle);

/* Get 1st time record from Indexes file.									 */
	XI64SetLong(&packetNum, 0, 0);

	metaStatus = MetaIndexGetTime(playConHandle,packetNum, midPoint);

	if ( (metaStatus != META_SUCCESS) 
		&& (metaStatus != META_WARN_AFTER_END)	
		&& (metaStatus != META_WARN_BEFORE_BEGIN))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getContextRecordMidPoint: Can't find Start Time  for Context %u!",
					  playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

/* Get last time record from Indexes file.									 */
	MetaUtlSetInvalidUI64(&packetNum);

	metaStatus = MetaIndexGetTime(playConHandle, packetNum,&endTime);
	
	if ( (metaStatus != META_SUCCESS) 
		&& (metaStatus != META_WARN_AFTER_END)	
		&& (metaStatus != META_WARN_BEFORE_BEGIN))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "getContextRecordMidPoint: Can't find End Time  for Context %u!",
					  playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

/* Calculate midpoint. (Overflow !!!)										 */
	XI64Sub(&endTime, &endTime, midPoint);
	XI64SetLong(&divider, 0, 2);
	XI64Div(&endTime, &endTime, &divider);
	XI64Add(midPoint, midPoint, &endTime);

	/* Say Goodbye to the world ... 								*/
	MetaUtlPrintf(moduleDebug, "getContextRecordMidPoint: midPoint time=%s.",
				  MetaUtlXi64ToHex(*midPoint, hex64Buffer));

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * calcTermTimecode - Calculate Timecode for the end of the content. Gets as 
 *					  a byproduct the last packet of the content.
 *
 * In Parameters
 *
 * Out Parameters
 *
 * Return Values
 *      META_SUCCESS
 *      Other failure status
 *
 ******************************************************************************/

static META_STATUS calcTermTimecode(CLIENT_DESC		*pClient)
{
	META_STATUS				metaStatus;
	META_ASSIGNMENT			termAssignment;
	XUCHAR					assignBuff[MAX_ASSIGNMENT_BUF_LENGTH];
	META_VALUE_LENGTH		assignBuffLength;

	termAssignment = META_NULL_HANDLE;
	

	/* Find the assignment following the last assignment.					 */
	if ((metaStatus = MetaVariableNextAssign(pClient->playConHandle,
											 pClient->lastNptDesc.assignHandle,
											 &termAssignment)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "calcTermTimecode: Can't find After last assignment for Context %u!",
					  pClient->playConHandle);
	}

	if (termAssignment != META_NULL_HANDLE)
	{
		/* Found assignment - store its properties.							 */
		if ((metaStatus = MetaGetAssignTime(pClient->playConHandle, 
											termAssignment, 
											&pClient->termNptDesc.time)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "calcTermTimecode: Can't find term Assignment's time !");
		}
		/* 
		  Calling MetaConvertTime instead of MetaGetAssignPacket in otder to be
		  consistent with the play driver since the play driver calls 
		  MetaConvertTime. MDI and play driver will think the same whether 
		  the current position is in the content or not though it may be diverted
		  from the position of the real content. This comes to solve the problem of
		  conversion inaccuracies.
		 */
		if ((metaStatus = MetaConvertTime(pClient->playConHandle,
										  META_ORIGIN_FILE_BEGIN,
										  pClient->termNptDesc.time,
										  NULL,
											  &pClient->termNptDesc.packet)) != META_SUCCESS)
			{
			MetaUtlPrintf(META_MESSAGE_ERROR, "calcTermTimecode: Can't find term Assignment's packet !");
			}
		}
	else
	{
		MetaUtlSetInvalidUI64(&pClient->termNptDesc.time);
		MetaUtlSetInvalidUI64(&pClient->termNptDesc.packet);
	}

	/* Get last assignment's time.											 */
	if ((metaStatus = MetaGetAssignTime(pClient->playConHandle, 
										pClient->lastNptDesc.assignHandle, 
										&pClient->lastNptDesc.time)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "calcTermTimecode: Could not get last Assignment's Time for Context !",
					  pClient->playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Get last assignment's value.											 */
	if ((metaStatus = MetaGetAssignValue(pClient->playConHandle, 
										 pClient->lastNptDesc.assignHandle, 
										 MAX_ASSIGNMENT_BUF_LENGTH, 
										 assignBuff, 
										 &assignBuffLength)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "calcTermTimecode: Could not get last Assignment's Value for Context !",
					  pClient->playConHandle);
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* Translate this assignment value.										 */
	if ((metaStatus = MetaNptValueToStruct(assignBuff,
										   &pClient->lastNptDesc.nptAssignment)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "calcTermTimecode: Cannot translate assignment to structure !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}

	/* need to translate Timecode.											 */
	if (!MetaUtlTestInvalidUI64(&pClient->termNptDesc.time))
	{
	if ((metaStatus = MetaNptMsecToCode(&pClient->lastNptDesc.nptAssignment, 
										pClient->lastNptDesc.time, 
											pClient->termNptDesc.time, 
										&pClient->termNptDesc.nptAssignment.timeCode)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "calcTermTimecode: Cannot calculate term timecode !");
		return(NPT_FAIL_INTERNAL_ERROR);
	}
	}

	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

static void printClientData(CLIENT_DESC	*pClient)
{
	META_NPT_CODE_STRING	mString;
	META_HEX64				hex64Buf;
	META_HEX64				hex64Buf2;

	MetaUtlPrintf(moduleDebug, "Properties of client:");
	MetaUtlPrintf(moduleDebug, "    ClientId = %u, playConHandle = %x",pClient->clientId, pClient->playConHandle);
	MetaUtlPrintf(moduleDebug, "    CurrentNtp = %s, Status = %s", 
					MetaNptTimeCodeString(&pClient->currentNptDesc.nptAssignment.timeCode, mString),
					((pClient->active == XTRUE)?("active"):("inactive")));

	if (pClient->requestHandle != INVALID_REQUEST_HANDLE)
	{
		MetaUtlPrintf(moduleDebug, "    NotifyPacket = %s, NotifyTimecode = %s", 
						MetaUtlXi64ToHex(pClient->notifyPacket, hex64Buf),
						MetaNptTimeCodeString(&pClient->notifyNpt.timeCode, mString));
	}
	MetaUtlPrintf(moduleDebug, "    FirstNtp: assignHandle = %u, time = %s", 
					pClient->firstNptDesc.assignHandle,
					MetaUtlXi64ToHex(pClient->firstNptDesc.time, hex64Buf));
	MetaUtlPrintf(moduleDebug, "        tpacket = %s, Timecode = %s",
					MetaUtlXi64ToHex(pClient->firstNptDesc.packet, hex64Buf2),
					MetaNptTimeCodeString(&pClient->firstNptDesc.nptAssignment.timeCode, mString));
	MetaUtlPrintf(moduleDebug, "    LastNtp: assignHandle = %u, time = %s", 
					pClient->lastNptDesc.assignHandle,
					MetaUtlXi64ToHex(pClient->lastNptDesc.time, hex64Buf));
	MetaUtlPrintf(moduleDebug, "        Timecode = %s",
					MetaNptTimeCodeString(&pClient->lastNptDesc.nptAssignment.timeCode, mString));
	MetaUtlPrintf(moduleDebug, "    ExtrapulatedNtp: time = %s, packet = %s", 
					MetaUtlXi64ToHex(pClient->termNptDesc.time, hex64Buf),
					MetaUtlXi64ToHex(pClient->termNptDesc.packet, hex64Buf2));
	MetaUtlPrintf(moduleDebug, "        Timecode = %s",
					(MetaUtlTestInvalidUI64(&pClient->termNptDesc.time)) ? "??Unknown??" : MetaNptTimeCodeString(&pClient->termNptDesc.nptAssignment.timeCode, mString));
	return;
}


/******************************************************************************
 *
 * NptMonPrintStatus -- show status for a Metadata Context
 *
 * This function is called, for test purposes, to show the status of a Metadata
 * Context's XConnection.
 *
 * INPUTS
 *		playConHandle			Metadata Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

XSTATUS NptMonPlayStatus	(META_CONTEXT					playConHandle,
							 int							fullStat)
{

	NPT_MON_PLAY_CONTEXT			   *pPlayContext;
	CLIENT_DESC				   *pClient;
	NPT_DESC				   *pNptDesc;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;

	/* Say Hello & Welcome to the world ... 								*/
	MetaUtlPrintf(moduleDebug, helloString);

	/* Look for context's data				 								*/
	for (pPlayContext = &ContextDescriptors[0];
		 pPlayContext < &ContextDescriptors[MAX_CONTEXTS];
		 pPlayContext++)
	{
		if (pPlayContext->playConHandle == playConHandle)
		{
			MetaUtlPrintf(moduleDebug, "MetaNptPrintStatus: Context %u, group %u.",
						  pPlayContext->playConHandle,
						  pPlayContext->contentGroup);
			MetaUtlPrintf(moduleDebug, "    Play Xconnection %u; current packet %s, speed %d.",
						  pPlayContext->playConnection,
						  MetaUtlXi64ToHex(pPlayContext->currentPlayPacket, hex64Buffer),
						  pPlayContext->currentPlaySpeed);
		}
	}

	/* Look for client's data												*/
	for (pClient = &ClientDescriptors[0];
		 pClient < &ClientDescriptors[MAX_CLIENTS];
		 pClient++)
	{
		if (pClient->playConHandle == playConHandle)
		{
			if (MetaUtlTestInvalidUI64(&pClient->notifyPacket))
			{
				MetaUtlPrintf(moduleDebug, "    Client %u: NO notification pending.",
							  pClient->clientId);
			}
			else
			{
				MetaUtlPrintf(moduleDebug, "    Client %u: Notification pending at packet=%s.",
							  pClient->clientId,
							  MetaUtlXi64ToHex(pClient->notifyPacket, hex64Buffer2));
			}
			pNptDesc = &pClient->currentNptDesc;
			MetaUtlPrintf(moduleDebug, "        Current Mapping Assign=%u, time=%s;%sActive.",
						  pNptDesc->assignHandle,
						  MetaUtlXi64ToHex(pNptDesc->time, hex64Buffer2),
						  (pNptDesc->nptAssignment.active) ? " " : " not ");
		}
	}


	/* Call platform specific PrintStatus									 */
	MetaNptPrintStatus(playConHandle, fullStat);

	return(META_SUCCESS);
}
