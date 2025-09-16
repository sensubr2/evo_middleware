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
*  File Name           :  apicontext.h
*  Author              :
*  Originated          :  05/03/2012
*
*  Description         :  Header file for the API functions related to
*                      :  the Context.
*
******************************************************************************/
#ifndef APICONTEXT_H
#define APICONTEXT_H

typedef USHORT      CONTEXT_ID;         /* Unique ID for the context */

#define 		CONTEXT_TYPE_NONE				0x00000000
#define			CONTEXT_TYPE_DISPLAY			0x00000001	/* Display Context */
#define			CONTEXT_TYPE_COMPONENT			0x00000002	/* Component Context */
#define			CONTEXT_TYPE_DECODER			0x00000004	/* Recoder Context */
#define			CONTEXT_TYPE_PLAYER				0x00000008	/* Player Context */
#define			CONTEXT_TYPE_RECORDER			0x00000010	/* Device Context */
#define			CONTEXT_TYPE_DEVICE				0x00000020	/* Decoder Context */
#define 		CONTEXT_ID_INVALID 				0xFFFF
#define 		MAX_NUM_CONSUMERS				4
#define 		MAX_VIDEO_OUTPUT_TYPE           2		    /* HD and SD */


typedef struct _window
{
    USHORT      top;        /* Y Position */
    USHORT      left;       /* X Position */
    USHORT      width;      /* Width */
    USHORT      height;     /* Height */
}WINDOW;

typedef  struct _display_context
{
    WINDOW      op_window[MAX_VIDEO_OUTPUT_TYPE]; /* Video Output Window */
    BOOLEAN     b_apply_aspect_ratio;  /* Aspect ration required */
    BOOLEAN     b_enable_video;		/* Need to enable the Video plane or not */
    UBYTE       display_order;      /* Display Order of the window */
    UBYTE       unused[3];      	/* unused */
    ULONG       reserved[4];       /* Reserved for future */

}DISPLAY_CONTEXT;

typedef  struct _component_context
{
    BOOLEAN     b_start_teletext;     /* Teletext Component */
    BOOLEAN     b_start_subtitle;     /* Subtitle Component */
    BOOLEAN     b_start_dsmcc;        /* DSMCC Component */
    BOOLEAN     b_audio_allowed;      /* Audio Component */
    ULONG       reserved[2];       /* Reserved for future */

}COMPONENT_CONTEXT;


/* Below are the structures defined for future use. */
typedef  struct _decoder_context
{
	
	ULONG		video_decoder_nr[MAX_NUM_CONSUMERS];
	ULONG		audio_decoder_nr[MAX_NUM_CONSUMERS];
	UBYTE		no_video_decoders;
	UBYTE		no_audio_decoders;
	UBYTE   	video_resolution;
	UBYTE		video_format;
	UBYTE   	audio_format;
	ULONG		reserved[4];	

} DECODER_CONTEXT;

typedef struct  _transcode_struct
{
 UBYTE dest_folder_name[100];
}transcode_struct;

typedef  struct _player_context
{
	UBYTE 		*player_name;
	UBYTE 		player_no;
	UBYTE 		player_type;
	UBYTE		unused[2];
	ULONG		reserved[3];
	union {
		transcode_struct transcode;
		}param;

} PLAYER_CONTEXT;


typedef  struct _recorder_context
{
	UBYTE		*recorder_name;
	UBYTE 		recoder_no;
	UBYTE 		recorder_type;
	UBYTE		unused[2];
	ULONG		reserved[3];

} RECORDER_CONTEXT;


typedef  struct _device_context
{
	UBYTE		*device_name;
	UBYTE 		device_type;
	UBYTE 		device_no;
	UBYTE		unused[2];
	ULONG		reserved[3];

}DEVICE_CONTEXT;



/* Context */

typedef struct _context
{
	BOOLEAN				b_primary;		/* Context is primary or secondary */
	XCONNECTION			xconn;			/* Current XCONNECTION Number associated with the context*/
	CONTEXT_ID			context_id;		/* ID for the Context */
    USHORT       		unused;      	/* unused */
	DISPLAY_CONTEXT		display_context;		/* Display Context */
	COMPONENT_CONTEXT	component_context;		/* Component Context */
	DECODER_CONTEXT		decoder_context;		/* Decoder Context */
	PLAYER_CONTEXT		player_context;		/* Player Context */
	RECORDER_CONTEXT	recorder_context;		/* Recorder Context */
	DEVICE_CONTEXT		device_context;		/* Device Context */

}CONTEXT;

/******************************************************************************
 * Function: APIInitialiseContext
 ******************************************************************************/
/*!
 *
 * \brief      This API is to create a new context
 *
 *
 * \param[in]  CONTEXT *context - Display information for the new Context
 * \param[out] CONTEXT_ID *context_id           - Context ID assigned to the new context
 *
 *
 * \return     OK - On Success
 *             NOT_OK - On Failure
 *
 ******************************************************************************/
STATUS APIInitialiseContext(CONTEXT *context, CONTEXT_ID *context_id);

/******************************************************************************
 * Function: APIUpdateContext
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to update contexts for an existing context.
 *
 * \param[in]  CONTEXT_ID context_id        - ID of the Context.
 * \param[in]  CONTEXT *context  			- context information to be updated.
 * \param[in]  ULONG context_type_mask  	- Cmask to indicate the type of contexts to be updated.
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure.
 *
 ******************************************************************************/
STATUS APIUpdateContext (CONTEXT_ID context_id, CONTEXT *context, ULONG context_type_mask);

/******************************************************************************
 * Function: APIGetContext
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to get context information for an existing context.
 *
 * \param[in]  CONTEXT_ID context_id 	- ID of the Context.
 * \param[in]  ULONG context_type_mask  - mask to indicate the type of contexts required.
 * \param[out]  CONTEXT *context  		- Context information.
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure.
 *
 ******************************************************************************/
STATUS APIGetContext (CONTEXT_ID context_id, ULONG context_type_mask, CONTEXT *context);


/******************************************************************************
 * Function: APISwapContext
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to swap the two contexts
 *
 * \param[in]  CONTEXT_ID context_a	- ID of one of the contexts to be swapped.
 * \param[in]  CONTEXT_ID context_b	- context to which the context_a to be swapped.
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure.
 *
 ******************************************************************************/
STATUS APISwapContext (CONTEXT_ID context_a, CONTEXT_ID context_b);


/******************************************************************************
 * Function: APIGetContextIDbyXConnection
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to get context id by its xconnection
 *
 * \param[in]  XCONNECTION xconn - xconnection for which the context is required.
 * \param[out]  CONTEXT_ID *context_id  - Context ID associated with the xconnection.
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure.
 *
 ******************************************************************************/
STATUS APIGetContextIDbyXConnection (XCONNECTION xconn, CONTEXT_ID *context_id);


/******************************************************************************
 * Function: APIGetNoOfContexts
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to get number of context been created by the application
 *				and the total number of contexts supported by the middleware
 *
 * \param[out] USHORT *max_no_contexts	- Maximum Number of context supported.
 * \param[out] USHORT *used_no_contexts - number of context being used by application.
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure.
 *
 ******************************************************************************/
STATUS APIGetNoOfContexts (USHORT *max_no_contexts, USHORT *used_no_contexts);

#endif
