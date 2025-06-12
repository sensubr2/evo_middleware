/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "AccessUnitDispatcher.h"
#include "AudioFrameHeaderParser.h"
#include "Chunk.h"
#include "DownloadableSegment.h"

namespace abr {
namespace deliverer {
namespace demux {

    AccessUnitDispatcher::AccessUnitDispatcher(DelivererCallback &callback)
        : m_callback(callback)
    {}

    void AccessUnitDispatcher::deliverSegment(AccessUnitSegment &s, abr_uint16_t videoPid, abr_uint16_t audioPid, ABR_TRICK_MODE_TYPE trickModeType) {
        bool isFirstAfterDiscontinuity = s.getChunk()->getDownloadableSegment()->isFirstSegmentAfterDiscontinuity();
        //handle tick first ...
        m_callback.handleTick(s.pcr.getValue());

        unsigned int streamFlags = s.m_streamInfo;
        unsigned int nextStreamFlags = s.m_streamInfo;

        // If pes is empty we are to assume that we are in the deep demux delivery mode.
        if(s.m_demuxed->m_pes.empty()) {
            //now delivery the video frames
            for(AccessUnitSegment::PICTURES::const_iterator n = s.m_demuxed->m_pictures.begin();n!=s.m_demuxed->m_pictures.end();++n) {
                abr::porting::vector<ABR_H264_NAL> nals;
                populateNalVector(n->m_nals, nals);
                ABR_PES pes;
                //the first entry is the PES header and not a NAL (assuming PES header is contained entirely in one packet).
                pes._streamType = ABR_STREAM_AUDIO;
                pes._data = nals.front()._data;
                pes._dataCount = 1;
                if (m_pcrClockBase == return_27mHz_pcr) {
                    pes._pts = n->m_pts.getValue();
                } else {
                    pes._pts = n->m_pts.getBase();
                }
                pes._cenc = NULL;
                pes._cencCount = 0;
                pes._nalLengths = NULL;
                pes._nalLengthCount = 0;

                //pass the pes header along with the "remaining" nals
                m_callback.handleH264Video(&pes, &nals[1], nals.size() - 1);
            }
            //now deliver the audio frames
            for(AccessUnitSegment::SOUNDS::const_iterator n = s.m_demuxed->m_sounds.begin();n!=s.m_demuxed->m_sounds.end();++n) {
                ABR_PES pes;
                assignToAbrStruct(pes, n->m_data);
                pes._streamType = ABR_STREAM_VIDEO;

                if (m_pcrClockBase == return_27mHz_pcr) {
                    pes._pts = n->m_pts.getValue();
                } else {
                    pes._pts = n->m_pts.getBase();
                }
                pes._cenc = NULL;
                pes._cencCount = 0;
                pes._nalLengths = NULL;
                pes._nalLengthCount = 0;

                // just send a clear bitfield
                m_callback.handleAllPes(&pes, ABR_STREAM_INFO_CLEAR_FLAGS);
            }
        } else {
            bool isTsSegment = s.getChunk()->isTsSegment(); // ISO vs TS
            // m_pes has data, this indicates we are in the simple demux delivery mode.
            int entryNo = 0;
            for(AccessUnitSegment::ALL_PES::iterator n = s.m_demuxed->m_pes.begin(); n != s.m_demuxed->m_pes.end(); ++n) {

                if ((trickModeType == ABR_TRICK_MODE_TYPE_IFRAME) && (!n->isIFrame)) {
                    continue;
                }

                ABR_PES pes;
                assignToAbrStruct(pes, n->m_data);
                pes._pts = n->m_pts.getBase();
                streamFlags = nextStreamFlags;
                // SET THE STREAM ID's
                if(entryNo == 0 && trickModeType != ABR_TRICK_MODE_TYPE_IFRAME && !s.m_videoOnly) {
                    // Due to the way we segment, we know that the first PES is audio (there will only be one)...
                    pes._id = audioPid;
                    pes._streamType = ABR_STREAM_AUDIO;

                    // Clear the postiion and discontinuity markers for the placeholder empty Audio PES
                    // (when a non-TS (Iso) segment is being demuxed and delivered.
                    if ((!isTsSegment) && (n->m_data.size() == 1) && (!(n->m_data[0]._dataLength))) {
                        streamFlags &= ~(ABR_STREAM_INFO_AT_END_OF_CHUNK
                                         | ABR_STREAM_INFO_AT_START_OF_CHUNK
                                         | ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY
                                         | ABR_STREAM_INFO_INTERNAL_DISCONTINUITY);
                    }
                } else {
                    // ... followed by zero to many video PES's
                    pes._id = videoPid;
                    pes._streamType = ABR_STREAM_VIDEO;

                    AccessUnitSegment::ALL_PES::iterator next = n;
                    ++next;
                    if(next != s.m_demuxed->m_pes.end()) {
                        streamFlags &= ~ABR_STREAM_INFO_AT_END_OF_CHUNK;
                        // remove start chunk and discontinuity from next part
                        nextStreamFlags &= ~ABR_STREAM_INFO_AT_START_OF_CHUNK;
                        nextStreamFlags &= ~ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY;
                        nextStreamFlags &= ~ABR_STREAM_INFO_INTERNAL_DISCONTINUITY;
                    } else {
                        if (s.m_remainingVideoFramesStatus) {
                            streamFlags &= ~ABR_STREAM_INFO_AT_END_OF_CHUNK;
                        }
                    }
                }

                ABR_CENC cenc;
                porting::vector<ABR_NAL_LENGTH> vNalLengths;
                porting::vector<ABR_CENC::SubSample> vSubSamples;
                if (n->m_cenc.get()) {
                    n->m_cenc->assignToAbrCencAndNalLengths(cenc, vSubSamples, &vNalLengths);
                    pes._cenc = &cenc;
                    pes._cencCount = 1;
                    pes._cenc->subsamples = (!vSubSamples.empty()) ? &vSubSamples[0] : NULL;
                    pes._nalLengthCount = vNalLengths.size();
                    pes._nalLengths = (!vNalLengths.empty()) ? &vNalLengths[0] : NULL;
                }
                else {
                    pes._cenc = NULL;
                    pes._cencCount = 0;
                    pes._nalLengths = NULL;
                    pes._nalLengthCount = 0;
                }

                if(isTsSegment && (pes._id == videoPid) && !s.m_videoOnly) {
                    if(s.getChunk()->m_videoSocDelivered == abr::Chunk::UNKNOWN) {
                        s.getChunk()->m_videoSocDelivered = abr::Chunk::DELIVERED;
                        streamFlags |= ABR_STREAM_INFO_AT_START_OF_CHUNK;
                    }
                    if(isFirstAfterDiscontinuity && (s.getChunk()->m_videoFadDelivered == abr::Chunk::UNKNOWN)) {
                        s.getChunk()->m_videoFadDelivered = abr::Chunk::DELIVERED;
                        streamFlags |= ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY;
                    }
                } else if(isTsSegment && (entryNo == 0) && (pes._id == videoPid) && s.m_videoOnly) {
                    streamFlags &= ~ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY;
                }

                if(isTsSegment && (entryNo == 0) && (pes._id == audioPid) && isFirstAfterDiscontinuity && (s.getChunk()->m_audioFadDelivered == abr::Chunk::UNKNOWN)) {
                    streamFlags |= ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY;
                    s.getChunk()->m_audioFadDelivered = abr::Chunk::DELIVERED;
                }

                // just send a clear bitfield
                m_callback.handleAllPes(&pes, streamFlags);
                ++entryNo;
            }
        }
    }

    /**
     * Audio specific config is defined in 14496_3, section 1.5.1
     * A mapping from ADTS (used in AAC/MP4 carriage in MPEG-2 TS) is defined and is a subset of the
     * full specification.
     * It is assumed that the caller has already allocated the memory for asc.
     * @param[in] audio The audio data to parse.
     * @param[in, out] asc The structure to populate with AudioSpecificConfig.
     * @return true if the config was populated.
     */
    static bool createAudioSpecificConfig(const porting::vector<iso13818_1::PES> &audio, ABR_AUDIO_SPECIFIC_CONFIG &asc) {
        iso13818_1::AudioFrameHeaderParser parser;
        AccessUnitSegment::SOUNDS::const_iterator n = audio.begin();
        while(n != audio.end()) {
            if(parser.parse(n->m_data)) {
                //in ADTS, the type field is only 2 bits but 5 are allocated in the full MP4 definition.
                //this subset is an overlay so the mapping is trivial
                asc.bytes[0] = static_cast<unsigned char>(parser.getObjectType() << 3);
                //last 3 bits of first byte and first bit of second byte are frequency
                const unsigned char frequencyIndex = parser.getSamplingFrequencyIndex();
                asc.bytes[0] = static_cast<unsigned char>(asc.bytes[0] | (frequencyIndex >> 1));
                asc.bytes[1] = static_cast<unsigned char>((frequencyIndex & 1) << 7);
                //4 bits after the end of frequency are the channel configuration
                //note that ADTS syntax only uses 3 bits and the MP4 definition indicates
                //that values 8-15 are reserved so this mismatch can be ignored today.
                asc.bytes[1] = static_cast<unsigned char>(asc.bytes[1] | ((parser.getChannelConfiguration() & 0x0F) << 3));
                break;
            } else {
                ++n;
            }
        }
        return n != audio.end();
    }

    bool AccessUnitDispatcher::deliverDemuxDataAvailable(const AccessUnitSegment::LIST &segments) {
        bool calledDemuxDataAvailable = false;
        AccessUnitSegment::PICTURES *pictures = 0;
        AccessUnitSegment::SOUNDS *sounds = 0;
        // If we have segments, but their data is not stored in the pes structure (indicating the normal fully demuxed delivery method).
        if(!segments.empty()){

            ABR_AUDIO_SPECIFIC_CONFIG asc;
            unsigned char data[] = { 0, 0 };
            asc.bytes = data;
            asc.byteLength = sizeof(data);

            LOG_ASSERT(segments.front().m_demuxed, "Error: demultiplexed representation is not set.");

            if(segments.front().m_demuxed->m_pes.empty()) {

                //search through all the segments with usable chunks for video and audio data
                for(AccessUnitSegment::LIST::const_iterator n = segments.begin();n!=segments.end() && (pictures == 0 || sounds == 0);++n) {
                    if(n->getChunk()->isSegmentAvailable()) {
                        if(pictures == 0 && !n->m_demuxed->m_pictures.empty()) {
                            pictures = &n->m_demuxed->m_pictures;
                        }
                        if(sounds == 0 && !n->m_demuxed->m_sounds.empty()) {
                            sounds = &n->m_demuxed->m_sounds;
                        }
                    }
                }
                if(pictures != 0 && sounds != 0) {
                    if(&segments.front().m_demuxed->m_pictures != pictures || &segments.front().m_demuxed->m_sounds != sounds) {
                        LOG_WARNING("A/V found despite bug");
                    }
                    //assume that the first picture will contain SPS and PPS.
                    abr::porting::vector<ABR_H264_NAL> nals;
                    populateNalVector(pictures->front().m_nals, nals);

                    //parse the config ... i feel that something should be done with the return value
                    //but i'm reluctant to hold up the stream searching for more audio data.
                    createAudioSpecificConfig(*sounds, asc);

                    m_callback.handleDemuxDataAvailable(&nals.front(), nals.size(), &asc);
                    calledDemuxDataAvailable = true;
                } else if(pictures == 0) {
                    LOG_ERROR("Trying to start delivery with no video data");
                } else if(sounds == 0) {
                    LOG_ERROR("Trying to start delivery with no audio data");
                } else {
                    //MISRA compliance
                }
            } else {
                // we have segments, and the m_pes structure is populated, indicating we should be using simple pes demux mode.
                // Every AU segment will begin with an audio PES, then will consist of all the corresponding video PES's
                porting::vector<iso13818_1::PES> audio;
                audio.push_back(segments.front().m_demuxed->m_pes.front());
                sounds = &audio;

                createAudioSpecificConfig(*sounds, asc);

                iso14996_10::H264PictureFinder picFinder;

                // Get the first video PES you can find. Should be in the first segment, but lets be safe...
                bool gotVideoPes = false;
                for(AccessUnitSegment::LIST::const_iterator n = segments.begin();n!=segments.end() && !gotVideoPes;++n) {
                    if(n->getChunk()->isSegmentAvailable() && n->m_demuxed->m_pes.size() > 1) {
                        AccessUnitSegment::ALL_PES::iterator iter = n->m_demuxed->m_pes.begin();
                        // Go through all portions associated with this pes
                        while (++iter!= n->m_demuxed->m_pes.end()) {
                            iso13818_1::TS_PAYLOAD_PORTIONS::iterator tppIter = iter->m_data.begin();
                            for (tppIter = iter->m_data.begin(); tppIter != iter->m_data.end(); ++tppIter) {
                                unsigned long sizeOfPayload = tppIter->_dataLength;
                                picFinder.handlePayload(tppIter->_data, sizeOfPayload);
                            }
                        }
                        gotVideoPes = true;
                    }
                }
                // Use the pic finder to populate the
                if (gotVideoPes) {
                    abr::porting::vector<ABR_H264_NAL> nals;
                    populateNalVector(picFinder.current()->m_nals, nals);
                    if(!nals.empty()) {
                        m_callback.handleDemuxDataAvailable(&nals.front(), nals.size(), &asc);
                        calledDemuxDataAvailable = true;
                    } else {
                        LOG_WARNING("No video was found in this group of segments. Not raising handleDemuxAvailable");
                    }
                } else {
                    LOG_WARNING("No video was found in this group of segments. Not raising handleDemuxAvailable");
                }
            }
        } else {
            LOG_ERROR("No Segments! Cannot raise HandeDemuxDataAvailable");
        }
        return calledDemuxDataAvailable;
    }

} // namespace demux
} // namespace deliverer
} // namespace abr // LCOV_EXCL_LINE
