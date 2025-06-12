#include "ForEachCircularBufferEntryTest.h"
#include "ForEachCircularBufferEntry.h"
#include "TsMock.h"

namespace abr { namespace test {

class CallCounter {
private:
    int _count;
public:
    CallCounter() : _count(0) {
    }
    void operator()(iso13818_1::TSPacket &pkt) {
        if(_count == pkt.getPID()) {
            ++_count;
        }
    }
    operator int() const {
        return _count;
    }
};

TEST_F(ForEachCircularBufferEntryTest, canIgnoreAux) {
    iso13818_1::test::TsMock ts;
    ts.packet(0).nextPacket(1);

    ABR_CIRCULAR_BUFFER_ENTRY entry;
    entry.p_buff = reinterpret_cast<char*>(ts.operator unsigned char *());
    entry.buff_length = static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE);
    entry.buff_aux_length = 0;
    entry.p_buff_aux = 0;
    entry.user_data = 0;

    CallCounter counter;
    forEachCircularBufferEntry(&entry, counter);

    EXPECT_EQ(2, counter);
}

TEST_F(ForEachCircularBufferEntryTest, canIncludeAux) {
    iso13818_1::test::TsMock ts;
    ts.packet(0).nextPacket(1);
    iso13818_1::test::TsMock aux;
    aux.packet(2).nextPacket(3);

    ABR_CIRCULAR_BUFFER_ENTRY entry;
    entry.p_buff = reinterpret_cast<char*>(ts.operator unsigned char *());
    entry.buff_length = static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE);
    entry.p_buff_aux = reinterpret_cast<char*>(aux.operator unsigned char *());;
    entry.buff_aux_length = static_cast<unsigned long>(aux.size() * iso13818_1::TS_PACKET_SIZE);
    entry.user_data = 0;

    CallCounter counter;
    forEachCircularBufferEntry(&entry, counter);

    EXPECT_EQ(4, counter);
}

}}
