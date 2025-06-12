/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ID3_TAG_PARSER_DETAIL_H
#define ID3_TAG_PARSER_DETAIL_H

#include "AbrCommon.h"
#include "ContiguousBuffer.h"
#include "BitstreamBuffer.h"
#include "BitstreamLocalStorage.h"
#include "BitstreamParser.h"
#include "BitstreamStructures.h"
#include "PCR.h"

#include "BitScatterCursor.h"
#include "Primitive.h"

namespace abr { namespace id3 {
    namespace detail {

        /**
         * Helper for parsing 32 bit synchsafe integer (top bit of each byte is zero to avoid looking like an audio sync-word
         * @param bitCursor Source to read 4 bytes from
         * @param[out] reservedBitsZeroed True if the top bits are all zero (sanity check of source content)
         * @returns parsed integer after combining the 4 bytes
         */
        porting::uint32_t readId3SynchsafeInt(BitScatterCursor &bitCursor, bool& reservedBitsZeroed);

        /**
         * Uses BitstreamParser to extract ID3v2 header from first 10 bytes of buffer
         *
         * Format is:
         *  ID3v2/file identifier      "ID3"
         *  ID3v2 version              $04 00
         *  ID3v2 flags                %abcd0000
         *  ID3v2 size             4 * %0xxxxxxx
         * Size is stored as a 32 bit synchsafe integer (top bit of each byte is zero to avoid looking like an audio sync-word
         */
        class ID3v2Header {
        protected:
            const abr::porting::uint32_t m_validIdentifier;

            Primitive<porting::uint32_t> m_identifier;
            Primitive<porting::uint8_t> m_majorVersion;
            Primitive<porting::uint8_t> m_minorVersion;
            Primitive<bool> m_unsynchronisation;
            Primitive<bool> m_extendedHeader;
            Primitive<bool> m_experimental;
            Primitive<bool> m_footer;
            Primitive<porting::uint32_t> m_length;
            Primitive<bool> m_zeroReservedBits;

            explicit ID3v2Header(abr::porting::uint32_t identifier) : m_validIdentifier(identifier)
            {}
        public:
            static const unsigned short m_size = 10;           // total size of this data in bytes

            ID3v2Header()
                : m_validIdentifier(0x494433)  // "ID3"
            {}

            /// @returns true if parsing is complete
            bool parse(const ScatterCursor &buffer) {
                BitScatterCursor bitCursor(ScatterCursor(buffer, m_size));
                m_identifier = BitCursorReader<24>(bitCursor);
                m_majorVersion = BitCursorReader<8>(bitCursor);
                m_minorVersion = BitCursorReader<8>(bitCursor);
                m_unsynchronisation = (BitCursorReader<1>(bitCursor) == 1);
                m_extendedHeader = (BitCursorReader<1>(bitCursor) == 1);
                m_experimental = (BitCursorReader<1>(bitCursor) == 1);
                m_footer = (BitCursorReader<1>(bitCursor) == 1);
                porting::uint8_t RESERVED = BitCursorReader<4>(bitCursor);
                bool zeroReservedBits = (RESERVED == 0);
                m_length = readId3SynchsafeInt(bitCursor, zeroReservedBits);
                m_zeroReservedBits = zeroReservedBits;
                return buffer.getRemainingBytes() >= m_size;
            }

            /// @returns true if ID3 identifier is correct and version is supported, Version 2.4 is supported
            /// Version 2.3 should be compatible but frame sizes are not necessarily synchsafe so unsynchronisation may have been applied
            /// Version 2.2 has different frame format, 3 byte id and 3 byte size
            bool isValid() const {
                // Id matches expected value
                if(m_identifier == m_validIdentifier) {
                    // version is known
                    if(m_majorVersion == 4) {
                        // reserved bits should be zero
                        if(m_zeroReservedBits) {
                            return true;
                        }
                    }
                }
                return false;
            }
            /// @returns true if unsynchronisation is applied on all frames
            bool hasUnsynchronisation() const {
                return m_unsynchronisation;
            }
            /// @returns true if the header is followed by an extended header.
            bool hasExtendedHeader() const {
                return m_extendedHeader;
            }
            /// @returns true when the ID3 tag is in an experimental stage.
            bool hasExperimental() const {
                return m_experimental;
            }
            /// @returns true when a footer structure is present at the very end of the tag. (footer is a repeat of the header)
            bool hasFooter() const {
                return m_footer;
            }
            /// @returns the length of data used for the extended header, ID3 frames and padding after the header
            size_t getLength() const {
                return static_cast<size_t>(m_length);
            }
            /// @returns the length of data from the start of the ID3 header to the end of the ID3 data
            size_t getTotalLength() const {
                return m_size + getLength() + (hasFooter() ? m_size : 0);
            }
        };

        /**
         * The extended header contains information that can provide further insight in the 
         * structure of the tag, but is not vital to the correct parsing of the tag information
         *
         * This class just extracts the size so that it can be skipped
         */
        class ID3v2ExtendedHeader {
            static const unsigned short m_size = 4;           // total size of this data in bytes
            
            Primitive<porting::uint32_t> m_length;
            Primitive<bool> m_zeroReservedBits;
        public:
            /// @returns true if parsing is complete
           bool parse(const ScatterCursor &buffer) {
                BitScatterCursor bitCursor(ScatterCursor(buffer, m_size));
                bool zeroReservedBits = false;
                m_length = readId3SynchsafeInt(bitCursor, zeroReservedBits);
                m_zeroReservedBits = zeroReservedBits;
                return buffer.getRemainingBytes() >= m_size;
            }
            /// @returns true if reserved bits are 0 as expected
            bool isValid() const {
                if(m_zeroReservedBits) {
                    return true;
                }
                return false;
            }
            /// @returns the length of data used for the extended header
            size_t getLength() const {
                return static_cast<size_t>(m_length);
            }
        };
        /**
         * Footer is same as header but identifier is "3DI" instead of "ID3"
         * Used for parsing backwards from the end of the ID3 tag.
         */
        class ID3v2Footer : public ID3v2Header {
        public:
            ID3v2Footer() : ID3v2Header(0x334449) {} // "3DI"
        };

        /**
         * All ID3v2 frames consists of one frame header followed by one or more fields containing
         * the actual information. The header is always 10 bytes and laid out as follows:
         *
         *  Frame ID      $xx xx xx xx  (four characters)
         *  Size      4 * %0xxxxxxx
         *  Flags         $xx xx
         *
         * @todo Frame compression, Frame Encryption and Frame Unsynchronisation support has not been implemented
         */
        class ID3v2Frame {
        protected:

            Primitive<porting::uint32_t> m_frameId;
            Primitive<porting::uint32_t> m_length;
            Primitive<porting::uint8_t> m_frameStatusFlags;
            Primitive<bool> m_groupingIdentityFlag;
            Primitive<bool> m_compressionFlag;
            Primitive<bool> m_encryptionFlag;
            Primitive<bool> m_unsynchronisationFlag;
            Primitive<bool> m_dataLengthIndicatorFlag;
            Primitive<bool> m_zeroReservedBits;

            /**
             * Helper function to remove ID3 unsynchronisation scheme
             * Tag creator will have replaced any 0xFF 0xEn or 0xFF 0xFn combinations with 0xFF 0x00 0xEn or 0xFF 0x00 0xFn
             * Any 0xFF 0x00 combinations were replaced with 0xFF 0x00 0x00
             * To decode, any 0x00 byte preceeded by a 0xFF byte will be removed
             * @param cb Contiguous buffer to scan and copy to destination
             * @param maxLen Maximum size of buffer to process
             * @param destination Destination for processed data
             */
            static void RemoveUnsynchronisationFromData(ScatterCursor &sc, size_t maxLen, porting::vector<char>& destination) {
                bool wasFF = false;
                uint64_t bytesNeeded = maxLen;
                while(bytesNeeded > 0) {
                    const ScatterListEntry entry = sc.getContiguousBlock(bytesNeeded);
                    if(entry.m_length == 0) {
                        break;
                    }
                    sc.move(entry.m_length);
                    for(size_t pos = 0; pos < entry.m_length; ++pos) {
                        if(entry.m_basePointer[pos] == 0 && wasFF) {
                            wasFF = false;
                        } else {
                            wasFF = (entry.m_basePointer[pos] == 0xFF);
                            destination.push_back(entry.m_basePointer[pos]);
                        }
                    }
                    bytesNeeded -= entry.m_length;
                }
            }

        public:
            static const unsigned short m_size = 10;           // total size of this data in bytes
                        
            /// @returns true if parsing is complete
            bool parse(const ScatterCursor &buffer) {
                BitScatterCursor bitCursor(ScatterCursor(buffer, m_size));
                m_frameId = BitCursorReader<32>(bitCursor);
                bool zeroReservedBits = true;
                m_length = readId3SynchsafeInt(bitCursor, zeroReservedBits);
                m_frameStatusFlags = BitCursorReader<8>(bitCursor);
                porting::uint8_t RESERVED5 = BitCursorReader<1>(bitCursor);
                m_groupingIdentityFlag = (BitCursorReader<1>(bitCursor) == 1);
                porting::uint8_t RESERVED6 = BitCursorReader<2>(bitCursor);
                m_compressionFlag = (BitCursorReader<1>(bitCursor) == 1);
                m_encryptionFlag = (BitCursorReader<1>(bitCursor) == 1);
                m_unsynchronisationFlag = (BitCursorReader<1>(bitCursor) == 1);
                m_dataLengthIndicatorFlag = (BitCursorReader<1>(bitCursor) == 1);
                zeroReservedBits &= (RESERVED5 == 0) && (RESERVED6 == 0);
                m_zeroReservedBits = zeroReservedBits;
                return buffer.getRemainingBytes() >= m_size;
            }
            /// @returns true if reserved bits are 0 as expected
            bool isValid() const {
                if(m_zeroReservedBits) {
                    return true;
                }
                return false;
            }
            /// @returns the length of data used within the frane
            size_t getLength() const {
                return static_cast<size_t>(m_length);
            }
            /// @returns the identifier for this frame
            abr::porting::uint32_t getFrameID() const {
                return m_frameId;
            }
            /// @returns the length of data from the start of the Frame header to the next Frame
            size_t getTotalLength() const {
                return m_size + getLength();
            }
            
            /// @returns true if there is a group identifier byte
            bool hasGroupingInformation() const {
                return m_groupingIdentityFlag;
            }
            /// @returns true if contents have been compressed
            bool hasCompression() const {
                return m_compressionFlag;
            }
            /// @returns true if contents have been encrypted
            bool hasEncryption() const {
                return m_encryptionFlag;
            }
            /// @returns true if contents have been unsynchronised
            bool hasUnsynchronisation() const {
                return m_unsynchronisationFlag;
            }
            /// @returns true if frame length after compression, encryption and unsynchronisation has been removed follows
            bool hasDataLengthIndicator() const {
                return m_dataLengthIndicatorFlag;
            }

            /**
             * @param buffer Buffer pointing to start of ID3v2Frame, header will be skipped over by this function
             * @returns array of data after removing unsynchronisation logic and removing extra frame header bytes indicated by the flags
             */
            porting::vector<char> getFrameData(const ScatterCursor &buffer) const {
                porting::vector<char> result;
                result.reserve(getLength());
                if(hasCompression() || hasEncryption()) {
                    // don't know what to do to remove this
                } else {
                    ScatterCursor sc(buffer);
                    sc += m_size; // skip over header data
                    if(hasUnsynchronisation()) {
                        RemoveUnsynchronisationFromData(sc, getLength(), result);
                    } else {
                        sc.getBytesAsVector(result, getLength());
                    }
                    size_t adjustment = 0;
                    if(hasGroupingInformation()) {
                        adjustment += 1; // skip over group identifier byte
                    }
                    if(hasDataLengthIndicator()) {
                        adjustment += 4; // skip over data length indicator
                    }
                    // remove non-data extras
                    if(adjustment > 0) {
                        if(adjustment >= result.size()) {
                            result.clear();
                        } else {
                            result = porting::vector<char>(result.begin() + adjustment, result.end());
                        }
                    }
                }
                return result;
            }
        };
        
        /**
         * This is a Private Frame, outside of the ID3 standard frame types
         * The format is:
         *
         *  Frame ID      P R I V  (four characters)
         *  Size      4 * %0xxxxxxx
         *  Flags         $xx xx
         *  Owner identifier      <text string> $00
         *  The private data      <binary data>
         */
        class ID3v2PRIV
        {
            porting::string m_owner;
            porting::vector<char> m_data;
        public:
            static const abr::porting::uint32_t FrameId = 0x50524956; // "PRIV"
            
            /**
             * Extracts Owner identifier and private data from the parsed Frame
             * @param frame ID3v2Frame header that has been parsed
             * @param buffer Data from start of IDv2Frame header
             * @returns true if owner and data is extracted
             */
            bool parse(const ID3v2Frame& frame, const ScatterCursor &buffer) {
                m_owner.clear();
                m_data.clear();
                bool result = false;
                if(frame.getLength() <= buffer.getRemainingBytes()) {
                    porting::vector<char> tempData = frame.getFrameData(buffer);
                    porting::vector<char>::iterator pos = tempData.begin();
                    while(pos != tempData.end() && *pos != 0) {
                        ++pos;
                    }
                    m_owner.assign(tempData.begin(), pos);
                    if(pos != tempData.end()) {
                        ++pos;
                        m_data.assign(pos, tempData.end());
                    }
                    result = true;
                }
                return result;
            }

            /// @returns owner string
            const abr::porting::string& getOwner() {
                return m_owner;
            }
            
            /// @returns private data
            const abr::porting::vector<char>& getData() {
                return m_data;
            }
        };
        
        /**
         * This is a helper for extracting a PTS timestamp from a Private frame following http://tools.ietf.org/html/draft-pantos-http-live-streaming-12#section-4
         * 
         *  Owner identifier:  "com.apple.streaming.transportStreamTimestamp"
         *  The private data:  a 33-bit MPEG-2 Program Elementary Stream timestamp expressed as a big-endian eight-octet number, with the upper 31 bits set to zero.
         */
        class ID3_TransportStreamTimestamp
        {
            static const unsigned short m_size = 8;           // total size of this data in bytes

            Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_ptsValue;

        public:
            /// @returns true if the owner matches Apple owner string and parsing of private data succeeded
            bool parse(const abr::porting::string& owner, const abr::porting::vector<char>& data) {
                bool result = false;
                if(owner == "com.apple.streaming.transportStreamTimestamp") {
                    ScatterCursor sc;
                    sc.addBuffer(reinterpret_cast<const unsigned char*>(&data[0]), data.size());
                    BitScatterCursor bitCursor(sc);
                    porting::uint32_t RESERVED = BitCursorReader<31>(bitCursor);
                    (void)RESERVED;
                    m_ptsValue = BitCursorReader<33>(bitCursor);
                    result = (sc.getRemainingBytes() >= m_size);
                }
                return result;
            }
            /// @returns th PTS value extracted during the parse
            iso13818_1::PCR getPTS() {
                return iso13818_1::PCR(m_ptsValue, 0);
            }
        };

    } // namespace detail
} // namespace id3 
} // namespace abr

#endif // ID3_TAG_PARSER_DETAIL_H
