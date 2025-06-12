/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef PROXY_DEFINITIONS
#define PROXY_DEFINITIONS

#include "Frameworks/CallbackProxy.h"

namespace abr {

    // CallbackProxy types used in ComponentTests
    typedef CallbackProxy1<ABR_START_OF_CONTENT, ABR_SESSION> StartOfContentProxy;
    typedef CallbackProxy1<ABR_END_OF_CONTENT, ABR_SESSION> EndOfContentProxy;
    typedef CallbackProxy1<ABR_FLUSH_COMPLETE_NOTIFICATION, ABR_SESSION> FlushCompleteNotificationProxy;
    typedef CallbackProxy1<ABR_END_OF_CHUNK, ABR_SESSION> EndOfChunkProxy;

    typedef CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*> ExposeStatsProxy;
    typedef CallbackProxy2<ABR_STATUS_CATCHER, ABR_SESSION, const ABR_STATUS> StatusCatcherProxy;
    typedef CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO *> StartOfAssetDownloadProxy;
    typedef CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> StartOfChunkProxy;
    typedef CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> HandlePesProxy;
    typedef CallbackProxy2<ABR_RENDER_DATA, ABR_SESSION, const ABR_RENDER_TYPE> RenderDataProxy;
    typedef CallbackProxy2<ABR_REVIEW_BUFFER_EXPIRING, ABR_SESSION, const unsigned long> ReviewBufferExpiringProxy;
    typedef CallbackProxy2<void(*)(ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY*), ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY*> FreeDownloadObjectProxy;
#ifdef ABR_USE_STREAM_FLAGS
    typedef CallbackProxy3<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const, const unsigned int> HandleAllPESProxy;
#else
    typedef CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> HandleAllPESProxy;
#endif

    typedef CallbackProxy3<ABR_SEEK_COMPLETE, ABR_SESSION, const ABR_SEEK_BOUNDARY_CLIPPING, const DurationMs> HandleSeekCompleteProxy;
    typedef CallbackProxy3<ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, ABR_SESSION, const ABR_DELIVERY_MODE, const ABR_DELIVERY_MODE> DeliveryModeChangeCompleteNotificationProxy;
    typedef CallbackProxy3<ABR_REFRESH_STREAMS, ABR_SESSION, ABR_STREAM_DETAIL *, const int> RefreshStreamsProxy;
#ifdef ABR_USE_STREAM_FLAGS
    typedef CallbackProxy4<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long, unsigned int> HandleDataProxy;
#else
    typedef CallbackProxy3<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long> HandleDataProxy;
#endif

    typedef CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long> RefreshSubchannelsProxy;
    typedef CallbackProxy4<ABR_STREAMING_READY, ABR_SESSION, const ABR_CHUNK_INFO * const, const int, const int> StreamingReadyProxy;
    typedef CallbackProxy4<ABR_HANDLE_DEMUX_READY, ABR_SESSION, const ABR_H264_NAL *const, const unsigned long, const ABR_AUDIO_SPECIFIC_CONFIG *const> HandleReadyProxy;


}

#endif // !PROXY_DEFINITIONS
