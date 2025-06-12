/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "AsyncToSyncChunkAdaptor.h"

#include "DownloadableSegment.h"
#include "Segmenter.h"
#include "TSPacketSC.h"

namespace abr {

    // structure to hold the AsyncHttpClient data and a CircularBuffer entry for segmentation/delivery code
    // Deleted when the deliverer has finished with the segments
    /// @TODO_TechDebt: remove and store Fragment data in DownloadableSegment SegmentData directly


    DeliveryData::DeliveryData(const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, bool sub_fragment)
        : m_fragment(fragment)
        , m_subFragment(sub_fragment)
        , m_handle(handle)
    {
        m_entry.p_buff = NULL;
        m_entry.p_buff_aux = NULL;
        m_entry.user_data = NULL;
        m_entry.buff_length = 0;
        m_entry.buff_aux_length = 0;

        if(fragment.size() < 2 || (handle->isCircular() && fragment.size() == 2)) {
            if(fragment.empty()) {
                // if fragment is empty then we leave m_entry.p_buff as NULL and DownloadableSegment doesn't free the circular buffer entry
                // this means the DeliveryData stays alive until the process exits and then crashes as the HttpHandleWrapper has a stale reference to a deleted HttpAsyncDownloadClient
                LOG_ERROR("FIXME: Empty fragments don't get freed properly");
            }
            // with 1 or 2 fragments we can directly map the fragments to the circular buffer entry
            // Note that this optimisation could be used even if the HttpClient is not using a circular buffer,
            // it may be better to always copy in this case so that TS packet alignment can be assured (or maybe in the 2 fragment case only)
            if(fragment.size() > 0) {
                m_entry.p_buff = reinterpret_cast<char*>(fragment[0].data);
                m_entry.buff_length = fragment[0].dataByteCount;
            }
            if(fragment.size() > 1) {
                m_entry.p_buff_aux = reinterpret_cast<char*>(fragment[1].data);
                m_entry.buff_aux_length = fragment[1].dataByteCount;
            }
            LOG_LOW("Mapped Http Fragment to Circular Buffer entry optimally: pieces=" + porting::lexical_cast<porting::string>(fragment.size()) + " isCircular=" + porting::lexical_cast<porting::string>(handle->isCircular()));
        } else {
            // copy data into contiguous buffer for parsing, segmentation and delivery
            m_allocatedMemory = true;
            if(handle->isCircular()) {
                LOG_WARNING("Http handle using Circular Buffer but can not map pieces optimally, copying memory");
            }

            for(porting::vector<ABR_HTTP_TRANSFER_PIECE>::const_iterator piece = fragment.begin(); piece != fragment.end(); ++piece) {
                m_entry.buff_length += piece->dataByteCount;
            }

            m_entry.p_buff = new char[m_entry.buff_length];

            char* pos = m_entry.p_buff;
            for(porting::vector<ABR_HTTP_TRANSFER_PIECE>::const_iterator piece = fragment.begin(); piece != fragment.end(); ++piece) {
                memcpy(pos, piece->data, piece->dataByteCount);
                pos += piece->dataByteCount;
            }
            LOG_LOW("Mapped Http Fragment to separate Contiguous buffer: pieces=" + porting::lexical_cast<porting::string>(fragment.size()) + " isCircular=" + porting::lexical_cast<porting::string>(handle->isCircular()));
        }
    }

    DeliveryData::~DeliveryData() {
        ABR_CIRCULAR_BUFFER_ENTRY entry = m_entry;
        freeCyclicObjectData(&entry);
        m_handle.reset();
    }

    void DeliveryData::freeFragment() {
        if (!m_subFragment)
        {
            m_handle->freeFragment(m_fragment);
        }
        m_fragment.clear();
    }

    void DeliveryData::freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {
        if(m_allocatedMemory) {
            memset(m_entry.p_buff, 0xCA, m_entry.buff_length);
            delete [] m_entry.p_buff;
            m_entry.p_buff = NULL;
        } else {
            m_entry.p_buff = NULL;
            m_entry.p_buff_aux = NULL;
        }
        *circular_buffer_entry = m_entry;
        freeFragment();
    }

    ABR_CIRCULAR_BUFFER_ENTRY DeliveryData::getCyclicObjectData() {
        ABR_CIRCULAR_BUFFER_ENTRY entry = m_entry;
        return entry;
    }

    ABR_CIRCULAR_BUFFER_ENTRY DeliveryData::getCyclicObjectDataWithoutPaddingData(unsigned long paddingDataLegth) {
        ABR_CIRCULAR_BUFFER_ENTRY entry = m_entry;
        Chunk::trimBufferRight(entry, paddingDataLegth);
        return entry;
    }


    HttpCallbackAdaptor::HttpCallbackAdaptor() {}

    HttpCallbackAdaptor::~HttpCallbackAdaptor() {
        porting::mutex::scoped_lock lock(dataMutux);

        while(!dataList.empty()) {
            dataList.pop_front();
        }
    }

    bool HttpCallbackAdaptor::isEmpty() {
        porting::mutex::scoped_lock lock(dataMutux);
        return dataList.empty();
    }

    porting::shared_ptr<DeliveryData> HttpCallbackAdaptor::addData(const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, bool sub_fragment) {
        porting::mutex::scoped_lock lock(dataMutux);
        porting::shared_ptr<DeliveryData> data(new DeliveryData(handle, fragment, sub_fragment));
        if (NULL != data)
        {
            dataList.push_back(data);
        }

        return data;
    }

    // adaptor for memory free callback
    void HttpCallbackAdaptor::freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {
        // can't drop reference to HttpHandleWrapper while holding dataMutex
        // don't want destruction of DeliveryData to trigger destruction of this object as the mutex is not recursive
        HttpHandleWrapper::Ptr handleSaver;
        {
            porting::mutex::scoped_lock lock(dataMutux);
            porting::list<porting::shared_ptr<DeliveryData> >::iterator it = dataList.end();
            for(it = dataList.begin(); it != dataList.end(); ++it) {
                if((*it)->getCyclicObjectData().p_buff == circular_buffer_entry->p_buff) {
                    break;
                }
            }
            if(it != dataList.end()) {
                handleSaver = (*it)->m_handle;
                dataList.erase(it);
            } else {
                LOG_ERROR("Can't find data to free");
            }
        }
    }


    HttpHandleWrapper::HttpHandleWrapper(HttpAsyncDownloadClient& client, ABR_HTTP_HANDLE handle, MemoryPoolType pool, int supportedUsage, size_t maxSize, unsigned int payloadThreshold)
        : m_client(client)
        , m_handle(handle)
        , m_pool(pool)
        , m_supportedUsage(supportedUsage)
        , m_currentRequestId(100000 * (1 + pool))
        , m_maxBufferSize(maxSize)
        , m_payloadThreshold(payloadThreshold)
    {
        LOG_MILESTONE("Created HTTP Client: " + porting::lexical_cast<porting::string>(m_handle));
    }

    HttpHandleWrapper::~HttpHandleWrapper() {
        if(m_adaptor && !m_adaptor->isEmpty()) {
            // shouldn't be possible to reach this point, since the allocated data has a handle to this object
            LOG_WARNING("Destroying HTTP Client before all allocated data has been freed");
        }
        m_adaptor.reset();
        if( ABR_IS_VALID_HTTP_HANDLE(m_handle) ) {
            LOG_MILESTONE("Destroying HTTP Client: " + porting::lexical_cast<porting::string>(m_handle));
            m_client.destroyAsyncHttpContentDownload(m_handle);
        } else {
            LOG_WARNING("Skipping destruction of invalid HTTP Client");
        }
    }

    HttpCallbackAdaptor* HttpHandleWrapper::getAdaptor() {
        // not thread-safe
        if(!m_adaptor) {
            m_adaptor.reset(new HttpCallbackAdaptor);
        }
        return m_adaptor.get();
    }

    // Check 10 (or as many as we can) sync bytes
    static bool isTSAndBulkEncrypted(const porting::shared_ptr<DownloadableSegment>& downloadableSegment) {
        bool isBulk = false;
        porting::shared_ptr<SegmentParserBase> segmentParser = downloadableSegment->getSegmentParser();
        if(segmentParser && segmentParser->getSegmentPayloadType() == TS_PAYLOAD) {
            const unsigned int maxOffset = iso13818_1::TS_PACKET_SIZE * 10;
            ScatterCursor sc(ScatterCursor::makeCursor(*downloadableSegment->getBuffer()), maxOffset);
            while (sc.getRemainingBytes() >= iso13818_1::TS_PACKET_SIZE) {
                if (!iso13818_1::TSPacketSC(sc).checkSyncByte()) {
                    isBulk = true;
                    break;
                }
                sc.move(iso13818_1::TS_PACKET_SIZE);
            }
        }
        return isBulk;
    }

    void logChunkSplitterState(ABR_STREAM_TYPE type, porting::shared_ptr<SegmentParserBase> parser);

    void logChunkSplitterState(ABR_STREAM_TYPE type, porting::shared_ptr<SegmentParserBase> parser) {
        if (parser.get()) {
            porting::string payloadTypeStr;
            switch (parser->getSegmentPayloadType()) {
            case AUDIO_PAYLOAD: payloadTypeStr = "Audio"; break;
            case ISO_BMFF_BOX_PAYLOAD: payloadTypeStr = "Bmff Box"; break;
            case SUBTITLE_TEXT: payloadTypeStr = "Text"; break;
            case TS_PAYLOAD: payloadTypeStr = "TS"; break;
            case MAX_PAYLOAD_TYPE:
            default:
                payloadTypeStr = "Unknown";
                break;
            }
            porting::string splitterNameStr = parser->getSplitter().getSegmenterName();
            LOG_LOW("Chunk Type: " + to_string(type) + ", Payload Type: " + payloadTypeStr + ", Splitter: " + splitterNameStr);
        
            if (type == ABR_STREAM_AUDIO && payloadTypeStr == "Bmff Box" && splitterNameStr != "IsoBmffAudioSegmentSplitter") {
                LOG_WARNING("Detected invalid audio splitter config: Chunk Type: " + to_string(type) + ", Payload Type: " + payloadTypeStr + ", Splitter: " + splitterNameStr);
            }
        } else {
            LOG_LOW("Chunk Type: " + to_string(type) + ", No Seg Parser!");
        }
    }

    static porting::shared_ptr<Chunk> makeVideoChunk(
        const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
        const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment,
        const Padding&  padding,
        const unsigned int streamInfo)
    {
        if(fragment.empty()) {
            porting::shared_ptr<Chunk> chunk(
                new Chunk(downloadableSegment,
                Chunk::MISSING_VIDEO,
                Chunk::REQUIRES_PACING));
            chunk->invalidateSegment();
            chunk->parseSegment();
            chunk->split();
            return chunk;
        } else {
            porting::shared_ptr<DeliveryData> data = AsyncToSyncChunkAdaptor::prepareBuffer(handle, fragment, downloadableSegment);
            downloadableSegment->setBulkLocalised(isTSAndBulkEncrypted(downloadableSegment));
            // Create a Chunk without the boundary adjustment
            porting::shared_ptr<Chunk> chunk(
                new Chunk(downloadableSegment,
                Chunk::SEGMENT_VIDEO_END,
                Chunk::REQUIRES_PACING,
                data->getCyclicObjectData(),
                NULL,
                0,
                1000000,
                -1,
                -1,
                streamInfo));
            // Trim the Chunk if necessary. This call will also update downloadableSegment by calling trimBuffer() of it.
            chunk->trimBuffer(padding);
            chunk->parseSegment();
            if (downloadableSegment->isValid()) {
                chunk->split();
            }
            return chunk;
        }
    }

    static porting::shared_ptr<Chunk> makeAudioChunk(
        const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
        const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment,
        unsigned long paddingLength,
        const unsigned int streamInfo)
    {
        porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_AUDIO, Chunk::REQUIRES_PACING));
        chunk->setFlags(streamInfo);
        downloadableSegment->setSegmentData(fragment, handle);
        downloadableSegment->trimSegmentData(0, static_cast<unsigned int>(paddingLength));
        downloadableSegment->setBulkLocalised(isTSAndBulkEncrypted(downloadableSegment));
        bool preParseValidity = downloadableSegment->isValid();
        if (preParseValidity) {
            chunk->parseSegment();
        }
        /** Replace segment with missing if:
         *   i) We invalidated it during the retrieval stage, OR
         *   ii)The content is readable, but the parse failed
         */
        if (!preParseValidity || (!downloadableSegment->isBulkLocalised() && !downloadableSegment->isValid())) {
             LOG_MESSAGE("Audio segment is invalid, so inserting missing chunk instead for: " + chunk->getIdentifyingString());
             chunk.reset(
                 new Chunk(downloadableSegment,
                        Chunk::MISSING_AUDIO,
                        Chunk::REQUIRES_PACING));
             chunk->invalidateSegment();
             downloadableSegment->getSegmentParser()->setManifestStreamType(ABR_STREAM_AUDIO);
             DurationMs segDuration = 0;
             downloadableSegment->getSegmentDurationMs(segDuration);
             downloadableSegment->getSegmentParser()->notifyOfMissingChunk(segDuration);
        }
        chunk->split();
        return chunk;
    }

    static porting::shared_ptr<Chunk> makeSubtitleChunk(
        const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
        const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment,
        unsigned long paddingLength,
        const unsigned int streamInfo)
    {
        downloadableSegment->setSegmentData(fragment, handle);
        downloadableSegment->trimSegmentData(0, static_cast<unsigned int>(paddingLength));
        downloadableSegment->setBulkLocalised(false);

        porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_SUBTITLE, Chunk::REQUIRES_PACING));
        chunk->setFlags(streamInfo);
        chunk->parseSegment();
        if(downloadableSegment->isValid()) {
            chunk->split();
        } else {
            LOG_LOW("Not splitting chunk as it is not valid: " + chunk->getIdentifyingString());
        }
        return chunk;
    }

    porting::shared_ptr<Chunk> AsyncToSyncChunkAdaptor::makeChunk(
        const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
        const ABR_STREAM_TYPE streamType,
        const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment,
        const Padding& padding,
        const unsigned int streamInfo)
    {
        if(!downloadableSegment->hasValidSegmentReferencePts()) {
            LOG_ERROR("No PTS for " + downloadableSegment->getLoggingId());
        }

        LOG_LOW("Creating chunk for " + downloadableSegment->getLoggingId());
        
        porting::shared_ptr<Chunk> chunk;
        switch(streamType)
        {
        case ABR_STREAM_VIDEO:
            chunk = makeVideoChunk(downloadableSegment, handle, fragment, padding, streamInfo);
            break;
        case ABR_STREAM_AUDIO:
            chunk = makeAudioChunk(downloadableSegment, handle, fragment, padding.getRear(), streamInfo);
            break;
        case ABR_STREAM_SUBTITLE:
            chunk = makeSubtitleChunk(downloadableSegment, handle, fragment, padding.getRear(), streamInfo);
            break;
        default:
            LOG_ERROR("Unsupported stream type - no chunk created");
            break;
        }
        // splitter used depends on parse being performed first!
        logChunkSplitterState(streamType, downloadableSegment->getSegmentParser());

        return chunk;
    }

    porting::shared_ptr<DeliveryData> AsyncToSyncChunkAdaptor::prepareBuffer(const HttpHandleWrapper::Ptr& handle, const Fragment& partialFragment, porting::shared_ptr<DownloadableSegment> segment) {
        HttpCallbackAdaptor* adaptor = handle->getAdaptor();
        porting::shared_ptr<DeliveryData> data = adaptor->addData(handle, partialFragment);
        segment->setDownloadCallbacks(adaptor);
        segment->updateDownloadStatus(Chunk::SEGMENT_VIDEO_END, data->getCyclicObjectData());
        return data;
    }

} // namespace abr // LCOV_EXCL_LINE
