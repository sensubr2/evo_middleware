/*
  Copyright (c) NDS Limited 2010
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef AVCU_API_H_
#define AVCU_API_H_

#ifdef AVCU_STANDALONE
#include "avcu_wrapper.h"
#else
#include "system_common.h"
#endif
#include "nds/xstd.h"


#define AVCU_API_LANG_CODE_SIZE		     		4U
#define AVCU_API_MAX_ES_IN_STREAM		     	32U

/** @brief stream ID */
typedef uint32_t		AVCU_API_STREAM_ID;
#define AVCU_API_STREAM_ID_ILLEGAL 				(0xFFFFFFFFU)	/*!< @brief Illegal stream id. */

/** @brief Handle to the context */
typedef uint32_t		AVCU_API_CONTEXT_HANDLE;
#define AVCU_API_CONTEXT_HANDLE_ILLEGAL         (0xFFFFFFFFU)	/*!< @brief Illegal handle. */

/* Time stamp is in milil seconds */
typedef uint32_t		AVCU_API_TIME_STAMP;
#define AVCU_API_TIME_STAMP_ILLEGAL         	(0xFFFFFFFFU)	/*!< @brief Illegal timestamp. */

typedef int32_t			AVCU_API_TIME_OFFSET;

/** @brief Default frame rate */
#define AVCU_API_FRAME_RATE_INVALID              (float)0.0

/** @brief Content capabilities */
typedef uint32_t		AVCU_API_CONTEXT_CAPS ;
#define AVCU_API_CONTEXT_CAPS_CONTAINER_NONE		 		 0U
#define AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK		 		 1U
#define AVCU_API_CONTEXT_CAPS_HTTP_RANGE					((uint32_t)1 << 1)
#define AVCU_API_CONTEXT_CAPS_HTTP_TIME_RANGE				((uint32_t)1 << 2)
#define AVCU_API_CONTEXT_CAPS_HTTP_STALL					((uint32_t)1 << 3U)

#define AVCU_API_CONTEXT_CAPS_TM_PAUSE						((uint32_t)1 << 18)
#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_SLOW				((uint32_t)1 << 19)
#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X_SMOOTH		((uint32_t)1 << 20)
#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X		    ((uint32_t)1 << 21)

#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED	    ((uint32_t)1 << 25)

#define	AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED		((uint32_t)1 << 31)


#define AVCU_API_ID	(1) /*!< @brief File id for avcu_api.h for creating specific statuses */

/** Error status definitions for entire AVCU components. Values are explicit and
in hexadecimal for easy reference when appear in DIAG traces. */
#ifndef AVCU_COMP_ID
#define AVCU_COMP_ID (100U)
#endif
#define AVCU_ERR_STAT(val, severity) (SYSTEM_MAKE_COMPONENT_STATUS(AVCU_COMP_ID, AVCU_API_ID, (severity), (val))) /*!< @brief RMF return status values */

/** @brief AVCU_API success return values. */
#define AVCU_API_STATUS_OK				(SYSTEM_MAKE_COMPONENT_STATUS(AVCU_COMP_ID, AVCU_API_ID, SEVERITY_NONE,0))
/** @brief AVCU_API failure return values. */
#define AVCU_API_STATUS_OPEN_FILE_FAILURE	AVCU_ERR_STAT(0x1U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_FAILURE				AVCU_ERR_STAT(0x2U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_IO_ERROR			AVCU_ERR_STAT(0x3U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OS_FAILURE			AVCU_ERR_STAT(0x4U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NO_AVAIL_MEM		AVCU_ERR_STAT(0x5U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NO_AVAIL_CONTEXT	AVCU_ERR_STAT(0x6U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_ILLEGAL_PARAMETER	AVCU_ERR_STAT(0x7U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NO_STREAM_SELECTED	AVCU_ERR_STAT(0x8U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_EOF_REACHED			AVCU_ERR_STAT(0x9U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_READ_WHILE_STALLED	AVCU_ERR_STAT(0xAU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NOT_SUPPORTED		AVCU_ERR_STAT(0xBU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OS_TIMEOUT			AVCU_ERR_STAT(0xCU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_INVALID_URL			AVCU_ERR_STAT(0xDU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OPERATION_HALTED	AVCU_ERR_STAT(0xEU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OBJECT_REDIRECTED	AVCU_ERR_STAT(0xFU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_ACCESS_FORBIDDEN	AVCU_ERR_STAT(0x10U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONTENT_NOT_FOUND	AVCU_ERR_STAT(0x11U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONTENT_GONE		AVCU_ERR_STAT(0x12U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_SERVER_ERROR		AVCU_ERR_STAT(0x13U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_IP_NETWORK_DOWN		AVCU_ERR_STAT(0x14U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONNECTION_ERROR	AVCU_ERR_STAT(0x15U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NAME_LOOKUP_FAILED	AVCU_ERR_STAT(0x16U, SEVERITY_SEVERE)

/** @brief Stream types */
typedef enum AVCU_API_STREAM_TYPE_Tag
{
	AVCU_API_STREAM_TYPE_UNDEF    = 0U,
	AVCU_API_STREAM_TYPE_VIDEO    = 1U,		/*!< @brief video stream type */
	AVCU_API_STREAM_TYPE_AUDIO    = 2U,		/*!< @brief audio stream type */
	AVCU_API_STREAM_TYPE_SUBTITLE = 4U,		/*!< @brief subtitles stream type */
	AVCU_API_STREAM_TYPE_LAST	  = 5U
}AVCU_API_STREAM_TYPE;

/** @brief coding types */
typedef enum AVCU_API_STREAM_ENCODING_TYPE_Tag
{
	AVCU_API_STREAM_ENCODING_TYPE_UNDEF 		= 0,
	AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1		= 1,	/*!< @brief MPEG1 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2		= 2,	/*!< @brief MPEG2 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_AVC			= 3,	/*!< @brief AVC encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_VC1			= 4,	/*!< @brief VC1 encoding type*/
	AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP		= 5,	/*!< @brief VC1 AP encoding type*/
	AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2		= 6,	/*!< @brief MPEG4 Part 2 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V1	= 7,	/*!< @brief Microsoft MPEG4 V1 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V2	= 8,	/*!< @brief Microsoft MPEG4 V2 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V3	= 9,	/*!< @brief Microsoft MPEG4 V3 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV1		= 10,	/*!< @brief Microsoft WMV1 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV2		= 11,	/*!< @brief Microsoft WMV2 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V1	= 12,	/*!< @brief Sorenson V1 encoding type */
	AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V3	= 13,	/*!< @brief Sorenson V3 encoding type */

	AVCU_API_STREAM_ENCODING_TYPE_A_MP1 		= 0x100,
	AVCU_API_STREAM_ENCODING_TYPE_A_MP2 		= 0x101,
	AVCU_API_STREAM_ENCODING_TYPE_A_MP3			= 0x102,
	AVCU_API_STREAM_ENCODING_TYPE_A_AAC			= 0x103,
	AVCU_API_STREAM_ENCODING_TYPE_A_AC3			= 0x104,
	AVCU_API_STREAM_ENCODING_TYPE_A_EAC3		= 0x105,
	AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1		= 0x106,
	AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2		= 0x107,
	AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO		= 0x108,
	AVCU_API_STREAM_ENCODING_TYPE_A_WMA_LOSSLESS= 0x109,
	AVCU_API_STREAM_ENCODING_TYPE_A_PCM			= 0x110,

	AVCU_API_STREAM_ENCODING_TYPE_S_DVD_SUBTITLE= 0x200,
	AVCU_API_STREAM_ENCODING_TYPE_S_DVB_SUBTITLE= 0x201,
	AVCU_API_STREAM_ENCODING_TYPE_S_TEXT		= 0x202,
	AVCU_API_STREAM_ENCODING_TYPE_S_XSUB		= 0x203,
	AVCU_API_STREAM_ENCODING_TYPE_S_SSA			= 0x204,
	AVCU_API_STREAM_ENCODING_TYPE_S_MOV_TEXT	= 0x205,
	AVCU_API_STREAM_ENCODING_TYPE_S_HDMV_PGS_SUBTITLE = 0x206,
	AVCU_API_STREAM_ENCODING_TYPE_S_DVB_TELETEXT= 0x207,
	AVCU_API_STREAM_ENCODING_TYPE_S_SRT			= 0x208,

	AVCU_API_STREAM_ENCODING_TYPE_LAST			= 0x209
}AVCU_API_STREAM_ENCODING_TYPE;


typedef enum AVCU_API_PCM_ENDIAN_Tag
{
	AVCU_API_PCM_ENDIAN_BIG,
	AVCU_API_PCM_ENDIAN_LITTLE,
	AVCU_API_PCM_ENDIAN_NEUTRAL /* used for uint8_t / int8_t */
}AVCU_API_PCM_ENDIAN;


typedef enum AVCU_API_PCM_SIGN_Tag
{
	AVCU_API_PCM_SIGN_SIGNED,
	AVCU_API_PCM_SIGN_UNSIGNED,
	AVCU_API_PCM_SIGN_FLOAT
}AVCU_API_PCM_SIGN;

typedef void* AVCU_API_PARAM_USER_DATA;
typedef xint64_t AVCU_API_PARAM_FILE_SIZE;
typedef uint32_t AVCU_API_PARAM_FILE_DURATION;
typedef char* AVCU_API_PARAM_DLNA_PCM_MIME_TYPE;
typedef char* AVCU_API_PARAM_DLNA_ADDITIONAL_INFO;
typedef void(*AVCU_API_PARAM_ERROR_NOTIFY_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status);

/** @brief  structure representing the parameters bag */ 

typedef struct AVCU_API_PARAM_BAG_Tag
{
	AVCU_API_PARAM_USER_DATA				user_data;
	AVCU_API_PARAM_FILE_SIZE				file_size;
	AVCU_API_PARAM_FILE_DURATION			file_duration;
	AVCU_API_PARAM_DLNA_PCM_MIME_TYPE		dlna_pcm_mime_type;
	AVCU_API_PARAM_DLNA_ADDITIONAL_INFO		dlna_additional_info;

	AVCU_API_PARAM_ERROR_NOTIFY_FUNC		error_notify_func;
}AVCU_API_PARAM_BAG;

/** @brief A structure representing the elementary stream parameters */
typedef struct AVCU_API_ES_PARAMS_Tag
{
	AVCU_API_STREAM_ID				streamId;							/*!< @brief stream id */
	AVCU_API_STREAM_TYPE			streamType;							/*!< @brief stream type */
	AVCU_API_STREAM_ENCODING_TYPE	encodingType;						/*!< @brief encoding type */
	char 							language[AVCU_API_LANG_CODE_SIZE]; 	/*!< @brief ISO 639-2/B 3-letter language code followed by NULL (empty string if undefined) */

	/* audio / video params */
	uint32_t						extraDataSize;						/*!< @brief extradata size */
	void							*pExtraData;						/*!< @brief pointer to extradata */
	float							frame_rate;

	/* video params */
	uint16_t						width;								/*!< @brief width */
	uint16_t						height;								/*!< @brief height */

	/* audio params */
	AVCU_API_PCM_SIGN				sign;
	AVCU_API_PCM_ENDIAN				endian;
	uint32_t						sample_rate;
	uint32_t						sample_size;
	uint32_t						channels_num;
}AVCU_API_ES_PARAMS;

/** @brief A structure representing the stream info */
typedef struct AVCU_API_STREAM_INFO_Tag
{
	AVCU_API_CONTEXT_CAPS       contextCaps;
	uint32_t					esNumber;							/*!< @brief number of elementary streams */
	AVCU_API_ES_PARAMS			esArray[AVCU_API_MAX_ES_IN_STREAM];	/*!< @brief array of elementary streams */
}AVCU_API_STREAM_INFO;

/** @brief A structure representing a frame in a stream */
typedef struct AVCU_API_FRAME_Tag
{
	AVCU_API_STREAM_ID		streamId;		/*!< @brief the stream id to which the frame belongs */
	AVCU_API_TIME_STAMP		timePosition;	/*!< @brief Position in stream - in milli seconds */
	void				   	*pBuffer;		/*!< @brief buffer that contains the frame row data */
	uint32_t				bufferSize;		/*!< @brief the frame row data buffer size */

	uint8_t					is_timeposition_accurate; /*!< @brief indicates if frame time position is accurate */
}AVCU_API_FRAME;

/** @brief A structure representing the triplet selected streams. Each of the streams can be AVCU_STREAM_ID_ILLEGAL, 
*  	meaning that there is no such stream type in the selection. */
typedef struct AVCU_API_SELECTED_STREAM_Tag
{
	AVCU_API_STREAM_ID audioStreamId;			/*!< @brief the selected audio stream id */
	AVCU_API_STREAM_ID videoStreamId;			/*!< @brief the selected video stream id */
	AVCU_API_STREAM_ID subtitleStreamId;		/*!< @brief the selected subtitles stream id */
} AVCU_API_SELECTED_STREAM;

/**  @brief Initialize the interface.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred
 */
SYSTEM_STATUS	AVCU_API_Init(void);


/**  @brief Terminate the interface.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS	AVCU_API_Term(void);


/**  @brief Create a AVCU context 
 *  @param[in] source the source of the content. can be url or file path
 *  @param[in] param_bag optional, can be set to NULL if not required
 *  @param[out] pContextHandle handle to the new context
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS	AVCU_API_CreateContext(const char *source, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE *pContextHandle);


/**  @brief Stall a AVCU context, notify that context will stop reading
 *  @param[in] contextHandle handle to the context to stall
 *  @param[in] enable 	boolean indicating if stalling enabled or disabled
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 		   AVCU_API_STATUS_NOT_SUPPORTED will return in case context can't be stalled (range not supported, thus pause functionality is illegal)
 */
SYSTEM_STATUS AVCU_API_StallContext(AVCU_API_CONTEXT_HANDLE contextHandle, uint8_t enable);


/**  @brief Halt a AVCU context. Calling this function ensures that if operation is in progress, it will exit and return.
 *              NOTES : 1. This function is NOT a long operation, and will return immediately
                        2. Once this function has been called for enabling halt mechanism, it must be called for disabling
                        	BEFORE resume seek/read operations
 *  @param[in] contextHandle handle to the context to halt
 *  @param[in] enable 	boolean indicating if halt mechanism enabled or disabled
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_HaltContext(AVCU_API_CONTEXT_HANDLE contextHandle, uint8_t enable);


/**  @brief Destroy a AVCU context 
 *  @param[in] contextHandle handle to the context to destroy
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 *
 *  In case the last frame is still opened, AVCU_API_DestroyContext() frees it.
 */
SYSTEM_STATUS	AVCU_API_DestroyContext(AVCU_API_CONTEXT_HANDLE contextHandle);


/**  @brief Read the stream info from a previously opened context. 
 *  @param[in] contextHandle handle to the context to read the stream info from. 
 *  @param[out] ppStreamInfo pointer to the stream info. 
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 *  
 *  @pre  function AVCU_CreateContext has been called.
 *  @post ppStreamInfo has to be freed using AVCU_API_FreeStreamInfo()
 */
SYSTEM_STATUS	AVCU_API_ReadStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO **ppStreamInfo);


/**  @brief Release the stream info.
 *  @param[in] contextHandle handle to the context. 
 *  @param[in] pStreamInfo pointer to the stream info to release.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS	AVCU_API_FreeStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO *pStreamInfo);

/**  @brief Select a stream info from a previously opened context. 
 *  @param[in] contextHandle handle to the context. 
 *  @param[in] pSelectedStreams pointer to the selected streams
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS	AVCU_API_SelectStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, const AVCU_API_SELECTED_STREAM *pSelectedStreams);

/**  @brief Get the data of the current read frame ( which will be one of the previously selected streams) 
 *  @param[in] contextHandle handle to the context 
 *  @param[out] pFrame pointer to frame to be read.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 *  
 *  @pre  function AVCU_SelectStreamInfo has been called.
 *
 *  The function can be called an unlimited amount of time to retrieve the current frame info, until the next call of 
 *  AVCU_API_AdvanceFrame()
 */
SYSTEM_STATUS	AVCU_API_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_FRAME *pFrame);

/**  @brief Advance to the next frame, after freeing the previously (potentially) opened frame.
 *  @param[in] contextHandle handle to the context. 
 *  @param[in] pFrame pointer to frame to free.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS	AVCU_API_AdvanceFrame(AVCU_API_CONTEXT_HANDLE contextHandle);

/**  @brief Seek to the given timestamp. 
 *  @param[in] contextHandle handle to the context. 
 *  @param[in] position position to seek to, relative to the video stream
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS	AVCU_API_Seek(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP position);

/**  @brief Seek to the given timestamp.
 *  @param[in] contextHandle 	handle to the context.
 *  @param[in] StreamId			The ES to bet with this offset
 *  @param[in] offset			Offset (in ms) to set the ES with. Signed.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS	AVCU_API_SetStreamOffset(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_ID StreamId, AVCU_API_TIME_OFFSET offset);

/**  @brief Get sample duration for the given handle. 
 *  @param[in] contextHandle handle to the context. 
 *  @param[out] p_duration pointer hold the duration in milli seconds
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_GetDuration(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP *p_duration);

/**  @brief Initialise a parameter Bag 
  *  @param[out] pBag parameter bag 
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Initialize the parameter bag
  */
SYSTEM_STATUS AVCU_API_InitParameterBag(AVCU_API_PARAM_BAG *p_bag);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_DLNA_PCM_MIME_TYPE within a parameter Bag 
  *  @param[in] pBag parameter bag to modify
  *  @param[in] p_dlna_pcm_mime parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_DLNA_PCM_MIME_TYPE parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagPcmMimeType(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_PCM_MIME_TYPE	*p_dlna_pcm_mime_type);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_DLNA_ADDITIONAL_INFO within a parameter Bag 
  *  @param[in] pBag parameter bag to modify
  *  @param[in] p_dlna_additional_info parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_DLNA_ADDITIONAL_INFO parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagAdditionalInfo(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_ADDITIONAL_INFO *p_dlna_additional_info);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_USER_DATA within a parameter Bag 
  *  @param[in] pBag parameter bag to modify
  *  @param[in] user_data parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_DLNA_ADDITIONAL_INFO parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagUserData(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_USER_DATA user_data);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_ERROR_NOTIFY_FUNC within a parameter Bag 
  *  @param[in] pBag parameter bag to modify
  *  @param[in] error_notify_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_ERROR_NOTIFY_FUNC parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagErrNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ERROR_NOTIFY_FUNC error_notify_func);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_FILE_SIZE within a parameter Bag 
  *  @param[in] pBag parameter bag to modify
  *  @param[in] file_size to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_FILE_SIZE parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagFileSize(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_SIZE file_size);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_FILE_DURATION within a parameter Bag 
  *  @param[in] pBag parameter bag to modify
  *  @param[in] file_duration file to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_FILE_DURATION parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagFileDuration(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_DURATION file_duration);
#endif
