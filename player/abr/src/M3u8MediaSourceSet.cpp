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
#include "M3u8MediaSourceSet.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

namespace m3u8 {

M3u8MediaSourceSet::M3u8MediaSourceSet(const DurationMs targetDurationMs, int versionNumber, bool iframesOnly)
    : m_targetDurationMs(targetDurationMs)
    , m_versionNumber(versionNumber)
    , m_iframesOnly(iframesOnly)
    , m_assetType(ABR_ASSET_TYPE_LIVE)
    , m_reloadRequired(false)
{
}

bool M3u8MediaSourceSet::isIFrameOnly() const {
    return m_iframesOnly;
}

//For debug use only - uncomment here and in .h file if needed - don't forget to check if m_mediaSources exists
/*
void M3u8MediaSourceSet::dumpMediaSourceSet() {
    uint32_t  media_source_set_size = (unsigned)size();
    fprintf( stderr, "MediaSourceSet %p. %u entries\n", this, media_source_set_size );
    uint32_t i = 0;

    for ( M3u8MediaSourceSet::const_iterator it = begin(); it != end(); ++it ) {
        if ((i < 4) // the first four
            ||(i >= (media_source_set_size-8))) // and the last eight
        {
            ByteRangeUri* uri = (*it).m_uriDetails.get();
            if ( uri ) {
                fprintf( stderr, "%lu]  %s %lu %s\n", (*it).m_mediaSequenceNo.value(), uri->getAbsoluteUri().toString().c_str(),
                                                        (*it).m_durationMs.value(), (*it).m_utcAsEpochMs.toString().c_str() );
            }
        }
        i++;
    }
}
*/

bool M3u8MediaSourceSet::trimToSequence( unsigned long seq ) {
    std::vector<M3u8MediaSource>::iterator it;
    for ( it = begin(); it != end(); ++it ) {
        if ( (*it).m_mediaSequenceNo.value() == seq ) {
            break;
        }
    }
    if ( it == end() ) {
        return false;    /* we would end up trimming everything (caller will reset parser) */
    }
    if ( it == begin() ) {
        return true;    /* nothing to trim */
    }
    erase( begin(), it );
    return true;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif

