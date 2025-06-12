/*
 * Copyright (c) 2014: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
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

namespace legacy_abr { namespace id3 {
    /// Namespace for the parsing of different parts of the ID3 tag
    namespace detail {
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
            enum Fields {
                IDENTIFIER,
                MAJOR_VERSION,
                MINOR_VERSION,
                UNSYNCHRONISATION,
                EXTENDED_HEADER,
                EXPERIMENTAL,
                FOOTER,
                RESERVED,
                RESERVED1,
                LENGTH1,
                RESERVED2,
                LENGTH2,
                RESERVED3,
                LENGTH3,
                RESERVED4,
                LENGTH4
            };

            typedef bitstream::Field16<
                bitstream::LocalStorage,
                Fields,
                bitstream::Uimsbf<24>, IDENTIFIER,
                bitstream::Uimsbf<8>, MAJOR_VERSION,
                bitstream::Uimsbf<8>, MINOR_VERSION,
                bitstream::Uimsbf<1>, UNSYNCHRONISATION,
                bitstream::Uimsbf<1>, EXTENDED_HEADER,
                bitstream::Uimsbf<1>, EXPERIMENTAL,
                bitstream::Uimsbf<1>, FOOTER,
                bitstream::Uimsbf<4>, RESERVED,
                bitstream::Uimsbf<1>, RESERVED1,
                bitstream::Uimsbf<7>, LENGTH1,
                bitstream::Uimsbf<1>, RESERVED2,
                bitstream::Uimsbf<7>, LENGTH2,
                bitstream::Uimsbf<1>, RESERVED3,
                bitstream::Uimsbf<7>, LENGTH3,
                bitstream::Uimsbf<1>, RESERVED4,
                bitstream::Uimsbf<7>, LENGTH4
            > Type;

            Type m_fields;

            const legacy_abr::porting::uint32_t m_validIdentifier;

            explicit ID3v2Header(legacy_abr::porting::uint32_t identifier) : m_validIdentifier(identifier)
            {}
        public:
            static const unsigned short m_size = 10;           // total size of this data in bytes

            ID3v2Header() : m_validIdentifier(0x494433)  // "ID3"
            {}

            /// @returns true if parsing is complete
            bool parse(ContiguousBuffer &buffer) {
                bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::make_buffer(buffer, m_size));
                return !parser.eof() && parser.parseAll(m_fields);
            }

            /// @returns true if ID3 identifier is correct and version is supported, Version 2.4 is supported
            /// Version 2.3 should be compatible but frame sizes are not necessarily synchsafe so unsynchronisation may have been applied
            /// Version 2.2 has different frame format, 3 byte id and 3 byte size
            bool isValid() const {
                // Id matches expected value
                if(m_fields.get<IDENTIFIER>().m_data.m_value == m_validIdentifier) {
                    // version is known
                    if(m_fields.get<MAJOR_VERSION>().m_data.m_value == 4) {
                        // reserved bits should be zero
                        if(m_fields.get<RESERVED>().m_data.m_value == 0) {
                            if(m_fields.get<RESERVED1>().m_data.m_value == 0 && 
                                m_fields.get<RESERVED2>().m_data.m_value == 0 && 
                                m_fields.get<RESERVED3>().m_data.m_value == 0 && 
                                m_fields.get<RESERVED4>().m_data.m_value == 0)
                            {
                                return true;
                            }
                        }
                    }
                }
                return false;
            }
            /// @returns true if unsynchronisation is applied on all frames
            bool hasUnsynchronisation() const {
                return m_fields.get<UNSYNCHRONISATION>().m_data.m_value == 1;
            }
            /// @returns true if the header is followed by an extended header.
            bool hasExtendedHeader() const {
                return m_fields.get<EXTENDED_HEADER>().m_data.m_value == 1;
            }
            /// @returns true when the ID3 tag is in an experimental stage.
            bool hasExperimental() const {
                return m_fields.get<EXPERIMENTAL>().m_data.m_value == 1;
            }
            /// @returns true when a footer structure is present at the very end of the tag. (footer is a repeat of the header)
            bool hasFooter() const {
                return m_fields.get<FOOTER>().m_data.m_value == 1;
            }
            /// @returns the length of data used for the extended header, ID3 frames and padding after the header
            size_t getLength() const {
                return (static_cast<size_t>(m_fields.get<LENGTH1>().m_data.m_value) << 21) |
                    (static_cast<size_t>(m_fields.get<LENGTH2>().m_data.m_value) << 14) |
                    (static_cast<size_t>(m_fields.get<LENGTH3>().m_data.m_value) << 7) |
                    static_cast<size_t>(m_fields.get<LENGTH4>().m_data.m_value);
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

            enum Fields {
                RESERVED1,
                LENGTH1,
                RESERVED2,
                LENGTH2,
                RESERVED3,
                LENGTH3,
                RESERVED4,
                LENGTH4
            };

            typedef bitstream::Field8<
                bitstream::LocalStorage,
                Fields,
                bitstream::Uimsbf<1>, RESERVED1,
                bitstream::Uimsbf<7>, LENGTH1,
                bitstream::Uimsbf<1>, RESERVED2,
                bitstream::Uimsbf<7>, LENGTH2,
                bitstream::Uimsbf<1>, RESERVED3,
                bitstream::Uimsbf<7>, LENGTH3,
                bitstream::Uimsbf<1>, RESERVED4,
                bitstream::Uimsbf<7>, LENGTH4
                // ignoring any extended flags here
            > Type;

            Type m_fields;
        public:
            /// @returns true if parsing is complete
            bool parse(ContiguousBuffer &buffer) {
                bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::make_buffer(buffer, m_size));
                return !parser.eof() && parser.parseAll(m_fields);
            }
            /// @returns true if reserved bits are 0 as expected
            bool isValid() const {
                if(m_fields.get<RESERVED1>().m_data.m_value == 0 && 
                    m_fields.get<RESERVED2>().m_data.m_value == 0 && 
                    m_fields.get<RESERVED3>().m_data.m_value == 0 && 
                    m_fields.get<RESERVED4>().m_data.m_value == 0) {
                        return true;
                }
                return false;
            }
            /// @returns the length of data used for the extended header
            size_t getLength() const {
                return (static_cast<size_t>(m_fields.get<LENGTH1>().m_data.m_value) << 21) |
                    (static_cast<size_t>(m_fields.get<LENGTH2>().m_data.m_value) << 14) |
                    (static_cast<size_t>(m_fields.get<LENGTH3>().m_data.m_value) << 7) |
                    static_cast<size_t>(m_fields.get<LENGTH4>().m_data.m_value);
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
            enum Fields {
                FRAME_ID,
                RESERVED1,
                LENGTH1,
                RESERVED2,
                LENGTH2,
                RESERVED3,
                LENGTH3,
                RESERVED4,
                LENGTH4,
                FRAME_STATUS_FLAGS,
                RESERVED5,
                GROUPING_IDENTITY_FLAG,
                RESERVED6,
                COMPRESSION_FLAG,
                ENCRYPTION_FLAG,
                UNSYNCHRONISATION_FLAG,
                DATA_LENGTH_INDICATOR_FLAG
            };

            typedef bitstream::Field17<
                bitstream::LocalStorage,
                Fields,
                bitstream::Uimsbf<32>, FRAME_ID,
                bitstream::Uimsbf<1>, RESERVED1,
                bitstream::Uimsbf<7>, LENGTH1,
                bitstream::Uimsbf<1>, RESERVED2,
                bitstream::Uimsbf<7>, LENGTH2,
                bitstream::Uimsbf<1>, RESERVED3,
                bitstream::Uimsbf<7>, LENGTH3,
                bitstream::Uimsbf<1>, RESERVED4,
                bitstream::Uimsbf<7>, LENGTH4,
                bitstream::Uimsbf<8>, FRAME_STATUS_FLAGS,
                bitstream::Uimsbf<1>, RESERVED5,
                bitstream::Uimsbf<1>, GROUPING_IDENTITY_FLAG,
                bitstream::Uimsbf<2>, RESERVED6,
                bitstream::Uimsbf<1>, COMPRESSION_FLAG,
                bitstream::Uimsbf<1>, ENCRYPTION_FLAG,
                bitstream::Uimsbf<1>, UNSYNCHRONISATION_FLAG,
                bitstream::Uimsbf<1>, DATA_LENGTH_INDICATOR_FLAG
            > Type;

            Type m_fields;

            /**
             * Helper function to remove ID3 unsynchronisation scheme
             * Tag creator will have replaced any 0xFF 0xEn or 0xFF 0xFn combinations with 0xFF 0x00 0xEn or 0xFF 0x00 0xFn
             * Any 0xFF 0x00 combinations were replaced with 0xFF 0x00 0x00
             * To decode, any 0x00 byte preceeded by a 0xFF byte will be removed
             * @param cb Contiguous buffer to scan and copy to destination
             * @param maxLen Maximum size of buffer to process
             * @param destination Destination for processed data
             */
            static void RemoveUnsynchronisationFromData(ContiguousBuffer& cb, size_t maxLen, porting::vector<char>& destination) {
                bool wasFF = false;
                size_t pos = 0;
                while(!cb.eof() && pos < maxLen) {
                    if(cb[pos] == 0 && wasFF) {
                        wasFF = false;
                    } else {
                        wasFF = (static_cast<unsigned char>(cb[pos]) == 0xFF);
                        destination.push_back(cb[pos]);
                    }
                    ++pos;
                }
            }

        public:
            static const unsigned short m_size = 10;           // total size of this data in bytes
            
            /// @returns true if parsing is complete
            bool parse(ContiguousBuffer &buffer) {
                // Is this right, doesn't this eliminate the benifit of the Contiguous Buffer?
                bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::make_buffer(buffer, m_size));
                return !parser.eof() && parser.parseAll(m_fields);
            }
            /// @returns true if reserved bits are 0 as expected
            bool isValid() const {
                if(m_fields.get<RESERVED1>().m_data.m_value == 0 && 
                    m_fields.get<RESERVED2>().m_data.m_value == 0 && 
                    m_fields.get<RESERVED3>().m_data.m_value == 0 && 
                    m_fields.get<RESERVED4>().m_data.m_value == 0)
                {
                    return true;
                }
                return false;
            }
            /// @returns the length of data used within the frane
            size_t getLength() const {
                return (static_cast<size_t>(m_fields.get<LENGTH1>().m_data.m_value) << 21) |
                    (static_cast<size_t>(m_fields.get<LENGTH2>().m_data.m_value) << 14) |
                    (static_cast<size_t>(m_fields.get<LENGTH3>().m_data.m_value) << 7) |
                    static_cast<size_t>(m_fields.get<LENGTH4>().m_data.m_value);
            }
            /// @returns the identifier for this frame
            legacy_abr::porting::uint32_t getFrameID() const {
                return m_fields.get<FRAME_ID>().m_data.m_value;
            }
            /// @returns the length of data from the start of the Frame header to the next Frame
            size_t getTotalLength() const {
                return m_size + getLength();
            }
            
            /// @returns true if there is a group identifier byte
            bool hasGroupingInformation() const {
                return m_fields.get<GROUPING_IDENTITY_FLAG>().m_data.m_value == 1;
            }
            /// @returns true if contents have been compressed
            bool hasCompression() const {
                return m_fields.get<COMPRESSION_FLAG>().m_data.m_value == 1;
            }
            /// @returns true if contents have been encrypted
            bool hasEncryption() const {
                return m_fields.get<ENCRYPTION_FLAG>().m_data.m_value == 1;
            }
            /// @returns true if contents have been unsynchronised
            bool hasUnsynchronisation() const {
                return m_fields.get<UNSYNCHRONISATION_FLAG>().m_data.m_value == 1;
            }
            /// @returns true if frame length after compression, encryption and unsynchronisation has been removed follows
            bool hasDataLengthIndicator() const {
                return m_fields.get<DATA_LENGTH_INDICATOR_FLAG>().m_data.m_value == 1;
            }

            /**
             * @param buffer Buffer pointing to start of ID3v2Frame, header will be skipped over by this function
             * @returns array of data after removing unsynchronisation logic and removing extra frame header bytes indicated by the flags
             */
            porting::vector<char> getFrameData(const ContiguousBuffer &buffer) const {
                porting::vector<char> result;
                result.reserve(getLength());
                if(hasCompression() || hasEncryption()) {
                    // don't know what to do to remove this
                } else {
                    ContiguousBuffer cb(buffer);
                    cb += m_size; // skip over header data
                    if(hasUnsynchronisation()) {
                        RemoveUnsynchronisationFromData(cb, getLength(), result);
                    } else {
                        size_t pos = 0;
                        size_t maxLen = getLength();
                        while(!cb.eof() && pos < maxLen) {
                            result.push_back(cb[pos]);
                            ++pos;
                        }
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
            static const legacy_abr::porting::uint32_t FrameId = 0x50524956; // "PRIV"
            
            /**
             * Extracts Owner identifier and private data from the parsed Frame
             * @param frame ID3v2Frame header that has been parsed
             * @param buffer Data from start of IDv2Frame header
             * @returns true if owner and data is extracted
             */
            bool parse(const ID3v2Frame& frame, const ContiguousBuffer &buffer) {
                m_owner.clear();
                m_data.clear();
                bool result = false;
                if(frame.getLength() <= buffer.remainingSize()) {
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
            const legacy_abr::porting::string& getOwner() {
                return m_owner;
            }
            
            /// @returns private data
            const legacy_abr::porting::vector<char>& getData() {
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

            enum Fields {
                RESERVED,
                PTS
            };

            typedef bitstream::Field2<
                bitstream::LocalStorage,
                Fields,
                bitstream::Uimsbf<31>, RESERVED,
                bitstream::Uimsbf<33>, PTS
            > Type;

            Type m_fields;
        public:
            /// @returns true if the owner matches Apple owner string and parsing of private data succeeded
            bool parse(const legacy_abr::porting::string& owner, const legacy_abr::porting::vector<char>& data) {
                bool result = false;
                if(owner == "com.apple.streaming.transportStreamTimestamp") {
                    bitstream::BitstreamParser<bitstream::BitstreamBuffer<const char*> > parser(bitstream::make_buffer(data, m_size));
                    result = (!parser.eof() && parser.parseAll(m_fields));
                }
                return result;
            }
            /// @returns th PTS value extracted during the parse
            legacy_iso13818_1::PCR getPTS() {
                return legacy_iso13818_1::PCR(m_fields.get<PTS>().m_data.m_value, 0);
            }
        };

    }
}
}

#endif // ID3_TAG_PARSER_DETAIL_H
