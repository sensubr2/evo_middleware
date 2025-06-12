/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "TSPacketSC.h"

using namespace abr;

namespace iso13818_1 {

    TSPacketSC::TSHeader::TSHeader(const abr::ScatterCursor& cursor) {
        BitScatterCursor bsc(abr::ScatterCursor(cursor, TS_HEADER_SIZE));
        syncByte = BitCursorReader<8>(bsc);
        transportErrorIndicator = BitFlag(bsc);
        payloadUnitStartIndicator = BitFlag(bsc);
        transportPriority = BitFlag(bsc);
        pid = BitCursorReader<13>(bsc);
        transportScramblingControl = BitCursorReader<2>(bsc);
        adaptationFieldControl = BitCursorReader<2>(bsc);
        continuityCounter = BitCursorReader<4>(bsc);
    }

    TSPacketSC::TSAdaptationField::TSAdaptationField(const abr::ScatterCursor& cursor, const TSPacketSC::TSHeader& header) : byteSize(0) {
        if((header.adaptationFieldControl & AF_AdaptationOnly) != 0) {
            BitScatterCursor bsc(cursor);
            bsc.move(header.SizeBits());
            adaptationFieldLength = BitCursorReader<8>(bsc);
            byteSize = 1 + adaptationFieldLength;
            if(adaptationFieldLength > 0) {
                discontinuityIndicator = BitFlag(bsc);
                randomAccessIndicator = BitFlag(bsc);
                elementaryStreamPriorityIndicator = BitFlag(bsc);
                pcrFlag = BitFlag(bsc);
                opcrFlag = BitFlag(bsc);
                splicingPointFlag = BitFlag(bsc);
                transportPrivateDataFlag = BitFlag(bsc);
                adaptationFieldExtensionFlag = BitFlag(bsc);

                if(pcrFlag) {
                    const PCR::PCR_BASE_TYPE programClockReferenceBase = BitCursorReader<33>(bsc);
                    const porting::uint8_t reserved = BitCursorReader<6>(bsc);
                    const PCR::PCR_BASE_TYPE programClockReferenceExtension = BitCursorReader<9>(bsc);

                    // ignore reserved values
                    (void)reserved;

                    pcr = PCR(programClockReferenceBase, programClockReferenceExtension);
                }
            }
        }
    }

    namespace PesHeaderNames {
        enum PTS_DTS_flags {
            PTS_Only = bitstream::Binary<0x10>::value,
            PTS_And_DTS = bitstream::Binary<0x11>::value,
        };
        /**
         * Names and values taken from
         * Table 2-22 Stream_id assignments
         * in Rec. ITU-T H.222.0 (10/2014)
         * ISO/IEC 13818-1
         */
        enum StreamIdNames {
            program_stream_map       = bitstream::Binary<0x10111100>::value,
            private_stream_1         = bitstream::Binary<0x10111101>::value,
            padding_stream           = bitstream::Binary<0x10111110>::value,
            private_stream_2         = bitstream::Binary<0x10111111>::value,
            ECM_stream               = bitstream::Binary<0x11110000>::value,
            EMM_stream               = bitstream::Binary<0x11110001>::value,
            DSMCC_stream             = bitstream::Binary<0x11110010>::value,
            IEC_13522_stream         = bitstream::Binary<0x11110011>::value,
            H222_1_type_A            = bitstream::Binary<0x11110100>::value,
            H222_1_type_B            = bitstream::Binary<0x11110101>::value,
            H222_1_type_C            = bitstream::Binary<0x11110110>::value,
            H222_1_type_D            = bitstream::Binary<0x11110111>::value,
            H222_1_type_E            = bitstream::Binary<0x11111000>::value,
            ancillary_stream         = bitstream::Binary<0x11111001>::value,
            packetized_stream        = bitstream::Binary<0x11111010>::value,
            FlexMux_stream           = bitstream::Binary<0x11111011>::value,
            metadata_stream          = bitstream::Binary<0x11111100>::value,
            extended_stream_id       = bitstream::Binary<0x11111101>::value,
            reserved_data_stream     = bitstream::Binary<0x11111110>::value,
            program_stream_directory = bitstream::Binary<0x11111111>::value,
        };

        // masks for reading audio and video stream ids

        static const abr::porting::uint8_t VideoIdPrefix = bitstream::Binary<0x11100000>::value;
        static const abr::porting::uint8_t VideoIdMask   = bitstream::Binary<0x11110000>::value;
        static const abr::porting::uint8_t VideoIdNumber = bitstream::Binary<0x00001111>::value;
        static const abr::porting::uint8_t AudioIdPrefix = bitstream::Binary<0x11000000>::value;
        static const abr::porting::uint8_t AudioIdMask   = bitstream::Binary<0x11100000>::value;
        static const abr::porting::uint8_t AudioIdNumber = bitstream::Binary<0x00011111>::value;
    }

    TSPacketSC::TSPes::TSPes(const abr::ScatterCursor& cursor) {
        using namespace PesHeaderNames;
        BitScatterCursor bsc(cursor);
        packetStartCodePrefix = BitCursorReader<24>(bsc);
        streamId = BitCursorReader<8>(bsc);
        pesPacketLength = BitCursorReader<16>(bsc);
        if(streamId != program_stream_map
            && streamId != padding_stream
            && streamId != private_stream_2
            && streamId != ECM_stream
            && streamId != EMM_stream
            && streamId != program_stream_directory
            && streamId != DSMCC_stream
            && streamId != H222_1_type_E)
        {
            const porting::uint8_t OneZero = BitCursorReader<2>(bsc);
            (void)OneZero;
            pesScramblingControl = BitCursorReader<2>(bsc);
            pesPriority = BitFlag(bsc);
            dataAlignmentIndicator = BitFlag(bsc);
            copyright = BitFlag(bsc);
            originalOrCopy = BitFlag(bsc);
            ptsDtsFlags = BitCursorReader<2>(bsc);
            escrFlag = BitFlag(bsc);
            esRateFlag = BitFlag(bsc);
            dsmTrickModeFlag = BitFlag(bsc);
            additionalCopyInfoFlag = BitFlag(bsc);
            pesCrcFlag = BitFlag(bsc);
            pesExtensionFlag = BitFlag(bsc);
            pesHeaderDataLength = BitCursorReader<8>(bsc);
            if(ptsDtsFlags == PTS_Only) {
                porting::uint8_t marker = BitCursorReader<4>(bsc);
                (void)marker;
                PCR::PCR_BASE_TYPE ptsBase = 0;
                ptsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<3>(bsc)) << 30;
                marker = BitCursorReader<1>(bsc);
                ptsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<15>(bsc)) << 15;
                marker = BitCursorReader<1>(bsc);
                ptsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<15>(bsc));
                marker = BitCursorReader<1>(bsc);
                pts = PCR(ptsBase, 0);
            } else if(ptsDtsFlags == PTS_And_DTS) {
                porting::uint8_t marker = BitCursorReader<4>(bsc);
                (void)marker;
                PCR::PCR_BASE_TYPE ptsBase = 0;
                ptsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<3>(bsc)) << 30;
                marker = BitCursorReader<1>(bsc);
                ptsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<15>(bsc)) << 15;
                marker = BitCursorReader<1>(bsc);
                ptsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<15>(bsc));
                marker = BitCursorReader<1>(bsc);
                marker = BitCursorReader<4>(bsc);
                PCR::PCR_BASE_TYPE dtsBase = 0;
                dtsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<3>(bsc)) << 30;
                marker = BitCursorReader<1>(bsc);
                dtsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<15>(bsc)) << 15;
                marker = BitCursorReader<1>(bsc);
                dtsBase |= static_cast<PCR::PCR_BASE_TYPE>(BitCursorReader<15>(bsc));
                marker = BitCursorReader<1>(bsc);
                pts = PCR(ptsBase, 0);
                dts = PCR(dtsBase, 0);
            } else {
                // no PTS or DTS
            }
        }
    }

    bool TSPacketSC::TSPes::isAudioStream() const {
        using namespace PesHeaderNames;
        // check for Stream Id pattern 110x xxxx
        return (streamId & AudioIdMask) == AudioIdPrefix;
    }

    bool TSPacketSC::TSPes::isVideoStream() const {
        using namespace PesHeaderNames;
        // check for Stream Id pattern 1110 xxxx
        return ((streamId & VideoIdMask) == VideoIdPrefix);
    }

    abr::porting::uint8_t TSPacketSC::TSPes::getStreamType() const {
        using namespace PesHeaderNames;
        if(isVideoStream()) {
            return VideoIdPrefix;
        } else if(isAudioStream()) {
            return AudioIdPrefix;
        } else {
            return 0;
        }
    }
    abr::porting::uint8_t TSPacketSC::TSPes::getStreamNumber() const {
        using namespace PesHeaderNames;
        if(isVideoStream()) {
            return (streamId & VideoIdNumber);
        } else if(isAudioStream()) {
            return (streamId & AudioIdNumber);
        } else {
            return 0;
        }
    }

    unsigned int TSPacketSC::TSPes::getHeaderLength() const {
        using namespace PesHeaderNames;
        unsigned int length = 6; // minimum number of bytes until streamId
        if (streamId != program_stream_map
            && streamId != padding_stream
            && streamId != private_stream_2
            && streamId != ECM_stream
            && streamId != EMM_stream
            && streamId != program_stream_directory
            && streamId != DSMCC_stream
            && streamId != H222_1_type_E)
        {
            length += 3 + pesHeaderDataLength;
        } else {
            // no extra length fields
        }
        return length;
    }

    size_t TSPacketSC::TSAdaptationField::SizeBits() const {
        return BITS_IN_BYTE * byteSize;
    }

    TSPacketSC::TSPacketSC(const ScatterCursor& cursor)
        : m_cursor(cursor, TS_PACKET_SIZE)
        , m_header(m_cursor)
        , m_adaptationField(m_cursor, m_header)
    {
    }
    TSPacketSC::~TSPacketSC() {}

    bool TSPacketSC::checkSyncByte() const {
        return (m_header.syncByte == SYNC_BYTE);
    }

    bool TSPacketSC::isTEISet() const {
        return m_header.transportErrorIndicator;
    }

    bool TSPacketSC::isPUSISet() const {
        return m_header.payloadUnitStartIndicator;
    }

    bool TSPacketSC::isPrioritySet() const {
        return m_header.transportPriority;
    }

    unsigned short TSPacketSC::getPID() const {
        return m_header.pid;
    }

    TSPacketSC::TSC TSPacketSC::getTransportScramblingControl() const {
        return static_cast<TSC>(m_header.transportScramblingControl);
    }

    TSPacketSC::AF TSPacketSC::getAdaptationFieldControl() const {
        return static_cast<AF>(m_header.adaptationFieldControl);
    }

    unsigned char TSPacketSC::getContinuityCounter() const {
        return m_header.continuityCounter;
    }

    const PCR& TSPacketSC::getPcr(bool* isDiscontinuous) const {
        if(isDiscontinuous != NULL) {
            *isDiscontinuous = m_adaptationField.discontinuityIndicator;
        }
        return m_adaptationField.pcr;
    }

    ScatterCursor TSPacketSC::getPacketPayload() const {
        ScatterCursor packet(m_cursor);
        ScatterCursor payload;

        packet.move(TS_HEADER_SIZE);
        switch(getAdaptationFieldControl()) {
        case AF_Both:  // adaptation field AND payload - calculate offset.
            // offset past the packet header + adaptation field size indicator + adaptation field
            {
                const unsigned short adaptationFieldSize = static_cast<unsigned short>(1 + m_adaptationField.adaptationFieldLength);
                if(adaptationFieldSize < TS_PAYLOAD_SIZE) {
                    packet.move(adaptationFieldSize);
                    payload = packet;
                } else {
                    // This means the adaptation field is >= the packet but it should have space for some payload
                    // Lets act like there is no payload
                }
            }
            break;
        case AF_PayloadOnly:
            payload = packet;
            break;
        case AF_Undefined:
        case AF_AdaptationOnly:
        default:
            break;
        }
        return payload;
    }

    ScatterCursor TSPacketSC::getSectionData() const {
         ScatterCursor section = getPacketPayload();
         if(isPUSISet() && section.getRemainingBytes() > 0) {
             const porting::uint8_t pointerField = section.get8();
             section.move(pointerField);
         }
         return section;
    }

    bool TSPacketSC::parsePesHeader(unsigned short* pSize, unsigned char* streamType, PCR* pPTStime, PCR* pDTStime, unsigned int *pesHeaderDataLength) const {
        bool pesHeaderRetrieved = false;

        if(pPTStime != NULL) {
            pPTStime->invalidate();
        }
        if(pDTStime != NULL) {
            pDTStime->invalidate();
        }

        if(checkSyncByte()) {
            ScatterCursor section = getPacketPayload();
            *pSize = static_cast<unsigned short>(section.getRemainingBytes());
            if(isPUSISet() && section.getRemainingBytes() > 0) {
                const TSPes pes(section);
                if (pes.packetStartCodePrefix == 0x000001) {
                    pesHeaderRetrieved = true;
                    bool foundAc3 = false;
                    if (pes.streamId == PesHeaderNames::private_stream_1) {
                        // Private stream 1 can be used for AC-3 audio
                        // to distinguish this and subtitle data we inspect the rest of the packet
                        // If there is enough data to include the AC-3 sync frame after the PES header
                        // we consider this to be audio data
                        ScatterCursor data(section);
                        data.move(pes.getHeaderLength());
                        if (data.getRemainingBytes() >= 2) {
                            const abr::porting::uint8_t first = data.get8();
                            const abr::porting::uint8_t second = data.get8();
                            if (first == 0x0B && second == 0x77) {
                                // AC-3 sync frame
                                foundAc3 = true;
                            } else {
                                // private stream data doesn't look like AC-3 audio?
                                LOG_LOW("Ignoring PTS for Private PES, doesn't look like AC-3 Audio.");
                            }
                        } else {
                            LOG_LOW("Ignoring PTS for Private PES, not enough data to detect AC-3 Audio.");
                        }
                    }

                    if(pes.isVideoStream() || pes.isAudioStream() || foundAc3) {
                        if(streamType) {
                            if (foundAc3) {
                                *streamType = PesHeaderNames::AudioIdPrefix;
                            } else {
                                *streamType = pes.getStreamType();
                            }
                        }
                        if(pes.pesPacketLength != 0) {
                            const unsigned short distanceToStart = 3;
                            // total size minus that used in the PES header.
                            *pSize = static_cast<unsigned short>(pes.pesPacketLength - pes.pesHeaderDataLength - distanceToStart);
                        }
                        if (pPTStime) {
                            *pPTStime = pes.pts;
                        }
                        if(pDTStime) {
                            *pDTStime = pes.dts;
                        }
                    }
                    if(pesHeaderDataLength) {
                        *pesHeaderDataLength = pes.pesHeaderDataLength;
                    }
                }
            }
        }
        return pesHeaderRetrieved;
    }

} // namespace iso13818_1 // LCOV_EXCL_LINE
