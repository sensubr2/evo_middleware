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

#include "M3u8PlaylistUriTagData.h"
#include "M3u8ExtStreamInfRepresentation.h"
#include "M3u8ExtMediaRepresentation.h"
#include "M3u8ExtIFrameStreamInfRepresentation.h"
#include "M3u8ParserErrorHandler.h"

namespace abr {

namespace m3u8 {

M3u8PlaylistUriTagData::M3u8PlaylistUriTagData(M3u8RepresentationSet &representationSet, M3u8ParserErrorHandler &errorHandler, M3u8Tag::TagMapType &tagMap) :
    m_representationSet(representationSet),
    m_errorHandler(errorHandler),
    m_tagMap(tagMap) {
    resetTagData();
}

void M3u8PlaylistUriTagData::commit(porting::shared_ptr<ByteRangeUri>& uriDetails, 
                                    const int versionNumber) {

    LOG_PROD_MILESTONE("Found playlist " + static_cast<const porting::string&>(uriDetails->getAbsoluteUri()));

    if (m_representationSet.getVersion() == -1) {
        m_representationSet.setVersion(versionNumber);
    }
    M3u8RepresentationSetItemType representation;
    
    if (!m_isExtMedia) // if this is a subchannel data
    {

        if(!m_iframeOnly) {
            M3u8ExtStreamInfRepresentation *rep = new M3u8ExtStreamInfRepresentation(
                uriDetails,
                m_programId,
                m_bandwidth,
                m_resolution.first,
                m_resolution.second,
                m_name,
                m_tagMap,
                porting::shared_ptr<M3u8MediaSourceSet>(),
                m_streamIdCounter);

            if (!m_codecs.empty()) {
                rep->parseCodecsString(m_codecs);
            }

            rep->setAudioGroup(m_audioRendition);
            rep->setVideoGroup(m_videoRendition);
            rep->setSubtitleGroup(m_subtitleRendition);
            representation.reset(rep);
        } else {
            M3u8ExtIFrameStreamInfRepresentation *rep = new M3u8ExtIFrameStreamInfRepresentation(
                uriDetails,
                m_programId,
                m_bandwidth,
                m_resolution.first,
                m_resolution.second,
                m_name,
                m_tagMap,
                porting::shared_ptr<M3u8MediaSourceSet>(),
                m_streamIdCounter);

            if (!m_codecs.empty()) {
                rep->parseCodecsString(m_codecs);
            }

            rep->setVideoGroup(m_videoRendition);
            representation.reset(rep);
        }
    }
    else
    {
        representation.reset(new M3u8ExtMediaRepresentation(
            uriDetails,
            m_name,
            m_tagMap,
            porting::shared_ptr<M3u8MediaSourceSet>(),
            m_extMediaData,
            (!uriDetails->getAbsoluteUri().empty()) ? m_streamIdCounter.value() : m_internalIdCounter.value()));

            m_isExtMedia = false;

    }

    addRepresentation(representation);

    ++m_streamIdCounter;
    ++m_internalIdCounter;

    resetTagData();
}

void M3u8PlaylistUriTagData::resetTagData() {
    m_isExtMedia = false;
    m_iframeOnly = false;
    m_codecs.clear();
    m_programId = 0;
    m_bandwidth = 0;
    m_resolution.first = 0;
    m_resolution.second = 0;
    m_audioRendition.clear();
    m_videoRendition.clear();
    m_subtitleRendition.clear();
    m_name.clear();
    m_uri.absoluteUri = Uri();
    m_uri.relativeUri = Uri();
}

bool M3u8PlaylistUriTagData::empty() const {
    return m_representationSet.empty();
}

void M3u8PlaylistUriTagData::setProgramId(const int programId) {
    m_programId = programId;
}

void M3u8PlaylistUriTagData::setBandwidth(const int bandwidth) {
    m_isExtMedia = false;
    m_bandwidth = bandwidth;
}

void M3u8PlaylistUriTagData::setCodecs(const porting::string &codecs) {
    m_codecs = codecs;
}

void M3u8PlaylistUriTagData::setResolution(const porting::pair<int, int> &resolution) {
    m_resolution = resolution;
}

void M3u8PlaylistUriTagData::setAudioRendition(const porting::string &audioRendition) {
    m_audioRendition = audioRendition;
}

void M3u8PlaylistUriTagData::setVideoRendition(const porting::string &videoRendition) {
    m_videoRendition = videoRendition;
}

void M3u8PlaylistUriTagData::setSubtitleRendition(const porting::string &subtitleRendition) {
    m_subtitleRendition = subtitleRendition;
}

void M3u8PlaylistUriTagData::setExtMediaData(const ExtMediaStreamData &data)
{
    m_extMediaData = data;
    m_isExtMedia = true;

}

void M3u8PlaylistUriTagData::setName(const porting::string &name) {
    m_name = name;
}

const ExtMediaStreamData &M3u8PlaylistUriTagData::getExtMediaData() const
{
    return m_extMediaData;
}

const UriPair& M3u8PlaylistUriTagData::getUri() const {
    return m_uri;
}
    
void M3u8PlaylistUriTagData::setUri(const Uri& absoluteUri, const Uri& uri) {
    m_uri.absoluteUri = absoluteUri;
    m_uri.relativeUri = uri;
    m_iframeOnly = true;
}

void M3u8PlaylistUriTagData::addRepresentation(const M3u8RepresentationSetItemType& representation) {

    M3u8RepresentationSet::iterator repIter;
    for (repIter = m_representationSet.begin(); repIter != m_representationSet.end(); repIter++) {
        if (repIter->absoluteUri == representation->getAbsoluteUri()) {
            for (size_t i = 0; i < repIter->m3u8RepresentationSetItems.size(); ++i) {

                bool foundIdenticalRepresentation = false;
                if (repIter->m3u8RepresentationSetItems[i]->getType() == representation->getType()) {
                    if (representation->getType() == M3u8Representation::EXT_STREAM_INF) {
                        const M3u8ExtStreamInfRepresentation *repInContainer = static_cast<const M3u8ExtStreamInfRepresentation *>(repIter->m3u8RepresentationSetItems[i].get());
                        const M3u8ExtStreamInfRepresentation *repToCompare = static_cast<const M3u8ExtStreamInfRepresentation *>(representation.get());

                        // We'll mark this representation as identical if all the groups and codecs are the same.
                        if (repInContainer->getVideoGroup() == repToCompare->getVideoGroup() &&
                            repInContainer->getAudioGroup() == repToCompare->getAudioGroup() &&
                            repInContainer->getSubtitleGroup() == repToCompare->getSubtitleGroup() &&
                            repInContainer->getVideoCodec() == repToCompare->getVideoCodec() &&
                            repInContainer->getAudioCodec() == repToCompare->getAudioCodec()) {

                            foundIdenticalRepresentation = true;
                        }
                    }
                    else {
                        // At this point we've found identical uri and same type. We'll remove
                        // the representation in the container and we'll add the new one for this uri.
                        foundIdenticalRepresentation = true;
                    }

                    if (foundIdenticalRepresentation) {
                        LOG_WARNING("Have removed an identical representation with URI " +
                            representation->getAbsoluteUri().toString() + " and Label " + representation->getLabel());
                        repIter->m3u8RepresentationSetItems.erase(repIter->m3u8RepresentationSetItems.begin() + i);
                        break;
                    }
                }
            }
            repIter->m3u8RepresentationSetItems.push_back(representation);
            break;
        }
    }
    if (repIter == m_representationSet.end()) {
        M3u8RepresentationSetPerUri m3u8RepresentationSetPerUri(representation->getAbsoluteUri());
        m3u8RepresentationSetPerUri.m3u8RepresentationSetItems.push_back(representation);
        m_representationSet.push_back(m3u8RepresentationSetPerUri);
    }
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
