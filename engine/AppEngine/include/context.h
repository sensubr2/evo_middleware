/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  PiP                                                 *
*  Task/Module Name    :  context                                             *
*  File Name           :  context.h                                           *
*  Author              :  Ashwin N                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Context                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _CONTEXT_H_
#define _CONTEXT_H_

#define STREAM_TRANSITION_IN_PROGRESS   (2)

typedef struct
_CLIENT_CONTEXT_CONFIGURATION {
    BOOLEAN     is_primary;                            /* Context is primary or not */
    WINDOW      output_video_window[MAX_VIDEO_OUTPUT_TYPE]; /* 0th index SD Video Output port Window, 1st index is for HD */
    UBYTE       display_order;                       /* Display Order of the window */
    UBYTE       enable_diplay;                       /* Need to enable or disable the display */
    BOOLEAN     enable_video_plane;                     /* Need to enable the Video plane or not */
    BOOLEAN     is_aspect_ratio_required;                /* Is Aspect ratio required */
    BOOLEAN     is_teletext_required;                     /* Is Teletext Component required */
    BOOLEAN     is_subtitle_required;                      /* Is Subtitle Component required*/
    BOOLEAN     is_dsmcc_required;                      /* Is DSMCC Component required*/
    BOOLEAN     is_audio_required;                  /* Is Audio Component allowed*/
    COMPONENT_ENABLE_STATE comp_enable;             /* Component enabled state */
} CLIENT_CONTEXT_CONFIGURATION;

typedef enum
_CONTEXT_SWAP_STATE
{
    SWAP_STATE_NONE = 0,
    SWAP_STATE_PENDING
} CONTEXT_SWAP_STATE;

typedef enum
_CONTEXT_SWAP_TYPE
{
    CONTEXT_SWAP_TYPE_NONE = 0,
    CONTEXT_SWAP_TYPE_COMPONENT
} CONTEXT_SWAP_TYPE;

typedef enum
_CONTEXT_SWAP_STATUS
{
    SWAP_SUCCESS = 0,
    SWAP_FAILED
} CONTEXT_SWAP_STATUS;

typedef enum
_CONTEXT_NOTIFY_EVENT
{
    CONTEXT_NOTIFY_EVENT_SWAP = 1,            /* swap notification*/
    CONTEXT_NOTIFY_EVENT_LAST
} CONTEXT_NOTIFY_EVENT;

typedef struct
_CONTEXT_SWAP_DATA
{
    CONTEXT_SWAP_STATE swap_state;
    CONTEXT_ID context_id[EPGE_MAX_NUMBER_OF_CONTEXTS];
} CONTEXT_SWAP_DATA;

typedef struct _CONTEXT_NOTIFY_SWAP_DATA
{
    CONTEXT_SWAP_TYPE swap_type;        /* swap type */
    CONTEXT_ID context_a;
    CONTEXT_ID context_b;
    CONTEXT_SWAP_STATUS swap_status;    /* swap status:success/fail */
} CONTEXT_NOTIFY_SWAP_DATA;

typedef struct _CONTEXT_NOTIFY_PAYLOAD
{
    CONTEXT_NOTIFY_EVENT event_type;
    union {
        CONTEXT_NOTIFY_SWAP_DATA swap_data; /* Data for swap notification */
    }event_payload;
} CONTEXT_NOTIFY_PAYLOAD;

/* Callback function to notify JNI all the events related to player context */
typedef void
    (*PlayerContextCallBack)(_in_ CONTEXT_ID context_id, _in_ ULONG event_type);

/* Callback function to notify JNI the swap status */
typedef void
    (*ContextSwapStatusCallBack)(_in_ ULONG status);

/* Callback function to notify context related notifications */
typedef void
    (*ContextCallBackFunc)(      _in_ CONTEXT_NOTIFY_PAYLOAD *payload);

/* Transcoding context is not exposed to the application but we need to maintain
it in the streamstate so we are doing the below calculation */

#ifdef FEATURE_CONTENT_STREAMING
#define MAX_CONTENT_STREAMING_CONTEXTS    (MAX_NUMBER_OF_TRANSCODER_SESSIONS * 2)
#else
#define MAX_CONTENT_STREAMING_CONTEXTS    0
#endif /* FEATURE_CONTENT_STREAMING */

#define MAX_NUMBER_OF_CONTEXTS  (EPGE_MAX_NUMBER_OF_CONTEXTS) + (MAX_CONTENT_STREAMING_CONTEXTS)

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextGetNumberOfContexts
 *  Description   : Gets the number of contexts supported
 *
 *  Parameters    : _out_ number of supported contexts
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextGetNumberOfContexts(_out_ USHORT *number_of_contexts);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextIsPrimaryContext
 *  Description   : Checks whether the context is primary or not
 *
 *  Parameters    : _in_ CONTEXT_ID , the context id
 *                          _out_ BOOLEAN *is_primary, whether context is primary or not
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextIsPrimaryContext(_in_ CONTEXT_ID context_id, _out_ BOOLEAN *is_primary);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextGetPrimaryContextID
 *  Description   : Gets the primary context ID
 *
 *  Parameters    : _out_ CONTEXT_ID, the primary context ID
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextSetVideoOutputWindow
 *  Description   : Sets the video output window co-ordinates
 *
 *  Parameters    : _in_ CONTEXT_ID, the context ID, _in_ WINDOW, window co-ordinates
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextSetVideoOutputWindow(_in_ CONTEXT_ID context_id, _in_ WINDOW *window);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextEnableVideoPlane
 *  Description   : Enable the video plane for the given context
 *
 *  Parameters    : _in_ CONTEXT_ID, the context id, _in_ BOOLEAN, whether to enable or disable
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextEnableVideoPlane(_in_ CONTEXT_ID context_id, _in_ BOOLEAN enable);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextPrioritisePipVideoPlane
 *  Description   : Prioritise the PIP video plane for the given context
 *
 *  Parameters    : _in_ CONTEXT_ID, the context id, _in_ BOOLEAN, whether to enable or disable
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextPrioritisePipVideoPlane(_in_ CONTEXT_ID context_id, _in_ BOOLEAN enable);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextIsVideoPlaneEnabled
 *  Description   : Checks whether the videoplane is enabled or not
 *
 *  Parameters    : _in_ CONTEXT_ID, the context id, _out_ BOOLEAN, whether video plane
 *                          is enabled or disabled
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextIsVideoPlaneEnabled(_in_ CONTEXT_ID context_id, _out_ BOOLEAN *enabled);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextRegisterPlayerContextHandler
 *  Description   : Registration function to listen for the events related to context
 *
 *  Parameters    : _in_ PlayerContextCallBack handler, the callback function
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
void
    ENGAPIContextRegisterPlayerContextHandler(_in_ PlayerContextCallBack handler);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextRegisterPlayerContextSwapHandler
 *  Description   : Registration function to listen for the swap event
 *
 *  Parameters    : _in_ ContextSwapStatusCallBack handler, the callback function
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
void
    ENGAPIContextRegisterPlayerContextSwapHandler(_in_ ContextSwapStatusCallBack handler);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextSwapContext
 *  Description   : Swaps the two contexts and the property associated with the contexts also change
 *
 *  Parameters    : _in_ CONTEXT_ID context_id_1, _in_ CONTEXT_ID context_id_2
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextSwapContext(_in_ CONTEXT_ID context_id_1,_in_ CONTEXT_ID context_id_2);


/*******************************************************************************
 *
 *  Function Name : ENGAPIContextSwapContextEx
 *  Description   : Swaps the two contexts based on the swap type
 *
 *  Parameters    : _in_ CONTEXT_ID context_id_1,
 *                  _in_ CONTEXT_ID context_id_2,
 *                  _in_ CONTEXT_SWAP_TYPE swap_type
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextSwapContextEx(_in_ CONTEXT_ID context_id_1,
                                      _in_ CONTEXT_ID context_id_2,
                                      _in_ CONTEXT_SWAP_TYPE swap_type);

/*******************************************************************************
 *
 *  Function Name : ENGAPIContextIsValid
 *  Description   : Checks whether the given context ID is valid or not
 *
 *  Parameters    : _in_ CONTEXT_ID context_id, _out_ *is_valid, whether valid context or not
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    ENGAPIContextIsValid(_in_ CONTEXT_ID context_id, _out_ BOOLEAN *is_valid);

/*****************************************************************************
*
* Function Name :   ENGAPIContextOverrideViewingRestrictions
* Description   :      Temporarily override the CA restrictionsn eg blocked , parental
*
*  Parameters    : _in_ CONTEXT_ID context_id
*                         _in_ ULONG user_restrictions, the user restriction need to passed

* Returns       : OK on success, ERROR on failure
*
*****************************************************************************/
STATUS ENGAPIContextOverrideViewingRestrictions(_in_ CONTEXT_ID context_id,
    _in_ ULONG user_restrictions);


/*****************************************************************************
*
* Function Name :   ENGAPIContextRegisterClient
* Description   :   Method to register as client with context
*
* Parameters    :   handler: Client call back function
* Returns       :   void
*
*****************************************************************************/
void ENGAPIContextRegisterClient(_in_ ContextCallBackFunc handler);

/*******************************************************************************
 *
 *  Function Name : CONTEXT_Init
 *  Description   : Initialise context
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns        : OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    CONTEXT_Init(void);

/*******************************************************************************
 *
 *  Function Name : CONTEXT_Handler
 *  Description   : Handler for context related notifications
 *
 *  Parameters    : _in_ ULONG event, the event and _in_ void* payload, the payload
 *  Changes       :
 *  Returns        : None
 *
 ******************************************************************************/
void
    CONTEXT_Handler(_in_ ULONG event, _in_ void* payload);

/*******************************************************************************
 *
 *  Function Name : CONTEXT_SwapContexts
 *  Description   : Swap the two contexts
 *
 *  Parameters    : _in_ ULONG event, the event and _in_ void* payload, the payload
 *  Changes       :
 *  Returns        : None
 *
 ******************************************************************************/
void
    CONTEXT_SwapContexts(void);

/*******************************************************************************
 *
 *  Function Name : CONTEXT_SwapContextComponents
 *  Description   : Swap the two context components
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void
    CONTEXT_SwapContextComponents(void);

/*******************************************************************************
 *
 *  Function Name : CONTEXT_NotifyApplicationStatusChange
 *  Description   : This function is called from each module of engine to notify
 *                  the application if there is a change in the staus
 *
 *  Parameters    : _in_ CONTEXT_ID context_id, the context ID
 *                         _in_ ULONG event_type, the type of event for which the
                                notification has come
 *  Changes       :
 *  Returns       : OK on success, ERROR on failure
 *
 ******************************************************************************/
void
    CONTEXT_NotifyApplicationStatusChange(_in_ CONTEXT_ID context_id, _in_ ULONG event_Type);

/*******************************************************************************
 *
 *  Function Name : CONTEXT_NotifyApplicationSwapStatus
 *  Description   : Notifies application the swap status
 *
 *  Parameters    : _out_ ULONG status, swap status
 *  Changes       :
 *  Returns        : None
 *
 ******************************************************************************/
void
    CONTEXT_NotifyApplicationSwapStatus(_out_ ULONG status);

/*******************************************************************************
 *
 *  Function Name : CONTEXT_GetContextSwapState
 *  Description   : Gets the context swap state
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns        : CONTEXT_SWAP_STATE, the swap state
 *
 ******************************************************************************/

CONTEXT_SWAP_STATE
    CONTEXT_GetContextSwapState(void);

/*****************************************************************************
*
* Function Name :   CONTEXT_InitGlobals
* Description   :   Initialize all the global vairables of the module.
*
* Parameters    :   None
* Returns       :   void
*
*****************************************************************************/
void CONTEXT_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   CONTEXT_HandleComponentStatus
* Description   :   Handles the component status event
*
* Parameters    : ULONG event, event associated with component status
                        void *payload, payload associated with component status
* Returns       :   void
*
*****************************************************************************/
void CONTEXT_HandleComponentStatus(ULONG event, void *payload);

#endif /* _CONTEXT_H_ */
