/*****************************************************************************
*  Copyright (c) 1997-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IEngine
*  Task/Module Name    :
*  File Name           :  api_ieng.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.19  $$Author:   sivaprakasamg  $$Date:   Dec 27 2005 12:25:44  $
*
******************************************************************************/

#ifndef _API_IENG_H_
#define _API_IENG_H_

/* Returns a string detailing the iEngine library version */


extern char *iEngine_GetVersion(void);

extern void InitIEngineTask(void);

/* API For Mpeg Audio Clip */

extern STATUS APIStopAudioClip( ULONG qualifier );
extern STATUS APIPlayAudioClip( UBYTE *data, ULONG size, ULONG playcount, ULONG* qualifier );

typedef enum { /* based on AUDIO_TYPE in hdiaudio.h. */
    /* Not all platforms support all these values. */
    AUDIO_CLIP_TYPE_INVALID                             = -1, /* used when autodetection fails; don't specify this explicitly */
    AUDIO_CLIP_TYPE_MPEG1_PES                           = 0,
    AUDIO_CLIP_TYPE_MPEG2_PES                           = 1,
    AUDIO_CLIP_TYPE_LPCM_PES                            = 2,
    AUDIO_CLIP_TYPE_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF   = 3
} AUDIO_CLIP_TYPE;

extern STATUS APIPlayAudioClipEx( AUDIO_CLIP_TYPE type, UBYTE *data, ULONG size, BOOLEAN bLoop, ULONG qualifier );

/* URL Decode tools */

typedef enum {
    URL_SCHEME_FILE = 0, /* Don't renumber these; the value of URL_SCHEME_UNKNOWN is used below */
    URL_SCHEME_DSMCC,
    URL_SCHEME_HTTP,
    URL_SCHEME_HTTPS,
    URL_SCHEME_FRAGMENT,
    URL_SCHEME_TV,
#ifndef DIRECTV
    URL_SCHEME_DVB,
#endif /*DIRECTV*/
    URL_SCHEME_MAILTO,
#ifdef DIRECTV
    URL_SCHEME_EID,
    URL_SCHEME_BFDP,      /* these two are not supported, but may */
    URL_SCHEME_UDPSTREAM, /* as well put in a placeholder for now */
#endif /*DIRECTV*/
    URL_SCHEME_UNKNOWN    /* keep this as the last item; it's used below */
} URL_SCHEME_TYPE;

#define NUM_KNOWN_URL_SCHEMES   ((unsigned int)URL_SCHEME_UNKNOWN)
#define MAX_URL_LENGTH          (300) /* Maximum size of a URL */
#define MAX_URL_SCHEME_LENGTH   (10)  /* Max text length for url scheme name */

extern STATUS APIGetURLSchemeType( UBYTE *szURL, URL_SCHEME_TYPE *scheme );

extern STATUS APIDecodeURL( UBYTE *url,
                     URL_SCHEME_TYPE *url_scheme_type, UBYTE *scheme, ULONG *scheme_len,
                     UBYTE *hostname, ULONG *hostname_len,
                     UBYTE *port, ULONG *port_len,
                     UBYTE *path, ULONG *path_len,
                     UBYTE *search, ULONG *search_len,
                     UBYTE *hash, ULONG *hash_len );

/*****************************************************************************
*
* Function Name : APIResolveURL
* Description   : Resolves a given URL relative to a base URL
*
* Arguments     : IN:  szUrl     - URL to resolve
*                 IN:  szBaseUrl - Base URL
*                 OUT: buffer    - Pointer to a buffer for storing the
*                                  resolved URL. This must be large enough to
*                                  store MAX_URL_LEN number of characters.
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
extern STATUS APIResolveURL(const UBYTE *szUrl, const UBYTE *szBaseUrl, UBYTE *buffer);

/*******************/
/***** Cookies *****/
/*******************/

typedef enum {
    COOKIE_LIFESPAN_TRANSIENT,
    COOKIE_LIFESPAN_NONVOLATILE
} COOKIE_LIFESPAN_TYPE;

extern void APIInitCookies(void);
extern void APIClearCookies(void);
extern STATUS APISetCookie(UBYTE *szURL, UBYTE *szValue, COOKIE_LIFESPAN_TYPE lifespan, BOOLEAN unicode, BOOLEAN ignoreSchemaType );
extern STATUS APIGetAllCookies(UBYTE *szURL, UBYTE **szValue, BOOLEAN isSchemeTypeIgnored, BOOLEAN unicode);
extern void APIReleaseCookieString( UBYTE *cookie_allocated_string );


/* NOTE: 0x00000101UL------EVENTS BEGINNING WITH THIS OFFSET ARE DOM EVENTS */
/* NOTE: 0x00000201UL------EVENTS BEGINNING WITH THIS OFFSET ARE APPSTORE EVENTS */

/**************************/
/***** iEngine events *****/
/**************************/

#define EV_IENGINE                      (0x000B0000UL)
#define EV_IENGINE_MASK                 (0xFFFF0000UL)


/**********************/
/***** DOM Events *****/
/**********************/

#define EV_DOM						 (EV_IENGINE + 0x00000100UL)
#define EVENT_DOM_MASK			     (0xFFFFFF00UL)



/* All pending async loads have completed */
#define EV_DOM_DATA_READY               (EV_IENGINE + 0x00000101UL)

/* Ran out of memory when acquiring module file */
#define EV_DOM_OUT_OF_MEMORY            (EV_IENGINE + 0x00000102UL)

/* A load operation failed */
#define EV_DOM_DATA_NOT_FOUND           (EV_IENGINE + 0x00000103UL)

/* An active document datamodule has changed some values */
#define EV_DOM_CONTENT_CHANGED          (EV_IENGINE + 0x00000104UL)

/* The index module has changed! The document is probably different now */
#define EV_DOM_DOCUMENT_CHANGED         (EV_IENGINE + 0x00000105UL)

#define EV_IENG_HASHFILE_STATUS                 (EV_IENGINE + 0x00000010UL)

/***********************/
/**** XSEG Events ******/
/***********************/

#define EV_XSEG_NOTIFY_REACHED_BEGIN    (EV_IENGINE + 0x00000021UL)
#define EV_XSEG_NOTIFY_REACHED_END      (EV_IENGINE + 0x00000022UL)
#define EV_XSEG_NOTIFY_SPEED            (EV_IENGINE + 0x00000023UL)
#define EV_XSEG_NOTIFY_OFFSET           (EV_IENGINE + 0x00000024UL)
#define EV_XSEG_NOTIFY_SEGMENT_ENTRY    (EV_IENGINE + 0x00000025UL)
#define EV_XSEG_NOTIFY_SEGMENT_EXIT     (EV_IENGINE + 0x00000026UL)


/********************/
/**** iVG Events ****/
/********************/

#define EV_IVG_CONFIG_CHANGE            (EV_IENGINE + 0x00000041UL)

/****** Animation Engine Status Event **************/
#define EV_ANIMATION_STATUS              (EV_IENGINE + 0x00000042UL)
/****** Animation Engine Status Event END **************/

/***** App Catalog and DownloadManager Events ********/
#ifdef FEATURE_APPSTORE
#define EV_APPSTORE					 					(EV_IENGINE + 0x00000200UL)
#define EVENT_APPSTORE_MASK		 					    (0xFFFFFF00UL)
#define EV_APPCATALOG_PAGE_ACQUIRED 					(EV_IENGINE + 0x00000201UL)
#define EV_APPCATALOG_PAGE_NOT_ACQUIRED 			(EV_APPCATALOG_PAGE_ACQUIRED + 1)
#define EV_APPCATALOG_PAGE_START 			        		(EV_APPCATALOG_PAGE_NOT_ACQUIRED + 1)
#define EV_APPCATALOG_PAGE_END 			            		(EV_APPCATALOG_PAGE_START + 1)
#define EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION		(EV_APPCATALOG_PAGE_END + 1)
#define EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION 	(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION + 1)
#define EV_SAL_REQUEST_HTTP_FILE_ACQUISITION		       (EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION + 1)
#define EV_SAL_REQUEST_SERVICE_TUNE					(EV_SAL_REQUEST_HTTP_FILE_ACQUISITION + 1)

#define EV_SAL_REQUEST_SELECT_COMPONENT				(EV_SAL_REQUEST_SERVICE_TUNE + 1)
#define EV_SAL_REPLY_DSMCCFILE_ACQUISITION 			(EV_SAL_REQUEST_SELECT_COMPONENT + 1)
#define EV_SAL_REPLY_HTTPFILE_ACQUISITION 			(EV_SAL_REPLY_DSMCCFILE_ACQUISITION + 1)
#define EV_SAL_REPLY_SERVICE_TUNE 						(EV_SAL_REPLY_HTTPFILE_ACQUISITION + 1)

#define EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION 		(EV_SAL_REPLY_SERVICE_TUNE + 1)
#define EV_APPDOWNLOAD_PARTIAL						(EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION + 1)
#define EV_APPDOWNLOAD_SUCCESS						(EV_APPDOWNLOAD_PARTIAL + 1)
#define EV_APPDOWNLOAD_FAILED						(EV_APPDOWNLOAD_SUCCESS + 1)

#endif /*FEATURE_APPSTORE*/
/***** App Catalog and DownloadManager Events END********/

/***** OFS File Acquisition related Events ********/
#define EV_ACQUIRE_OFS_FILE 				        (EV_IENGINE + 0x00000083UL)

#ifdef FEATURE_GAMESENGINE
#define EV_GAME_LOOP              (EV_IENGINE + 0x00000084UL)
#endif /*FEATURE_GAMESENGINE*/

/****** Async image decoding Status Event **************/
#define EV_DRAW_IMAGE_ON_CANVAS_STATUS              (EV_IENGINE + 0x00000085UL)
/****** Async image decoding Status Event END **********/

#define EV_SOCKET_ACCEPT              (EV_IENGINE + 0x00000086UL)


/**************************************************************************

                           I  V   V  GGGGG
                              V   V  G
                           I  V   V  G  GG
                           I   V V   G   G
                           I    V    GGGGG

**************************************************************************/

/* Maximum number of iVG CA queries that can be active at once */
#define MAX_IVG_QUERY               (12)

/* Audio clip to be played in loop inifinitely. */
#define AUDIO_DATA_LOOP_INFINITE             (0)

typedef enum _APP_SIGN_ERRORS
{
    APPSIGN_HASHFILE_CONF_FAILED =1,
    APPSIGN_HASHFILE_NOT_ACQUIRED,
    APPSIGN_HASHFILE_INVALID,
    APPSIGN_HASHFILE_STATUS_UNKNOWN,
    APPSIGN_VALIDATION_FAILURE,
    APPSIGN_URL_ERROR,
    APPSIGN_OUT_OF_MEM,
    APPSIGN_HASHFILE_TAG_ERR,
    APPSIGN_HASHFILE_URL_ERR,
    APPSIGN_HASHFILE_ERROR,
    APPSIGN_APPDATA_ERROR,
    APPSIGN_DIGEST_ERR,
    APPSIGN_FILE_NOT_FOUND_ERR,
    APPSIGN_HASHFILE_PARS_ERROR

}APP_SIGN_ERRORS;
typedef enum _HASHFILE_STATUS
{
    HASHFILE_VALID, /*Hashfile has been acquired,FS certificate and RSA signature has been verified OK*/
    HASHFILE_INVALID,   /*Hashfile has been acquired,FS certificate and RSA signature has been verified as invalid*/
    HASHFILE_NOT_ACQUIRED, /*Hashfile is not present on the carousel*/
    HASHFILE_ACQUISITION_IN_PROGRESS /*Awaiting notification from core on hashfile acquisition*/

} HASHFILE_STATUS;

typedef struct pl_hashfile_status_notification
{
  UBYTE *szURL; /* start URL of the application */
  USHORT url_len;
  HASHFILE_STATUS hashfile_status;

}PL_HASHFILE_STATUS_NOTIFICATION;

/*************************************Offline Communication  ********************************/

#define MAX_NAME_STR_LEN 64

#ifndef CUSTOM_MAX_NUMBER_OFFLINE_MESSAGES
	#define MAX_NUMBER_OFFLINE_MESSAGES (10)
#else
	#define MAX_NUMBER_OFFLINE_MESSAGES CUSTOM_MAX_NUMBER_OFFLINE_MESSAGES
#endif

#ifndef CUSTOM_MAX_OFFLINE_MSG_MEMORY_SIZE
	#define MAX_OFFLINE_MSG_MEMORY_SIZE (2*1024)
#else
	#define MAX_OFFLINE_MSG_MEMORY_SIZE CUSTOM_MAX_OFFLINE_MSG_MEMORY_SIZE
#endif

typedef enum _OFFLINEMSG_ERROR_CODES
{
	ERR_LIST_FULL	= 2000,
	ERR_MEMORY_ALLOCATION_FAILURE = 2001,
	ERR_MEMORY_OPERATION_FAILURE = 2002,
	ERR_MSG_NOT_FOUND = 2003,
	ERR_INVALID_MSG_ID = 2004,
	ERR_INVALID_ARGUMENTS = 2005,
	ERR_MSG_LIST_INITIALIZATION_FAILURE = 2006,
	ERR_MSG_LIST_EMPTY = 2007,
	ERR_NO_MEMORY = 2008
}OFFLINEMSG_ERROR_CODES;

typedef enum _APP_ID_TYPE
{
    APP_ID_INVALID = 200,
    APP_ID_ITV,
    APP_ID_EPG,
    APP_ID_ALL
}APP_ID_TYPE;

typedef enum _OFFLINE_MSG_SEARCH_FILTER
{
	ALL_MSGS = 100,
	MSG_PRIORITY,
	SENDER_ID,
	RECEIVER_ID,
	SENDER_APP_NAME,
	RECEIVER_APP_NAME,
	MESSAGE_NAME
}OFFLINE_MSG_SEARCH_FILTER;

typedef enum _MESG_PRIORITY
{
	MSG_PRIORITY_LOW = 300,
	MSG_PRIORITY_MEDIUM,
	MSG_PRIORITY_HIGH
}MESG_PRIORITY;

/* this will be used internally by iengine */
typedef struct _OFFLINE_MESSAGE_HEADER
{
	MESG_PRIORITY msg_priority;
	APP_ID_TYPE sender_id;
	APP_ID_TYPE receiver_id;
	ULONG msg_size;
	ULONG sender_data_size;
	void* sender_app_name_Tag;		/*This field holds the sender's name Tag */
	void* receiver_app_name_Tag;	/*This field holds the receiver's name Tag */
	void* msg_name_Tag;			/*This field holds the message name Tag */
	void* sender_data_Tag;			/*This field holds the sender's data Tag */
}OFFLINE_MESSAGE_HEADER;

/* information will be received from java/browser layer through this structure to allocate OFFLINE_MSG_HEADER */
typedef struct _OFFLINE_MSG_HEADER
{
    MESG_PRIORITY msg_priority;
    APP_ID_TYPE sender_id;
    APP_ID_TYPE receiver_id;
    ULONG msg_size;
    UBYTE sender_app_name[MAX_NAME_STR_LEN];
    UBYTE receiver_app_name[MAX_NAME_STR_LEN];
    UBYTE msg_name[MAX_NAME_STR_LEN];
    UBYTE *sender_data;
    ULONG sender_data_size;
}OFFLINE_MSG_HEADER;

typedef struct _message
{
    void* header_Tag;
    void* payload_Tag;
    SHORT msg_id;
    ULONG total_msg_size;
}MESSAGE;


typedef struct msgnode
{
    MESSAGE offline_message;
    struct msgnode *next;
} MsgNode;

typedef struct msglist
{
    MsgNode* head;
    MsgNode* tail;
    USHORT listsize;
    ULONG total_consumed_size;
    BOOLEAN id_avail[MAX_NUMBER_OFFLINE_MESSAGES];
} MSGLIST;


/*****************************************************************************
*
* Function Name : APIDeleteOfflineMessage
* Description   : Deletes the offline Message
* Arguments     : IN:  msg_id     - the message_id of offline message
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*****************************************************************************/
extern STATUS APIDeleteOfflineMessage(USHORT msg_id);

/*****************************************************************************
*
* Function Name : APISendOfflineMessage
* Description   : Stores the offline Message in CMM heap and creates offline message object
*
* Arguments     : IN:  msg_header     - the message header
*			  : IN:  payload	      - the message payload
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APISendOfflineMessage(OFFLINE_MSG_HEADER* msg_header,UBYTE* payload);

/*****************************************************************************
*
* Function Name : APIReadOfflineMessagesWithNames
* Description   : Searches for offline messages on the basis of a search filter
*
* Arguments     : IN:  search_filter     - the search filter
*			  : IN:  name	      	      - the filter value
*			  : OUT: msg_ids	      - array of message ids
*			  : OUT: num_msgs      - number of messages
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APIReadOfflineMessagesWithNames(OFFLINE_MSG_SEARCH_FILTER search_filter, UBYTE*  name,USHORT* msg_ids,USHORT* num_msgs);

/*****************************************************************************
*
* Function Name : APIReadOfflineMessages
* Description   : Searches for offline messages on the basis of a search filter
*
* Arguments     : IN:  search_filter     - the search filter
*			  : IN:  filter_value	      	      - the filter value
*			  : OUT: msg_ids	      - array of message ids
*			  : OUT: num_msgs      - number of messages
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APIReadOfflineMessages(OFFLINE_MSG_SEARCH_FILTER search_filter, USHORT filter_value , USHORT* msg_ids, USHORT* num_msgs);

/*****************************************************************************
*
* Function Name : APIGetMsgPayloadSize
* Description   : Returns the payload size of the message
*
* Arguments     : IN:  msg_id     	      - message id
*			  : OUT: msg_size	      - message size
*
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APIGetMsgPayloadSize(USHORT msg_id,ULONG* msg_size);

/*****************************************************************************
*
* Function Name : APIGetClientAdditionalHeaderData
* Description   : Returns the client's additional header data
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : OUT: sender_data_size	 - size of the client additional data
*
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APIGetClientAdditionalHeaderData(USHORT msg_id, ULONG* sender_data_size);

/*****************************************************************************
*
* Function Name : APIReadOfflineMessage
* Description   : Returns the sender's data size of the message
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : OUT: payload	 		 - the message payload
*			  : OUT: message_header	 - the offline message header
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APIReadOfflineMessage(USHORT msg_id, UBYTE* payload, OFFLINE_MSG_HEADER* message_header);

/*****************************************************************************
*
* Function Name : APIResetPayload
* Description   : Returns the message id
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : IN:  payload	 		 - the message payload
*			  : IN:  payload_size	 - the size of the payload
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APIResetPayload(USHORT msg_id,UBYTE * payload, ULONG payload_size);

/*****************************************************************************
*
* Function Name : APIResetHeader
* Description   : Returns the message id
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : IN:  header	 		 	 - the message header
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
extern STATUS APIResetHeader(USHORT msg_id,OFFLINE_MSG_HEADER* header);


/*************************************Offline Communication END********************************/


/*****************/
/**** iVG API ****/
/*****************/

/*****************************************************************************
*
* Function Name : APIInitIvg
* Description   : Initialises iVideoGuard functionality within the iEngine and
*                 triggers the loading of the config object file.
*                 Called by the EPG after a EV_OFS_START_URL_TRIGGER event is
*                 received or for a stored trigger event just before
*                 interactive is started.
*
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/

#ifdef FEATURE_IVG
STATUS APIInitIvg(UBYTE *szStartUrl);

/*****************************************************************************
*
* Function Name : APICloseIvg
* Description   : Shutsdown iVideoGuard functionality within the iEngine. This
*                 frees all memory allocated for storage of CA query slots and
*                 triggers the process of detaching any currently attached
*                 config object.
*                 Called by the EPG either when interactive exits on error or
*                 if a service selection takes place.
*
* Arguments     :
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APICloseIvg(void);

/*****************************************************************************
*
* Function Name : APIStoreCaQueryHandle
* Description   : Stores a record of a CA query handle.
*                 Called by an iTV engine after getting a handle from the
*                 iVerifier for a successful CA status query.
*
* Arguments     : IN: handle - CA query handle to store
* Modifies      : f_querySlots
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APIStoreCaQueryHandle(ULONG handle);

/*****************************************************************************
*
* Function Name : APIClearCaQueryHandle
* Description   : Clears a record of a CA query handle.
*                 Called by an iTV engine after receiving a CA status event
*                 to determine whether the event was the result of issuing a
*                 CA status query (or whether it was the result of a change in
*                 the CA status for the current event).
*
* Arguments     : IN: handle - CA query handle to clear.
* Modifies      : f_querySlots
* Returns       : OK if the handle provided was the result of a CA status
*                 query or ERROR otherwise
*
*****************************************************************************/
STATUS APIClearCaQueryHandle(ULONG handle);

/*****************************************************************************
*
* Function Name : APIClearAllCaQueryHandles
* Description   : Clears all stored records of CA query handles.
*                 Called by an iTV engine on shutdown to ensure that all
*                 stored CA query handles are cleared.
*
* Arguments     :
* Modifies      : f_querySlots
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APIClearAllCaQueryHandles(void);

#endif /*FEATURE_IVG*/

/*****************************************************************************
*
* Function Name : APICreateUserAgentString
* Description   : Constructs the user agent param to be configured by Engine to the CORE.
*                 Format for User Agent:: User agent = Company-Name Engine/Engine-Version-number (comment)
*                 Example - NDS VM Engine/1.1.01 (OSD: 32)
*                 By default only OSD format will come in comment section. if any Engine wants to add
*                 anything specific to engine then pass pointer to comment string as comments.
*                 Every comment should be separated by ";".
*                 Example - NDS VM Engine/1.1.01 (OSD: 32; ABC: 123; XYZ:456)
*
* Arguments     : OUT: dest - pointer to user agent buffer.
*                 IN: product - pointer to product name string.
*                 Product should be in format "CompanyName EngineNeme"
*                 IN: version_str - pointer to corresponding engine version string.
*                 IN: comments - pointer to array of comments.
*                 IN: number_of_comments - number_of_comments.
* Modifies      : user agent buffer
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APICreateUserAgentString( UBYTE *dest, const UBYTE *product, const UBYTE *version_str, UBYTE **comments, USHORT number_of_comments );


/*****************************************************************************
*
* Function Name : APIFindCaQueryHandle
* Description   : Search for IECM handle
*
* Arguments     : IN: reqHandle - Pass the request handle to query.
* Returns       : TRUE if the iVG handle is found and in use.
*                 FALSE If handle not found.
*
*****************************************************************************/
#ifdef FEATURE_IVG
BOOLEAN APIFindCaQueryHandle(ULONG reqHandle);
#endif /* FEATURE_IVG*/

#define MAX_USERAGENT_COMMENTS (10)
#define MAX_USERAGENT_BUFFERSIZE (100)

#ifdef FEATURE_APPLICATION_SIGNING
/**************************************************************************/

/*****************************************************************************
*
* Function Name : APIInitAppVerification
* Description   : Initialises the iVideoGuard functionality of Application Verification
*                 within the iEngine. This triggers the loading and verification of the
*                 hashfile by the IEngine task. Called by the EPG after a EV_OFS_START_URL_TRIGGER event is
*                 received or for a stored trigger event just before
*                 interactive is started. NOTE: It should be called the
*                 call to load iCO file(APIInitiVG).
*
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APIInitAppVerification(UBYTE *szStartUrl);


/*****************************************************************************
*
* Function Name : APIGetHashfileStatus
* Description   : Returns the status of the hashfile for a given application URL.
*                 should be called by active Engine (HTML/VM) prior to
*                 loading the application.
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
*                 OUT:hashfile_status - status of the hashfile
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APIGetHashfileStatus( HASHFILE_STATUS *hashfile_status);

/*****************************************************************************
*
* Function Name : APIValidateFile
* Description   : validates if a name match was found for the file name within the hashfile
*                 If a name match is found, it passes the file data to verifier to compute an SHA1
*                 digest code. this is compared to the corresponding value in the hashfile.
*
* Arguments     : IN: szUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
*                 IN:UBYTE *file_name
*                 IN:UBYTE *file_data, USHORT file_name_len, ULONG file_len
*
* Modifies      :
* Returns       : OK - If file name and digest matches
*                 ERROR - otherwise
*
*****************************************************************************/
STATUS APIValidateFile(UBYTE *szURL, UBYTE *file_data,  ULONG file_len);


/*****************************************************************************
*
* Function Name : APIUnloadHashfile
* Description   : releases memory for previously loaded hashfile data.
*                 This will also cancel update notifications and free memory
*                 for any stored hashfile URL.
*
* Arguments     : None
*
*****************************************************************************/
STATUS APIUnloadHashfile(void);


/*****************************************************************************
*
* Function Name : APIIsSameStartTriggerContext
* Description   : check the new file url and tell us that this new file is from
*                 same context or not
*
*
* Arguments     : UBYTE *szURL: url of new file
*
*****************************************************************************/

BOOLEAN APIIsSameStartTriggerContext(UBYTE *szURL);

/*****************************************************************************
*
* Function Name : APIGetApplicationId
* Description   : This Api returns the  applicationId of current iApp
*
*
* Arguments     : ULONG *
* Modifies      :
* Returns       : TRUE - If Valid ApplicationId exists
*                 FALSE - otherwise
*
*****************************************************************************/

BOOLEAN APIGetApplicationId(ULONG *appId);



/*****************************************************************************
*
* Function Name : APIGetProviderId
* Description   : This Api returns the  provider Id of current iApp
*
*
* Arguments     : ULONG *
* Modifies      :
* Returns       : TRUE - If Valid ProviderId exists
*                 FALSE - otherwise
*
*****************************************************************************/


BOOLEAN APIGetProviderId(ULONG *providerId);


/*****************************************************************************
*
* Function Name : APIIsVerificationRequestSent
* Description   : It will tell that nds.hashfile request has been sent or not
*
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
* Modifies      :
* Returns       : BOOLEAN
*
*****************************************************************************/


BOOLEAN APIIsVerificationRequestSent(UBYTE *szStartUrl);

#endif /*FEATURE_APPLICATION_SIGNING*/

/*****************************************************************************
*
* Function Name : APISetPSTNConnectionStatus
* Description   : Sets the PSTN return path status
*
* Arguments     : IN: PSTNConnectionStatus - pstn return path connection status
*
* Modifies      :
* Returns       : void
*
*****************************************************************************/


void APISetPSTNConnectionStatus(BOOLEAN PSTNConnectionStatus);

/*****************************************************************************
*
* Function Name : APIGetPSTNConnectionStatus
* Description   : It will tell that nds.hashfile request has been sent or not
*
* Arguments     : IN: void
*
* Modifies      :
* Returns       : BOOLEAN - return path connection status
*
*****************************************************************************/


BOOLEAN APIGetPSTNConnectionStatus( void );




/*****************************************************************************
*
* Function Name : APIGetPSTNRequestStatus
* Description   : Get the PSTN request status
*
* Arguments     : IN: void
*
* Modifies      :
* Returns       : BOOLEAN - return path request status
*
*****************************************************************************/

BOOLEAN APIGetPSTNRequestStatus( void );




/*****************************************************************************
*
* Function Name : APISetPSTNRequestStatus
* Description   : Set the PSTN request status
*
* Arguments     : IN: PSTN Request status
*
* Modifies      :
* Returns       : void - return path request status
*
*****************************************************************************/

void APISetPSTNRequestStatus( BOOLEAN status );



/**************************************************************************

                  BBBBB     DDDDD    OOOO   M     M
                  B    B    D    D  O    O  MM   MM
                  B  BB     D    D  O    O  M M M M
                  B    B    D    D  O    O  M  M  M
                  BBBBB     DDDDD    OOOO   M     M

**************************************************************************/

typedef ULONG   DOM_EVENT_LISTENER;
typedef ULONG   DOM_HANDLE;

typedef struct tagDOM_CONTEXT       DOM_CONTEXT;
typedef struct tagDOM_NODE          DOM_NODE;
typedef struct tagDOM_NODELIST      DOM_NODELIST;
typedef struct tagDOM_NAMEDNODEMAP  DOM_NAMEDNODEMAP;


/***********************/
/**** DOM Payloads *****/
/***********************/

typedef struct tagPL_DOM_CONTENT_CHANGED
{
    DOM_CONTEXT     *context;
} PL_DOM_CONTENT_CHANGED;

typedef struct tagPL_DOM_DOCUMENT_CHANGED
{
    DOM_CONTEXT     *context;
} PL_DOM_DOCUMENT_CHANGED;

typedef struct tagPL_DOM_DATA_NOT_FOUND
{
    DOM_CONTEXT     *context;
} PL_DOM_DATA_NOT_FOUND;

typedef struct tagPL_DOM_DATA_READY
{
    DOM_CONTEXT     *context;
} PL_DOM_DATA_READY;

typedef struct tagPL_DOM_OUT_OF_MEMORY
{
    DOM_CONTEXT     *context;
} PL_DOM_OUT_OF_MEMORY;


/*****************************/
/***** DOM Status Values *****/
/*****************************/

#define ERR_DOM_DATA_NOT_AVAILABLE      (3000)
#define ERR_DOM_STRING_TOO_BIG          (3001)
#define ERR_DOM_INVALID_NODE_TYPE       (3002)
#define ERR_DOM_BAD_CONTEXT             (3003)
#define ERR_DOM_UNKNOWN_BINARY_ENCODING (3004)

/***************************/
/***** DOM Event Types *****/
/***************************/

typedef enum
{
    event_type_dummy = 0
} DOM_EVENT_TYPE;


/**********************************/
/***** DOM Load Status Values *****/
/**********************************/

typedef enum
{
    DOM_LOAD_STATUS_LOADING     =   0,
    DOM_LOAD_STATUS_COMPLETED   =   1,
    DOM_LOAD_STATUS_UNDEFINED   =   2
} DOM_LOAD_STATUS;


/**************************/
/***** DOM Node Types *****/
/**************************/

/* These values map directly to the constants set out
   for the DOM ECMA script language bindings */
typedef enum {
    DOM_INVALID_NODE = 0,
    DOM_ELEMENT_NODE = 1,
    DOM_ATTRIBUTE_NODE = 2,
    DOM_CHARDATA_NODE = 4,
    DOM_DOCUMENT_NODE = 9
} DOM_NODE_TYPE;


/*******************/
/***** DOM API *****/
/*******************/

extern STATUS APIDomLock( DOM_CONTEXT *context );
extern STATUS APIDomUnlock( DOM_CONTEXT *context );

extern STATUS APIDomValidateContext( DOM_CONTEXT *context, BOOLEAN *result );

extern STATUS APIDomNew( DOM_CONTEXT **context );
extern STATUS APIDomUnload( DOM_CONTEXT *context );

extern STATUS APIDomLoad( DOM_CONTEXT *context, const UBYTE *srcURL );
extern STATUS APIDomGetLoadStatus( DOM_CONTEXT *context, DOM_LOAD_STATUS *status );
extern STATUS APIDomFlush( DOM_CONTEXT *context );

extern STATUS APIDomDocumentElement( DOM_CONTEXT *context, DOM_NODE **docElement );

extern STATUS APIDomNodeName( DOM_CONTEXT *context, DOM_NODE *node, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIDomNodeValue( DOM_CONTEXT *context, DOM_NODE *node, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIDomNodeType( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE_TYPE *type );
extern STATUS APIDomNodeParent( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **parent );
extern STATUS APIDomNodeChildren( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODELIST **children );
extern STATUS APIDomNodeFirstChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child );
extern STATUS APIDomNodeLastChild( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **child );
extern STATUS APIDomNodePrevSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling );
extern STATUS APIDomNodeNextSibling( DOM_CONTEXT *context, DOM_NODE *node, DOM_NODE **sibling );
extern STATUS APIDomNodeAttributes( DOM_CONTEXT *context, DOM_NODE *node, DOM_NAMEDNODEMAP **attributes );
extern STATUS APIDomNodeHasChildren( DOM_CONTEXT *context, DOM_NODE *node, BOOLEAN *bHasChildren );
extern STATUS APIDomReleaseNode( DOM_CONTEXT *context, DOM_NODE *node );

extern STATUS APIDomGetElementsByTagName( DOM_CONTEXT *context, const UBYTE *tagName, DOM_NODELIST **nodeList );
extern STATUS APIDomGetElementByID( DOM_CONTEXT *context, const UBYTE *tagId, DOM_NODE **node );

extern STATUS APIDomElementTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIDomElementAttribute( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *attributeName, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIDomElementAttributeNode( DOM_CONTEXT *context, DOM_NODE *elementNode, UBYTE *attributeName, DOM_NODE **attributeNode );
extern STATUS APIDomElementGetElementsByTagName( DOM_CONTEXT *context, DOM_NODE *elementNode, const UBYTE *tagName, DOM_NODELIST **nodeList );

extern STATUS APIDomAttributeName( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIDomAttributeValue( DOM_CONTEXT *context, DOM_NODE *attributeNode, UBYTE *buffer, ULONG *bufferMaxLen );

extern STATUS APIDomTextData( DOM_CONTEXT *context, DOM_NODE *textNode, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIDomTextLength( DOM_CONTEXT *context, DOM_NODE *textNode, ULONG *length );
extern STATUS APIDomTextDataSubstr( DOM_CONTEXT *context, DOM_NODE *textNode, ULONG offset, ULONG length, UBYTE *buffer, ULONG *bufferMaxLen );

extern STATUS APIDomNodeListLength( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG *length );
extern STATUS APIDomNodeListItem( DOM_CONTEXT *context, DOM_NODELIST *nodeList, ULONG dom_index, DOM_NODE **item );
extern STATUS APIDomReleaseNodeList( DOM_CONTEXT *context, DOM_NODELIST *nodeList );

extern STATUS APIDomNamedNodeMapLength( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG *length );
extern STATUS APIDomNamedNodeMapNamedItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, const UBYTE *name, DOM_NODE **item );
extern STATUS APIDomNamedNodeMapItem( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *nodeMap, ULONG dom_index, DOM_NODE **item );
extern STATUS APIDomReleaseNamedNodeMap( DOM_CONTEXT *context, DOM_NAMEDNODEMAP *namedNodeMap );

extern STATUS APIDomNewEventListener( DOM_CONTEXT *context, void (*sendClientDOMEvent)(DOM_EVENT_LISTENER *, DOM_HANDLE), DOM_HANDLE clientHandle, DOM_EVENT_LISTENER **listener );
extern STATUS APIDomAddEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener, DOM_NODE *node, DOM_EVENT_TYPE eventType );
extern STATUS APIDomRemoveEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener );
extern STATUS APIDomReleaseEventListener( DOM_CONTEXT *context, DOM_EVENT_LISTENER *listener );

extern STATUS APIDomMemoryUsage( DOM_CONTEXT *context, ULONG *memInternals, ULONG *memModules );

extern STATUS APIInitialiseIVG(const UBYTE*url);

extern STATUS APIAddCaStatusQueryHandle(ULONG request_handle);
extern STATUS APIDeleteCaStatusQueryHandle(ULONG request_handle);
extern STATUS APIClearAllCaStatusQueryHandles(void);


/*****************************************ANIMATION ENGINE **************************************************/
typedef struct _PL_ANIMATION_STATUS
{
    ULONG animation_tag ;
    ULONG animation_state;
	void* jAnimation_obj;/*holds the java animation object, this is used to decide whether to post an event to application or not
						, since there is a possibility that animation events(syop/OOB) are in app queue and Animation has been destroyed.
						In this case, the events in the app task are being ignored*/
}PL_ANIMATION_STATUS;

/*****************************************ANIMATION ENGINE END **************************************************/

/*************************************************************************/

#endif
