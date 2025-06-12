/*
 * Copyright (c) 2016: NDS Limited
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
#ifndef CSMLICENCE_H
#define CSMLICENCE_H

#include "ABR.h"
#include "Primitive.h"

namespace abr {

    /**
     * License provided by CSM
     * Must be used in one Start-Of-Chunk callback to notify TSP/DRM of new license
     *
     * The license is provided in a custom HTTP Header when requesting a segment
     * and needs to be added to one Start-Of-Chunk callback.
     * The segment that originally provided the header is discarded, due to timeouts or 
     * cancellation, then it must be added to the next segment.
     *
     * @note Hopefully this is just a temporary workaround and a better technique 
     *  can be found to pass license information instead of a HTTP Header
     */
    class CsmLicense {
    public:
        CsmLicense(const porting::string &csmLicense)
            : m_license(csmLicense)
        {}
        ~CsmLicense() {
            if(!used()) {
                LOG_WARNING("Discarding CSM License without using it");
            }
        }
        /// @returns true if getLicenseForStartOfChunk() has been called
        bool used() const { 
            return m_usedInStartOfChunkCallback;
        }
        /**
         * Gets the license, marks it as used
         * @param[out] licenseUsed  set to false if we have not previously used this license
         * @returns the license header
         */
        const porting::string& getLicenseForStartOfChunk(bool &licenseUsed) {
            licenseUsed = usedInStartOfChunk();
            return m_license;
        }
    private:
        Primitive<bool, false> m_usedInStartOfChunkCallback;
        porting::string m_license;

        /**
         * Marks this license as used
         * @returns false if we have not previously used this license
         */
        bool usedInStartOfChunk() { 
            bool previouslyUsed = m_usedInStartOfChunkCallback;
            m_usedInStartOfChunkCallback = true;
            return previouslyUsed;
        }
    };

}   // namespace abr

#endif // CSMLICENCE_H

