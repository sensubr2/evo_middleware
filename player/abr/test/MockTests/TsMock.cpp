#include "TsMock.h"
#include "TsPacketMock.h"

namespace iso13818_1 { namespace test {

std::streamsize TsMock::size() const {
    return _stream.size();
}
TsMock::operator unsigned char *() const {
    return const_cast<unsigned char*>(_stream.front()._bytes);
}
TsMock::TsPacketModifier &TsMock::packet(const unsigned short pid) {
    if(_stream.empty()) {
        _packet.reset(new TsPacketModifier(*this));
    }
    TsPacketMockBuffer pkt;
    ::memset(&pkt, 0, sizeof(pkt));
    bitstream::BitstreamBuffer<unsigned char*> buffer(pkt._bytes, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE);
    test::TsPacketMock mock(buffer);
    mock.pid = pid;
    mock.af.pcr = iso13818_1::PCR().getValue();

    _stream.push_back(pkt);
    return *_packet;
}

TsMock::TsPacketModifier::TsPacketModifier(iso13818_1::test::TsMock &parent) : TsPayloadModifier(parent) {
}

TsMock::TsPayloadModifier &TsMock::TsPacketModifier::af(const iso13818_1::PCR &pcr) {
    bitstream::BitstreamBuffer<unsigned char*> buffer(_parent._stream.back()._bytes, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE);
    test::TsPacketMock mock(buffer);
    mock.af.pcr = pcr.getValue();
    return *this;
}

TsMock::TsPacketModifier &TsMock::TsPacketModifier::tsc(const iso13818_1::TSPacket::TSC t) {
    bitstream::BitstreamBuffer<unsigned char*> buffer(_parent._stream.back()._bytes, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE);
    test::TsPacketMock mock(buffer);
    mock.tsc = t;
    return *this;
}

TsMock::TsPayloadModifier::TsPayloadModifier(iso13818_1::test::TsMock &parent) : _parent(parent) {
}

TsMock::TsPayloadModifier &TsMock::TsPayloadModifier::pes(const iso13818_1::PCR& pts, const unsigned char streamType, const unsigned short pesDataLength) {
    bitstream::BitstreamBuffer<unsigned char*> buffer(_parent._stream.back()._bytes, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE);
    test::TsPacketMock mock(buffer);
    mock.pes.streamType = streamType;
    mock.pes.pts = pts.getValue();
    mock.pes.pesLength = pesDataLength;
    mock.pes.flags = 0x0404;
    return *this;
}
TsMock::TsPayloadModifier &TsMock::TsPayloadModifier::payload(unsigned char *payload, const unsigned char payloadLength) {
    bitstream::BitstreamBuffer<unsigned char*> buffer(_parent._stream.back()._bytes, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE);
    test::TsPacketMock mock(buffer);
    mock.payload = payload;
    mock.payloadLength = payloadLength;
    return *this;
}

TsMock::TsPayloadModifier &TsMock::TsPayloadModifier::section(const unsigned char tableID, const int crc) {
    bitstream::BitstreamBuffer<unsigned char*> buffer(_parent._stream.back()._bytes, iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE);
    test::TsPacketMock mock(buffer);
    mock.section.id = tableID;
    mock.section.crc = crc;
    return *this;
}

TsMock::TsPacketModifier &TsMock::TsPayloadModifier::nextPacket(const unsigned short pid) {
    return _parent.packet(pid);
}

}}
