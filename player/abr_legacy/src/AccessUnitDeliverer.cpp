/*
 * Copyright (c) 2011: NDS Limited 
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
 * $Id: $
 */
#include "AbrCommon.h"
#include "AccessUnitDeliverer.h"
#include "AudioFrameHeaderParser.h"
#include "Chunk.h"

namespace legacy_abr {
namespace deliverer { 
namespace demux {

AccessUnitDeliverer::AccessUnitDeliverer(BaseSystemCounter &systemCounter, BaseBandwidthPolicy &bandwidthPolicy, DeliveryClock &deliveryClock, BaseDeliveryQueue &deliveryQueue, StreamStatistics &streamStatistics, DeliveryMode &deliveryMode, bool useSimpleDemux, DelivererCallback &callback) 
: legacy_abr::deliverer::PacedDeliverer<AccessUnitDeliverer, AccessUnitSegment, SimpleFlowController<AccessUnitSegment> >(
    systemCounter,
    bandwidthPolicy,
    deliveryClock,
    deliveryQueue,
    streamStatistics,
    deliveryMode,
    callback,
    0,
    legacy_iso13818_1::PCR()) {

    m_segmenter.setDemuxType(useSimpleDemux ? ChunkTsDemux::CHUNK_PES_DEMUX : ChunkTsDemux::CHUNK_AU_DEMUX);
}

AccessUnitDeliverer::~AccessUnitDeliverer() {
}

bool markSegmentDiscontinuity(AccessUnitSegment &) {
    return true;
}

/**
 * Helper to put the content of the vector (V) into the array (A) for use in a callback.
 */
template<typename A, typename V>
void assignToAbrStruct(A &a, const V &v) {
    a._data = &v.front();
    a._dataCount = v.size();
}

/**
 * Populate a vector of NALs to pass into a callback.
 * @param[in] nals The source NAL collection (internal representation for automatic memory management).
 * @param[out] nalVector The destination NAL collection (with no memory management, just a copy).
 */
template<typename T>
static void populateNalVector(const iso14996_10::NALS &nals, T &nalVector) {
    for(iso14996_10::NALS::const_iterator i = nals.begin();i!=nals.end();++i) {
        DEPRECATED_ABR_H264_NAL nal;
        nal._nalTypeByte = i->m_nalTypeByte;
        assignToAbrStruct(nal, i->m_data);
        nalVector.push_back(nal);
    }
}

unsigned long AccessUnitDeliverer::deliverSegment(const AccessUnitSegment &s) {
    //handle tick first ...
    m_callback.handleTick(s.pcr.getValue());
    
    // If pes is empty we are to assume that we are in the deep demux delivery mode.
    if(s.m_demuxed->m_pes.empty()) {
        //now delivery the video frames
        for(AccessUnitSegment::PICTURES::const_iterator n = s.m_demuxed->m_pictures.begin();n!=s.m_demuxed->m_pictures.end();++n) {
            legacy_abr::porting::vector<DEPRECATED_ABR_H264_NAL> nals;
            populateNalVector(n->m_nals, nals);
            DEPRECATED_ABR_PES pes;
            //the first entry is the PES header and not a NAL (assuming PES header is contained entirely in one packet).
            pes._data = nals.front()._data;
            pes._dataCount = 1;
            pes._pts = n->m_pts.getValue();
            //pass the pes header along with the "remaining" nals
            m_callback.handleH264Video(&pes, &nals[1], nals.size() - 1);
        }
        //now deliver the audio frames
        for(AccessUnitSegment::SOUNDS::const_iterator n = s.m_demuxed->m_sounds.begin();n!=s.m_demuxed->m_sounds.end();++n) {
            DEPRECATED_ABR_PES pes;
            assignToAbrStruct(pes, n->m_data);
            pes._pts = n->m_pts.getValue();
            m_callback.handleAudio(&pes);
        }
    } else {
        // m_pes has data, this indicates we are in the simple demux delivery mode.
        int entryNo = 0;
        for(AccessUnitSegment::ALL_PES::iterator n = s.m_demuxed->m_pes.begin(); n != s.m_demuxed->m_pes.end(); ++n) {

            DEPRECATED_ABR_PES pes;
            assignToAbrStruct(pes, n->m_data);
            pes._pts = n->m_pts.getBase();
            // SET THE STREAM ID's
            if(entryNo == 0) {
                // Due to the way we segment, we know that the first PES is audio (there will only be one)...
                pes._id = m_segmenter.getAudioPid();
            } else {
                // ... followed by zero to many video PES's
                pes._id = m_segmenter.getVideoPid();
            }

            m_callback.handleAllPes(&pes);
            ++entryNo;
        }
    }
    //@todo return length of TS data (somehow)
    return 0;
}

void AccessUnitDeliverer::dispatchSegments() {
    //nothing to do here
}

void AccessUnitDeliverer::initialiseDeliveryClock(const AccessUnitSegment &s, const legacy_iso13818_1::PCR &flowTransitionPoint, const legacy_iso13818_1::PCR &totalFirstBurstPcr) {
	m_deliveryClock.initialiseDeliveryTime(flowTransitionPoint, totalFirstBurstPcr);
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
static bool createAudioSpecificConfig(const porting::vector<legacy_iso13818_1::PES> &audio, DEPRECATED_ABR_AUDIO_SPECIFIC_CONFIG &asc) {
    legacy_iso13818_1::AudioFrameHeaderParser parser;
    AccessUnitSegment::SOUNDS::const_iterator n = audio.begin();
    while(n != audio.end()) {
        if(parser.parse(n->m_data)) {
            //in ADTS, the type field is only 2 bits but 5 are allocated in the full MP4 definition.
            //this subset is an overlay so the mapping is trivial
            asc.bytes[0] = parser.getObjectType() << 3;
            //last 3 bits of first byte and first bit of second byte are frequency
            const unsigned char frequencyIndex = parser.getSamplingFrequencyIndex();
            asc.bytes[0] |= (frequencyIndex >> 1);
            asc.bytes[1] = (frequencyIndex & 1) << 7;
            //4 bits after the end of frequency are the channel configuration
            //note that ADTS syntax only uses 3 bits and the MP4 definition indicates
            //that values 8-15 are reserved so this mismatch can be ignored today.
            asc.bytes[1] |= ((parser.getChannelConfiguration() & 0x0F) << 3);
            break;
        } else {
            ++n;
        }
    }
    return n != audio.end();
}

void AccessUnitDeliverer::deliverStreamingReady(const legacy_abr::deliverer::demux::AccessUnitSegment::LIST &segments, const AccessUnitSegment::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange) {
    
    AccessUnitSegment::PICTURES *pictures = 0;
    AccessUnitSegment::SOUNDS *sounds = 0;
    // If we have segments, but their data is not stored in the pes structure (indicating the normal fully demuxed delivery method).
    if(!segments.empty()){

        DEPRECATED_ABR_AUDIO_SPECIFIC_CONFIG asc;
        unsigned char data[] = { 0, 0 };
        asc.bytes = data;
        asc.byteLength = sizeof(data);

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
                legacy_abr::porting::vector<DEPRECATED_ABR_H264_NAL> nals;
                populateNalVector(pictures->front().m_nals, nals);

                //parse the config ... i feel that something should be done with the return value
                //but i'm reluctant to hold up the stream searching for more audio data.
                createAudioSpecificConfig(*sounds, asc);

                m_callback.handleDemuxDataAvailable(&nals.front(), nals.size(), &asc);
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
            sounds = &segments.front().m_demuxed->m_pes;
           
            createAudioSpecificConfig(*sounds, asc);

            iso14996_10::H264PictureFinder picFinder;

            // Get the first video PES you can find. Should be in the first segment, but lets be safe...
            bool gotVideoPes = false;
            for(AccessUnitSegment::LIST::const_iterator n = segments.begin();n!=segments.end() && !gotVideoPes;++n) {
                if(n->getChunk()->isSegmentAvailable() && n->m_demuxed->m_pes.size() > 1) {
                    AccessUnitSegment::ALL_PES::iterator iter = n->m_demuxed->m_pes.begin();
                    // Go through all portions associated with this pes
                    while (++iter!= n->m_demuxed->m_pes.end()) {
                        unsigned short sizeOfPayload = static_cast<unsigned short>(iter->m_data.front()._dataLength);
                        picFinder.handlePayload(iter->m_data.front()._data, sizeOfPayload);
                    }
                    gotVideoPes = true;
                }
            }
            // Use the pic finder to populate the 
            if (gotVideoPes) {
                legacy_abr::porting::vector<DEPRECATED_ABR_H264_NAL> nals;
                populateNalVector(picFinder.current()->m_nals, nals);
                m_callback.handleDemuxDataAvailable(&nals.front(), nals.size(), &asc);
            } else {
                LOG_WARNING("No video was found in this group of segments. Not raising handleDemuxAvailable");
            }
        }
    } else {
        LOG_ERROR("No Segments! Cannot raise HandeDemuxDataAvailable");
    }
}

} //namespace demux
} //namespace deliverer
} //namespace legacy_abr

