/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile:   sml_api.h  $    $Revision:   1.0  $
  VSS last change:    $Author:   satisha  $    $Date:   Sep 22 2006 19:26:26  $    $Modtime:   May 01 2006 14:31:56  $
  
\*****************************************************************************/

#ifndef _SML_API_H_
#define _SML_API_H_


/* 
   NOTE: This is a copy of the api and should be used only when the real
   api is not accessible 
*/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_ASYNC_READS_PER_TYPE    5

#define MAX_SESSION_NUM				2
#define MAX_ASYNC_READ_ALLOWED		1

/* some SML error/warnings return values */
#define SML_RET_ERROR_INVALID_XCONN			3
#define SML_RET_ERROR_EXIST_XCONN			4
#define SML_RET_ERROR_OVERFLOW_XCONN		5
#define SML_RET_ERROR_INVALID_NODE			6
#define SML_RET_ERROR_XCONN_ALREADY_EXIST	7
#define SML_RET_ERROR_DATALINE_TABLE_FULL	8

#define SML_RET_WARN_NULLPTR_FUNC			17


typedef struct _SML_XNSP_HEADER
{ 
	XULONG	rangeStart;
	XULONG	rangeEnd;
} SML_XNSP_HEADER;

typedef struct _SML_CONTENT_HEADER
{
    XULONG  			startPacketNum;
    XULONG  			endPacketNum;
/*	SML_XNSP_HEADER		header; */
    XBOOL   			keyFrameStart;
    XBOOL   			keyFrameEnd;
    XBOOL   			discontinuity;
    XBOOL   			smooth;
    XBOOL   			flush;
    XUCHAR  			firstTSPacketOffset;
    XSHORT  			speed;
} SML_CONTENT_HEADER;

typedef struct _SML_KEYREF_HEADER
{
    XULONG  			startPacketNum;
    XULONG  			endPacketNum;
/*	ML_XNSP_HEADER		header; */
	XUSHORT				keyRefType;
	/* TBD char	additionalFields[???];	*/
} SML_KEYREF_HEADER;

typedef struct _SML_KEY_HEADER
{
/*	SML_XNSP_HEADER		header; */
	XUSHORT				keyType;
	/* TBD char	additionalFields[???];	*/
} SML_KEY_HEADER;

typedef struct _SML_PMT_HEADER
{
/*	SML_XNSP_HEADER		header; */
    XULONG  startPacketNum;
} SML_PMT_HEADER;		/* Currently not needed !!! */


/*  When SML communication is being opened, receive functions should be 
    registered:
    - Receive PMT function
    - Receive KeyRef function
    - Receive Key function
    - Receive Content function
    Therefore a prototype for such functions should be defined here:        */

typedef int (*SML_FN_RecvPMT)(SML_PMT_HEADER  *pPmtData, 
                              int            pmtLen,
                              char          *pPMT,
                              void          *userData);

typedef int (*SML_FN_RecvKeyRef)(SML_KEYREF_HEADER  *pKeyRefData,
                                 int               KeyRefLen,
                                 char             *pKeyRef,
                                 void             *userData);

typedef int (*SML_FN_RecvKey)(SML_KEY_HEADER  *pKeyData,
							  int            KeyLen,
                              char          *pKey,
                              void          *userData);

typedef int (*SML_FN_RecvContent)(SML_CONTENT_HEADER  *pContentData,
                                  int                contentLen,
                                  char              *pContent,
				  int                contentAuxLen,
				  char              *pContentAuxLen,
                                  void              *userData);


/*****

Global Remarks:
===============
* Received packets with unknown session ID will be discarded. 
==---> SML need to keep all known session IDs.

* Send functions are blocking functions!

* Need to define structures to receive/send all the auxiliary data of XNSP 
header and to add this structure as parameterin the functions and the 
callback functions. ==---> DONE.

* Need table: type - XConnection - sessionId - userData: data will be kept 
even with no session Id!.

* Need to keep packets if received before attachment:
- One for PMT/Key.  
- 6 (?) for KeyRef and to make sure these are not duplicates (since KeyRef 
sent in semi-reliable method).
- No need to keep Content packets.

* Detach won't clear PMT/Key/KeyRef data.

* 3 DBs:
1. Xcon <-> SessionId + index to table 2 + index to table 3
2. Xcon <-> Callback functions
3. SessionId <-> PMT + Key + KeyRef

* NULL value for callback functions in attach will cause error.

* Specific error return values.
 
* Both sides (Server & Client) uses Open Session to associate sessionId to 
XConnection.

*****/



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*\
  Server functions
  \*---------------------------------------------------------------------------*/

/*===========================================================================*/

PUBFUNC XSTATUS SML_InitServer(void);
/*!<
  \Description: Init SML server session. Should Init/Start whatever needed in lower 
  layers (i.e start network session in NSL).

  \Parameters:

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/

PUBFUNC XSTATUS SML_OpenSessionServer ( _in_ XCONNECTION xconn,
					_in_ XULONG sessionId,
					_in_ XUCHAR * nodeName,
					_in_ XULONG portNum );

/*!<
  \Description: Open an SML session and associates the session Id to the local 
  XConnection (or vice versa?)

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.
  \- sessionId : The associated session ID.
  \- nodeName : The name of the client node
  \- destResourceId: The resource id of the destination client resource
  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_CloseSessionServer(_in_   XCONNECTION         xconn);
/*!<
  \Description: Close communication path. The sessionId XConnection couple will 
  be released. In case there are still Call back functions 
  attached to this XConnection they will be freed.

  \Parameters:
  \- xconn : The local XConnection closes this communication path.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_GetMaxPayloadLength(_in_  int    *pLength);
/*!<
  \Description: Get The maximum length of payload can be used for sending. This
  size will be calculated from the max size given by XNSP minus
  header (if not done by XNSP) minus Prolog size.

  \Parameters:
  \- pLength : The max payload size.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_SendPMT(_in_   XCONNECTION      xconn,
                            _in_   SML_PMT_HEADER     *pXNSP_PmtHeaderFields,
                            _in_   int              lengthPMT,
                            _in_   char             *pPMT);
/*!<
  \Description: Send a PMT suitable for play and its packet number range

  \Parameters:
  \- xconn : The local XConnection send this PMT.
  \- pXNSP_PMT_HeaderFields : Fields of XNSP header that SML sends to the XNSP stack.
  \- lengthPMT : Length of PMT data.
  \- pPMT : PMT data.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_SendKeyRef(_in_   XCONNECTION       xconn,
                               _in_   SML_KEYREF_HEADER  *pXNSP_KeyRefHeaderFields,
                               _in_   int               lengthKeyRef,
                               _in_   char             *pKeyRef);
/*!<
  \Description: Send a KeyRef and its packet number range

  \Parameters:
  \- xconn : The local XConnection send this KeyRef.
  \- pXNSP_KeyRefHeaderFields : Fields of XNSP header that SML sends to the XNSP stack.
  \- lengthKeyRef : Length of KeyRef data.
  \- pKeyRef : KeyRef data.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_SendKey(_in_   XCONNECTION    xconn,
							_in_   SML_KEY_HEADER *pXNSP_KeyHeaderFields,
                            _in_   int            lengthKey,
                            _in_   char          *pKey);
/*!<
  \Description: Send a Key and refernce to its KeyRef

  \Parameters:
  \- xconn : The local XConnection send this Key.
  \- pKeyData : Fields of XNSP header that SML sends to the XNSP stack.
  \- lengthKey : Length of Key data.
  \- pKey : Key data.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_SendContent(_in_   XCONNECTION         xconn,
                                _in_   SML_CONTENT_HEADER    *pXNSP_ContentHeaderFields,
                                _in_   int                 lengthContent,
                                _in_   char                *pContent,
				_in_   int                 lengthContentAux,
				_in_   char                *pContentAux);
/*!<
  \Description: Send Content and its packet number range

  \Parameters:
  \- xconn : The local XConnection send this Content.
  \- pXNSP_ContentHeaderFields : Fields of XNSP header that SML sends to the XNSP stack.
  \- lengthContent : Length of Content data.
  \- pContent : Comtent data.
  \- lengthContentAux : Length of additional content data if such exists.
  \- pContentAux : Additional content data.


  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/



/*---------------------------------------------------------------------------*\
  Client Functions
  \*---------------------------------------------------------------------------*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_InitClient(void);
/*!<
  \Description: Init SML server session. Should Init/Start whatever needed in lower 
  layers (i.e start network session in NSL).

  \Parameters:

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
PUBFUNC XSTATUS SML_OpenSessionClient( _in_ XCONNECTION xconn,
				       _in_ XULONG sessionId,
				       _in_ XULONG destResourceId );

/*!<
  \Description: Open an SML session and associates the session Id to the local 
  XConnection (or vice versa?)

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.
  \- sessionId : The associated session ID.
  \- destResourceId: The resource id of the destination client resource

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_CloseSessionClient(_in_   XCONNECTION         xconn);
/*!<
  \Description: Close communication path. The sessionId XConnection couple will 
  be released. In case there are still Call back functions 
  attached to this XConnection they will be freed.

  \Parameters:
  \- xconn : The local XConnection closes this communication path.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_AttachPMT(_in_  XCONNECTION     xconn,
                              _in_  void           *pUserDataPMT,
                              _in_  SML_FN_RecvPMT  pFuncRecvKeyRef);
/*!<
  \Description: Attach the Higher level application responsible for PMT to an 
  existing session.

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.
  \- pUserDataPMT : A pointer that will be sent back in the notify function.
  \- pFuncRecvPMT : Callback function to call when receiving PMT on this 
  communication path.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_AttachKeyRef(_in_  XCONNECTION      xconn,
                                 _in_  void            *pUserDataKeyRef,
                                 _in_  SML_FN_RecvKeyRef  pFuncRecvKeyRef);
/*!<
  \Description: Attach the Higher level application responsible for KeyRef to an 
  existing session.

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.
  \- pUserDataKeyRef : A pointer that will be sent back in the notify function.
  \- pFuncRecvKeyRef : Callback function to call when receiving KeyRef on this 
  communication path.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_AttachKey(_in_  XCONNECTION    xconn,
                              _in_  void          *pUserDataKey,
                              _in_  SML_FN_RecvKey  pFuncRecvKey);
/*!<
  \Description: Attach the Higher level application responsible for Key to an 
  existing session.

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.
  \- pUserDataKey : A pointer that will be sent back in the notify function.
  \- pFuncRecvKey : Callback function to call when receiving Key on this 
  communication path.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_AttachContent(_in_  XCONNECTION         xconn,
                                  _in_  void               *pUserDataContent,
                                  _in_  SML_FN_RecvContent  pFuncRecvContent);
/*!<
  \Description: Attach the Higher level application responsible for Content  
  to an existing session.

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.
  \- pUserDataContent : A pointer that will be sent back in the notify function.
  \- pFuncRecvContent : Callback function to call when receiving Content on this 
  communication path.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_GetMaxAsyncRead(_in_   int  *max);
/*!<
  \Description: Inform Content component how many AsyncReads allowed at any 
  time.

  \Parameters:
  \- max : Max Async read allows for the same type if XSTATUS_OK.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_AsyncReadContent(_in_   XCONNECTION         xconn,
                                     _in_   int                 lengthContent,
                                     _in_   char                *pContent,
				     _in_   int                 lengthContentAux,
                                     _in_   char                *pContentAux);
/*!<
  \Description: Send Content and its relevant data.

  \Parameters:
  \- xconn : The local XConnection waits for this Content.
  \- pXNSP_ContentHeaderFields : Fields of XNSP header that SML sends to the requestor.
  \- lengthContent : Length of Content data.
  \- pContent : Content data.
  \- lengthContentAux : Length of additional data
  \- pContentAux : Additional content data.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_DetachPMT(_in_  XCONNECTION     xconn);
/*!<
  \Description: Detach the Higher level application responsible for PMT to an 
  existing session (Call back function and user data will be 
  cleaned).

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_DetachKeyRef(_in_  XCONNECTION      xconn);
/*!<
  \Description: Detach the Higher level application responsible for KeyRef to an 
  existing session (Call back function and user data will be 
  cleaned).

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_DetachKey(_in_  XCONNECTION    xconn);
/*!<
  \Description: Detach the Higher level application responsible for Key to an 
  existing session (Call back function and user data will be 
  cleaned).

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SML_DetachContent(_in_  XCONNECTION         xconn);
/*!<
  \Description: Detach the Higher level application responsible for Content  
  to an existing session (Call back function and user data will be 
  cleaned).

  \Parameters:
  \- xconn : The local XConnection this communication path was opened for.

  \Returns: XSTATUS_OK if ok, other if error
  \*===========================================================================*/
#endif  /* _SML_API_H_ */
