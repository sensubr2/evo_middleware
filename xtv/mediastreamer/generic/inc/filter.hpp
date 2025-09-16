/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef FILTER_H
#define FILTER_H

/** @addtogroup filter filter
 * @{
 */
/**
 *
 * @file   filter.h
 * @author Ariel Zentner
 * @date   Mon Dec 31 10:19:30 2007
 *
 * @brief  The Filter base class include file.
 *
 *
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "destination.hpp"
#include "ms_utils.hpp"
#include "trace_association.hpp"

#ifdef __cplusplus

extern "C" {
#endif

/* project include files */
#include "ms_types.h"
#include "source.h"

#ifdef __cplusplus
}

namespace MSCPP
{

#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MS_FILTER_INVALID           XNULL
#define MS_MAX_SHARING_ITEMS        4  /*!< @brief maximum number of items that
					 can share a single filter simultaneously
					 this effects only the REMUX and TEE
					 filters at present */

#define MS_MAX_SPLICING_ITEMS       2  /*!< @brief maximum number of items that
					 can be prepared for splicing from the same
					 splicer */

/* asynchronous callback prototype */
typedef void (*FILTER_ASYNC_CALLBACK)(
    _in_ void            *p_user_data,
    _in_ MS_STATUS        result);


/**
 * @brief The various types of filter object available.
 *
 */
typedef enum _MS_FILTER_TYPE
{
    E_MS_FILTER_TYPE_UNDEFINED = 0,

    E_MS_FILTER_TYPE_REMUX,      /*!< @brief remux device */
    E_MS_FILTER_TYPE_TRANSCODER,      /*!< @brief xcode output device */
    E_MS_FILTER_TYPE_DISK_SRC,   /*!< @brief source file */
    E_MS_FILTER_TYPE_NET_SRC,    /*!< @brief network source */

    E_MS_FILTER_TYPE_TEE,        /*!< @brief stream splitter */
    E_MS_FILTER_TYPE_POSITIONER, /*!< @brief trick mode handler */
    E_MS_FILTER_TYPE_NET_TRICK,  /*!< @brief trick mode handler for client side */
    E_MS_FILTER_TYPE_SPLCPULLNTO1,   /*!< @brief smooth switcher for pull chain */
    E_MS_FILTER_TYPE_SPLCPUSH1TON,   /*!< @brief smooth "one to many" switcher for push chain */
    E_MS_FILTER_TYPE_SPLCPUSHNTO1,   /*!< @brief smooth "many to one" switcher for push chain */
    E_MS_FILTER_TYPE_PUSH2PULL,  /*!< @brief convert push src to pull src */
    E_MS_FILTER_TYPE_BUFFERPUMP,     /*!< @brief convert pull src to push src */

    E_MS_FILTER_TYPE_DEMUXINP,   /*!< @brief demux input device */
    E_MS_FILTER_TYPE_SECURITY,   /*!< @brief synchronises the stream with MD range */
    E_MS_FILTER_TYPE_POSITION_TRACKER, /*!< @brief replace security filter in project that the CA are not NDS*/
    E_MS_FILTER_TYPE_CAMM_SECURITY,   /*!< @brief synchronises the stream with MD getKPs API */
    E_MS_FILTER_TYPE_VOD_SECURITY,   /*!< @brief synchronises the stream with verifier VOD */
    E_MS_FILTER_TYPE_DISK_DEST,  /*!< @brief destination file */
    E_MS_FILTER_TYPE_NET_DEST,   /*!< @brief network destination */
    E_MS_FILTER_TYPE_DISPLAY,        /*!< @brief responsible of all devices responsible for
				       streaming to the display starting from the demux
				       input buffer */
    E_MS_FILTER_TYPE_PACER,  /*!< @brief Paces the streaming. Used during playback to network */
    E_MS_FILTER_TYPE_PULL_PACER, /*!< @brief Paces pull chain streaming. */
    E_MS_FILTER_TYPE_FT_SRC,   /*!< @brief source remote file */
    E_MS_FILTER_TYPE_DIAGNOSTIC,  /*!< @brief diagnostic filter  */
    E_MS_FILTER_TYPE_BUFF_DEST, /*!< @brief destenation buffer */
    E_MS_FILTER_TYPE_PULL_NET_SRC,    /*!< @brief pull network source */
    E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC,    /*!< @brief pull horizontal network source */
    E_MS_FILTER_TYPE_REPEATER,  /*!< @brief Repeats part of the stream in a cycle. Used during playback from horizontal */
    E_MS_FILTER_TYPE_ABRSRC_ASYNC,  /*!< @brief managing the data streaming form the network through ABR lib to the destination, used for adaptive_bitrate_live and adaptive bitrate recording */
    E_MS_FILTER_TYPE_ABRSRC_SYNC,
    E_MS_FILTER_TYPE_BDL,
    E_MS_FILTER_TYPE_ESP,  /*!< @brief ES Processor device handler (Splicing/Dynamic) */
    E_MS_FILTER_TYPE_INJECTION_LIMITER, /*!< @brief Flow control for injection to the CDI rate buffers (used in Dynamic) */
    E_MS_FILTER_TYPE_UC_PARSER, /*!< @brief reads from AVCU interface */
    E_MS_FILTER_TYPE_DECODER_WRITER, /*!< @brief write to a "general" CDI decoder */
    E_MS_FILTER_TYPE_HUB,           /*!< @brief stream hubbing - "one to many" push filter */
    E_MS_FILTER_TYPE_INDEXING_SYNC,
    E_MS_FILTER_TYPE_STREAMING_SYNC,
    E_MS_FILTER_TYPE_DECODER_SYNC,  /*!< @brief sync between decoder start and first read  */
    E_MS_FILTER_TYPE_DRM_PUSH_FILTER,  /*!< @brief drm push filter */
    E_MS_FILTER_TYPE_DRM_PULL_FILTER,  /*!< @brief drm pull filter */
    E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER,/*!< @brief drm license store push filter - interact with MSM indexer */
    E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER,/*!< @brief drm license mgr pull filter - interact with MSM indexer */
    E_MS_FILTER_TYPE_DTT,
    E_MS_FILTER_TYPE_BLOB_INJECTOR,
    E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC, 
    E_MS_FILTER_TYPE_SOFT_RASP,
    E_MS_FILTER_TYPE_PMTINJECTOR,
    E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER,
    E_MS_FILTER_TYPE_SW_DEMUX_RESTAMP_FILTER, /*!< @brief performs PTS restamping and demuxing of TS into PES data */
    E_MS_FILTER_TYPE_SW_TSP_FILTER, /*!< @brief performs read ts packets from remux ouput buffer and inject into chunk input buffer */
    E_MS_FILTER_TYPE_USB_CAM,
    E_MS_FILTER_TYPE_LAST
} MS_FILTER_TYPE;

/**
 * @brief Types of filters that can be attached. Used for <i>double-dispatch</i>.
 */
typedef enum ATTACH_FILTER_TYPE_
{
    E_ATTACH_SOURCE_FILTER,
    E_ATTACH_DEST_FILTER,
    E_ATTACH_SOURCE_PULL,
    E_ATTACH_DEST_PULL,
    E_ATTACH_SOURCE_PUSH,
    E_ATTACH_DEST_PUSH,
    E_ATTACH_COPIER
}ATTACH_FILTER_TYPE;

/**
 * @brief types of commands that can be sent through the chain.
 */
typedef enum _CMD_TYPE
{
    E_CMD_TYPE_INVALID,
    E_CMD_TYPE_SOURCE,
    E_CMD_TYPE_DEST,
    E_CMD_TYPE_LAST
} CMD_TYPE;

/**
 * @brief dedicates a multiple purpose filter to a specific use
 */
typedef enum _FILTER_ROLE
{
    E_FILTER_ROLE_UNDEF,
    E_FILTER_ROLE_DEFAULT,
    E_FILTER_ROLE_VIDEO_DECODER_WRITER, /* applies to decoder writer. Dedicates the filter to video decoder.*/
    E_FILTER_ROLE_AUDIO_DECODER_WRITER, /* applies to decoder writer. Dedicates the filter to audio decoder.*/
    E_FILTER_ROLE_SUBTITLES_DECODER_WRITER, /* applies to decoder writer. Dedicates the filter to subtitles decoder.*/
    E_FILTER_ROLE_VIDEO_BUFFER_PUMP, /* applies to a buffer pump filter. Dedicates the filter to video. */
    E_FILTER_ROLE_AUDIO_BUFFER_PUMP, /* applies to a buffer pump filter. Dedicates the filter to audio. */
    E_FILTER_ROLE_SUBTITLES_BUFFER_PUMP, /* applies to a buffer pump filter. Dedicates the filter to subtitles. */
    E_FILTER_ROLE_LAST
} FILTER_ROLE;

/**
 * @brief the body of commands, @sa CMD_TYPE
 */
typedef struct _CMD
{
    CMD_TYPE type;
    union
    {
	SRC_CMD  src_cmd;
	DEST_CMD dest_cmd;
    } data;
} CMD;


typedef enum _FILTER_GET_POSITION_DATA_TYPE
{
    E_FILTER_GET_POSITION_DATA_TYPE_INVALID,
    E_FILTER_GET_POSITION_DATA_TYPE_PTS,
    E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER,
    E_FILTER_GET_POSITION_DATA_TYPE_TIME,
    E_FILTER_GET_POSITION_DATA_TYPE_LAST

} FILTER_GET_POSITION_DATA_TYPE;

typedef struct _FILTER_GET_POSITION_DATA
{
    FILTER_GET_POSITION_DATA_TYPE type;
    union
    {
 	XI64 packet_number;
 	XI64 time;
 	XI64 pts; 
    } u;
} FILTER_GET_POSITION_DATA;

typedef void (*FILTER_GET_POSITION_CALLBACK)(_in_ void                    *p_user_data,
					     _in_ XBOOL                    has_advanced,
					     _in_ FILTER_GET_POSITION_DATA data,
					     _in_ MS_STATUS                ms_status);

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/
#ifdef __cplusplus

/**
 * @brief The Filter Object
 */

class MS_FILTER : public TRACE_ASSOCIATION, private virtual NonCopyable
{
public:
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type,
			      _in_ void                 *p_other) = 0;
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type) = 0;
    MS_FILTER(TRACE_ASSOCIATION *p_parent);
    virtual ~MS_FILTER() {};
    MS_FILTER_TYPE GetType();
    uint32_t GetNumItemRefs();
    void     IncrementRefCount();
    void     DecrementRefCount();
    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item) = 0;
    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item) = 0;
    virtual void Command(_in_ CMD          *p_cmd) {};
    virtual void GetPosition(_in_ GET_POSITION_METHOD           method,
			     _in_ FILTER_GET_POSITION_CALLBACK  callback,
			     _in_ void                         *p_user_data){};

    static const char * TypeToString(_in_ MS_FILTER_TYPE type);
    
protected:
    /** 
     * @brief Stores the given callback and the user data
     * The callback will be raised when the concrete filter
     * finished an asynchronous call.
     * 
     * @param callback The callback 
     * @param p_user_data The user data to raise with the callback
     *
     * @sa RaiseAsyncCallback
     */
    void StoreAsyncCallback(
	_in_ FILTER_ASYNC_CALLBACK  callback,
	_in_ void                  *p_user_data);
    
    /** 
     * @brief Calls the stored callback with the given result
     * @pre StoreAsyncCallback was called
     * 
     * @param result The results of the asynchronous call
     * 
     * @sa StoreAsyncCallback
     */
    void RaiseAsyncCallback(MS_STATUS result);	
    
    MS_FILTER_TYPE            m_type; /*!< @brief type of filter */
    XUCHAR                    m_num_items;  /*!< @brief num items referencing
					      this filter */

    FILTER_ASYNC_CALLBACK  m_async_callback;
    void                  *m_p_async_callback_user_data;



};
};
#endif // cpp

#endif /* FILTER_H */
