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
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8Representation.h"

#include "FileParserBase.h"
#include "M3u8ContentLoader.h"
#include "M3u8MediaSource.h"
#include "M3u8TagDetails.h"
#include "SubChannel.h" // for SUB_CHANNEL_PREFIX
#include "Casts.h"

namespace abr {

namespace m3u8 {

M3u8Representation::M3u8Representation(
    const porting::shared_ptr<ByteRangeUri>& uriDetails,
    const porting::string &name,
    M3u8Tag::TagMapType &tagMap,
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
    int16_t id,
    ABR_ASSET_TYPE assetType,
    DurationMs targetDuration
    ) :
        m_uriDetails(uriDetails),
        m_name(name),
        m_tagMap(&tagMap),
        m_mediaSources(mediaSources),
        m_assetType(assetType),
        m_targetDuration(targetDuration),
        m_streamUniqueId(id) {
}

const M3u8MediaSource *M3u8Representation::getMediaSourceBySequenceId(const unsigned long mediaSequenceNo, DurationMs& currentPosition) const {
    const M3u8MediaSource *mediaSource = 0;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = getMediaSourceSet();
    if (mediaSources.get()) {
        currentPosition = 0;
        for (M3u8MediaSourceSet::const_iterator mediaSourceIter = mediaSources->begin(); mediaSourceIter != mediaSources->end(); ++mediaSourceIter) {
            if (mediaSourceIter->m_mediaSequenceNo == mediaSequenceNo) {
                mediaSource = &*mediaSourceIter;
                break;
            }
            if (mediaSourceIter->m_discontinuityOffsetFromPrevious == 1) {
                // Work out size of discontinuity
                LOG_LOW("Discontinuity in playlist");
                if (mediaSourceIter->m_utcAsEpochMs.isValid() && mediaSourceIter != mediaSources->begin()) {
                    M3u8MediaSourceSet::const_iterator prev = mediaSourceIter; --prev;
                    currentPosition -= static_cast<DurationMs>(prev->m_durationMs); // remove the previous duration, as it will be added again with the differences of epochs
                    currentPosition += saturating_cast<DurationMs>((mediaSourceIter->m_utcAsEpochMs - prev->m_utcAsEpochMs)());
                }

            }
            // If a mediaSources is not found at the end, the current position
            // will be intentionally set to the end of the last segment
            currentPosition += static_cast<DurationMs>(mediaSourceIter->m_durationMs);
        }
    }

    return mediaSource;
}

const M3u8MediaSource *M3u8Representation::getMediaSourceByRelativeUri(const Uri& relativeUri, DurationMs& currentPosition) const {
    const M3u8MediaSource *mediaSource = 0;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = getMediaSourceSet();
    if (mediaSources.get()) {
        currentPosition = 0;
        M3u8MediaSourceSet::const_iterator mediaSourceIter;
        for (mediaSourceIter = mediaSources->begin(); mediaSourceIter != mediaSources->end(); ++mediaSourceIter) {
            if (mediaSourceIter->m_uriDetails->getRelativeUri() == relativeUri) {
                mediaSource = &*mediaSourceIter;
                break;
            }
            if (mediaSourceIter->m_discontinuityOffsetFromPrevious == 1) {
                // Work out size of discontinuity
                LOG_LOW("Discontinuity in playlist");
                if (mediaSourceIter->m_utcAsEpochMs.isValid() && mediaSourceIter != mediaSources->begin()) {
                    M3u8MediaSourceSet::const_iterator prev = mediaSourceIter; --prev;
                    currentPosition -= static_cast<DurationMs>(prev->m_durationMs); // remove the previous duration, as it will be added again with the differences of epochs
                    currentPosition += saturating_cast<DurationMs>((mediaSourceIter->m_utcAsEpochMs - prev->m_utcAsEpochMs)());
                }

            }
            // If a mediaSources is not found at the end, the current position
            // will be intentionally set to the end of the last segment
            currentPosition += static_cast<DurationMs>(mediaSourceIter->m_durationMs);
        }
    }

    return mediaSource;
}

const M3u8MediaSource *M3u8Representation::getMediaSourceByUriDetails(const ByteRangeUri& uriDetails, DurationMs& currentPosition) const {
    const M3u8MediaSource *mediaSource = 0;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = getMediaSourceSet();
    if (mediaSources.get()) {
        currentPosition = 0;
        M3u8MediaSourceSet::const_iterator mediaSourceIter;
        for (mediaSourceIter = mediaSources->begin(); mediaSourceIter != mediaSources->end(); ++mediaSourceIter) {
            if (mediaSourceIter->m_uriDetails->getRelativeUri() == uriDetails.getRelativeUri() &&
                mediaSourceIter->m_uriDetails->getByteRange() == uriDetails.getByteRange()) {

                mediaSource = &*mediaSourceIter;
                break;
            }
            if (mediaSourceIter->m_discontinuityOffsetFromPrevious == 1) {
                // Work out size of discontinuity
                LOG_LOW("Discontinuity in playlist");
                if (mediaSourceIter->m_utcAsEpochMs.isValid() && mediaSourceIter != mediaSources->begin()) {
                    M3u8MediaSourceSet::const_iterator prev = mediaSourceIter; --prev;
                    currentPosition -= static_cast<DurationMs>(prev->m_durationMs); // remove the previous duration, as it will be added again with the differences of epochs
                    currentPosition += saturating_cast<DurationMs>((mediaSourceIter->m_utcAsEpochMs - prev->m_utcAsEpochMs)());
                }

            }
            // If a mediaSources is not found at the end, the current position
            // will be intentionally set to the end of the last segment
            currentPosition += static_cast<DurationMs>(mediaSourceIter->m_durationMs);
        }
    }
    else {
        LOG_ERROR("No media sources associated with this representation");
    }

    return mediaSource;
}

const M3u8MediaSource *M3u8Representation::getMediaSourceByDirection(DurationMs& currentPosition,
                                                                    const NEXT_FRAGMENT_DIRECTION nextFragmentDirection) const {
    const DurationMs INVALID_POSITION = -1;
    const M3u8MediaSource *mediaSource = 0;

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = getMediaSourceSet();
    DurationMs totalDuration = 0;

    if (mediaSources.get()) {
        if (currentPosition == INVALID_POSITION) {
            if (!mediaSources->empty()) {
                // In case both the positions are invalid, just choose the first one
                mediaSource = &mediaSources->front();
                currentPosition = static_cast<DurationMs>(mediaSource->m_durationMs);
            }
        } else {
            bool shouldBreak = false;

            for (M3u8MediaSourceSet::const_iterator i = mediaSources->begin(); i != mediaSources->end() && !mediaSource && !shouldBreak; ++i) {
                // We'll get the next chunk based on the current position in the playlist mediaSequencePosition
                if (totalDuration + static_cast<DurationMs>(i->m_durationMs) > currentPosition) {
                    // Take the target pts and the direction requirements into account
                    switch(nextFragmentDirection) {
                    case DIRECTION_PREVIOUS:
                        if(i != mediaSources->begin()) {
                            mediaSource = &*(i-1);
                            currentPosition = totalDuration - static_cast<DurationMs>((i-1)->m_durationMs); // update the current position
                        }
                        break;
                    case DIRECTION_NEXT:
                        if((i+1) != mediaSources->end()) {
                            mediaSource = &*(i+1);
                            currentPosition = totalDuration + static_cast<DurationMs>(i->m_durationMs); // update the current position
                        }
                        break;
                    case DIRECTION_NONE:
                        mediaSource = &*i;
                        currentPosition = totalDuration;
                        break;
                    default:
                        // Required by Misra
                        break;
                    }
                    shouldBreak = true;
                }

                if (!shouldBreak) {
                    totalDuration += static_cast<DurationMs>(i->m_durationMs);
                }
            }
        }
    }
    return mediaSource;
}

const porting::string& M3u8Representation::getName() const {
    return m_name;
}

void M3u8Representation::populateMediaSet(M3u8ContentLoader &contentLoader) {
    ABR_STATUS errorStatus;
    if (contentLoader.parsedOk(errorStatus)) {
        m_mediaSources = contentLoader.getMediaSources();
        m_assetType = contentLoader.getAssetType();
        m_targetDuration = contentLoader.getTargetDuration();
    }
}

const porting::shared_ptr<M3u8MediaSourceSet> M3u8Representation::getMediaSourceSet() const {
    return m_mediaSources;
}

ABR_ASSET_TYPE M3u8Representation::getAssetType() const {
    return m_assetType;
}

DurationMs M3u8Representation::getTargetDuration() const {
    return m_targetDuration;
}

bool M3u8Representation::operator==(const porting::string &uriString) const {
    Uri uri = Uri(uriString);
    return uri == m_uriDetails->getAbsoluteUri();
}

const Uri& M3u8Representation::getAbsoluteUri(void) const {
    return m_uriDetails->getAbsoluteUri();
}

const Uri& M3u8Representation::getRelativeUri(void) const {
    return m_uriDetails->getRelativeUri();
}

const porting::string M3u8Representation::getLabel() const {
    return m_label;
}

int M3u8Representation::getStreamUniqueId() const {
    return m_streamUniqueId;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

