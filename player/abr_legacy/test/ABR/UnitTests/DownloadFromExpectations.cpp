/*
 * Copyright (c) 2013: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: DownloadFromExpectations.cpp 9995 2014-07-23 09:48:57Z casadoma $
 */

#include "gtest/gtest.h"
#include "DownloadFromExpectations.h"
#include "DeliveryMode.h"

#ifdef ABR_NO_STL
std::ostream &operator <<(std::ostream& os, const abr::porting::string& val) {
  os << val.c_str();
  return os;
}
#endif

#define FAIL_NO_RETURN() GTEST_MESSAGE_("Failure", ::testing::TestPartResult::kFatalFailure)

namespace abr {
namespace mocks {

RepresentativeSegmentData::RepresentativeSegmentData(const BitsPerSecond dataRate, const DurationMs duration) 
    : ExpectationPlaceholder<size_t>(static_cast<size_t>(dataRate * duration / 8000LL)), 
    m_duration(duration) {
}

MissingSegmentData::MissingSegmentData(void) 
    : ExpectationPlaceholder<size_t>(static_cast<size_t>(500)) {
}

Seek::Seek(const int seekPosition, const ABR_POSITION_TYPE positionMode, const bool sendFlush, const trick_mode::TrickModeConfiguration &trickModeConfiguration)
    : ExpectationPlaceholder<int>(seekPosition), m_positionMode(positionMode), m_sendFlush(sendFlush),m_trickModeConfiguration(trickModeConfiguration) {

}

HttpByteRange::HttpByteRange(abr_uint64_t len, abr_uint64_t offset)
    : ExpectationPlaceholder<abr_uint64_t>(len), m_offset(offset) {
}

DownloadFromExpectations::DownloadFromExpectations() : m_nextTime(0), m_nextTimePlaylists(0), m_rate(0), m_bandwidthPolicy(NULL), m_deliveryClock(NULL), m_bufferReceiver(NULL), m_deliveryMode(NULL), m_hadError(false), m_bufferDuration(0), m_segmentCounter(0) {

}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const ExpectationDetail &type) {
    bool done = false;

    if(!m_downloads.empty() && type.m_type == Segment){
        ExpectationDetail &current = m_downloads.back();
        if (current.m_type == PreExpectationCheckerFunctor){
            // if the previuos Expectation is a previous-exectation-check
            // move this check to the  m_preExpectationChecker field of the current expectation
            ExpectationDetail t(type.m_url.c_str(),type.m_type);
            t.m_preExpectationChecker = current.m_preExpectationChecker;
            m_downloads.pop_back();
            m_downloads.push_back(t);
            done = true;
        }
    }
    if(!done) {
        m_downloads.push_back(type);
    }
    return *this;
}



DownloadFromExpectations &DownloadFromExpectations::operator <<(const char * blob) {
    EXPECT_GT(m_rate, 0);
    EXPECT_FALSE(m_downloads.empty());

    if(m_rate > 0 && !m_downloads.empty()) {
        const int byteCount = ::strlen(blob);
        abr::porting::vector<char> data(blob, blob + byteCount);
        ExpectationDetail &current = m_downloads.back();
        bool isValid = true;
        switch(current.m_type)
        {
        case Segment:
            //automagically build the size of the vector up with the data specified to the first common multiple of packet size and blob size
            while(data.size() % 1880) {
                data.insert(data.end(), blob, blob + byteCount);
            }
            break;
        case TextSegment:
            break;
        case Playlist:
            m_nextTimePlaylists += static_cast<AbsoluteTimeValue>(8000LL * data.size() / m_rate);
            current.m_dataPiecesPlaylists.push_back(ExpectationDetail::Pieces(m_nextTimePlaylists, 0, data));
            break;
        default:
            FAIL_NO_RETURN() << "Using string with non-Segment and non-Playlist ExpectationDetail";
            isValid = false;
            break;
        }

        if(isValid) {
            m_nextTime += static_cast<AbsoluteTimeValue>(8000LL * data.size() / m_rate);
            //at the moment, there is just one per download detail ...
            current.m_dataPieces.push_back(ExpectationDetail::Pieces(m_nextTime, 0, data));
        }
    } else {
       FAIL_NO_RETURN() << "Using string without ExpectationDetail";
    }
    return *this;
}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const RepresentativeSegmentData &segmentData) {
    EXPECT_GT(m_rate, 0);
    EXPECT_FALSE(m_downloads.empty());

    if(m_rate > 0 && !m_downloads.empty()) {
        ExpectationDetail &current = m_downloads.back();
        if ((current.m_type == Segment) || (current.m_type = TextSegment)) {
            const size_t dataSize = segmentData;
            m_nextTime += static_cast<AbsoluteTimeValue>(8000LL * dataSize / m_rate);
            current.m_dataPieces.push_back(ExpectationDetail::Pieces(m_nextTime, segmentData.m_duration, dataSize));
        } else {
            FAIL_NO_RETURN() << "Using RepresentativeSegmentData with non-Segment ExpectationDetail";
        }
    } else {
        FAIL_NO_RETURN() << "Using RepresentativeSegmentData without ExpectationDetail";
    }
    return *this;
}


DownloadFromExpectations &DownloadFromExpectations::operator <<(const HttpByteRange &httpByteRange) {

    EXPECT_GT(m_rate, 0);
    EXPECT_FALSE(m_downloads.empty());

    if(m_rate > 0 && !m_downloads.empty()) {
        ExpectationDetail &current = m_downloads.back();
        if ((current.m_type == Segment) || (current.m_type = TextSegment)) {
            current.m_byteRange.setLength(httpByteRange.m_t);
            current.m_byteRange.setOffset(httpByteRange.m_offset);
        } else {
            FAIL_NO_RETURN() << "Using httpByteRange with non-Segment ExpectationDetail";
        }
    } else {
        FAIL_NO_RETURN() << "Using RepresentativeSegmentData without ExpectationDetail";
    }
    return *this;
}


DownloadFromExpectations &DownloadFromExpectations::operator <<(const XBitRateHeader &xBitRateHeader) {
    if (!m_downloads.empty()) {
        ExpectationDetail &current = m_downloads.back();
        EXPECT_TRUE(current.m_type == Segment);
        if (current.m_type == Segment) {
            current.m_xBitRateHeader = xBitRateHeader.m_t.c_str();
        } else {
            FAIL_NO_RETURN() << "Using XBitRateHeader with non-Segment ExpectationDetail";
        }
    } else {
        FAIL_NO_RETURN() << "Using XBitRateHeader without ExpectationDetail";
    }

    return *this;
}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const MissingSegmentData &segmentData) {
    EXPECT_GT(m_rate, 0);
    EXPECT_FALSE(m_downloads.empty());

    // For a missing segment, we may still want to download some data.
    if(m_rate > 0 && !m_downloads.empty()) {
        ExpectationDetail &current = m_downloads.back();
        if (current.m_type == Segment || current.m_type == DownloadError) {
            current.m_dataPieces.push_back(ExpectationDetail::Pieces(m_nextTime, 0, abr::porting::vector<char>()));
            current.m_dataPieces.back().m_isMissing = true;
        } else {
            FAIL_NO_RETURN() << "Using MissingSegmentData with non-Segment and non-DownloadError ExpectationDetail";
        }
    } else {
        FAIL_NO_RETURN() << "Using MissingSegmentData without ExpectationDetail";
    }
    return *this;
}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const DownloadRate &bps) {
    m_rate = bps;
    return *this;
}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const TimeFromNow &fromNow) {
    ExpectationDetail a("", Accept);
    m_nextTime += static_cast<AbsoluteTimeValue>(fromNow);

    a.m_dataPieces.push_back(ExpectationDetail::Pieces(m_nextTime, static_cast<DurationMs>(fromNow), abr::porting::vector<char>()));

    m_downloads.push_back(a);
    return *this;
}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const DelivererBurstPoint &burstPoint) {
    ExpectationDetail d("", DelivererStart);
    //Delivery is aligned to segment boundaries (no "early delivery" yet).
    //The size of burst is the delta between the two timestamp entries.
    d.m_dataPieces.push_back(ExpectationDetail::Pieces(m_nextTime, burstPoint, abr::porting::vector<char>()));

    m_downloads.push_back(d);

    return *this;
}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const ChannelChange &channelChange) {
    ExpectationDetail d(static_cast<abr::porting::string>(channelChange).c_str(), SetUrl);
    m_downloads.push_back(d);
    return *this;
}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const SeekToDate &seekTodate){
    ExpectationDetail s("", SeekToUtc);
    s.m_timeInstant = seekTodate;
    m_downloads.push_back(s);
    return *this;

}

DownloadFromExpectations &DownloadFromExpectations::operator <<(const Seek &seek){
    ExpectationDetail s("", SeekTo);
    s.m_seekInfo.m_seekPosition = seek;
    s.m_seekInfo.m_positionMode = seek.m_positionMode;
    s.m_seekInfo.m_sendFlush = seek.m_sendFlush;
    s.m_seekInfo.m_trickModeConfiguration = seek.m_trickModeConfiguration;

    m_downloads.push_back(s);
    return *this;

}


DownloadFromExpectations &DownloadFromExpectations::operator <<(const SetDeliveryMode &setDeliveriMode) {
    ExpectationDetail s("", ChangeDeliveryMode);
    s.m_deliveryMode = setDeliveriMode;
    m_downloads.push_back(s);
    return *this;
}


DownloadFromExpectations &DownloadFromExpectations::operator <<(const Checker &checker){
    ExpectationDetail c("", CheckerFunctor);
    c.m_checker.reset(checker.clone());
    m_downloads.push_back(c);
    return *this;
}


DownloadFromExpectations &DownloadFromExpectations::operator <<(const PreExpectationChecker &preExpectationCheck){
     ExpectationDetail c("", PreExpectationCheckerFunctor);
     c.m_preExpectationChecker.reset(preExpectationCheck.clone());
     m_downloads.push_back(c);
     return *this;
 }


DownloadFromExpectations &DownloadFromExpectations::operator <<(const ErrorCode &errorCode) {
    EXPECT_FALSE(m_downloads.empty());

    if(!m_downloads.empty()) {
        ExpectationDetail &current = m_downloads.back();
        if(current.m_type == DownloadError) {
            const size_t ec = errorCode;
            current.m_dataPieces.push_back(ExpectationDetail::Pieces(m_nextTime, ec, abr::porting::vector<char>()));
        } else {
            FAIL_NO_RETURN() << "Using ErrorCode with non-DownloadError ExpectationDetail";
        }
    } else {
        FAIL_NO_RETURN() << "Using ErrorCode without ExpectationDetail";
    }
    return *this;
}

void DownloadFromExpectations::operator <<(const End &) {
    // set the delivery mode to delivering to free all chunks that can be stored in the preprocesor.
    *this << SetDeliveryMode(ABR_DELIVERY_MODE_DELIVERING);
    //Kick the clock forward 20s to simulate delivery at the end of the asset
    for(int x=0;x<20;x+=5) {
        *this << TimeFromNow(5000);
    }
    m_nextTime = 0;
    m_nextTimePlaylists = 0;
    m_sleptTime = 0;
}

void DownloadFromExpectations::setTime(const AbsoluteTimeValue time) {
    LOG_MESSAGE("Updating Next Time to : " + porting::lexical_cast<porting::string>(time))
    m_nextTime = time;
}

void DownloadFromExpectations::setTimePlaylists(const AbsoluteTimeValue time) {
    LOG_MESSAGE("Updating Next Time Playlists to : " + porting::lexical_cast<porting::string>(time))
    m_nextTimePlaylists = time;
}

void DownloadFromExpectations::setBandwidthPolicy(abr::BaseBandwidthPolicy &bandwidthPolicy) {
    m_bandwidthPolicy = &bandwidthPolicy;
}

void DownloadFromExpectations::setDeliveryClock(abr::deliverer::DeliveryClock &deliveryClock) {
    m_deliveryClock = &deliveryClock;
}

void DownloadFromExpectations::setBufferReceiver(abr::BufferReceiver &bufferReceiver) {
    m_bufferReceiver = &bufferReceiver;
}

void DownloadFromExpectations::setDeliveryMode(abr::DeliveryMode  &deliveryMode) {
    m_deliveryMode = &deliveryMode;
}

void DownloadFromExpectations::resetBufferDuration() {
    m_bufferDuration = 0;
    m_lastSimulatedDeliveryTime.reset();
    m_lastSimulatedDeliveryTimePlaylists.reset();
    m_deliveryClock->invalidateDeliveryTime();
}

void DownloadFromExpectations::simulateDeliverer(const DurationMs pendingAmountToRemove) {
    if(m_bandwidthPolicy) {
        //Upgrade pending amounts to real amounts first.
        if(pendingAmountToRemove > 0) {
            m_bufferDuration +=  pendingAmountToRemove;
            m_bandwidthPolicy->setBufferDurationMs(m_bufferDuration, pendingAmountToRemove);
        }
        //Now adjust buffer level according to elapsed system time.
        if(m_lastSimulatedDeliveryTime.get() && m_lastSimulatedDeliveryTimePlaylists.get()) {
            const DurationMs bufferReduction = ((m_nextTime + m_sleptTime) - m_nextTimePlaylists) - (*m_lastSimulatedDeliveryTime - *m_lastSimulatedDeliveryTimePlaylists);
            ASSERT_GE((m_nextTime + m_sleptTime), *m_lastSimulatedDeliveryTime);
            ASSERT_GE(m_nextTimePlaylists, *m_lastSimulatedDeliveryTimePlaylists);
            if(bufferReduction > 0) {
                if(m_bufferDuration > bufferReduction) {
                    m_bufferDuration -= bufferReduction;
                } else {
                    m_bufferDuration = 0;
                }
                m_bandwidthPolicy->setBufferDurationMs(m_bufferDuration);
                *m_lastSimulatedDeliveryTime = (m_nextTime + m_sleptTime);
                *m_lastSimulatedDeliveryTimePlaylists = m_nextTimePlaylists;
            }
        }
    }
}

int DownloadFromExpectations::kickClock() {
    int kickedCount = 0;
    if(!m_downloads.empty()) {
        ExpectationDetail &detail = m_downloads.front();
        switch(detail.m_type) {
        case Playlist:
            setTime(detail.m_dataPieces.front().m_timeOfArrival);
            break;
        case Accept:
            setTime(detail.m_dataPieces.front().m_timeOfArrival);
            //no need to pop the data pieces as this kind of entry only contains one timestamp with no data.
            m_downloads.pop_front();
            ++kickedCount;
            break;
        case DownloadInitialiser:
            m_downloads.pop_front();
            break;
        case DelivererStart:
            {
                const DurationMs burstSize = detail.m_dataPieces.back().m_contentDuration;
                m_bufferDuration -= burstSize;
                m_bandwidthPolicy->setBufferDurationMs(m_bufferDuration);
                m_lastSimulatedDeliveryTime.reset(new AbsoluteTimeValue(m_nextTime));
                m_lastSimulatedDeliveryTimePlaylists.reset(new AbsoluteTimeValue(m_nextTimePlaylists));
                m_deliveryClock->initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(m_nextTime), iso13818_1::PCR().fromMilliseconds(burstSize));
                m_downloads.pop_front();
                ++kickedCount;
            }
            break;
        case SetUrl:
            m_bufferReceiver->setChannel(detail.m_url, 0, ABR_POSITION_START_POINT, true);
            m_downloads.pop_front();
            ++kickedCount;
            break;
        case SeekToUtc:
            m_bufferReceiver->seekToDate(detail.m_timeInstant);
            m_downloads.pop_front();
            ++kickedCount;
            break;
        case SeekTo:
            m_bufferReceiver->seek(detail.m_seekInfo.m_seekPosition,detail.m_seekInfo.m_positionMode,detail.m_seekInfo.m_sendFlush,detail.m_seekInfo.m_trickModeConfiguration);
            m_downloads.pop_front();
            ++kickedCount;
            break;
        case CheckerFunctor:
            detail.m_checker->check();
            m_downloads.pop_front();
            ++kickedCount;
            break;
        case ChangeDeliveryMode:
            m_deliveryMode->setDeliveryMode(detail.m_deliveryMode,false);
            m_downloads.pop_front();
            ++kickedCount;
            break;
        default:
            break;
        }
    }
    if(kickedCount > 0) {
        simulateDeliverer(0);
    }
    return kickedCount;
}

AbsoluteTimeValue DownloadFromExpectations::get(const bool requestSystemClock) {
    return m_nextTime + m_sleptTime;
}

::testing::AssertionResult segmentRequestCheck(const abr::porting::string& path, const ExpectationDetail &d, int segmentCounter, bool &satisfyRequest) {
    if(Segment == d.m_type || DownloadError == d.m_type) {
        if(path == d.m_url) {
            satisfyRequest = true;
            return ::testing::AssertionSuccess();
        } else {
            return ::testing::AssertionFailure() << "at segment " << segmentCounter << " expected " << d.m_url << " but got " << path;
        }
    } else {
        return ::testing::AssertionFailure() << 
            "segment " << 
            segmentCounter <<
            " [" <<
            path <<
            "] was requested instead of playlist " << 
            d.m_url;
    }
}

int DownloadFromExpectations::getPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE * objectSize) {
    int ret = 0;
    if(!m_downloads.empty()) {
        // Get d and grab the size of all the data pieces that make up the download
        ExpectationDetail d = m_downloads.front();
        *objectSize = 0U;
        for (porting::list<ExpectationDetail::Pieces>::iterator i = d.m_dataPieces.begin(); i != d.m_dataPieces.end(); i++) {
            *objectSize += i->m_data->size();
        }
        ret = 1;
    } 
    return ret;
}

ABR_DOWNLOAD_STATUS DownloadFromExpectations::downloadCyclicObject(ABR_HTTP_HANDLE downloadHandle,
                                                                   const char* const objectURI,
                                                                   ABR_CIRCULAR_BUFFER_ENTRY *objectData
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                                   , const abr_uint64_t *byteRangeOffset,
                                                                   const abr_uint64_t *byteRangeLength
#endif
                                                                   ) {
    // For now, this will make the assumption that all content downloads are satisfied asynchronously...
    ABR_DOWNLOAD_STATUS status = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    ::memset(objectData, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    if(!m_downloads.empty()) {
        //copy d but don't pop since we will satisfy the request asynchronously
        ExpectationDetail d = m_downloads.front();
        bool satisfyRequest = false;
        EXPECT_TRUE(segmentRequestCheck(porting::string(objectURI), d, m_segmentCounter, satisfyRequest));
#ifdef ABR_BYTE_RANGE_SUPPORTED
        if (d.m_byteRange.isValid()) {
            if (byteRangeLength!=NULL) {
                EXPECT_EQ(d.m_byteRange.getLength(),*byteRangeLength);
                if (NULL != byteRangeOffset) {
                    EXPECT_EQ(d.m_byteRange.getOffset(),*byteRangeOffset);
                }
            } else {
                ::testing::AssertionFailure() << " expected url with byterange: expected length:" <<
                                                 d.m_byteRange.getLength() <<" but got NULL as length";
            }
        }
#endif

        if(satisfyRequest && Segment == d.m_type) {
            if (d.m_preExpectationChecker.get()) {
                d.m_preExpectationChecker->check();
            }
            // Pretend it takes no time for the headers to be received
            m_xBitRateHeader = d.m_xBitRateHeader;
            status = ABR_DOWNLOAD_IO_PENDING;
            m_downloadInProgress = true;
       } else if (satisfyRequest && DownloadError == d.m_type) {
            // return expected failure error code for the download and move time along
            status = static_cast<ABR_DOWNLOAD_STATUS>(d.m_dataPieces.front().m_contentDuration);
            setTime(d.m_dataPieces.front().m_timeOfArrival);
            ++m_segmentCounter;
            m_downloads.pop_front();
            kickClock();
        } else {
            m_hadError = true;
            status = ABR_DOWNLOAD_CANCELLED;
            m_downloads.pop_front();
        }
    }
    return status;
}

ABR_DOWNLOAD_STATUS DownloadFromExpectations::continueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize) {
    ABR_DOWNLOAD_STATUS status = ABR_DOWNLOAD_BAD_HTTP_HANDLE;

    EXPECT_FALSE(m_downloads.empty());
    if (!m_downloads.empty()) {
        // copy d but don't pop it until all the data has been slurped out of it.
        ExpectationDetail d = m_downloads.front();
        EXPECT_FALSE(d.m_dataPieces.empty());
        if (!d.m_dataPieces.empty()) {

            // copy the next data piece and pop it from the list.
            ExpectationDetail::Pieces p = d.m_dataPieces.front();
            m_downloads.front().m_dataPieces.pop_front();
            if (m_downloads.front().m_dataPieces.empty()) {
                m_downloads.pop_front();
                ++m_segmentCounter;
                status = ABR_DOWNLOAD_COMPLETE;
                m_downloadInProgress = false;
            } else {
                status = ABR_DOWNLOAD_IO_PENDING;
            }
            // Stick the data into the circular buffer entry, resizing as necessary
            LOG_MESSAGE(__FUNCTION__ + " Allocating ... ");
            objectData->p_buff = static_cast<char *>(::realloc(objectData->p_buff, objectData->buff_length + p.m_data->size()));
            std::copy(p.m_data->begin(), p.m_data->end(), &objectData->p_buff[objectData->buff_length]);
            objectData->buff_length += p.m_data->size();
            *totalObjectSize = objectData->buff_length;
            setTime(p.m_timeOfArrival);
#ifdef ABR_BYTE_RANGE_SUPPORTED
            if (status == ABR_DOWNLOAD_COMPLETE && d.m_byteRange.isValid()) {
                // no more pieces so
                // check the size of the http range.
                EXPECT_EQ(d.m_byteRange.getLength(),objectData->buff_length);
            }
#endif
        }
    }
    return status;
}

void DownloadFromExpectations::freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {
    free(circular_buffer_entry->p_buff);
}

::testing::AssertionResult playlistRequestCheck(const abr::porting::string& path, const ExpectationDetail &d, int segmentCounter, bool &satisfyRequest) {
    if((Playlist == d.m_type) || (TextSegment == d.m_type)) {
        if(path == d.m_url) {
            satisfyRequest = true;
            return ::testing::AssertionSuccess();
        } else {
            return ::testing::AssertionFailure() << "prior to segment " << segmentCounter << " expected " << d.m_url << " but got " << path;
        }
    } if(DownloadError == d.m_type) {
        if(path == d.m_url) {
            return ::testing::AssertionSuccess();
        } else {
            return ::testing::AssertionFailure() << "prior to segment " << segmentCounter << " expected " << d.m_url << " but got " << path;
        }
    } else {
        return ::testing::AssertionFailure() << 
            "playlist download from " << 
            path << 
            " was seen instead of download of segment " <<
            segmentCounter <<
            " [" <<
            d.m_url <<
            "]";
    }
}

int DownloadFromExpectations::downloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength) {
    ABR_DOWNLOAD_STATUS status = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    porting::string path(objectURI);
    if(!m_downloads.empty()) {
        ExpectationDetail& d = m_downloads.front();
        bool satisfyRequest = false;
        EXPECT_TRUE(playlistRequestCheck(path, d, m_segmentCounter, satisfyRequest));
        if(satisfyRequest) {
            char * buf = new char[d.m_dataPieces.front().m_data->size()];
            std::copy(d.m_dataPieces.front().m_data->begin(), d.m_dataPieces.front().m_data->end(), buf);
            *objectData = buf;
            *objectDataLength = d.m_dataPieces.front().m_data->size();
            setTime(d.m_dataPieces.front().m_timeOfArrival);
            status = ABR_DOWNLOAD_COMPLETE;

            // This is a playlist, so also add timeOfArrival to m_dataPiecesPlaylists
            if (d.m_type == Playlist)
            {
                setTimePlaylists(d.m_dataPiecesPlaylists.front().m_timeOfArrival);
            }

        } else {
            if(DownloadError == d.m_type) {
                // return expected failure error code for the download and move time along
                status = static_cast<ABR_DOWNLOAD_STATUS>(d.m_dataPieces.front().m_contentDuration);
                setTimePlaylists(d.m_dataPieces.front().m_timeOfArrival);
            } else {
                status = ABR_DOWNLOAD_CANCELLED;
                m_hadError = true;
            }
        }

        m_downloads.pop_front();
        // If the test requires the clock to be moved on after a manifest download, kick the clock.
        kickIfRequired();
    }
    return static_cast<int>(status);
}

void DownloadFromExpectations::freeObjectData(char* objectData) {
    delete[] objectData;
}

void DownloadFromExpectations::cancelDownload(ABR_HTTP_HANDLE downloadHandle) {
    if (!m_downloads.empty() && m_downloadInProgress) {
        m_downloads.pop_front();
        m_downloadInProgress = false;
    }
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

ABR_HEADER_PARSE_STATUS DownloadFromExpectations::getResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char* const responseHeader, const char** const responseValue) {
    ABR_HEADER_PARSE_STATUS headerStatus = ABR_HEADER_MISSING;

    // this callback currently only finds "X-Bitrate" headers in the expectations

    if(strcmp("X-Bitrate", responseHeader) == 0) {
        if (!m_xBitRateHeader.empty()) {
            if(responseValue != NULL) {
                *responseValue = m_xBitRateHeader.c_str();
                headerStatus = ABR_HEADER_PRESENT;
                LOG_MESSAGE("getResponseHeader callback: returning X-Bitrate header value: " + m_xBitRateHeader);
            }
        }
    }

    if (headerStatus == ABR_HEADER_MISSING) {
            LOG_ERROR("getResponseHeader callback: requested " + porting::string(responseHeader) + " header is missing");
    }

    return headerStatus;
}
#endif

const BLOBS &DownloadFromExpectations::getSegments() const {
    return m_downloads;
}

bool DownloadFromExpectations::hadError() const {
    return m_hadError;
}

void DownloadFromExpectations::kickIfRequired() {
    kickClock();
    while (!m_downloads.empty() && m_downloads.front().m_type == Accept) {
        setTime(m_downloads.front().m_dataPieces.front().m_timeOfArrival);
        //no need to pop the data pieces as this kind of entry only contains one timestamp with no data.
        m_downloads.pop_front();
        simulateDeliverer(0);
    }
}

void DownloadFromExpectations::sleep(const unsigned long timeoutMs) {
    m_sleptTime +=timeoutMs;
    simulateDeliverer(0);
}


void DownloadFromExpectations::waitForshutdownCalled() {
   abr::porting::mutex::scoped_lock lock(m_preprocesorMutex);
   while (!m_bufferReceiverEnded) {
    m_precesorCondition.wait(lock);
   }
}

void DownloadFromExpectations::shutdownCalled() {
    abr::porting::mutex::scoped_lock lock(m_preprocesorMutex);
    m_bufferReceiverEnded = true;
    // if there are still download expectations at this point the test is incomplete
    EXPECT_TRUE(m_downloads.empty());
    m_precesorCondition.notify_all();
}


} //namespace mocks
} //namespace abr

