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

/* API For Mpeg Audio Clip */

extern STATUS APIStopAudioClip( ULONG qualifier );
extern STATUS APIPlayAudioClip( UBYTE *data, ULONG size, BOOLEAN bLoop, ULONG qualifier );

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
extern STATUS APISetCookie(UBYTE *szURL, UBYTE *szValue, COOKIE_LIFESPAN_TYPE lifespan );
extern STATUS APIGetAllCookies(UBYTE *szURL, UBYTE **szValue);
extern void APIReleaseCookieString( UBYTE *cookie_allocated_string );


/**************************/
/***** iEngine events *****/
/**************************/

#define EV_IENGINE                      (0x000B0000UL)
#define EV_IENGINE_MASK                 (0xFFFF0000UL)


/**********************/
/***** DOM Events *****/
/**********************/

/* All pending async loads have completed */
#define EV_DOM_DATA_READY               (EV_IENGINE + 0x00000001UL)

/* Ran out of memory when acquiring module file */
#define EV_DOM_OUT_OF_MEMORY            (EV_IENGINE + 0x00000002UL)

/* A load operation failed */
#define	EV_DOM_DATA_NOT_FOUND           (EV_IENGINE + 0x00000003UL)

/* An active document datamodule has changed some values */
#define EV_DOM_CONTENT_CHANGED          (EV_IENGINE + 0x00000004UL)

/* The index module has changed! The document is probably different now */
#define EV_DOM_DOCUMENT_CHANGED		    (EV_IENGINE + 0x00000005UL)

#define EV_IENG_HASHFILE_STATUS					(EV_IENGINE + 0x00000010UL)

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


/**************************************************************************

                           I  V   V  GGGGG
                              V   V  G
                           I  V   V  G  GG
                           I   V V   G   G
                           I    V    GGGGG

**************************************************************************/

/* Maximum number of iVG CA queries that can be active at once */
#define MAX_IVG_QUERY               (12)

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
	HASHFILE_INVALID,	/*Hashfile has been acquired,FS certificate and RSA signature has been verified as invalid*/
	HASHFILE_NOT_ACQUIRED, /*Hashfile is not present on the carousel*/
	HASHFILE_ACQUISITION_IN_PROGRESS /*Awaiting notification from core on hashfile acquisition*/

} HASHFILE_STATUS;

typedef struct pl_hashfile_status_notification
{
  UBYTE *szURL;	/* start URL of the application */
  USHORT url_len;
  HASHFILE_STATUS hashfile_status;

}PL_HASHFILE_STATUS_NOTIFICATION;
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

/**************************************************************************/

/*****************************************************************************
*
* Function Name : APIInitAppVerification
* Description   : Initialises the iVideoGuard functionality of Application Verification
*				  within the iEngine. This triggers the loading and verification of the
*			      hashfile by the IEngine task. Called by the EPG after a EV_OFS_START_URL_TRIGGER event is
*                 received or for a stored trigger event just before
*                 interactive is started. NOTE: It should be called the
*				  call to load iCO file(APIInitiVG).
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
*				  should be called by active Engine (HTML/VM) prior to
*				  loading the application.
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
*				  OUT:hashfile_status - status of the hashfile
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APIGetHashfileStatus( HASHFILE_STATUS *hashfile_status);

/*****************************************************************************
*
* Function Name : APIValidateFile
* Description   : validates if a name match was found for the file name within the hashfile
*				  If a name match is found, it passes the file data to verifier to compute an SHA1
*				  digest code. this is compared to the corresponding value in the hashfile.
*
* Arguments     : IN: szUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
*				  IN:UBYTE *file_name
*				  IN:UBYTE *file_data, USHORT file_name_len, ULONG file_len
*
* Modifies      :
* Returns       : OK - If file name and digest matches
*				  ERROR - otherwise
*
*****************************************************************************/
STATUS APIValidateFile(UBYTE *szURL, UBYTE *file_name, UBYTE *file_data, USHORT file_name_len, ULONG file_len);

/*****************************************************************************
*
* Function Name : APIGetAppId
* Description   : Gets the Application ID and ProviderID for a given interactive
*                 application.
*
* Arguments     : OUT: ULONG *applicaionID
*				: OUT: ULONG *providerID
*                 IN: url   - Pointer to a URL string for a source file
*                             belonging to the interactive application
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/

STATUS APIGetAppId(ULONG *applicationID, ULONG *providerID, UBYTE *szURL);

/*****************************************************************************
*
* Function Name : APIUnloadHashfile
* Description   : releases memory for previously loaded hashfile data.
*				  This will also cancel update notifications and free memory
*				  for any stored hashfile URL.
*
* Arguments     : None
*
*****************************************************************************/
STATUS APIUnloadHashfile();


/**************************************************************************

                  BBBBB		DDDDD	 OOOO	M     M
                  B    B	D	 D	O    O  MM   MM
                  B  BB		D	 D  O	 O  M M M M
                  B    B	D	 D	O	 O  M  M  M
                  BBBBB		DDDDD	 OOOO   M     M

**************************************************************************/

typedef	ULONG	DOM_EVENT_LISTENER;
typedef	ULONG	DOM_HANDLE;

typedef struct tagDOM_CONTEXT		DOM_CONTEXT;
typedef struct tagDOM_NODE			DOM_NODE;
typedef struct tagDOM_NODELIST		DOM_NODELIST;
typedef struct tagDOM_NAMEDNODEMAP	DOM_NAMEDNODEMAP;


/***********************/
/**** DOM Payloads *****/
/***********************/

typedef struct tagPL_DOM_CONTENT_CHANGED
{
	DOM_CONTEXT		*context;
} PL_DOM_CONTENT_CHANGED;

typedef struct tagPL_DOM_DOCUMENT_CHANGED
{
	DOM_CONTEXT		*context;
} PL_DOM_DOCUMENT_CHANGED;

typedef struct tagPL_DOM_DATA_NOT_FOUND
{
	DOM_CONTEXT		*context;
} PL_DOM_DATA_NOT_FOUND;

typedef struct tagPL_DOM_DATA_READY
{
	DOM_CONTEXT		*context;
} PL_DOM_DATA_READY;

typedef struct tagPL_DOM_OUT_OF_MEMORY
{
	DOM_CONTEXT		*context;
} PL_DOM_OUT_OF_MEMORY;


/*****************************/
/***** DOM Status Values *****/
/*****************************/

#define	ERR_DOM_DATA_NOT_AVAILABLE		(3000)
#define ERR_DOM_STRING_TOO_BIG			(3001)
#define ERR_DOM_INVALID_NODE_TYPE		(3002)
#define ERR_DOM_BAD_CONTEXT				(3003)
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
	DOM_LOAD_STATUS_LOADING		=	0,
	DOM_LOAD_STATUS_COMPLETED	=	1,
	DOM_LOAD_STATUS_UNDEFINED	=	2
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

/*************************************************************************/

#endif
