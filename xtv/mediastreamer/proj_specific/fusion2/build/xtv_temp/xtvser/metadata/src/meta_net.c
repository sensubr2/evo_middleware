/******************************************************************************
 *
 * meta_net.c -- Metadata Indexer support for network over NSL.
 * 
 * This file contains the source code that implements the Meta Manager's 
 * network services over NSL.
 *
 * At the server, this module will initiate (and maintain) communication
 * with the client.  At the client, this module will accept connections and
 * data from server and pass the data to the required module.
 *
 * This module allows any MetaData module register to be notified when
 * communication established/broken with peer host.
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Oren Meiri
 *					 $Date: $
 *					 $Revision: $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_net.c $"

static const char *helloString		= FILE_NAME;


#include <stdio.h>		/* for codeStructToString */
#include <string.h>

#include "porting.h"
#include "porting.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_stb.h"
#include "meta_sup.h"
#include "xtt333.h"
#include "meta_net.h"

/*
  Define the maximum number of Contents per recording.
 */
#define MAX_NOTIFY_MODULES  3

#define MAX_BUFFERS			10

#define NET_INVALID_BUFFER	-1

typedef enum
{
	META_NET_STATE_IDLE,
	META_NET_STATE_CONNECTING,
	META_NET_STATE_CONNECTED,
	META_NET_STATE_CONNECTED_CLIENT_CLOSING,
} META_NET_STATE;

typedef struct
{
	void				   *pData;
	int						length;
} NET_BUFFER;

typedef struct
{
	META_FN_NET_RECEIVE_NOTIFY		func;
	META_NET_MODULE_ID				moduleId;
} RECEIVE_NOTIFY_CONTEXT;

typedef struct
{
	META_CONTEXT			playConHandle;
	META_NET_PEER_ADDRESS	peerAddr;
	META_NET_ACTIVITY		activity;
	META_NET_STATE			state;
	int						connectTag;
	int						netHandle;
	NET_BUFFER				netBuffer[MAX_BUFFERS];
} NET_CONTEXT;

typedef struct
{
	XBOOL					inUse;
	META_NET_PEER_ADDRESS	peerAddr;
	META_NET_ACTIVITY		activity;
	META_NET_STATE			state;
	int						connectTag;
	int						netHandle;
	NET_BUFFER				netBuffer[MAX_BUFFERS];
} NET_TEMP_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startPlayNotify	(META_CONTEXT					playConHandle,
							 XCONNECTION					connectionHandle,
							 META_FILE_DIR					src_url,
							 const char					   *dest_url);

static void stopPlayNotify	(META_CONTEXT					playConHandle);


static int connOpenNotify(char						   *node,
						  char						   *component,
						  char						   *activity,
						  int							handle,
						  int						   *ptag);

static int connCloseNotify(int							tag,
						   int							handle);

static int receiveNotify(int							tag,
				  int									handle,
				  char								   *data,
				  int									length);

static META_STATUS emptyInboundBuffers (META_CONTEXT	playConHandle,
										NET_BUFFER	   *pbuffer,
										XBOOL			processData);

static META_STATUS emptyOutboundBuffers	(NET_BUFFER		   *pBuffer,
										 int				netHandle);

static META_STATUS getFreeNetBuffer	(NET_BUFFER		   *pBuffer,
									 NET_BUFFER		  **ppFreeBuffer);

static META_STATUS deliverToModule(META_CONTEXT	playConHandle,
								   XUCHAR	   *pData,
								   int			length);

static META_STATUS getContextByMeta	(META_CONTEXT		playConHandle,
									 NET_CONTEXT	  **ppPlayContext);

static META_STATUS getContextByNetHandle(int			netHandle,
										 NET_CONTEXT  **ppPlayContext);

static META_STATUS getTempPlayContextByNetHandle(int				netHandle,
											 NET_TEMP_CONTEXT  **ppPlayContext);

META_STATUS getContextByAddrAct(char				   *pPeerAddr,
							   char					   *pActivity,
							   NET_CONTEXT			  **ppPlayContext);

META_STATUS getTempPlayContextByAddrAct(char				  *pPeerAddr,
								    char				  *pActivity,
								    NET_TEMP_CONTEXT	 **ppPlayContext);

META_STATUS allocTempPlayContextByAddrAct(NET_TEMP_CONTEXT	 **ppTempPlayContext);

static META_STATUS connectNotify (META_CONTEXT			playConHandle,
								  XBOOL					connect);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;

static NET_CONTEXT					netContext[VER_MAX_PLAY_CONTEXTS];

static NET_TEMP_CONTEXT				netTempPlayContext[VER_MAX_PLAY_CONTEXTS];

static unsigned int					NSL_Handle;

static META_FN_NET_CONNECT_NOTIFY	afnConnectNotifyFunction[MAX_NOTIFY_MODULES];
static int							numConnectNotifyFunctions;

static RECEIVE_NOTIFY_CONTEXT		afnReceiveNotifyContext[MAX_NOTIFY_MODULES];
static int							numReceiveNotifyContexts;

static int							lastTempTag;

static META_OS_SEMAPHORE			netSem;

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaNetInit -- module initialization
 *
 * This function initializes the module.  This involves any required
 * initialization of static data within the module.
 *
 * INPUTS
 *		pTimeCodeLength			-> buffer to contain Time Code length
 *		pContentIdLength		-> buffer to contain Content ID length
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeCodeLength			length of Time Code, in bytes
 *		pContentIdLength		length of Content ID, in bytes
 *
 ******************************************************************************/

META_STATUS MetaNetInit	(void)
{
	META_STATUS					status;
	NET_CONTEXT				   *pPlayContext;
	NET_TEMP_CONTEXT		   *pTempPlayContext;
	int							i;
	int							nslStat;
	int							osStatus;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Initialize the Context Descriptors.
	 */
	for (pPlayContext = &netContext[0];
		 pPlayContext < &netContext[VER_MAX_PLAY_CONTEXTS];
		 pPlayContext++)
	{
		pPlayContext->playConHandle = META_NULL_HANDLE;
		pPlayContext->state = META_NET_STATE_IDLE;
		for (i=0; i < MAX_BUFFERS; i++)
		{
			pPlayContext->netBuffer[i].pData = NULL;
			pPlayContext->netBuffer[i].length = 0;
		}
	}


		/*
	  Initialize the temp Context Descriptors.
	 */
	for (pTempPlayContext = &netTempPlayContext[0];
		 pTempPlayContext < &netTempPlayContext[VER_MAX_PLAY_CONTEXTS];
		 pTempPlayContext++)
	{
		pTempPlayContext->inUse = XFALSE;
		pTempPlayContext->state = META_NET_STATE_IDLE;
		for (i=0; i < MAX_BUFFERS; i++)
		{
			pTempPlayContext->netBuffer[i].pData = NULL;
			pTempPlayContext->netBuffer[i].length = 0;
		}
	}

	for (i=0; i < MAX_NOTIFY_MODULES; i++)
	{
		afnConnectNotifyFunction[i] = NULL;

	}

	numConnectNotifyFunctions = 0;


	for (i=0; i < MAX_NOTIFY_MODULES; i++)
	{
		afnReceiveNotifyContext[i].func = NULL;
		afnReceiveNotifyContext[i].moduleId = META_NET_MODULE_INVALID_ID;
	}

	numReceiveNotifyContexts = 0;

	lastTempTag = VER_MAX_PLAY_CONTEXTS;

	if ((osStatus = NDS_OS_CreateSemaphore(&netSem, 1)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetInit: NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	/* 
	  Register for notification of record start and stop.
	 */
	if ((status = MetaRegAppPlayNotify(startPlayNotify, stopPlayNotify)) != META_SUCCESS)
	{
		return(status);
	}

	MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaNetInit: NSL_StartNetworkService");
	nslStat = NSL_StartNetworkService("MDI", 
							NULL, 
							connOpenNotify, 
							connCloseNotify, 
							receiveNotify, 
							&NSL_Handle);
	if (nslStat != NSL_Ok)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetInit: NSL_StartNetworkService returned=%d",
			nslStat);
		return (META_FAIL_NSL_ERROR);
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaNetRegConnectNotify -- register to receive network status notifications
 *
 * This function allows other modules to register to receive whenever network
 * connection status has changed (established or lost) for any context.
 *
 * Up to MAX_CONNECT_NOTIFY functions may be registered for connect notification.
 *
 * INPUTS
 *		fnConnectNotify	notification function for connection status change
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaNetRegConnectNotify(META_FN_NET_CONNECT_NOTIFY	fnConnectNotify)
{

	/*
	  If an Connect Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (fnConnectNotify != NULL)
	{
		if (numConnectNotifyFunctions >= MAX_NOTIFY_MODULES)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetRegConnectNotify: Can't register connect notification %u!",
						  numConnectNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnConnectNotifyFunction[numConnectNotifyFunctions++] = fnConnectNotify;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaNetRegReceiveNotify -- register functino to receive network data
 *
 * This function allows other modules to register to receive data that
 * arrives over the network.  The module registers its ID and the callback
 * function to call whenever data with matching module ID arrives.
 *
 * Up to MAX_CONNECT_NOTIFY functions may be registered for receive notification.
 *
 * INPUTS
 *		moduleId			Id of registering module
 *		fnReceiveNotify		notification function for receiving data
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
META_STATUS MetaNetRegReceiveNotify(META_NET_MODULE_ID			moduleId,
									META_FN_NET_RECEIVE_NOTIFY	fnReceiveNotify)
{
	/*
	  If an Connect Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (fnReceiveNotify != NULL)
	{
		if (numReceiveNotifyContexts >= MAX_NOTIFY_MODULES)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetRegReceiveNotify: Can't register receive notification %u id=%d!",
						  numReceiveNotifyContexts,
						  moduleId);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnReceiveNotifyContext[numReceiveNotifyContexts].moduleId = moduleId;
		afnReceiveNotifyContext[numReceiveNotifyContexts].func = fnReceiveNotify;
		numReceiveNotifyContexts++;
	}

	return(META_SUCCESS);

}


/******************************************************************************
 *
 * MetaNetSendData -- send data to remote host
 *
 * This function sends the specified payload to the remote host.  If network
 * connection is not currently open, cache the data to send once connection
 * is established.
 *
 * INPUTS
 *		playConHandle		Metadata Context
 *		payload				buffer to deliver.
 *		payloadLength		size of buffer in bytes
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaNetSendData(META_CONTEXT			playConHandle,
							META_NET_MODULE_ID		moduleId,
							void				   *pPayload,
							int						payloadLength)
{
	NET_CONTEXT			   *pPlayContext;
	int						nslStat;
	NET_BUFFER			  *pFreeBuffer;
	META_STATUS				metaStatus;

	metaStatus = META_SUCCESS;

	if ((metaStatus = getContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetSendData: can't find Descriptor for Context %u!",
					  playConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	if (NDS_OS_RequestSemaphore(netSem) != META_SUCCESS)
	{
		return(META_FAIL_RTOS);
	}
	/*** START of Critical Section ***/

	switch(pPlayContext->state)
	{
		case META_NET_STATE_CONNECTED:
			nslStat = NSL_Send(pPlayContext->netHandle, pPayload, payloadLength);
			if (nslStat == NSL_Ok)
			{
				MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaNetSendData: NSL_Send %d bytes on handle=%x",
							payloadLength,
							playConHandle);
			}
			else
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetSendData: failed to send. handle=%x length=%d",
							playConHandle,
							payloadLength);
				metaStatus = META_FAIL_NSL_ERROR;
			}
			break;
		case META_NET_STATE_CONNECTING:

			if (metaStatus = getFreeNetBuffer(pPlayContext->netBuffer, &pFreeBuffer) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetSendData: state CNECT-ING. no free buffer slot. length=%d",
							payloadLength);
			}
			
			if (metaStatus == META_SUCCESS)
			{
				if (metaStatus = MetaMemAlloc(payloadLength, &pFreeBuffer->pData) != META_SUCCESS)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetSendData: state CNECT-ING. mem alloc failed. length=%d",
							payloadLength);
				}
				memcpy(pFreeBuffer->pData, pPayload, payloadLength);
				pFreeBuffer->length = payloadLength;
				MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaNetSendData: state CNECT-ING. caching length=%d",
						payloadLength);
			}

			break;
		case META_NET_STATE_IDLE:
		default:
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetSendData: state =%d.",
					pPlayContext->state);
			break;
	}

	NDS_OS_ReleaseSemaphore(netSem);
	/*** END of Critical Section ***/
	return(metaStatus);
}

/******************************************************************************
 *
 * MetaNetGetContextByAddrAct -- get Metadata's Context
 *
 * This function returns the META CONTEXT corresponding to the peer address
 * and activity supplied.  If it isn't found, an error status is returned 
 * -- but no message is printed, as this might not be an error condition!
 *
 * INPUTS
 *		peerAddr			address of peer host
 *		activity			activity of connection
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

META_STATUS MetaNetGetContextByAddrAct(char					  *pPeerAddr,
									   char					  *pActivity,
									   META_CONTEXT			  *pPlayContext)
{
	NET_CONTEXT		   *ptempPlayContext;
	META_STATUS			metaStatus;

	metaStatus = getContextByAddrAct(pPeerAddr, pActivity, &ptempPlayContext);
	if (metaStatus == META_SUCCESS)
	{
		*pPlayContext = ptempPlayContext->playConHandle;
	}

	return (metaStatus);

}


/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * startPlayNotify -- start processing for a playback
 *
 * This function is called at the start of Playback.  If there wasn't a Descriptor 
 * for this Context, one is initialized.  If there was one,
 * the new mode is added.
 *
 * INPUTS
 *		playConHandle			Metadata Context
 *		contextMode				indicates whether Record or Play is starting
 *		connectionHandle		Xconnection for the Record/Play
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void startPlayNotify	(META_CONTEXT				playConHandle,
							 XCONNECTION				connectionHandle,
							 META_FILE_DIR				src_url,
							const char				   *dest_url)
{
	
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		offset;
	NET_CONTEXT			   *pPlayContext;
	NET_TEMP_CONTEXT	   *pTempPlayContext;
	META_NET_PEER_ADDRESS	peerAddr;
	META_NET_ACTIVITY		activity;
	int						nslStat;
	META_PLAYBACK_TYPE		playType;

	MetaUtlPrintf(moduleDebug, "meta_net startPlayNotify (con=%x, xcon=%u) ...",
				  playConHandle,
				  connectionHandle);

	if ((metaStatus = getContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net startPlayNotify failed on context=%x",
					  playConHandle);
		return;
	}

	if (MetaUtlGetPlayContextOffset(playConHandle, &offset) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net startPlayNotify failed to acquire context offset");
		return;
	}

	if (MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net startPlayNotify: can't find playback type for Context %u!",
					  playConHandle);
		return;
	}

	switch (playType)
	{
		case META_PLAYBACK_SERVER:
			if (MetaUtlGetAddrAct(dest_url, peerAddr, activity) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net startPlayNotify: s play failed to get addr/act");
				return;
			}
			pPlayContext->playConHandle		= playConHandle;
			strcpy(pPlayContext->peerAddr, peerAddr);
			strcpy(pPlayContext->activity, activity);
			pPlayContext->connectTag = (int) offset;


			if (MetaPlayAttach(pPlayContext->playConHandle) != META_SUCCESS)
			{
				return;
			}

			MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net startPlayNotify: NSL_OpenConnection(hndl=%d, node=%s, comp=MDI, act=%s, tag=%d)",
						  NSL_Handle,
						  pPlayContext->peerAddr,
						  pPlayContext->activity,
						  pPlayContext->connectTag);


			/* 
			  need to update state before call to NSL_OpenConnection because callback notification
			  may arrive before it completes
			*/
			pPlayContext->state = META_NET_STATE_CONNECTING;

			/* server always initiates connection to client */
			nslStat = NSL_OpenConnection(NSL_Handle, 
										 pPlayContext->peerAddr, 
										 "MDI", 
										 pPlayContext->activity, 
										 0 /* false */, 
										 pPlayContext->connectTag, 
										 &pPlayContext->netHandle);
			if (nslStat != NSL_Ok)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net startPlayNotify: NSL_OpenConnection returned=%d",
						  nslStat);
				pPlayContext->state = META_NET_STATE_IDLE;		
			}
			break;

		case META_PLAYBACK_CLIENT:

			if (NDS_OS_RequestSemaphore(netSem) != META_SUCCESS)
			{
				return;
			}
			/*** START of Critical Section ***/

			if (MetaUtlGetAddrAct((char *)src_url, peerAddr, activity) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net startPlayNotify: c play failed to get addr/act");

				NDS_OS_ReleaseSemaphore(netSem);
				/*** END of Critical Section ***/
				return;
			}

			/* 
			  server connected before context created
			*/
			if (getTempPlayContextByAddrAct(peerAddr, activity, &pTempPlayContext) == META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net startPlayNotify: c play already connected to server state=%d",
					pTempPlayContext->state);

				if (MetaPlayAttach(playConHandle) == META_SUCCESS)
				{
					emptyInboundBuffers(playConHandle, pTempPlayContext->netBuffer, XTRUE);

					strcpy(pPlayContext->peerAddr, pTempPlayContext->peerAddr);
					pPlayContext->playConHandle = playConHandle;
					strcpy(pPlayContext->activity, pTempPlayContext->activity);
					pPlayContext->connectTag = pTempPlayContext->connectTag;
					pPlayContext->state = pTempPlayContext->state;
					pPlayContext->netHandle = pTempPlayContext->netHandle;

					pTempPlayContext->inUse = XFALSE;
				}

			}
			else
			{
				strcpy(pPlayContext->peerAddr, peerAddr);
				strcpy(pPlayContext->activity, activity);
				pPlayContext->connectTag = (int) offset;
				pPlayContext->state = META_NET_STATE_IDLE;
			}

			pPlayContext->playConHandle	= playConHandle;

			NDS_OS_ReleaseSemaphore(netSem);
			/*** END of Critical Section ***/
			break;

		default:
			MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net startPlayNotify: playback is type=%d Context=%x!",
						playType,
						playConHandle);
			break;
	}

	return;

}


/******************************************************************************
 *
 * stopPlayNotify -- stop processing for a playback
 *
 * This function is called at the end of Playback.  It stops the
 * corresponding processing for this Context.  If no other processing for the
 * Context is active, the Descriptor is deallocated.
 *
 * INPUTS
 *		playConHandle			Metadata Context
 *		contextMode				indicates whether Record or Play is stopping
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void stopPlayNotify	(META_CONTEXT				playConHandle)
{
	META_STATUS					metaStatus;
	NET_CONTEXT				   *pPlayContext;
	META_PLAYBACK_TYPE			playType;	
	int							nslStat;

	MetaUtlPrintf(moduleDebug, "meta_net stopPlayNotify (con=%x) ...",
				  playConHandle);

	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net stopPlayNotify can't find Descriptor for Context %u!",
					  playConHandle);
		return;
	}

	if (MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net stopPlayNotify: can't find playback type for Context %u!",
					  playConHandle);
		return;
	}

	if (playType == META_PLAYBACK_SERVER)
	{
		if (pPlayContext->state != META_NET_STATE_IDLE)
		{
			MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net stopNotify: NSL_CloseConnection(hndl=%d)",
						  pPlayContext->netHandle);

			nslStat = NSL_CloseConnection(pPlayContext->netHandle);

			if (nslStat != NSL_Ok)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net stopPlayNotify: NSL_CloseConnection returned=%d)",
						  nslStat);
			}
			pPlayContext->state = META_NET_STATE_IDLE;

			/*
			  Server side playback can detach from the Context.  
			  (client will wait for disconnect call from NSL first)
			 */
			MetaPlayDetach(pPlayContext->playConHandle);

			MetaUtlPrintf(moduleDebug, "meta_net stopPlayNotify: (server playback) deallocating Descriptor for Context %u.",
						  playConHandle);
		}
		pPlayContext->playConHandle = META_NULL_HANDLE;

	}
	else if (playType == META_PLAYBACK_CLIENT)
	{
		switch (pPlayContext->state)
		{ 
			case META_NET_STATE_CONNECTED:
					pPlayContext->state = META_NET_STATE_CONNECTED_CLIENT_CLOSING;
					break;

			case META_NET_STATE_IDLE:
					pPlayContext->playConHandle = META_NULL_HANDLE;
					break;

			default:
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net stopPlayNotify: (client playback) invalid state =%d for Context %u.",
						pPlayContext->state,
						playConHandle);
					break;
		}
	}

	return;
}


/******************************************************************************
 *
 * connOpenNotify -- connection requested/established with remote host
 *
 * This function is called when remote host requests to connect.  This function
 * may accept or reject the connection attempt.  Alternatively,the reply is 
 * provided for asynch attempt to connect *to* remote host.
 *
 * INPUTS
 *		node					remote host node name
 *		component				remote host component name
 *		activity				connection attempt activity
 *		handle					network layer provided identifier to identify 
 *								the connection in future calls
 *
 * OUTPUTS
 *		ptag					MDI specified tag for the connection.
 *
 ******************************************************************************/

static int connOpenNotify(char					   *node,
						  char					   *component,
						  char					   *activity,
						  int						handle,
						  int					   *ptag)
{

	NET_CONTEXT			   *pPlayContext;
	NET_TEMP_CONTEXT	   *pTempPlayContext;
	META_STATUS				metaStatus;
	META_PLAYBACK_TYPE		playType;
	int						ret;
	META_CONTEXT_OFF		offset;


	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net connOpenNotify: node=%s comp=%s act=%s handle=%x tag=%d",
					node,
					component,
					activity,
					handle,
					ptag);

	if (strcmp("MDI", component) != 0)
	{
		return(NSL_ConnRefused);
	}

	ret = NSL_Ok;

	if ((metaStatus = NDS_OS_RequestSemaphore(netSem)) != META_SUCCESS)
	{
		return(NSL_ConnRefused);
	}
	/*** START of Critical Section ***/

	/* find already allocated context for attempted connection */
	metaStatus = getContextByAddrAct(node, activity, &pPlayContext);

	if (metaStatus == META_SUCCESS)
	{

		emptyOutboundBuffers(pPlayContext->netBuffer, pPlayContext->netHandle);

		if (MetaUtlGetPlayContextOffset(pPlayContext->playConHandle, &offset) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify: can't find context offset Context=%x!",
						  pPlayContext->playConHandle);
			ret = NSL_ConnRefused;
		}
		
		if (MetaUtlGetPlaybackType(pPlayContext->playConHandle, &playType) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify: can't find playback type for Context=%x!",
						  pPlayContext->playConHandle);
			return NSL_ConnRefused;
		}

		if (ret == NSL_Ok)
		{
			switch (playType)
			{
				case META_PLAYBACK_SERVER:

					/* 
						if server playback then attach count will make sure the meta context 
						will not be deleted so can releast semaphore
					*/
					NDS_OS_ReleaseSemaphore(netSem);

					/*** END of Critical Section ***/

					if (handle == NSL_BadHandle)
					{
						MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify: server playback connection request refused. Context=%x!",
								  pPlayContext->playConHandle);
						pPlayContext->state = META_NET_STATE_IDLE;
						ret = NSL_ConnRefused;

						/* request abort playback ? */

						break;
					}
					else
					{
						if (pPlayContext->state == META_NET_STATE_CONNECTING)
						{
							MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net connOpenNotify: server playback connection request succeeded. Context=%x!",
									pPlayContext->playConHandle);
							pPlayContext->state = META_NET_STATE_CONNECTED;
							*ptag = pPlayContext->connectTag;
							connectNotify(pPlayContext->playConHandle, XTRUE);
							ret = NSL_Ok;
							break;
						}
						else
						{
							MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify: server playback not CONNECTING Context=%x!",
									pPlayContext->playConHandle);
							pPlayContext->state = META_NET_STATE_IDLE;
							ret = NSL_ConnRefused;

							/* request abort playback ? */

							break;
						}
					}
					break;

				case META_PLAYBACK_CLIENT:
					MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net connOpenNotify: client playback received connection request Context=%x!",
								  pPlayContext->playConHandle);

					if (pPlayContext->state != META_NET_STATE_IDLE)
					{
						MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify: unexpected client playback state=%d",
								  pPlayContext->state);
					}

					if (MetaPlayAttach(pPlayContext->playConHandle) != META_SUCCESS)
					{
						ret = NSL_ConnRefused;
					}
					else
					{
						ret = NSL_Ok;

						pPlayContext->state = META_NET_STATE_CONNECTED;
						pPlayContext->netHandle = handle;
						pPlayContext->connectTag = offset;
						*ptag = pPlayContext->connectTag;

						connectNotify(pPlayContext->playConHandle, XTRUE);
					}
					/* 
						if server playback then attach count will make sure the meta context 
						will not be deleted 
					*/
					NDS_OS_ReleaseSemaphore(netSem);

					/*** END of Critical Section ***/

					break;

				default:
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify: found context is not networked as expected Context=%x! mode=%d",
								  pPlayContext->playConHandle,
								  playType);
					ret = NSL_ConnRefused;
					break;
			}							/* switch */	
		}								/* if (ret == NSL_Ok) */
	}									/* if (metaStat == META_SUCCESS) */
	else if (metaStatus == META_FAIL_FILE_NOT_OPEN)
	{
		/* 
		  assume client got premature connection request from server.
		*/

		if (metaStatus = getTempPlayContextByAddrAct(node, activity, &pTempPlayContext) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net connOpenNotify could not find temp context node=%s activity=%s",
						  node,
						  activity);

			if (metaStatus = allocTempPlayContextByAddrAct(&pTempPlayContext) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify failed to alloc temp context node=%s activity=%s",
							  node,
							  activity);

				ret = NSL_ConnRefused;
			}
		}

		/* 
		  if this is first connect for this playback init all fields
		*/
		if ((ret == NSL_Ok) && (pTempPlayContext->inUse == XFALSE))
		{
			/* mark playConHandle in use.  We do not have real META_CONTEXT yet */
			pTempPlayContext->inUse = XTRUE;
			
			strcpy(pTempPlayContext->peerAddr, node);
			strcpy(pTempPlayContext->activity, activity);
			pTempPlayContext->connectTag = ++lastTempTag;
		}

		pTempPlayContext->netHandle = handle;

		if (ret == NSL_Ok)
		{
			if (pTempPlayContext->state != META_NET_STATE_IDLE)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connOpenNotify: tempPlayContext for addr=%s act=%s not in idle state(=%d)",
						  pTempPlayContext->peerAddr,
						  pTempPlayContext->activity,
						  pTempPlayContext->state);

				pTempPlayContext->inUse = XFALSE;
				
				/* ensure buffers are freed */
				emptyInboundBuffers(META_NULL_HANDLE, pTempPlayContext->netBuffer, XFALSE);

				ret = NSL_ConnRefused;
			}
			else
			{
				pTempPlayContext->state = META_NET_STATE_CONNECTED;
				pTempPlayContext->netHandle = handle;

				ret = NSL_Ok;
			}
		}

		NDS_OS_ReleaseSemaphore(netSem);
			
		/*** END of Critical Section ***/
	}

	return(ret);

}


/******************************************************************************
 *
 * connCloseNotify -- connection with remote host lost
 *
 * This function is called when connection is lost with remote host.  It occurs 
 * at the end of networked playback.  It can occur when error occured over network 
 * layer.  In this case, the server will try to reestablish communcation.
 *
 * INPUTS
 *		tag						MDI specified tag for the connection.
 *		handle					network layer provided identifier to identify 
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static int connCloseNotify(int						tag,
						   int						handle)
{
	NET_CONTEXT			   *pPlayContext;
	NET_TEMP_CONTEXT	   *pTempPlayContext;
	META_PLAYBACK_TYPE		playType;
	int						nslStat;
	XBOOL					cont;

	cont = XTRUE;

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net connCloseNotify: tag=%d",
			tag);

	if (NDS_OS_RequestSemaphore(netSem) != META_SUCCESS)
	{
		return(NSL_ConnRefused);
	}
	/*** START of Critical Section ***/

	/* find already active context for the closing connection */
	if (getContextByNetHandle(handle, &pPlayContext) == META_SUCCESS)
	{
		if (MetaUtlGetPlaybackType(pPlayContext->playConHandle, &playType) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: can't find playback type for Context=%x!",
						pPlayContext->playConHandle);
			cont = XFALSE;
		}

		if (cont)
		{
			switch (playType)
			{
				case META_PLAYBACK_SERVER:
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: s playback received disconnection notify. Context=%x!",
								pPlayContext->playConHandle);
					pPlayContext->state = META_NET_STATE_IDLE;
					connectNotify(pPlayContext->playConHandle, XFALSE);

					MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net connCloseNotify: NSL_OpenConnection(hndl=%d, node=%s, comp=MDI, act=%s, tag=%d)",
								NSL_Handle,
								pPlayContext->peerAddr,
								pPlayContext->activity,
								pPlayContext->connectTag);


					/* server always initiates connection to client */
					nslStat = NSL_OpenConnection(NSL_Handle, pPlayContext->peerAddr, "MDI", pPlayContext->activity, 0 /* false */, pPlayContext->connectTag, &pPlayContext->netHandle);
					if (nslStat == NSL_Ok)
					{
						pPlayContext->state = META_NET_STATE_CONNECTING;
					/* do not detach from play count because we are attempting to reconnect */
					}
					else
					{
						MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: NSL_OpenConnection returned=%d",
								nslStat);

						if (MetaPlayDetach(pPlayContext->playConHandle) != META_SUCCESS)
						{
							MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: failed to detach from s play context. Context=%x",
									pPlayContext->playConHandle);
						}
						/* request abort playback ? */
					}

					break;

				case META_PLAYBACK_CLIENT:

					MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net connCloseNotify: client playback received disconnection notify. Context=%x!",
								pPlayContext->playConHandle);

					connectNotify(pPlayContext->playConHandle, XFALSE);

					if (MetaPlayDetach(pPlayContext->playConHandle) != META_SUCCESS)
					{
						MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: failed to detach from c play context. context=%x",
								pPlayContext->playConHandle);
					}

					if (pPlayContext->state == META_NET_STATE_CONNECTED_CLIENT_CLOSING)
						pPlayContext->playConHandle = META_NULL_HANDLE;

					pPlayContext->state = META_NET_STATE_IDLE;

					break;

				default:
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: playType is not networked as expected Context=%x! mode=%d",
								pPlayContext->playConHandle,
								playType);
					break;
			}
		}
	}
	else if (getTempPlayContextByNetHandle(handle, &pTempPlayContext) == META_SUCCESS)
	{
		/* 
		  else if found temp context
		*/
		if (pTempPlayContext->state != META_NET_STATE_CONNECTED)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: unexpected state tempPlayContext=%x state=%d",
						pPlayContext->playConHandle,
						pTempPlayContext->state);
		}

		pTempPlayContext->state = META_NET_STATE_IDLE;
	}
	else
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net connCloseNotify: unknown net handle=%x",
					handle);
	}

	NDS_OS_ReleaseSemaphore(netSem);
	/*** END of Critical Section ***/

	return NSL_Ok;
}

/******************************************************************************
 *
 * receiveNotify -- stop processing for a recording or playback
 *
 * This function is called at the end of Recording or Playback.  It stops the
 * corresponding processing for this Context.  If no other processing for the
 * Context is active, the Descriptor is deallocated.
 *
 * INPUTS
 *		playConHandle			Metadata Context
 *		contextMode				indicates whether Record or Play is stopping
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static int receiveNotify(int						tag,
						int							handle,
						char						*data,
						int							length)
{
	NET_CONTEXT			   *pPlayContext;
	NET_TEMP_CONTEXT	   *pTempPlayContext;
	META_PLAYBACK_TYPE		playType;
	XBOOL					cont;
	META_STATUS				metaStatus;
	NET_BUFFER			   *pFreeBuffer;

	cont = XTRUE;

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net receiveNotify: received=%d bytes handle=%x",
				length,
				handle);

	if (NDS_OS_RequestSemaphore(netSem) != META_SUCCESS)
	{
		return(NSL_ConnRefused);
	}
	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net receiveNotify: after semaphore",
				length,
				handle);
	/*** START of Critical Section ***/

	/* find already active context for the received data */
	if (getContextByNetHandle(handle, &pPlayContext) == META_SUCCESS)
	{
		if (MetaUtlGetPlaybackType(pPlayContext->playConHandle, &playType) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net receiveNotify: can't find playback type for Context=%x!",
						pPlayContext->playConHandle);
			cont = XFALSE;
		}

		if (cont)
		{
			switch (playType)
			{
				case META_PLAYBACK_SERVER:
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net receiveNotify: s playback received unexpected data. tag=%d handle=%x Context=%x!",
								tag,
								handle,
								pPlayContext->playConHandle);
					break;

				case META_PLAYBACK_CLIENT:
					MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net receiveNotify: client playback received Context=%x",
								pPlayContext->playConHandle,
								length);

					deliverToModule(pPlayContext->playConHandle, data, length);
					break;

				default:
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net receiveNotify: playType is not networked as expected Context=%x! mode=%d len=%d",
								pPlayContext->playConHandle,
								playType,
								length);
					break;
			}
		}
	}
	else if (getTempPlayContextByNetHandle(handle, &pTempPlayContext) == META_SUCCESS)
	{
		/* 
		  else if found temp context
		*/
		if ((metaStatus = getFreeNetBuffer(pTempPlayContext->netBuffer, &pFreeBuffer)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net receiveNotify: no buffer free to cache tempPlayContext=%x state=%d len=%d",
						pPlayContext->playConHandle,
						pTempPlayContext->state,
						length);
		}

		if (metaStatus == META_SUCCESS)
		{
			if (metaStatus = MetaMemAlloc(length, &pFreeBuffer->pData) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net receiveNotify: state CNECT-ING. mem alloc failed. length=%d",
						length);
			}
			memcpy(pFreeBuffer->pData, data, length);
			pFreeBuffer->length = length;
			MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net receiveNotify: handle=%u caching length=%d",
					handle,
					length);
		}
	}
	else
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net receiveNotify: unknown net handle=%x",
					handle);
	}

	NDS_OS_ReleaseSemaphore(netSem);
	/*** END of Critical Section ***/

	return (NSL_Ok);

}

/******************************************************************************
 *
 * emptyInboundBuffers -- free allocated buffers of received network data
 *
 * This function is called to free the allocated buffers of a temp context.  
 * If specified, it first passes the data to be processed by the relevant module.
 *
 * INPUTS
 *		pBuffer				head of buffers linked list
 *		processData			indicates whether to pass the data for processing first
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/

static META_STATUS emptyInboundBuffers	(META_CONTEXT		playConHandle,
										 NET_BUFFER		   *pBuffer,
										 XBOOL				processData)
{
	NET_BUFFER		   *pCurrent;
	NET_BUFFER		   *pLast;

	pCurrent = pBuffer;
	pLast = pBuffer + MAX_BUFFERS - 1;
	while ((pCurrent->length != 0) && (pCurrent <= pLast))
	{
		if (processData)
		{
			deliverToModule(playConHandle, pCurrent->pData, pCurrent->length);
		}
		MetaMemFree(&(pCurrent->pData));
		pCurrent->length = 0;
		pCurrent++;
	}

	return(META_SUCCESS);

}

/******************************************************************************
 *
 * emptyOutboundBuffers -- free allocated buffers of data to send over the network
 *
 * This function is called to dispatch data that waited for connection to
 * be stablished.
 *
 * INPUTS
 *		pBuffer				head of buffers linked list
 *		netHandle			network connection handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS emptyOutboundBuffers	(NET_BUFFER		   *pBuffer,
										 int				netHandle)
{
	NET_BUFFER		   *pCurrent;
	NET_BUFFER		   *pLast;
	int					nslStat;

	pCurrent = pBuffer;
	pLast = pBuffer + MAX_BUFFERS - 1;

	while ((pCurrent->length != 0) && (pCurrent <= pLast))
	{

		MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net emptyOutboundBuffers: NSL_Send handle=%x length=%d",
					netHandle,
					pCurrent->length);
		nslStat = NSL_Send(netHandle, pCurrent->pData, pCurrent->length);
		if (nslStat != NSL_Ok)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net emptyOutboundBuffers: NSL_Send handle=%x return =%d",
						netHandle,
						nslStat);
		}
		MetaMemFree(&(pCurrent->pData));
		pCurrent->length = 0;
		pCurrent++;
	}

	return(META_SUCCESS);

}

/******************************************************************************
 *
 * getFreeNetBuffer -- allocate a free buffer
 *
 * This function is called to allocate a free buffer.
 *
 * INPUTS
 *		pBuffer					head of buffers linked list
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppFreeBuffer		if success, pointer to next free buffer
 *
 ******************************************************************************/

static META_STATUS getFreeNetBuffer	(NET_BUFFER		   *pBuffer,
									 NET_BUFFER		  **ppFreeBuffer)
{
	NET_BUFFER		   *pCurrent;
	NET_BUFFER		   *pLast;

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getFreeNetBuffer: pBuffer=%s",
				pBuffer);

	pCurrent = pBuffer;
	pLast = pBuffer + (MAX_BUFFERS - 1);

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getFreeNetBuffer: 1");

	while ((pCurrent->length != 0) && (pCurrent <= pLast))
	{
		pCurrent++;
	}

	if (pCurrent->length == 0)
	{
		*ppFreeBuffer = pCurrent;
        return(META_SUCCESS);
	}
	else
	{
		return(META_FAIL_BUFFER_TOO_SHORT);
	}
}

/******************************************************************************
 *
 * deliverToModule -- call the module's receiveNotify func
 *
 * This function locates and calls the relevant module's receiveNotify
 * function and passes the playload received from network layer.
 *
 * INPUTS
 *		pData				data block received over network
 *		length				size of the data block
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS deliverToModule(META_CONTEXT		playConHandle,
								   XUCHAR			   *pData,
								   int				length)
{
	int						i;
	META_NET_MODULE_ID		moduleId;

	/* 
	  obtain first byte only 
	*/
	moduleId = *pData;
	for (i = 0; i < MAX_NOTIFY_MODULES; i++)
	{
		if (afnReceiveNotifyContext[i].moduleId == moduleId)
		{
			(*afnReceiveNotifyContext[i].func) 
				(playConHandle, 
				pData,
				length);
			return(META_SUCCESS);
		}
	}

	MetaUtlPrintf(META_MESSAGE_ERROR, "meta_net deliverToModule: failed to find module. con=%x moduleId=%d",
				playConHandle,
				moduleId);

	return(META_FAIL_INVALID_MODULE_ID);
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
									 NET_CONTEXT			  **ppPlayContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	*ppPlayContext = &netContext[contextOff];
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getContextByNetHandle -- get Metadata's Context
 *
 * This function returns a pointer to a Context Descriptor, using the netHandle
 * to find it in the Descriptor Array.  If it isn't found, an error status is 
 * returned -- but no message is printed, as this might not be an error condition!
 *
 * INPUTS
 *		netHandle			the net handle to search
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getContextByNetHandle(int				netHandle,
										 NET_CONTEXT	  **ppPlayContext)
{

	NET_CONTEXT			   *ptempPlayContext;

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getContextByNetHandle: nethandle=%x",
				netHandle);

	for (ptempPlayContext = &netContext[0];
		 ptempPlayContext < &netContext[VER_MAX_PLAY_CONTEXTS];
		 ptempPlayContext++)
	{
		/*
		  We've found the Context if
			1)  it has a playConHandle and
			2)  its netHandle is identical to the argument
		 */
		if ((ptempPlayContext->playConHandle != META_NULL_HANDLE) &&
		    (ptempPlayContext->netHandle == netHandle))
		{
			*ppPlayContext = ptempPlayContext;
			MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getContextByNetHandle: nethandle=%x found!",
						netHandle);
			return(META_SUCCESS);
		}
	}

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getContextByNetHandle: nethandle=%x not found!",
				netHandle);
	return(META_FAIL_FILE_NOT_OPEN);
}

/******************************************************************************
 *
 * getTempPlayContextByNetHandle -- get active temp Context
 *
 * This function returns a pointer to a temp Context Descriptor, using the netHandle
 * to find it in the Temp Descriptor Array.  If it isn't found, an error status is 
 * returned -- but no message is printed, as this might not be an error condition!
 *
 * INPUTS
 *		netHandle			the net handle to search
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext			-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getTempPlayContextByNetHandle(int					netHandle,
											 NET_TEMP_CONTEXT	  **ppPlayContext)
{

	NET_TEMP_CONTEXT		   *ptempPlayContext;

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getTempPlayContextByNetHandle: nethandle=%x",
				netHandle);

	for (ptempPlayContext = &netTempPlayContext[0];
		 ptempPlayContext < &netTempPlayContext[VER_MAX_PLAY_CONTEXTS];
		 ptempPlayContext++)
	{
		/*
		  We've found the Context if
			1)  it has a playConHandle and
			2)  its netHandle is identical to the argument
		 */
		if ((ptempPlayContext->inUse) &&
		    (ptempPlayContext->netHandle == netHandle))
		{
			MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getTempPlayContextByNetHandle: nethandle=%x found!",
						netHandle);
			*ppPlayContext = ptempPlayContext;
			return(META_SUCCESS);
		}
	}

	MetaUtlPrintf(META_MESSAGE_DEBUG, "meta_net getTempPlayContextByNetHandle: nethandle=%x not found!",
				netHandle);
	return(META_FAIL_FILE_NOT_OPEN);
}


/******************************************************************************
 *
 * getContextByAddrAct -- get Metadata's Context
 *
 * This function returns a pointer to a Context Descriptor, using the peer address
 * and activity to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned -- but no message is printed, as this might not be
 * an error condition!
 *
 * INPUTS
 *		peerAddr			address of peer host
 *		activity			activity of connection
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

META_STATUS getContextByAddrAct(char				  *pPeerAddr,
							   char					  *pActivity,
							   NET_CONTEXT			 **ppPlayContext)
{
	NET_CONTEXT			   *pTempPlayContext;

	/* IMPORTANT NOTE!!! After merge with DD, this loop and one in meta_fil will be
	   combined in meta_utl to provide all searching needs */

	for (pTempPlayContext = &netContext[0];
		 pTempPlayContext < &netContext[VER_MAX_PLAY_CONTEXTS];
		 pTempPlayContext++)
	{
		/*
		  We've found the Context if
			1)  it has a Handle and
			2)  its connecting/connected state and its address/activity are 
				identical to the arguments
		 */
		if ((pTempPlayContext->playConHandle != META_NULL_HANDLE) &&
		    (strcmp(pTempPlayContext->peerAddr, pPeerAddr) == 0) && 
			(strcmp(pTempPlayContext->activity, pActivity) == 0))
		{
			*ppPlayContext = pTempPlayContext;
			return(META_SUCCESS);
		}
	}

	return(META_FAIL_FILE_NOT_OPEN);
}

/******************************************************************************
 *
 * getTempPlayContextByAddrAct -- get temp context
 *
 * This function returns a pointer to a temp context, using the peer address
 * and activity to find it in the Temp Descriptors Array.  If it isn't found, an
 * error status is returned -- but no message is printed, as this might not be
 * an error condition!
 *
 * INPUTS
 *		peerAddr			address of peer host
 *		activity			activity of connection
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppTempPlayContext			-> Context Descriptor if successful
 *
 ******************************************************************************/

META_STATUS getTempPlayContextByAddrAct(char				  *pPeerAddr,
								    char				  *pActivity,
								    NET_TEMP_CONTEXT	 **ppTempPlayContext)
{
	NET_TEMP_CONTEXT			   *pPlayContext;

	/* IMPORTANT NOTE!!! After merge with DD, this loop and one in meta_fil will be
	   combined in meta_utl to provide all searching needs */

	for (pPlayContext = &netTempPlayContext[0];
		 pPlayContext < &netTempPlayContext[VER_MAX_PLAY_CONTEXTS];
		 pPlayContext++)
	{
		/*
		  We've found the Context if
			1)  it is in use and
			2)  its address/activity are identical to the arguments
		 */
		if ((pPlayContext->inUse == XTRUE) &&
		    (strcmp(pPlayContext->peerAddr, pPeerAddr) == 0) && 
			(strcmp(pPlayContext->activity, pActivity) == 0))
		{
			*ppTempPlayContext = pPlayContext;
			return(META_SUCCESS);
		}
	}

	return(META_FAIL_FILE_NOT_OPEN);
}

/******************************************************************************
 *
 * allocTempPlayContextByAddrAct -- get temp context
 *
 * This function returns a pointer to an empty temp context, If it isn't found, 
 * an error status is returned.
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppTempPlayContext			-> Context Descriptor if successful
 *
 ******************************************************************************/

META_STATUS allocTempPlayContextByAddrAct(NET_TEMP_CONTEXT	 **ppTempPlayContext)
{
	NET_TEMP_CONTEXT			   *pPlayContext;

	for (pPlayContext = &netTempPlayContext[0];
		 pPlayContext < &netTempPlayContext[VER_MAX_PLAY_CONTEXTS];
		 pPlayContext++)
	{
		if (pPlayContext->inUse == XFALSE)
		{
			pPlayContext->state = META_NET_STATE_IDLE;
			*ppTempPlayContext = pPlayContext;
			return(META_SUCCESS);
		}
	}

	return(META_FAIL_FILE_NOT_OPEN);
}

/******************************************************************************
 *
 * connectNotify -- notify interested modules that network connection established/lost
 *
 * This function notifies all registered modules that network connection
 * has been established or lost.
 *
 * INPUTS
 *		playConHandle		context that notification applies to
 *		connect				indicate whether connection established or broken
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS connectNotify (META_CONTEXT			playConHandle,
								  XBOOL					connect)
{

	META_FN_NET_CONNECT_NOTIFY		   *pfnNotifyFunction;

	if (numConnectNotifyFunctions > 0)
	{
		for (pfnNotifyFunction  = &afnConnectNotifyFunction[numConnectNotifyFunctions-1];
			 pfnNotifyFunction >= &afnConnectNotifyFunction[0];
			 pfnNotifyFunction--)
		{
			(**pfnNotifyFunction) (playConHandle, connect);
		}
	}

	return(META_SUCCESS);
}


/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaNptPrintStatus -- show status for a Metadata Context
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

META_STATUS MetaNetStat	(META_CONTEXT		playConHandle,
						 int				fullStat)
{

	return(META_SUCCESS);
}