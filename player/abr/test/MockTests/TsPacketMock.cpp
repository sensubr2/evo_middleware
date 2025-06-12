#include "TsPacketMock.h"
#include "AbrCommon.h"
#include "BitstreamBuffer.h"

#include <vector>
#include <iterator>

namespace iso13818_1 {

    namespace test {
        class TsPacketMockData : public std::vector<unsigned char> {
        };
        // static assert that our mock class is the same size as a TS packet
        char assert_TsPacketMockBuffer_is_188_bytes[(sizeof(test::TsPacketMockBuffer) == TS_PACKET_SIZE) ? 1 : -1];
    }

TSPacket::TSPacket(unsigned char* const data)
: m_data(bitstream::BitstreamBuffer<unsigned char*>(data, TS_PACKET_SIZE * BITS_IN_BYTE)) {
    test::TsPacketMock mock(m_data.getBuffer());
    mock.mockData = static_cast<test::TsPacketMockData*>(NULL);
}

TSPacket::~TSPacket() {
    test::TsPacketMock mock(m_data.getBuffer());
    test::TsPacketMockData* d = mock.mockData;
    if(d != 0) {
        delete d;
        mock.mockData = static_cast<test::TsPacketMockData*>(NULL);
    }
}

#ifdef PACKET_HAS_TIMESTAMP
const PCR& TSPacket::getTimestamp() const {
    return m_timeStamp;
}

void TSPacket::setTimestamp(const PCR& time) {
}
#endif

bool TSPacket::checkSyncByte() const {
    return true;
}

bool TSPacket::isTEISet() const {
    return false;
}

void TSPacket::updateTEI(const bool isSet) {
}

bool TSPacket::isPUSISet() const {
    test::TsPacketMock mock(m_data.getBuffer());
    return mock.pes.streamType != 0 || mock.section.crc != 0;
}

void TSPacket::updatePUSI(const bool isSet) {
}

void TSPacket::updatePriority(const bool isSet){
}

bool TSPacket::isPrioritySet() const {
    return false;
}

unsigned short TSPacket::getPID(void) const {
    test::TsPacketMock mock(m_data.getBuffer());
    return mock.pid;
}

void TSPacket::setPID(const unsigned short usPID) {
}

TSPacket::TSC TSPacket::getTransportScramblingControl() const {
    test::TsPacketMock mock(m_data.getBuffer());
    return static_cast<TSPacket::TSC>(static_cast<unsigned char>(mock.tsc));
}

void TSPacket::setTransportScramblingControl(const TSPacket::TSC tscBits) {
}

TSPacket::AF TSPacket::getAdaptationFieldControl() const {
    return AF_Undefined;
}

void TSPacket::setAdaptationFieldControl(TSPacket::AF af)	{
}

unsigned char TSPacket::getContinuityCounter() const	{
    return 0;
}

void TSPacket::setContinuityCounter(const unsigned char ucContinuityCounter) {
}

PCR TSPacket::getPcr(bool* isDiscontinuous) const {
    test::TsPacketMock mock(m_data.getBuffer());
    return PCR(mock.af.pcr);
}

void TSPacket::setPcr(const PCR& pcrNewPCR) {
}

void TSPacket::setPcrDiscontinuity(const bool isSet) {
}

unsigned char* TSPacket::getPacketPayload(unsigned short* pSize) const	{
    //if the caller tries to get at the payload then it's necessary to do some work to
    //reconstruct a valid payload if it is distributed between PES header and a payload.
    //Copy the relevant information into the mockdata member (a vector) and
    //return that
    test::TsPacketMock mock(m_data.getBuffer());
    test::TsPacketMockData *data = mock.mockData;
    if(data == 0) {
        mock.mockData = new test::TsPacketMockData;
        data = mock.mockData;
    }
    if(mock.pes.streamType != 0) {
        //insert a PES header
        data->push_back(0);
        data->push_back(0);
        data->push_back(1);
        std::copy(m_data.getBuffer().getData() + test::TsPacketMock::StreamTypeStart/BITS_IN_BYTE,
            m_data.getBuffer().getData() + test::TsPacketMock::PtsStart/BITS_IN_BYTE,
            std::back_inserter(*data));
    }
    std::copy(static_cast<unsigned char*>(mock.payload),
        static_cast<unsigned char*>(mock.payload) + mock.payloadLength,
        std::back_inserter(*data));
    *pSize = data->size();
    return !data->empty() ? &data->front() : 0;
}

/**
 * Access the payload as though it is the start of a section.
 * This function will allow for the pointer field for you.
 * NB. The out parameter is not the size of the section but rather the number of bytes in the payload. THe
 * caller is responsible for acquiring the number of bytes in the section itself.
 * @param[out] size		The number of bytes from the position indicated by the pointer field to the end of the packet.
 */
unsigned char* TSPacket::getSectionData(unsigned short& size)	const {
    test::TsPacketMock mock(m_data.getBuffer());
    if(mock.section.crc != 0) {
        //fake section is enough to hold the crc only
        size = 7;
        return m_data.getBuffer().getData() + test::TsPacketMock::TableIdStart/BITS_IN_BYTE;
    } else {
        return 0;
    }
}

bool TSPacket::parsePesHeader(unsigned short* pSize, unsigned char* streamType, PCR* pPTStime, PCR* pDTStime, unsigned int *pesHeaderDataLength) const {
    bool pesHeaderRetrieved = false;
    test::TsPacketMock mock(m_data.getBuffer());
    if(mock.pes.streamType != 0) {
        if(streamType != 0) {
            *streamType = mock.pes.streamType;
        }
        if(pPTStime != 0) {
            *pPTStime = iso13818_1::PCR(mock.pes.pts);
        }
        *pSize = mock.pes.pesLength;
        pesHeaderRetrieved = true;
    }
    return pesHeaderRetrieved;
}

unsigned char *TSPacket::getData() const {
    return m_data.getBuffer().getData();
}

}
