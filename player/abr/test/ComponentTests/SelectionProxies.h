/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef SELECTION_PROXIES
#define SELECTION_PROXIES

#include "ProxyDefinitions.h"

namespace abr {

    class filterChannelCallbackProxy : public RefreshSubchannelsProxy {
    public:
        enum FilterMode { FILTER_LOWEST_ONLY, FILTER_HIGHEST_ONLY, FILTER_NONE, FILTER_ALL };

        filterChannelCallbackProxy();
        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs);
        bool waitUntilFilterIsDone(int timeout);
        void changeFilterMode(FilterMode newMode);
        void automaticallyChangeFilterMode(FilterMode newMode);
        void getSubchannelsSelected(porting::vector<ABR_SUBCHANNEL_DETAIL>& selectedSubchannels);
    private:
        porting::condition m_condFilterIsDone;
        porting::mutex m_lockFilterIsDone;
        bool m_filterIsDone;
        FilterMode m_filterMode;
        bool m_hasPendingFilterMode;
        FilterMode m_nextFilterMode;
        porting::vector<ABR_SUBCHANNEL_DETAIL> m_subchannelsSelected;
    };

    class SeekCompleteProxy : public HandleSeekCompleteProxy {
    public:
        SeekCompleteProxy();
        void execute(ABR_SESSION session, const ABR_SEEK_BOUNDARY_CLIPPING clipping, const DurationMs attainedSeekPosition);
        ABR_SEEK_BOUNDARY_CLIPPING m_clipping;
        DurationMs m_attainedSeekPosition;
    };

    class SelectStreamsBlocker : public RefreshStreamsProxy {
    public:
        SelectStreamsBlocker();

        void execute(ABR_SESSION session, ABR_STREAM_DETAIL *streams, const int noOfStreams);
        void allowStreamsToBeSelected(bool allow = true);

    private:
        bool m_selectStreams;
    };

}


#endif // SELECTION_PROXIES
