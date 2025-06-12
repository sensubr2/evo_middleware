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
#include "ID3TagParser.h"
#include "ID3TagParserDetail.h"

namespace legacy_abr { namespace id3 {

    bool hasID3Tag(const char* buffer, size_t len) {
        const static size_t ID3_LENGTH = 3;
        const static char ID3_MARKER[] = "ID3";
        
        bool result = false;
        if(len >= ID3_LENGTH) {
            result = memcmp(buffer, ID3_MARKER, ID3_LENGTH) == 0;
        }
        return result;
    }

    bool ID3v2Parser::parse(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY& buffer) {
        using namespace detail;
        size_t remainingFrameData = 0;
        bool result = false;
        ID3v2Header header;
        ContiguousBuffer cb(buffer);
        if(header.parse(cb) && header.isValid()) {
            // is an ID3 tag
            result = true;
            remainingFrameData = header.getLength();
            cb += ID3v2Header::m_size;
            if(header.hasExtendedHeader()) {
                // skip over extended header
                ID3v2ExtendedHeader extHeader;
                if(extHeader.parse(cb) && extHeader.isValid()) {
                    cb += extHeader.getLength();
                    remainingFrameData -= extHeader.getLength();
                } else {
                    // parsing failure
                    result = false;
                }
            }
            // loop through all ID3 frames until we find the PTS timestamp
            while(result && !cb.eof() && remainingFrameData != 0) {
                ID3v2Frame frame;
                if(frame.parse(cb) && frame.isValid()) {
                    if(frame.getFrameID() == ID3v2PRIV::FrameId) {
                        // parsed frame is a PRIV frame, parse the data inside
                        ID3v2PRIV privFrame;
                        if(privFrame.parse(frame, cb)) {
                            ID3_TransportStreamTimestamp timestamp;
                            if(timestamp.parse(privFrame.getOwner(), privFrame.getData())) {
                                // owner matches Apple PTS owner, get the PTS data
                                m_pts = timestamp.getPTS();
                            }
                        }
                    } else {
                        // unknown frame type
                    }
                    cb += frame.getTotalLength();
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
}
}
