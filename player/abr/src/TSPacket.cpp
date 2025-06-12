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
#include "TSPacket.h"

#include "BitstreamRead.h"
#include "PesHeaderTypes.h"

namespace iso13818_1 {

/*
 * Following groups of consts/inlines allow access to the
 *   - TS Packet Header
 *   - Adaptation Data
 *   - PES data
 * using just a pointer to the start of a defined section of data.
 * This defined section matches the 'structs' that were previously defined for
 * these data items.
 *
 * Layout is:
 *  - const MASKs, to isolate the bits in question from the bytes that contain them
 *  - const SHIFTs
 *  - inline Get/Set functions, to access the values
 */

/* TS Packet Header */

TSPacket::TSPacket(unsigned char* const data) :
    m_data(bitstream::BitstreamBuffer<unsigned char *>(data, TS_PACKET_SIZE * BITS_IN_BYTE), bitstream::EmptyDecodingProfile()) {
}

TSPacket::~TSPacket() {
}

#ifdef PACKET_HAS_TIMESTAMP
const PCR& TSPacket::getTimestamp() const {
    return m_timeStamp;
}

void TSPacket::setTimestamp(const PCR& time) {
    m_timeStamp = time;
}
#endif

bool TSPacket::checkSyncByte() const {
    return m_data.get<iso13818_1::ts_packet::SYNC_BYTE>() == SYNC_BYTE;
}

bool TSPacket::isTEISet() const {
    return m_data.get<iso13818_1::ts_packet::TRANSPORT_ERROR_INDICATOR>() == 1;
}

void TSPacket::updateTEI(const bool isSet) {
    m_data.get<iso13818_1::ts_packet::TRANSPORT_ERROR_INDICATOR>() = isSet;
}

bool TSPacket::isPUSISet() const {
    return m_data.get<iso13818_1::ts_packet::PAYLOAD_UNIT_START_INDICATOR>() == 1;
}

void TSPacket::updatePUSI(const bool isSet) {
    m_data.get<iso13818_1::ts_packet::PAYLOAD_UNIT_START_INDICATOR>() = isSet;
}

void TSPacket::updatePriority(const bool isSet) {
    m_data.get<iso13818_1::ts_packet::TRANSPORT_PRIORITY>() = isSet;
}

bool TSPacket::isPrioritySet() const {
    return m_data.get<iso13818_1::ts_packet::TRANSPORT_PRIORITY>() == 1;
}

unsigned short TSPacket::getPID() const {
    return m_data.get<iso13818_1::ts_packet::PID>();
}

void TSPacket::setPID(const unsigned short pid) {
    m_data.get<iso13818_1::ts_packet::PID>() = pid;
}

TSPacket::TSC TSPacket::getTransportScramblingControl() const {
    return static_cast<TSC>(
        static_cast<abr::porting::uint8_t>(m_data.get<iso13818_1::ts_packet::TRANSPORT_SCRAMBLING_CONTROL>()));
}

void TSPacket::setTransportScramblingControl(const TSPacket::TSC tscBits) {
    m_data.get<iso13818_1::ts_packet::TRANSPORT_SCRAMBLING_CONTROL>() = static_cast<abr::porting::uint8_t>(tscBits);
}

TSPacket::AF TSPacket::getAdaptationFieldControl() const {
    return static_cast<AF>(
        static_cast<abr::porting::uint8_t>(
            m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD_CONTROL>()));
}

void TSPacket::setAdaptationFieldControl(TSPacket::AF af) {
    m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD_CONTROL>() = static_cast<abr::porting::uint8_t>(af);
}

unsigned char TSPacket::getContinuityCounter() const {
    return m_data.get<iso13818_1::ts_packet::CONTINUITY_COUNTER>();
}

void TSPacket::setContinuityCounter(const unsigned char continuityCounter) {
    m_data.get<iso13818_1::ts_packet::CONTINUITY_COUNTER>() = continuityCounter;
}


PCR TSPacket::getPcr(bool* isDiscontinuous) const {
    PCR pcrPCR;

    if(getAdaptationFieldControl() & AF_AdaptationOnly) {
        m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>();
        if (
            m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_LENGTH>() != 0) {
            if (
                m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                    ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                    ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR_FLAG>()) {

                PCR::PCR_BASE_TYPE pcrBase =
                    m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                    ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                    ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR>()
                    ->get<iso13818_1::ts_packet::adaptation_field::payload::pcr::PROGRAM_CLOCK_REFERENCE_BASE>();

                PCR::PCR_BASE_TYPE pcrExt =
                    m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                    ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                    ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR>()
                    ->get<iso13818_1::ts_packet::adaptation_field::payload::pcr::PROGRAM_CLOCK_REFERENCE_EXTENSION>();

                pcrPCR = iso13818_1::PCR(pcrBase * static_cast<PCR::PCR_BASE_TYPE>(300) + pcrExt);
            }
            if(isDiscontinuous != NULL) {
                *isDiscontinuous =
                    m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                        ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                        ->get<iso13818_1::ts_packet::adaptation_field::payload::DISCONTINUITY_INDICATOR>() == 1;
            }
        }
    }

    return pcrPCR;
}

void TSPacket::setPcr(const PCR& pcrNewPCR) {
    if (getAdaptationFieldControl() & AF_AdaptationOnly) {
        if (m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_LENGTH>() != 0) {
            if (
                m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR_FLAG>() == 1) {
                if (pcrNewPCR.isValid()) {
                    PCR::PCR_BASE_TYPE pcrBase = pcrNewPCR.getBase();
                    abr::porting::uint16_t pcrExt = pcrNewPCR.getExt(pcrBase);

                    m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                        ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                        ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR>()
                        ->get<iso13818_1::ts_packet::adaptation_field::payload::pcr::PROGRAM_CLOCK_REFERENCE_BASE>() = pcrBase;

                    m_data.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
                        ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
                        ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR>()
                        ->get<iso13818_1::ts_packet::adaptation_field::payload::pcr::PROGRAM_CLOCK_REFERENCE_EXTENSION>() = pcrExt;
                }
            }
        }
    }
}

void TSPacket::setPcrDiscontinuity(const bool isSet) {
    m_data
        .get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
        ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
        ->get<iso13818_1::ts_packet::adaptation_field::payload::DISCONTINUITY_INDICATOR>() = 1;
}

unsigned char* TSPacket::getPacketPayload(unsigned short* pSize) const    {
    unsigned char* pPayloadStart = NULL;

    switch(getAdaptationFieldControl()) {
    case AF_Both:  // adaptation field AND payload - calculate offset.
        // offset past the packet header + adaptation field size indicator + adaptation field
        {
            const unsigned short adaptationFieldSize = static_cast<unsigned short>(1 + m_data.getBuffer().getData()[TS_HEADER_SIZE]);
            if(adaptationFieldSize < TS_PAYLOAD_SIZE) {
                *pSize = static_cast<unsigned short>(TS_PAYLOAD_SIZE - adaptationFieldSize);
                pPayloadStart = m_data.getBuffer().getData() + TS_HEADER_SIZE + adaptationFieldSize;
            } else {
                // This means the adaptation field is >= the packet but it should have space for some payload
                // Lets act like there is no payload
                *pSize = 0;
                pPayloadStart = NULL;
            }
        }
        break;
    case AF_PayloadOnly:
        *pSize = TS_PAYLOAD_SIZE;
        pPayloadStart = m_data.getBuffer().getData() + TS_HEADER_SIZE;
        break;
    case AF_Undefined:
    case AF_AdaptationOnly:
    default:
        *pSize = 0;
        pPayloadStart = NULL;
        break;
    }

    return pPayloadStart;
}

/**
 * Access the payload as though it is the start of a section.
 * This function will allow for the pointer field for you.
 * NB. The out parameter is not the size of the section but rather the number of bytes in the payload. THe
 * caller is responsible for acquiring the number of bytes in the section itself.
 * @param[out] size        The number of bytes from the position indicated by the pointer field to the end of the packet.
 */
unsigned char* TSPacket::getSectionData(unsigned short& size) const {

    unsigned char* pSectionStart = getPacketPayload(&size);

    if(isPUSISet() && pSectionStart != NULL) {
        if((1 + *pSectionStart) < size) {
            size = static_cast<unsigned short>(size - (1 + *pSectionStart));
            pSectionStart += (1 + *pSectionStart);
        } else {
            // pointer field pointed outside the packet!
            // give up and act like there is no payload
            size = 0;
            pSectionStart = NULL;
        }
    }

    return pSectionStart;
}

static iso13818_1::PCR reconstructPts(
    bitstream::LocalStorage<bitstream::Uimsbf<3> >::LocalStorageType bits32_30,
    bitstream::LocalStorage<bitstream::Uimsbf<15> >::LocalStorageType bits29_15,
    bitstream::LocalStorage<bitstream::Uimsbf<15> >::LocalStorageType bits14_0) {
    enum {
        BIT_OFFSET_32_30 = 30,
        BIT_OFFSET_29_15 = 15
    };
    bitstream::LocalStorage<bitstream::Uimsbf<3> > pcr32_30(bits32_30);
    bitstream::LocalStorage<bitstream::Uimsbf<15> > pcr29_15(bits29_15);
    bitstream::LocalStorage<bitstream::Uimsbf<15> > pcr14_0(bits14_0);

    pcr32_30.postRead(pcr32_30.m_value);
    pcr29_15.postRead(pcr29_15.m_value);
    pcr14_0.postRead(pcr14_0.m_value);

    return iso13818_1::PCR(
        static_cast<iso13818_1::PCR::PCR_BASE_TYPE>(pcr32_30.m_value) << BIT_OFFSET_32_30 |
        static_cast<iso13818_1::PCR::PCR_BASE_TYPE>(pcr29_15.m_value) << BIT_OFFSET_29_15 |
        static_cast<iso13818_1::PCR::PCR_BASE_TYPE>(pcr14_0.m_value)
        , 0);}

bool TSPacket::parsePesHeader(unsigned short* pSize, unsigned char* streamType, PCR* pPTStime, PCR* pDTStime, unsigned int *pesHeaderDataLength) const {
    bool pesHeaderRetrieved = false;

    if(pPTStime != NULL) {
        pPTStime->invalidate();
    }
    if(pDTStime != NULL) {
        pDTStime->invalidate();
    }

    if(checkSyncByte()) {
        unsigned short payloadSize = 0;
        unsigned char* pSectionStart = getPacketPayload(&payloadSize);
        if (pSize) {
            *pSize = payloadSize;
        }
        if(isPUSISet() && pSectionStart != NULL) {

            bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<unsigned char*>, iso13818_1::pes::Type, bitstream::EmptyDecodingProfile> pesData(
                bitstream::BitstreamBuffer<unsigned char*>(pSectionStart, (TS_PACKET_SIZE - (pSectionStart - m_data.getBuffer().getData())) * BITS_IN_BYTE));

            bitstream::Read<iso13818_1::pes::Type, iso13818_1::pes::PACKET_START_CODE_PREFIX> startCode(pesData);

            static char pesStartCodePrefix[3] = { 0x00, 0x00, 0x01 };

            enum {
                AUDIO_STREAM_ID = 0xc0,
                VIDEO_STREAM_ID = 0xe0,
                PRIVATE_STREAM_ID = 0xbd,
            };

            if (startCode == pesStartCodePrefix) {
                bitstream::Read<iso13818_1::pes::Type, iso13818_1::pes::STREAM_ID> streamId(pesData);

                bitstream::Read<iso13818_1::pes::stream_id_group_1::Type, iso13818_1::pes::stream_id_group_1::PES_HEADER_LENGTH>
                    headerLength(*pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>());

                bool foundAc3 = false;
                if (streamId == PRIVATE_STREAM_ID) {
                    // Private stream 1 can be used for AC-3 audio
                    // to distinguish this and subtitle data we inspect the rest of the packet
                    // If there is enough data to include the AC-3 sync frame after the PES header
                    // we consider this to be audio data
                    if (payloadSize >= 6 + 3 + headerLength + 2) {
                        unsigned char* dataStart = pSectionStart + 6 + 3 + headerLength;
                        if (dataStart[0] == 0x0B && dataStart[1] == 0x77) {
                            // AC-3 audio
                            foundAc3 = true;
                        } else {
                            LOG_LOW("Ignoring PTS for Private PES, doesn't look like AC-3 Audio.");
                        }
                    } else {
                        LOG_LOW("Ignoring PTS for Private PES, not enough data to detect AC-3 Audio.");
                    }
                }

                if ((streamId &0xE0) == AUDIO_STREAM_ID || (streamId &0xF0) == VIDEO_STREAM_ID || foundAc3) {
                    if (streamType) {
                        if (streamId == PRIVATE_STREAM_ID) {
                            // private audio stream is used for AC-3 audio
                            *streamType = AUDIO_STREAM_ID;
                        } else {
                            if ((streamId & 0xF0) == VIDEO_STREAM_ID) {
                                *streamType = VIDEO_STREAM_ID;
                            } else {
                                *streamType = AUDIO_STREAM_ID;
                            }
                        }
                    }

                    // The size of the pes from the point of the size field.
                    bitstream::Read<iso13818_1::pes::Type, iso13818_1::pes::PES_PACKET_LENGTH> packetLength(pesData);
                    if(packetLength != 0) {
                        const unsigned short distanceToStart = 3;
                        // total size minus that used in the PES header.
                        *pSize = static_cast<unsigned short>(packetLength - headerLength - distanceToStart);
                    }

                    bitstream::Read<iso13818_1::pes::stream_id_group_1::Type, iso13818_1::pes::stream_id_group_1::PTS_DTS_FLAGS>
                        ptsDtsFlags(*pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>());

                    enum {
                        PTS_DTS_FLAGS_PTS_ONLY = 0x2,
                        PTS_DTS_FLAGS_PTS_AND_DTS = 0x3
                    };

                    if (ptsDtsFlags == PTS_DTS_FLAGS_PTS_ONLY && pPTStime) {
                        bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_10::Type, iso13818_1::pes::stream_id_group_1::pts_dts_10::BIN_VALUE_0010> bv0010(
                            *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>());
                        *pPTStime = reconstructPts(
                            bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_10::Type, iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_32_30>(
                            *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()),
                            bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_10::Type, iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_29_15>(
                            *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()),
                            bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_10::Type, iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_14_0>(
                            *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()));
                    } else if (ptsDtsFlags == PTS_DTS_FLAGS_PTS_AND_DTS) {

                        if (pPTStime) {
                            *pPTStime = reconstructPts(
                                bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_11::Type, iso13818_1::pes::stream_id_group_1::pts_dts_11::PTS_32_30>(
                                *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_11>()),
                                bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_11::Type, iso13818_1::pes::stream_id_group_1::pts_dts_11::PTS_29_15>(
                                *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_11>()),
                                bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_11::Type, iso13818_1::pes::stream_id_group_1::pts_dts_11::PTS_14_0>(
                                *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_11>()));
                        }
                        if (pDTStime) {
                            *pDTStime = reconstructPts(
                                bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_11::Type, iso13818_1::pes::stream_id_group_1::pts_dts_11::DTS_32_30>(
                                *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_11>()),
                                bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_11::Type, iso13818_1::pes::stream_id_group_1::pts_dts_11::DTS_29_15>(
                                *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_11>()),
                                bitstream::Read<iso13818_1::pes::stream_id_group_1::pts_dts_11::Type, iso13818_1::pes::stream_id_group_1::pts_dts_11::DTS_14_0>(
                                *pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_11>()));
                        }
                    } else {
                        // MISRA requirement to terminate if-else-if with an unconditional else
                    }
                }

                if (pesHeaderDataLength) {
                    *pesHeaderDataLength = headerLength;
                }

                pesHeaderRetrieved = true;
            }
        }
    } else {
        LOG_LOW("TSPacket with bad sync byte, can't parse PES Header");
        pesHeaderRetrieved = false; // this isn't a TS packet!
    }

    return pesHeaderRetrieved;
}

unsigned char *TSPacket::getData() const {
    return m_data.getBuffer().getData();
}

} // namespace iso13818_1 // LCOV_EXCL_LINE
