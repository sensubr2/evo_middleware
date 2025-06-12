/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ID3TagParser.h"
#include "ID3TagParserDetail.h"

namespace abr {

namespace id3 {

    namespace detail {

        porting::uint32_t readId3SynchsafeInt(BitScatterCursor &bitCursor, bool& reservedBitsZeroed) {
            porting::uint8_t RESERVED1 = BitCursorReader<1>(bitCursor);
            porting::uint32_t LENGTH1 = BitCursorReader<7>(bitCursor);
            porting::uint8_t RESERVED2 = BitCursorReader<1>(bitCursor);
            porting::uint32_t LENGTH2 = BitCursorReader<7>(bitCursor);
            porting::uint8_t RESERVED3 = BitCursorReader<1>(bitCursor);
            porting::uint32_t LENGTH3 = BitCursorReader<7>(bitCursor);
            porting::uint8_t RESERVED4 = BitCursorReader<1>(bitCursor);
            porting::uint32_t LENGTH4 = BitCursorReader<7>(bitCursor);
            reservedBitsZeroed &= (RESERVED1 == 0) && (RESERVED2 == 0) && (RESERVED3 == 0) && (RESERVED4 == 0);
            return (LENGTH1 << 21) | (LENGTH2 << 14) | (LENGTH3 << 7) | (LENGTH4);
        }

    } // namespace detail

    bool ID3v2Parser::hasID3Tag(const ScatterCursor& buffer) {
        const static size_t ID3_LENGTH = 3;
        const static char ID3_MARKER[] = "ID3";
        char tagData[ID3_LENGTH];
        BitScatterCursor tag(buffer);
        // reads the first 3 bytes into an array and compares them to the ID3 marker
        // using BitScatterCursor instead of ScatterCursor::get8() should be faster as the contiguous buffer data is cached
        tagData[0] = static_cast<char>(BitCursorReader<8>(tag));
        tagData[1] = static_cast<char>(BitCursorReader<8>(tag));
        tagData[2] = static_cast<char>(BitCursorReader<8>(tag));
        return (memcmp(tagData, ID3_MARKER, ID3_LENGTH) == 0);
    }

    bool ID3v2Parser::parse(const ScatterCursor& buffer) {
        using namespace detail;
        size_t remainingFrameData = 0;
        bool result = false;
        ID3v2Header header;
        ScatterCursor sc(buffer);
        if(header.parse(sc) && header.isValid()) {
            // is an ID3 tag
            result = true;
            remainingFrameData = header.getLength();
            sc += ID3v2Header::m_size;
            if(header.hasExtendedHeader()) {
                // skip over extended header
                ID3v2ExtendedHeader extHeader;
                if(extHeader.parse(sc) && extHeader.isValid()) {
                    sc += extHeader.getLength();
                    remainingFrameData -= extHeader.getLength();
                } else {
                    // parsing failure
                    result = false;
                }
            }
            // loop through all ID3 frames until we find the PTS timestamp
            while(result && sc.getRemainingBytes() >= 0 && remainingFrameData != 0) {
                ID3v2Frame frame;
                if(frame.parse(sc) && frame.isValid()) {
                    if(frame.getFrameID() == ID3v2PRIV::FrameId) {
                        // parsed frame is a PRIV frame, parse the data inside
                        ID3v2PRIV privFrame;
                        if(privFrame.parse(frame, sc)) {
                            ID3_TransportStreamTimestamp timestamp;
                            if(timestamp.parse(privFrame.getOwner(), privFrame.getData())) {
                                // owner matches Apple PTS owner, get the PTS data
                                m_pts = timestamp.getPTS();
                            }
                        }
                    } else {
                        // unknown frame type
                    }
                    sc += frame.getTotalLength();
                    remainingFrameData -= frame.getTotalLength();
                } else {
                    // parsing failure
                    result = false;
                    break;
                }
            }
            m_endOfID3DataOffset = header.getTotalLength();
        }
        return result;
    }

} // namespace id3

} // namespace abr // LCOV_EXCL_LINE
