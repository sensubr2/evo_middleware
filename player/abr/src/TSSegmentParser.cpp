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
#include "PMT.h"

namespace abr {

TSSegmentParser::TSSegmentParser(abr::ChunkSegmenter &segmenter) :
    SegmentParserBase(segmenter)
{
    m_persistData.reset(new TSSegmentParserPersist());
}

TSSegmentParser::TSSegmentParser(SegmentParserPersistContainer &persistContainer, abr::ChunkSegmenter &segmenter) :
    SegmentParserBase(segmenter),
    m_persistData(persistContainer.find(*this)) {
}

TSSegmentParser::TSSegmentParser(SegmentParserPersistContainer &persistContainer, abr::ChunkSegmenter &segmenter, porting::shared_ptr<porting::vector<char> > initSeg) :
    SegmentParserBase(segmenter),
    m_persistData(persistContainer.find(*this)),
    m_initSeg(initSeg) {
}

void TSSegmentParser::setDetails(porting::vector<ABR_STREAM_DETAIL>& allStreams) {
    if (getSplitter().usesSoftwareDemux()) {
        uint16_t audioPid;
        uint16_t videoPid;

        getPersistData().getSelectedPid(allStreams, ABR_STREAM_AUDIO, audioPid);
        getPersistData().getSelectedPid(allStreams, ABR_STREAM_VIDEO, videoPid);
//      getPersistData().getSelectedPid(allStreams, ABR_STREAM_SUBTITLE, subtitlePid);

        getSplitter().setPids(videoPid, audioPid);

        getPersistData().streamCollection.swap(allStreams);
    }

    // Clear the flag indicating that availability is changed
    getPersistData().m_availableStreamsUpdated = false;

    // Set the flag indicating that the selection has been modified
    getPersistData().m_selectedStreamsUpdated = true;

}

porting::vector<ABR_STREAM_DETAIL> TSSegmentParser::getDetails() {
    if (getSplitter().usesSoftwareDemux()) {
        return getPersistData().streamCollection;
    } else {
        return porting::vector<ABR_STREAM_DETAIL>();
    }
}

bool TSSegmentParser::discoverPatPmt(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry)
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
    return porting::shared_ptr<SegmentParserPersistBase> (new TSSegmentParserPersist());
}


void TSSegmentParser::parse(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
    ABR_CHUNK_INFO &segmentInfo,
    bool &isValid,
    bool isFirstSegment)
{
    porting::shared_ptr<ContiguousBuffer> cb;
    EntryContainsInitSection entryContainsInitSection = MEDIA_SEGMENT_WITHOUT_INIT_SECTION;

    if (NULL != m_initSeg.get() && !m_initSeg->empty()) {
        entryContainsInitSection = INIT_SEGMENT;
        ABR_CIRCULAR_BUFFER_ENTRY initSegEntry = { 0 };
        initSegEntry.p_buff = const_cast<char*>(&(*m_initSeg)[0]);
        initSegEntry.buff_length = m_initSeg->size();
        cb.reset(new ContiguousBuffer(initSegEntry));
        parseSegment(initSegEntry, entryContainsInitSection, cb, segmentInfo, isValid, isFirstSegment);
        entryContainsInitSection = MEDIA_SEGMENT_WITH_INIT_SECTION; // to be used in the next call of parseSegment
    }

    cb.reset(new ContiguousBuffer(circularBufferEntry));
    // If cb is already set to init segment entry, we need to use that
    // instead of the normal segment's entry in order to find PAT, PMT.

    parseSegment(circularBufferEntry, entryContainsInitSection, cb, segmentInfo, isValid, isFirstSegment);
}

void TSSegmentParser::parseSegment(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
    EntryContainsInitSection entryContainsInitSection,
    porting::shared_ptr<ContiguousBuffer>& cb,
    ABR_CHUNK_INFO &segmentInfo,
    bool &isValid,
    bool isFirstSegment) {

    typedef porting::vector<unsigned char*> ECM_LIST;

    //The index is ultimately needed to fill in everything (I-frame index)
    //but until then it's possible to guesstimate.
    //pmt is second packet
    const int crcLength = 4;
    isValid = true;

    // Recover the PAT and PMT.
    if(discoverPatPmt(circularBufferEntry) && MEDIA_SEGMENT_WITH_INIT_SECTION != entryContainsInitSection) {
        const iso13818_1::TSPacket pat(reinterpret_cast<unsigned char*>(&(*cb)[static_cast<size_t>(m_streamAnalysisData.getPatByteOffset())]));
        const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&(*cb)[static_cast<size_t>(m_streamAnalysisData.getPmtByteOffset())]));
        unsigned short size = 0;
        unsigned char* section = pmt.getSectionData(size);
        // must have a section
        // section must be large enough to contain table id and section length (3 bytes)
        // table id must match PMT id
        if(size >= 3 && section != 0 && *section == iso13818_1::PMT_TABLE_ID) {
            // make sure we read the full 12bit section length so we can detect and reject multi-packet PMT correctly
            const int sectionLength = (static_cast<int>(section[1] & 0xF) << 8) + section[2] + 3;
            // section can not be larger than this packet
            // section must be large enough to include crc at end
            if(sectionLength > size || sectionLength < 3 + crcLength) {
                isValid = false;
                LOG_ERROR("PMT is not valid. Wrong section length. Length is " + porting::lexical_cast<porting::string>(sectionLength));
            } else {
                segmentInfo._pmt = reinterpret_cast<unsigned char*>(&(*cb)[static_cast<size_t>(m_streamAnalysisData.getPmtByteOffset())]);
                //note that this is all screwed generally if the PMT is greater than
                //1 packet so don't worry about it (yet).
                segmentInfo._pmtLength = iso13818_1::TS_PACKET_SIZE;

                // Check CRC for Version change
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
                    isValid = pmt.parsePmt(getPersistData().streamCollection, sectionLength);
                    getPersistData().m_availableStreamsUpdated = true;
                }
            }
        } else {
            isValid = false;
            LOG_ERROR("PMT is not valid.  Either it contains no payload or the section id is incorrect.");
        }

        /// @TODO to be honest, I'm wondering if PMT ought to be first here!
        // Don't look at the PAT if the PMT is wrong
        if(isValid) {
            section = pat.getSectionData(size);
            // must have a section
            // section must be large enough to contain table id and section length (3 bytes)
            // table id must match PAT id
            if (size >= 3 && section != 0 && *section == iso13818_1::PAT_TABLE_ID) {
                const int sectionLength = (static_cast<int>(section[1] & 0xF) << 8) + section[2] + 3;
                // section can not be larger than this packet
                // section must be large enough to include crc at end
                if (sectionLength > size || sectionLength < 3 + crcLength) {
                    isValid = false;
                    LOG_ERROR("PAT is not valid. Wrong section length. Length is " + porting::lexical_cast<porting::string>(sectionLength));
                } else {
                    segmentInfo._pat = reinterpret_cast<unsigned char*>(&(*cb)[static_cast<size_t>(m_streamAnalysisData.getPatByteOffset())]);
                    segmentInfo._patLength = iso13818_1::TS_PACKET_SIZE;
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
                }
            } else {
                isValid = false;
                LOG_ERROR("PAT is not valid.  Either it contains no payload or the section id is incorrect.");
            }
        }
    }
    else {
        if (m_streamAnalysisData.multiplePmtDiscovered()) {
            isValid = false;
            LOG_ERROR("PAT is not supported. Contained multiple PMT entries.");
        } else {
            if (MEDIA_SEGMENT_WITHOUT_INIT_SECTION != entryContainsInitSection) {
                // Not reported as an error, some inputs result in this:
                // 1. Localisation encrypted data
                // 2. Trickmodes
                // If we set isValid to false then this data will not be segmented and delivered!
                LOG_WARNING("Could not find all the PSI, bulk localized data?");
            }
        }
    }

    if (INIT_SEGMENT != entryContainsInitSection) {
        // Check if the basic section syntax is used and see if it's an ECM
        // ... if it's video then there are no more ECM packets.
        ECM_LIST ecms;

        // If this media segment contains init section, we start checking for ECM from the 3rd packet.
        // If it's a media segment without init section, we start from the 1st packet.
        for (unsigned long x = (MEDIA_SEGMENT_WITH_INIT_SECTION == entryContainsInitSection) ? iso13818_1::TS_PACKET_SIZE * 2 : 0;
             x < (*cb).getSize();
             x += iso13818_1::TS_PACKET_SIZE) {

            const iso13818_1::TSPacket pkt(reinterpret_cast<unsigned char*>(&(*cb)[static_cast<size_t>(x)]));

            iso13818_1::PCR pts;
            unsigned short size = 0;
            unsigned char streamType = 0;

            if (pkt.parsePesHeader(&size, &streamType, &pts) && pts.isValid()) {
                //this is video so no more ECM packets are here.
                segmentInfo._info.referencePts = pts.getBase();
                segmentInfo._firstPTS = segmentInfo._info.referencePts;

                porting::string streamTypeStr("UKNOWN");
                if (0xc0 == streamType) {
                    streamTypeStr = "AUDIO";
                }
                else if(0xe0 == streamType) {
                    streamTypeStr = "VIDEO";
                }
                LOG_LOW("Pts after parsing Pes header: " + porting::lexical_cast<porting::string>(pts.getBase()) + " with stream type: " + streamTypeStr);
                break;
            }
            else {
                if (pkt.checkSyncByte()) {
                    unsigned char* section = pkt.getSectionData(size);
                    if (section != 0) {
                        if (*section == 0x80 || *section == 0x81) {
                            ecms.push_back(reinterpret_cast<unsigned char*>(&(*cb)[static_cast<size_t>(x)]));

                            LOG_LOW("Table ID: " + porting::lexical_cast<porting::string>(*section) +
                                    ", packet's PID: " + porting::lexical_cast<porting::string>(pkt.getPID()));
                            if (m_ecmTableId == 0) {
                                m_ecmTableId = *section;
                            }
                        }
                    }
                } else {
                    // unlikely to find any ECM packets - give up before we fill logs with bad sync byte messages!
                    // parsePesHeader has already logged a message, so no need here
                    break;
                }
            }
        }
        if (!ecms.empty()) {
            segmentInfo._ecmCount = ecms.size();
            segmentInfo._ecms = new unsigned char*[segmentInfo._ecmCount]; // MISRA does not like this
            segmentInfo._ecmLengths = new unsigned long[segmentInfo._ecmCount];
            for (unsigned long x = 0; x < segmentInfo._ecmCount; ++x) {
                unsigned char *ecm = ecms[x];
                segmentInfo._ecms[x] = ecm;
                //again, sections over a packet are an E2E problem so don't bother (yet)
                segmentInfo._ecmLengths[x] = iso13818_1::TS_PACKET_SIZE;
            }
        }
    }

}

TSSegmentParserPersist &TSSegmentParser::getPersistData() {
    /* Keep klocwork happy by declaring a static/default return in the
     * infinitely improbable case that m_persistData is empty
     */
    static TSSegmentParserPersist dummyPersist;
    TSSegmentParserPersist *persistData(NULL);
    persistData = static_cast<TSSegmentParserPersist *>(m_persistData.get());

    if (persistData == NULL) {
        persistData = &dummyPersist;
    }

    return *persistData;
}

} // namespace abr // LCOV_EXCL_LINE
