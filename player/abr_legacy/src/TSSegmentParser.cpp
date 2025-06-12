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
 * $Id: $
 */

#include "TSSegmentParser.h"
#include "ChunkSegmenter.h"
#include "ContiguousBuffer.h"
#include "PMT.h"

namespace legacy_abr {

TSSegmentParser::TSSegmentParser(legacy_abr::ChunkSegmenter &segmenter) :
    SegmentParserBase(segmenter),
    m_ecmTableId(0) {
    m_persistData.reset(new TSSegmentParserPersistData());
}

TSSegmentParser::TSSegmentParser(SegmentParserPersistContainer &persistContainer, legacy_abr::ChunkSegmenter &segmenter) :
    SegmentParserBase(segmenter),
    m_ecmTableId(0),
    m_persistData(persistContainer.find(*this)) {
}

class HideousPersistentDataWrapper : public MultipleStreamContext, public Allocatable {
public:
    HideousPersistentDataWrapper(TSSegmentParserPersistData &data) : m_data(data) {
    }
    void setDetails(porting::vector<DEPRECATED_ABR_STREAM_DETAIL>& allStreams) {
        //Clear the flag indicating that availability is changed
        m_data.m_availableStreamsUpdated = false;
        //Set the flag indicating that the selection has been modified
        m_data.m_selectedStreamsUpdated = true;
    }

    porting::vector<DEPRECATED_ABR_STREAM_DETAIL> getDetails() {
        static porting::vector<DEPRECATED_ABR_STREAM_DETAIL> emptyVector;
        return emptyVector;
    }

    bool availabilityHasChanged() const {
        return m_data.m_availableStreamsUpdated;
    }

    bool selectionHasChanged() const {
        return m_data.m_selectedStreamsUpdated;
    }
private:
    TSSegmentParserPersistData &m_data;
};

MultipleStreamContext *TSSegmentParser::getMultipleStreamContext() {
    MultipleStreamContext *ctx = NULL;
    if(m_associatedSegmenter.usesSoftwareDemux()) {
        //Give full access to the context
        ctx = &getPersistData();
    } else {
        //The regular TS output doesn't advertise its streams from within
        //the TS which is bad but now is not the time to fix.
        m_nastyHack.reset(new HideousPersistentDataWrapper(getPersistData()));
        ctx = m_nastyHack.get();
    }

    return ctx;
}

bool TSSegmentParser::discoverPatPmt(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry)
{
    unsigned char *circularBufferPtr;
    if (!m_streamAnalysisData.isPmtDiscovered() && !m_streamAnalysisData.getBytesAnalysed()) {
        // Analyse the stream now.
        circularBufferPtr = reinterpret_cast<unsigned char *>(circularBufferEntry.p_buff);
        m_streamAnalysisData.analyse(circularBufferPtr, circularBufferEntry.buff_length);

        if (!m_streamAnalysisData.isPmtDiscovered()) {
            circularBufferPtr = reinterpret_cast<unsigned char *>(circularBufferEntry.p_buff_aux);
            m_streamAnalysisData.analyse(circularBufferPtr, circularBufferEntry.buff_aux_length);
        }
    }

    return m_streamAnalysisData.isPmtDiscovered();
}


porting::shared_ptr<SegmentParserPersistBase> TSSegmentParser::constructPersistData() {
    return porting::shared_ptr<SegmentParserPersistBase> (new TSSegmentParserPersistData());
}


void TSSegmentParser::parse(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
                            DEPRECATED_ABR_CHUNK_INFO &segmentInfo,
                            bool &isValid)
{
    typedef porting::vector<unsigned char*> ECM_LIST;

    const int crcLength = 4;
    //The index is ultimately needed to fill in everything (I-frame index)
    //but until then it's possible to guesstimate.
    //pmt is second packet
    ContiguousBuffer cb(circularBufferEntry);

    // Recover the PAT and PMT.
    if(discoverPatPmt(circularBufferEntry)) {
        const legacy_iso13818_1::TSPacket pat(reinterpret_cast<unsigned char*>(&cb[m_streamAnalysisData.getPatByteOffset()]));
        const legacy_iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&cb[m_streamAnalysisData.getPmtByteOffset()]));
        unsigned short size = 0;
        unsigned char* section = pmt.getSectionData(size);
        if(section != 0 && *section == legacy_iso13818_1::PMT_TABLE_ID) {
            segmentInfo._pmt = reinterpret_cast<unsigned char*>(&cb[m_streamAnalysisData.getPmtByteOffset()]);
            //note that this is all screwed generally if the PMT is greater than
            //1 packet so don't worry about it (yet).
            segmentInfo._pmtLength = legacy_iso13818_1::TS_PACKET_SIZE;

            // Check CRC for Version change
            const int sectionLength = section[2] + 3;

            unsigned char* p = &section[sectionLength - crcLength];
            const int pmtChecksum =
                (static_cast<int>(p[3]) << 24) |
                (static_cast<int>(p[2]) << 16) |
                (static_cast<int>(p[1]) << 8) |
                static_cast<int>(p[0]);

            if (pmtChecksum != getPersistData().lastPmtChecksum) {
                segmentInfo._psiChangedFlag = 1;
                getPersistData().lastPmtChecksum = pmtChecksum;

                // Only parse the PMT content on a version change
                pmt.parsePmt(getPersistData().streamCollection);
                getPersistData().m_availableStreamsUpdated = true;
            }

        } else {
            isValid = false;
            LOG_ERROR("PMT is not valid.  Either it contains no payload or the section id is incorrect.");
        }

        //Don't look at the PAT if the PMT is wrong (to be honest, I'm wondering if PMT ought to be first here!)
        if(isValid) {
            section = pat.getSectionData(size);
            if (section != 0 && *section == legacy_iso13818_1::PAT_TABLE_ID) {
                segmentInfo._pat = reinterpret_cast<unsigned char*>(&cb[m_streamAnalysisData.getPatByteOffset()]);
                segmentInfo._patLength = legacy_iso13818_1::TS_PACKET_SIZE;
                const int sectionLength = section[2] + 3;

                unsigned char* p = &section[sectionLength - crcLength];
                const int patChecksum =
                    (static_cast<int>(p[3]) << 24) |
                    (static_cast<int>(p[2]) << 16) |
                    (static_cast<int>(p[1]) << 8) |
                    static_cast<int>(p[0]);

                if (patChecksum != getPersistData().lastPatChecksum) {
                    segmentInfo._psiChangedFlag = 1;
                    getPersistData().lastPatChecksum = patChecksum;
                }
            } else {
                isValid = false;
                LOG_ERROR("PAT is not valid.  Either it contains no payload or the section id is incorrect.");
            }

        }

        //from the 3rd packet onwards, check if the basic section syntax is used
        //and see if it's an ECM ... if it's video then there are no more ECM packets.
        ECM_LIST ecms;

        for (unsigned long x = legacy_iso13818_1::TS_PACKET_SIZE * 2; x < cb.getSize(); x += legacy_iso13818_1::TS_PACKET_SIZE) {
            const legacy_iso13818_1::TSPacket pkt(reinterpret_cast<unsigned char*>(&cb[x]));
            legacy_iso13818_1::PCR pts;
            size = 0;

            if(pkt.parsePesHeader(&size, 0, &pts) && pts.isValid()) {
                //this is video so no more ECM packets are here.
                segmentInfo._info.referencePts = pts.getBase();
                segmentInfo._firstPTS = segmentInfo._info.referencePts;
                break;
            } else {
                if (pkt.checkSyncByte()) {
                    section = pkt.getSectionData(size);
                    if(section != 0) {
                        if(*section == 0x80 || *section == 0x81) {
                            ecms.push_back(reinterpret_cast<unsigned char*>(&cb[x]));
                            if(m_ecmTableId == 0) {
                                m_ecmTableId = *section;
                            }
                        }
                    }
                }
            }
        }
        if(!ecms.empty()) {
            segmentInfo._ecmCount = ecms.size();
            segmentInfo._ecms = new unsigned char*[segmentInfo._ecmCount]; // MISRA does not like this
            segmentInfo._ecmLengths = new unsigned long[segmentInfo._ecmCount];
            for (unsigned long x = 0; x < segmentInfo._ecmCount; ++x) {
                unsigned char *ecm = ecms[x];
                segmentInfo._ecms[x] = ecm;
                //again, sections over a packet are an E2E problem so don't bother (yet)
                segmentInfo._ecmLengths[x] = legacy_iso13818_1::TS_PACKET_SIZE;
            }
        }
    } else {
        isValid = false;
        LOG_WARNING("Could not find all the PSI, bulk localized data?");
    }

}


void TSSegmentParser::getPids(unsigned short &videoPid, unsigned short &audioPid) {
    bool video_set = false;
    bool audio_set = false;
    porting::vector<DEPRECATED_ABR_STREAM_DETAIL> &streamCollection = getPersistData().streamCollection;
    porting::vector<DEPRECATED_ABR_STREAM_DETAIL>::iterator iter = streamCollection.begin();

    for( ; iter != streamCollection.end(); ++iter){
        if ((iter->_isSelected == DEPRECATED_USE_STREAM) && (iter->_type == DEPRECATED_ABR_STREAM_VIDEO)) {
            if (video_set == true) {
                LOG_WARNING("More than 1 VIDEO TS selected - skipping PID" +
                            porting::lexical_cast<porting::string>(iter->_id));
            } else if(iter->_id >= legacy_iso13818_1::INVALID_PID) {
                LOG_WARNING("Can't select external video stream - skipping PID" +
                            porting::lexical_cast<porting::string>(iter->_id));
            } else {
                videoPid = iter->_id;
                video_set = true;
            }
        }

        if ((iter->_isSelected == DEPRECATED_USE_STREAM) && (iter->_type == DEPRECATED_ABR_STREAM_AUDIO)) {
            if (audio_set == true) {
                LOG_WARNING("More than 1 AUDIO TS selected - skipping PID" +
                            porting::lexical_cast<porting::string>(iter->_id));
            } else if(iter->_id >= legacy_iso13818_1::INVALID_PID) {
                LOG_WARNING("Can't select external audio stream - skipping PID" +
                            porting::lexical_cast<porting::string>(iter->_id));
            } else {
                audioPid = iter->_id;
                audio_set = true;
            }
        }
    }

    if (audio_set == false) {
        LOG_WARNING("No Audio TS Selected");
    }
    if (video_set == false) {
        LOG_WARNING("No Video TS Selected");
    }
    //Clear the flag indicating the a change in selection is pending
    getPersistData().m_selectedStreamsUpdated = false;
}

TSSegmentParserPersistData &TSSegmentParser::getPersistData() {
    /* Keep klocwork happy by declaring a static/default return in the
     * infinitely improbable case that m_persistData is empty
     */
    static TSSegmentParserPersistData dummyPersist;
    TSSegmentParserPersistData *persistData(NULL);
    persistData = static_cast<TSSegmentParserPersistData *>(m_persistData.get());

    if (persistData == NULL) {
        persistData = &dummyPersist;
    }

    return *persistData;
}

}
