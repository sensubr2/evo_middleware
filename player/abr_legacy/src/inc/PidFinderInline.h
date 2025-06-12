/*
 * Copyright (c) 2012: NDS Limited 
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
#ifndef PIDFINDERINLINE_H
#define PIDFINDERINLINE_H

#include "PidFinder.h"

#include "TSPacket.h"

namespace legacy_abr {

template<typename F>
unsigned char *PidFinder::findPids(unsigned char *buffer, const size_t sizeBytes, F callback) {
    size_t byteCount = 0;
    //calculate integer number of packets provided (ignore partials)
    const size_t tsPacketAligned = legacy_iso13818_1::roundDownToPacketSize(sizeBytes);
    for (; (byteCount < tsPacketAligned) && !BaseType::empty(); byteCount += legacy_iso13818_1::TS_PACKET_SIZE) {
        legacy_iso13818_1::TSPacket pkt(&buffer[byteCount]);

        if(!pkt.checkSyncByte()) {
            break; // Not a TS Packet!
        }

        porting::uint16_t pid = pkt.getPID();

        BaseType::iterator i = porting::find(BaseType::begin(), BaseType::end(), pid);
        if (i != BaseType::end()) {
            bool continueSearchingForPid = true;
            // Boost bind wont compile using a temporary. No idea why! :(
            unsigned char *packetStart = buffer + byteCount;
            callback(pid, buffer, packetStart, porting::ref(continueSearchingForPid));
            // Pid found in pid finder map.
            if (!continueSearchingForPid) {
                // Iterator 'i' could have been invalidated by container 
                // operation from callback.  Search again for the pid.
                i = porting::find(BaseType::begin(), BaseType::end(), pid);

                // If we found the pid, then erase it.
                if (i != BaseType::end()) {
                    BaseType::erase(i);
                }
            }
        }
    }

    return &buffer[byteCount];
}

} // namespace abr

#endif
