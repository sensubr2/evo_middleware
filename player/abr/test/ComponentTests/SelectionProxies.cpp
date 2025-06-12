#include "SelectionProxies.h"

namespace abr {

// -----------------------------filterChannelCallbackProxy-----------------------------

filterChannelCallbackProxy::filterChannelCallbackProxy()
    : m_filterIsDone(false)
    , m_filterMode(FILTER_LOWEST_ONLY)
    , m_hasPendingFilterMode(false)
    , m_nextFilterMode(FILTER_LOWEST_ONLY)
{
}

void filterChannelCallbackProxy::execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
    for (int counter = 0; counter < noOfSubchans; ++counter) {
        LOG_MESSAGE("bitrate " + porting::lexical_cast<porting::string>(subchannels[counter]._bitrate) + " is a subchannel option.");
    }
    m_subchannelsSelected.clear();
    porting::mutex::scoped_lock l(m_lockFilterIsDone);
    switch (m_filterMode)
    {
    case FILTER_LOWEST_ONLY: // filter higher subchannels
    {
        unsigned long bitrate = (noOfSubchans > 0 ? subchannels[0]._bitrate : 0);
        int lowestSubchannel = -1;
        for (int i = 0; i < noOfSubchans; ++i) {
            if (subchannels[i]._bitrate <= bitrate) {
                bitrate = subchannels[i]._bitrate;
                lowestSubchannel = i;
            }
        }
        LOG_MESSAGE("Only allow bitrate " + porting::lexical_cast<porting::string>(bitrate));
        for (int i = 0; i < noOfSubchans; ++i) {
            subchannels[i]._canBeSelected = IGNORE_SUBCHANNEL;
            if (i == lowestSubchannel) {
                subchannels[i]._canBeSelected = USE_SUBCHANNEL;
                m_subchannelsSelected.push_back(subchannels[i]);
            }
        }
    }
    break;
    case FILTER_HIGHEST_ONLY: // filter lower subchannels
    {
        unsigned long bitrate = (noOfSubchans > 0 ? subchannels[0]._bitrate : 0);
        int highestSubchannel = -1;
        for (int i = 0; i < noOfSubchans; ++i) {
            if (subchannels[i]._bitrate >= bitrate) {
                bitrate = subchannels[i]._bitrate;
                highestSubchannel = i;
            }
        }
        LOG_MESSAGE("Only allow bitrate " + porting::lexical_cast<porting::string>(bitrate));
        for (int i = 0; i < noOfSubchans; ++i) {
            subchannels[i]._canBeSelected = IGNORE_SUBCHANNEL;
            if (i == highestSubchannel) {
                subchannels[i]._canBeSelected = USE_SUBCHANNEL;
                m_subchannelsSelected.push_back(subchannels[i]);
            }
        }
    }
    break;
    case FILTER_NONE: // Don't select any subchannels
    {
        LOG_MESSAGE("Not allowing any sub-channels");
        for (int i = 0; i < noOfSubchans; ++i) {
            subchannels[i]._canBeSelected = IGNORE_SUBCHANNEL;
        }
    }
    default: // let everything through
        LOG_MESSAGE("Allow any bitrate");
        for (int i = 0; i < noOfSubchans; ++i) {
            m_subchannelsSelected.push_back(subchannels[i]);
        }
        break;
    }
    if (m_hasPendingFilterMode) {
        m_filterMode = m_nextFilterMode;
        m_hasPendingFilterMode = false;
    }
    m_filterIsDone = true;
    m_condFilterIsDone.notify_one();
}

bool filterChannelCallbackProxy::waitUntilFilterIsDone(int timeout) {
    porting::mutex::scoped_lock l(m_lockFilterIsDone);
    return m_condFilterIsDone.timed_wait(l, porting::milliseconds(timeout), porting::make_until_true(m_filterIsDone));
}

void filterChannelCallbackProxy::changeFilterMode(FilterMode newMode) {
    porting::mutex::scoped_lock l(m_lockFilterIsDone);
    m_filterIsDone = false;
    m_filterMode = newMode;
    m_hasPendingFilterMode = false;
}

void filterChannelCallbackProxy::automaticallyChangeFilterMode(FilterMode newMode) {
    porting::mutex::scoped_lock l(m_lockFilterIsDone);
    m_nextFilterMode = newMode;
    m_hasPendingFilterMode = true;
}

void filterChannelCallbackProxy::getSubchannelsSelected(porting::vector<ABR_SUBCHANNEL_DETAIL>& selectedSubchannels) {
    selectedSubchannels = m_subchannelsSelected;
}


// -----------------------------SeekCompleteProxy-----------------------------

SeekCompleteProxy::SeekCompleteProxy()
{}

void SeekCompleteProxy::execute(ABR_SESSION session, const ABR_SEEK_BOUNDARY_CLIPPING clipping, const DurationMs attainedSeekPosition) {
    m_clipping = clipping;
    m_attainedSeekPosition = attainedSeekPosition;
}

// -----------------------------SelectStreamsBlocker-----------------------------

SelectStreamsBlocker::SelectStreamsBlocker()
    : m_selectStreams(false) {
}

void SelectStreamsBlocker::execute(ABR_SESSION session, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    if (!m_selectStreams) {
        for (int i = 0; i < noOfStreams; ++i) {
            streams[i]._isSelected = IGNORE_STREAM;
        }
    }
}

void SelectStreamsBlocker::allowStreamsToBeSelected(bool allow) {
    m_selectStreams = allow;
}

} // abr
