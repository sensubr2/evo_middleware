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
#include "M3u8Common.h"
#include "SubChannel.h" // for SUB_CHANNEL_PREFIX

namespace legacy_abr {

namespace m3u8 {

M3u8Representation::M3u8Representation(
    const porting::shared_ptr<ByteRangeUri>& uriDetails,
    const porting::string &name,
    M3u8Tag::TagMapType &tagMap,
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
    int16_t id,
    DEPRECATED_ABR_ASSET_TYPE assetType,
    unsigned long targetDuration
    ) :
        m_uriDetails(uriDetails),
        m_name(name),
        m_tagMap(&tagMap),
        m_mediaSources(mediaSources),
        m_assetType(assetType),
        m_targetDuration(targetDuration),
        m_streamUniqueId(id) {
}

const M3u8MediaSource *M3u8Representation::getMediaSourceBySequenceId(const unsigned long mediaSequenceNo) const {
    const M3u8MediaSource *mediaSource = 0;

    // Get the media source set.  This will acquire the media source from the
    // network for this representation if it hasn't yet been acquired.
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = getMediaSourceSet();

    if (mediaSources.get()) {
        for (M3u8MediaSourceSet::const_iterator i = mediaSources->begin(); i != mediaSources->end() && !mediaSource; ++i) {
            if (i->m_mediaSequenceNo == mediaSequenceNo) {
                mediaSource = &*i;
            }
        }
    }

    return mediaSource;
}



const porting::string& M3u8Representation::getName() const {
    return m_name;
}

void M3u8Representation::populateMediaSet(M3u8ContentLoader &contentLoader) {
    if (contentLoader.parsedOk()) {
        m_mediaSources = contentLoader.getMediaSources();
        m_assetType = contentLoader.getAssetType();
        m_targetDuration = contentLoader.getTargetDuration();
    }
}

const porting::shared_ptr<M3u8MediaSourceSet> M3u8Representation::getMediaSourceSet() const {
    return m_mediaSources;
}

DEPRECATED_ABR_ASSET_TYPE M3u8Representation::getAssetType() const {
    return m_assetType;
}

unsigned long M3u8Representation::getTargetDuration() const {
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

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

