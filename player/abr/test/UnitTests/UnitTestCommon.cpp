
#include "TSPacket.h"

namespace abr{
namespace test {

void fakeTSPacket(char * pPkt,
        unsigned short pid,
        iso13818_1::PCR pcr,
        iso13818_1::PCR pts) {
    bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, iso13818_1::ts_packet::Type> accessor(bitstream::BitstreamBuffer<char *>(pPkt, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE));
    unsigned char afLength = 0;

    memset(pPkt, 0, iso13818_1::TS_PACKET_SIZE);
    accessor.get<iso13818_1::ts_packet::SYNC_BYTE>() = iso13818_1::SYNC_BYTE;
    if (pts.isValid()) {
        accessor.get<iso13818_1::ts_packet::PAYLOAD_UNIT_START_INDICATOR>() = 1;
    }
    accessor.get<iso13818_1::ts_packet::PID>() = pid;
    if (pcr.isValid()) {
        afLength = 8;
        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD_CONTROL>() = 3;

        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
            ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_LENGTH>() = afLength;
        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
            ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
            ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR_FLAG>() = 1;
        accessor.get<iso13818_1::ts_packet::ADAPTATION_FIELD>()
            ->get<iso13818_1::ts_packet::adaptation_field::ADAPTATION_FIELD_PAYLOAD>()
            ->get<iso13818_1::ts_packet::adaptation_field::payload::PCR>()
            ->get<iso13818_1::ts_packet::adaptation_field::payload::pcr::PROGRAM_CLOCK_REFERENCE_BASE>() = pcr.getBase();
    }

    bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<char *>, iso13818_1::pes::Type>
        pesData(bitstream::BitstreamBuffer<char *>(pPkt + iso13818_1::TS_HEADER_SIZE + afLength + 1, (iso13818_1::TS_PAYLOAD_SIZE - (afLength + 1)) * BITS_IN_BYTE));

#if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
    pesData.get<iso13818_1::pes::PACKET_START_CODE_PREFIX>() = 0x01000000;
#else
    pesData.get<iso13818_1::pes::PACKET_START_CODE_PREFIX>() = 0x00000001;
#endif
    pesData.get<iso13818_1::pes::STREAM_ID>() = 0xe0;

    if (pts.isValid()) {
        bitstream::LocalStorage<bitstream::Uimsbf<3> > pts32_30((pts.getBase() >> 30) & 0x7);
        pts32_30.preCommit(pts32_30.m_value);
        bitstream::LocalStorage<bitstream::Uimsbf<15> > pts29_15((pts.getBase() >> 15) & 0x7FFF);
        pts29_15.preCommit(pts29_15.m_value);
        bitstream::LocalStorage<bitstream::Uimsbf<15> > pts14_0(pts.getBase() & 0x7FFF);
        pts14_0.preCommit(pts14_0.m_value);

        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_FLAGS>() = 0x2;
        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()
            ->get<iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_32_30>() = pts32_30.m_value;
        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()
            ->get<iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_29_15>() = pts29_15.m_value;
        pesData.get<iso13818_1::pes::STREAM_ID_GROUP_1>()
            ->get<iso13818_1::pes::stream_id_group_1::PTS_DTS_10>()
            ->get<iso13818_1::pes::stream_id_group_1::pts_dts_10::PTS_14_0>() = pts14_0.m_value;
    }
}

} // test

} // abr
