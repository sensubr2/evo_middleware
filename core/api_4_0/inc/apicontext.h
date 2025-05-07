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


#define         CONTEXT_TYPE_NONE               0x00000000
#define         CONTEXT_TYPE_DISPLAY            0x00000001  /* Display Context */
#define         CONTEXT_TYPE_COMPONENT          0x00000002  /* Component Context */
#define         CONTEXT_TYPE_DECODER            0x00000004  /* Recoder Context */
#define         CONTEXT_TYPE_PLAYER             0x00000008  /* Player Context */
#define         CONTEXT_TYPE_RECORDER           0x00000010  /* Device Context */
#define         CONTEXT_TYPE_DEVICE             0x00000020  /* Decoder Context */
#define         CONTEXT_TYPE_TRANSCODER         0x00000040  /* Transcoder Context */
#define         CONTEXT_ID_INVALID              0xFFFF
#ifdef CORE_MAX_NUM_DECODERS
#define         MAX_NUM_CONSUMERS               CORE_MAX_NUM_DECODERS
#else
#define         MAX_NUM_CONSUMERS               4
#endif

#define         MAX_VIDEO_OUTPUT_TYPE           2           /* HD and SD */

#ifndef MAX_CONCURRENT_SUBSTITUTION_XCONNECTIONS
#define MAX_CONCURRENT_SUBSTITUTION_XCONNECTIONS 2
#endif

#define CONTEXT_MAX_EVENT_FILE_NAME             (32)

typedef enum component_enable_state
{
    COMPONENT_NO_CONTROL = 0,
    COMPONENT_ENABLED,
    COMPONENT_DISABLED
}COMPONENT_ENABLE_STATE;

/*! \brief Window */
typedef struct _window
{
    USHORT      top;        /* Y Position */
    USHORT      left;       /* X Position */
    USHORT      width;      /* Width */
    USHORT      height;     /* Height */
}WINDOW;

/*! \brief Display Context */
typedef  struct _display_context
{
    WINDOW      op_window[MAX_VIDEO_OUTPUT_TYPE]; /* Video Output Window */
    BOOLEAN     b_apply_aspect_ratio;  /* Aspect ration required */
    BOOLEAN     b_enable_video;     /* Need to enable the Video plane or not */
    UBYTE       display_order;      /* Display Order of the window */
    UBYTE       enable_diplay;     /* Need to enable or disable the display */
    WINDOW      userop_window;     /* User set Video Output Window without any calculation*/
    UBYTE       unused[2];          /* unused */
    ULONG       reserved[4];       /* Reserved for future */

}DISPLAY_CONTEXT;

/*! \brief Component Context */
typedef  struct _component_context
{
    BOOLEAN                     b_start_teletext;     /* Teletext Component */
    BOOLEAN                     b_start_subtitle;     /* Subtitle Component */
    BOOLEAN                     b_start_dsmcc;        /* DSMCC Component */
    BOOLEAN                     b_audio_allowed;      /* Audio Component */
    COMPONENT_ENABLE_STATE      comp_enable;            /* Component enable state */
    VIDEO_STOP_MODES            stop_mode;              /* video stop mode */

}COMPONENT_CONTEXT;


/*! \brief Decoder Context */
typedef  struct _decoder_context
{
    ULONG       video_decoder_nr[MAX_NUM_CONSUMERS];    /* Video Decoder device Numbers */
    ULONG       audio_decoder_nr[MAX_NUM_CONSUMERS];    /* Audio Decoder device Numbers */
    UBYTE       no_video_decoders;                      /* Number of video decoders */
    UBYTE       no_audio_decoders;                      /* Number of audio decoders */
    UBYTE       video_resolution;                       /* Video Resolution Currently Not Used */
    UBYTE       video_format;                           /* Video Format Currently Not Used */
    UBYTE       audio_format;                           /* Audio Format Currently Not Used */
    UBYTE       decoder_no;                             /* Logical Decoder Number */
    ULONG       reserved[4];

}DECODER_CONTEXT;

/*! \brief Recorded content streaming params */
typedef struct _player_stream_content_param
{
    ULONG   client_id;
    UBYTE   source_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];

}PLAYER_STREAM_CONTENT_PARAM;

/*! \brief Transcoding content params */
typedef struct _player_transcode_content_param
{
    UBYTE   source_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE   dest_folder_name[CONTEXT_MAX_EVENT_FILE_NAME];
    UBYTE   dest_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];

}PLAYER_TRANSCODE_CONTENT_PARAM;

/*! \brief Transfer content params */
typedef struct _player_transfer_content_param
{
    ULONG   client_id;
    UBYTE   source_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];

}PLAYER_TRANSFER_CONTENT_PARAM;

/*! \brief Player Context */
typedef  struct _player_context
{
    union
    {
        PLAYER_STREAM_CONTENT_PARAM     streaming;  /* Recorded Content Streaming*/
        PLAYER_TRANSCODE_CONTENT_PARAM  transcode;  /* Recorded Content Transcoding */
        PLAYER_TRANSFER_CONTENT_PARAM   transfer;   /* Content Transfer */
    }param;

} PLAYER_CONTEXT;

/*! \brief Transcoder Context */
typedef struct _transcoder_context
{
    ULONG       transcoding_profile_id;

}TRANSCODER_CONTEXT;

/*! \brief Recorder Context */
typedef  struct _recorder_context
{
    UBYTE       *recorder_name;
    UBYTE       recoder_no;
    UBYTE       recorder_type;
    UBYTE       unused[2];
    ULONG       reserved[3];

} RECORDER_CONTEXT;


/*! \brief Device Context */
typedef  struct _device_context
{
    UBYTE       *device_name;
    UBYTE       device_type;
    UBYTE       device_no;
    UBYTE       unused[2];
    ULONG       reserved[3];

}DEVICE_CONTEXT;

/*! \brief Internal Information */
typedef  struct _internal_info
{
    BOOLEAN    window_enable_to_be_applied; /* Enable video plane */
    BOOLEAN    window_size_to_be_applied;   /* Set output video window */

}INTERNAL_INFO;

/*! \brief Context */
typedef struct _context
{
    BOOLEAN             b_primary;      /* Context is primary or secondary */
    XCONNECTION         xconn;          /* Current XCONNECTION Number associated with the context*/
    XCONNECTION         subst_xconn[MAX_CONCURRENT_SUBSTITUTION_XCONNECTIONS];    /* Current Ads substitution XCONNECTION Number associated with the context*/
    CONTEXT_ID          context_id;     /* ID for the Context */
    USHORT              unused;         /* unused */
    DISPLAY_CONTEXT     display_context;        /* Display Context */
    COMPONENT_CONTEXT   component_context;      /* Component Context */
    DECODER_CONTEXT     decoder_context;        /* Decoder Context */
    DECODER_CONTEXT     subt_decoder_context;   /* Decoder Context for subst_xconn */
    PLAYER_CONTEXT      player_context;     /* Player Context */
    RECORDER_CONTEXT    recorder_context;       /* Recorder Context */
    DEVICE_CONTEXT      device_context;     /* Device Context */
    TRANSCODER_CONTEXT  transcoder_context; /* Transcoder Context */
    INTERNAL_INFO       internal_info; /* Internal Information */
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
 * Function: APISwapContextComponents
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to swap the context components like audio/subtitles.
 *             Atleast one context shall have audio/subtitles enabled so that the swap
 *             functionality shall succeed. Also, video swap shall not be performed
 *             as part of this API.
 *
 * \param[in]  CONTEXT_ID context_a - ID of one of the contexts to be swapped.
 * \param[in]  CONTEXT_ID context_b - context to which the context_a to be swapped.
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure
 *             NOT_OK - On failure
 *
 ******************************************************************************/
STATUS APISwapContextComponents(CONTEXT_ID context_a, CONTEXT_ID context_b);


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


/******************************************************************************
 * Function: APICreateContext
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to create a new context for a given feature
 *
 *
 * \param[in] FEATURE_ID feature_id - feature for which the context is created.
 * \param[in] ULONG      reserved_1 - reserved for future use.
 * \param[out] CONTEXT_ID *context_id   - id for the context.
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure.
 *
 ******************************************************************************/
STATUS APICreateContext (FEATURE_ID feature_id, ULONG reserved_1,CONTEXT_ID *context_id);


/******************************************************************************
 * Function: APIDestroyContext
 ******************************************************************************/
 /*!
 *
 * \brief      This API is to destroy a given context
 *
 *
 * \param[in] CONTEXT_ID context_id - ID of context to be destroyed.
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure.
 *
 ******************************************************************************/
STATUS APIDestroyContext (CONTEXT_ID context_id);

/******************************************************************************
 * Function: APIContextPrioritisePipVideoPlane
 ******************************************************************************/
 /*!
 *
 * \brief      This API is used to set the zorder of pip plane over the OSD plane
 *
 * \param[in]  CONTEXT_ID context_id 	- ID of the Context.
 * \param[in]  BOOLEAN 		true or false
 *
 *
 * \return     OK/ NOT_OK/ ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIContextPrioritisePipVideoPlane (CONTEXT_ID context_id, BOOLEAN enable);


#endif
