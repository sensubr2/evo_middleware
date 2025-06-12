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
#ifndef PIDFINDER_H
#define PIDFINDER_H

#include "PortableObjects.h"

namespace legacy_abr {

/**
 * A class to find pids in a transport stream and provide a callback for each pid found.
 */
class PidFinder : public porting::set<porting::uint16_t> {
public:
    /// The base type used as a container.
    typedef porting::set<porting::uint16_t> BaseType;

    /**
     * Find the configured pids and call back for each pid found.
     * For each found pid, a callback is made which should take the following 
     * parameters.
     *  - pid: The pid that was found from the container.
     *  - buffer: A pointer to the original buffer provided for finding.
     *  - tsPacket: A pointer to the first byte of the packet found.
     *  - removePid: A bool reference that indicates if searching for this pid is complete.
     * The callback must return a boolean to indicate if we should continue 
     * searching for the pid.  When no more pids are left for searching, or the 
     * end of the buffer has been reached, the function returns.
     * Only complete TS packets will be searched.
     *
     * If the callback indicates that a pid should no longer be searched for,
     * then it is permenantly removed from the pid search map, even for 
     * subsequent calls and needs to be readded if it is required to be 
     * searched for on the next find call.
     *
     * Similarly, new pids can be added for search before, during or after
     * a findPids call has been made, however the finder does not provide
     * thread safety.
     *
     * @param F The callback function signature.
     * @param buffer The buffer to search.
     * @param bufferSizeBytes The size of the buffer in bytes.
     * @param callback A callback for each found pid, parameters are (pid, buffer, ts packet buffer ptr);
     * @return The byte after the last packet examined.
     */
    template<typename F>
    unsigned char *findPids(unsigned char *buffer, const size_t bufferSizeBytes, F callback);
};

} // namespace abr

#include "PidFinderInline.h"

#endif
