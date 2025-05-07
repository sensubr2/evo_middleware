/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  Service Monitor
*  File Name           :  context.h
*  Author              : Nitin Srivastava
*  Originated          :  05/03/2012
*
*  Description         :  Header file for the functions related to
*                      :  the Context.
*
******************************************************************************/
#ifndef CONTEXT_H
#define CONTEXT_H

#define  CONTEXT_APP_MASK				(CONTEXT_TYPE_COMPONENT | CONTEXT_TYPE_DISPLAY | CONTEXT_TYPE_PLAYER | CONTEXT_TYPE_TRANSCODER)
										/* Display, Component, Player and Transcoder Context */
#define  MAX_MULTI_SCREEN_CONTEXT       (4)


/* If not define define it as 0 */
#ifndef MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS
#define MAX_NUMBER_OF_VERTICAL_STREAMING_CONTEXTS   0
#else
#define MAX_NUMBER_OF_VERTICAL_STREAMING_CONTEXTS   (2* MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS)
#endif


#ifndef MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS
/* If MAX_NUMBER_OF_TRANSCODER_SESSIONS defined then use it, tatasky is using MAX_NUMBER_OF_TRANSCODER_SESSIONS for horizontal devices */
#ifdef MAX_NUMBER_OF_TRANSCODER_SESSIONS
#define MAX_NUMBER_OF_HORIZONTAL_STREAMING_CONTEXTS   (2 * MAX_NUMBER_OF_TRANSCODER_SESSIONS)
#else
#define MAX_NUMBER_OF_HORIZONTAL_STREAMING_CONTEXTS   0
#endif
#else
#define MAX_NUMBER_OF_HORIZONTAL_STREAMING_CONTEXTS   (2 * MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)
#endif

#define  MAX_CONTENT_STREAMING_CONTEXT    (MAX_NUMBER_OF_VERTICAL_STREAMING_CONTEXTS + MAX_NUMBER_OF_HORIZONTAL_STREAMING_CONTEXTS)

#ifdef ENABLE_SYNC_AND_GO
#define  MAX_TRANSCODING_CONTEXT        (MAX_NUMBER_OF_HORIZONTAL_STREAMING_CONTEXTS)
/*CQ 2356965 - CLONE of 2356907: 503 error shown when transfer queue priority is changed in CD*/
#define  MAX_CONTENT_TRANSFER_CONTEXT   (2)
#else
#define  MAX_TRANSCODING_CONTEXT        (0)
#define  MAX_CONTENT_TRANSFER_CONTEXT   (0)
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_FCZ
#define  MAX_FCZ_CONTEXT                (MAX_NUMBER_OF_FCZ_SESSIONS)
#else
#define  MAX_FCZ_CONTEXT                (0)
#endif

#define  MAX_CONTEXT            MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT + MAX_CONTENT_STREAMING_CONTEXT + MAX_TRANSCODING_CONTEXT + MAX_CONTENT_TRANSFER_CONTEXT

#define  VIDEO_DISPLAY_MASK  	0x3F
#define  MOVE_STEP_SIZE 		1

typedef enum _context_group
{
    CONTEXT_GROUP_UNDEFINED,
    CONTEXT_GROUP_MULTI_SCREEN,
    CONTEXT_GROUP_CONTENT_STREAMING, /* streaming to vertical device, horizontal device (with and without transcoding) */
    CONTEXT_GROUP_TRANSCODING,       /* transcoding to disk */
    CONTEXT_GROUP_CONTENT_TRANSFER,  /* trasfer the transcoded content to horizontal device */
}CONTEXT_GROUP;

/*
 **************************************************************************
 * NOTE Following functions shall be called only in Service Monitor Task. *
 **************************************************************************
 */
void InitialiseContexts(void);
STATUS ActionGetContext(void *payload);
STATUS ActionGetContextID(void *payload);
STATUS ActionGetUsedContexts(void *payload);
STATUS ActionUpdateContext(void *payload);
STATUS ActionSwapContexts(void *payload);
STATUS ActionSwapContextComponents(void *payload);
STATUS ActionCreateContext(void *payload);
STATUS ActionDestroyContext(void *payload);

extern BOOLEAN	CONTEXT_GetAvailability(CONTEXT_ID context_id);
extern XCONNECTION	CONTEXT_GetXconnection(CONTEXT_ID context_id);
extern void CONTEXT_UpdateDecoderContext(CONTEXT_ID context_id, DECODER_CONTEXT *dec_context);
extern void CONTEXT_SetXconnection(CONTEXT_ID context_id,XCONNECTION xconnection);
extern void CONTEXT_GetDefaultContext(CONTEXT **pContext);
extern STATUS CONTEXT_GetContextByID(CONTEXT_ID context_id, CONTEXT **pcontext);
extern STATUS CONTEXT_GetContextByXconnection(XCONNECTION xconn, CONTEXT **pcontext);
extern STATUS CONTEXT_GetContextIDByXconnection(XCONNECTION xconn, CONTEXT_ID *context_id);
extern BOOLEAN CONTEXT_GetCompEnableByType(CONTEXT *pContext,COMPONENT_TYPE comp_type);
extern STATUS CONTEXT_GetFreeContext(CONTEXT_GROUP context_group, CONTEXT_ID *context_id);
extern STATUS CONTEXT_FreeContext(CONTEXT_ID context_id);
extern STATUS CONTEXT_ApplyDisplaySettings(CONTEXT *pcontext);
#ifdef CORE_FIX_FOR_SINGLE_HD_VIEWPORT
extern DEVICE_NO CONTEXT_GetLastPrimaryDecoder(void);
extern void CONTEXT_SetLastPrimaryDecoder(DEVICE_NO dev_no);
#endif
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
extern STATUS CONTEXT_HandlePendingSwap(void);
#endif

#endif

