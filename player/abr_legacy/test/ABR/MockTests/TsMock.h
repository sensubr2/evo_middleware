#ifndef __TS_MOCK_H__
#define __TS_MOCK_H__

#include "TsPacketMock.h"
#include <memory>
#include <vector>
#include <ostream>

namespace iso13818_1 { namespace test {

/**
 * Allows construction of a fake MPEG-2 TS for testing code that uses TSPacket.
 */
class TsMock {
public:
    class TsPacketModifier;
    /**
     * A payload modifier can only touch the contents of a packet's payload.
     */
    class TsPayloadModifier {
    protected:
        TsMock &_parent;
        TsPayloadModifier(TsMock &parent);
    public:
        /**
         * Modify (or create) the packet's PES header
         */
        TsPayloadModifier &pes(const iso13818_1::PCR& pts, const unsigned char streamType, const unsigned short pesDataLength = 0);
        /**
         * Set the bytes after the (optional) PES header that make up the rest of the packet payload.
         */
        TsPayloadModifier &payload(unsigned char *payload, const unsigned char payloadLength);
        /**
         * Generate a dummy section payload with crc.
         */
        TsPayloadModifier &section(const unsigned char tableID, const int crc);
        /**
         * Create a new packet in the stream (this is a convenience function that uses the parent TsMock).
         */
        TsPacketModifier &nextPacket(const unsigned short pid);
    };
    /**
     * A packet modifier can modify any of the contents of a packet.
     */
    class TsPacketModifier : public TsPayloadModifier {
    private:
        //Only the mock can access the constructor
        TsPacketModifier(TsMock &parent);
    public:
        /**
         * Create the packet's adaptation field.
         * As it is not possible to insert multiple af, the return value is only a TsPayloadModifier.
         */
        TsPayloadModifier &af(const iso13818_1::PCR &pcr);
        /**
         * Set the packet's tsc bits.
         */
        TsPacketModifier &tsc(const iso13818_1::TSPacket::TSC t);
        //Allow the mock to create an instance of this
        friend class TsMock;
    };
    //The payload modifier can touch the underlying structure directly.
    friend class TsPayloadModifier;
    /**
     * Return the number of packets in the fake TS.
     */
    std::streamsize size() const;
    /**
     * Return a pointer for use with TSPacket
     */
    operator unsigned char *() const;
    /**
     * Create a new packet in this stream.
     */
    TsPacketModifier &packet(const unsigned short pid);
private:
    ///The underlying stream
    std::vector<TsPacketMockBuffer> _stream;
    ///Helper object for safe creation of test streams
    std::auto_ptr<TsPacketModifier> _packet;
};

}}

#endif
