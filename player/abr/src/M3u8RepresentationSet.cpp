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

#include "M3u8RepresentationSet.h"
#include "PortableObjects.h"
#include "M3u8ExtStreamInfRepresentation.h"
#include "M3u8ExtMediaRepresentation.h"
#include "M3u8ExtIFrameStreamInfRepresentation.h"

namespace abr {

namespace m3u8 {


const M3u8Representation *M3u8RepresentationSet::getFirstNonEmptyRepresentation(const bool trickSpeedEnabled) const {
    bool found = false;
    size_t i = 0;
    porting::vector<M3u8RepresentationSetPerUri>::const_iterator representationSetIter = BaseContainer::begin();
    while (representationSetIter != BaseContainer::end() && !found) {
        for (i = 0; i < representationSetIter->m3u8RepresentationSetItems.size(); ++i) {
            if (representationSetIter->m3u8RepresentationSetItems[i]->getMediaSourceSet().get() &&
                !representationSetIter->m3u8RepresentationSetItems[i]->getMediaSourceSet()->empty()) {

                // Only get I-Frame playlists for trick speed enabled
                if ((trickSpeedEnabled && representationSetIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) ||
                    (!trickSpeedEnabled && representationSetIter->m3u8RepresentationSetItems[i]->getType() != M3u8Representation::EXT_I_FRAME_STREAM_INF)) {
                    found = true;
                    break;
                }
            }
        }
        if (!found) {
            ++representationSetIter;
        }
    }
    return (!found) ? 0 : representationSetIter->m3u8RepresentationSetItems[i].get();
}

const porting::shared_ptr<M3u8MediaSourceSet> M3u8RepresentationSet::getMediaSourceOfRepresentation(const abr::porting::string& labelledBitrate, const bool trickSpeedEnabled) const {

    if (labelledBitrate.empty()) {
        const M3u8Representation *const representation = getFirstNonEmptyRepresentation(trickSpeedEnabled);
        return  representation ? representation->getMediaSourceSet() : porting::shared_ptr<M3u8MediaSourceSet>();
    } else {
        return getMediaSourceSet(labelledBitrate, trickSpeedEnabled);
    }
}

bool M3u8RepresentationSet::populateRepresentation(const porting::string &filePath, const porting::string& lastBitrate, M3u8ContentLoader &contentLoader) {
    bool valid = false;

    size_t i = 0;
    porting::vector<M3u8RepresentationSetPerUri>::const_iterator representationSetIter = BaseContainer::begin();
    while (representationSetIter != BaseContainer::end() && !valid) {
        if (representationSetIter->absoluteUri.toString() == filePath) {
            for (i = 0; i < representationSetIter->m3u8RepresentationSetItems.size(); ++i) {
                if (representationSetIter->m3u8RepresentationSetItems[i]->getLabel() == lastBitrate || lastBitrate.empty()) {
                    valid = true;
                    break;
                }
            }
        }
        if (!valid) {
            ++representationSetIter;
        }
    }

    if (valid) {
        // a Representation has been found matching the url
        representationSetIter->m3u8RepresentationSetItems[i]->populateMediaSet(contentLoader);
    }

    return valid;
}

void M3u8RepresentationSet::populateFirstVideoSourceData(porting::vector<ABR_STREAM_DETAIL> &streamDetailsForRefreshing) const {
    ABR_STREAM_DETAIL videoStreamDetails = { 0 };
    bool found = false;
    for (BaseContainer::const_iterator representationIter = BaseContainer::begin(); representationIter != BaseContainer::end(); ++representationIter) {
        for (size_t i = 0; (i < representationIter->m3u8RepresentationSetItems.size() && !found); ++i) {
            if (representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_STREAM_INF) {
                const M3u8ExtStreamInfRepresentation *representation =
                    static_cast<const M3u8ExtStreamInfRepresentation *>(representationIter->m3u8RepresentationSetItems[i].get());
                videoStreamDetails._type = ABR_STREAM_VIDEO;
                videoStreamDetails._fullCodecName = representation->getVideoCodec().c_str();
                // Video stream is not reported through RefreshStreams callback for other projects, so host expects video stream to have Id 0
                // this matches the behaviour of BufferReceiver, where the main video segments had stream id 0
                videoStreamDetails._id = 0;
                videoStreamDetails._friendlyName = NULL;
                videoStreamDetails._parentGroup = representation->getVideoGroup().c_str();
                videoStreamDetails._lang[0] = '\0';
                videoStreamDetails._extendedLang = NULL;
                streamDetailsForRefreshing.push_back(videoStreamDetails);
                found = true;
            }
        }
    }
}

porting::vector<ABR_SUBCHANNEL_DETAIL> M3u8RepresentationSet::getSubchannelCollection(const bool trickSpeedEnabled) const {
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection(0);

    subChanCollection.reserve(BaseContainer::size());

    for (BaseContainer::const_iterator representationIter = BaseContainer::begin(); representationIter != BaseContainer::end(); ++representationIter) {
        for (size_t i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
            // If trick speed is enabled we need only the I-Frame representations.
            // Otherwise we only need the video representations.
            if ((trickSpeedEnabled && (representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF))
                || (!trickSpeedEnabled && (representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_STREAM_INF))) {

                const M3u8ExtStreamInfRepresentation *representation =
                    static_cast<const M3u8ExtStreamInfRepresentation *>(representationIter->m3u8RepresentationSetItems[i].get());
                if (!representation->getAudioCodec().empty() && representation->getVideoCodec().empty()) {
                    LOG_MESSAGE("Filtering out subchannel " + representation->getLabel() + " because it is audio-only");
                }
                else {
                    ABR_SUBCHANNEL_DETAIL subChannelDetail;
                    memset(&subChannelDetail, 0, sizeof(subChannelDetail));
                    subChannelDetail._canBeSelected = USE_SUBCHANNEL;
                    subChannelDetail._bitrate = representation->getBandwidth() / 1000;
                    subChannelDetail._horizontalRes = representation->getHorizontalResolution();
                    subChannelDetail._verticalRes = representation->getVerticalResolution();
                    if (!representationIter->m3u8RepresentationSetItems[i]->getName().empty()) {
                        subChannelDetail._name = representationIter->m3u8RepresentationSetItems[i]->getName().c_str();
                    }
                    else { // if the subchannel name is not set, it should be NULL
                        subChannelDetail._name = NULL;
                    }
                    subChannelDetail._bitrateBps = representation->getBandwidth();
                    subChanCollection.push_back(subChannelDetail);
                }
            }
        }
    }
    return subChanCollection;
}

void M3u8RepresentationSet::getExtMediaCollection(porting::vector<ExtMediaStreamData> &extMediaData) const {
    extMediaData.clear();
    // the size should be smaller but we don't know in advance how many ext media streams are in the list
    extMediaData.reserve(BaseContainer::size());
     for (BaseContainer::const_iterator representationIter = begin(); representationIter != BaseContainer::end(); ++representationIter) {
         for (size_t i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
             if (representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_MEDIA) {
                 const M3u8ExtMediaRepresentation *representation =
                     static_cast<const M3u8ExtMediaRepresentation *>(representationIter->m3u8RepresentationSetItems[i].get());
                 extMediaData.push_back(representation->GetExtMediaData());
             }
         }
    }

}

UriPair M3u8RepresentationSet::getPlaylistUrl(const porting::string& labelledBitrate, const bool trickSpeedEnabled) const {
    BaseContainer::const_iterator representationIter = BaseContainer::begin();
    bool found = false;
    size_t i = 0;
    while(representationIter != BaseContainer::end() && !found) {
        for (i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
            if (representationIter->m3u8RepresentationSetItems[i]->getLabel() == labelledBitrate) {
                // Only get I-Frame playlists for trick speed enabled
                if ((trickSpeedEnabled && representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) ||
                    (!trickSpeedEnabled && representationIter->m3u8RepresentationSetItems[i]->getType() != M3u8Representation::EXT_I_FRAME_STREAM_INF)) {
                    found = true;
                    break;
                }
            }
        }
        if (!found) {
            ++representationIter;
        }
    }

    UriPair urls;

    if (!found) {
        // no matching bitrate was found
        LOG_WARNING("Could not find representation for bandwidth '" + labelledBitrate + "'.");
    } else {
        urls.absoluteUri = representationIter->m3u8RepresentationSetItems[i]->getAbsoluteUri();
        urls.relativeUri = representationIter->m3u8RepresentationSetItems[i]->getRelativeUri();
    }

    return urls;
}

void M3u8RepresentationSet::getPlaylistsUrls(MediaPlaylistsUris& playlists) {

    ABR_STREAM_TYPE streamType;
    BaseContainer::iterator representationIter;
    for (representationIter = begin(); representationIter != end(); representationIter++){
        for (size_t i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
            if (representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_MEDIA) {
                M3u8ExtMediaRepresentation *extMedia = static_cast<M3u8ExtMediaRepresentation *>(representationIter->m3u8RepresentationSetItems[i].get());
                streamType = extMedia->GetExtMediaData().getStreamType();  // AUDIO or SUBTITLE

            }
            else {  // EXT_STREAM_INF or EXT_I_FRAME_STREAM_INF
                streamType = ABR_STREAM_VIDEO;
            }
            playlists.insert(porting::make_pair(representationIter->m3u8RepresentationSetItems[i]->getAbsoluteUri(), streamType));
        }
    }
}

const porting::shared_ptr<M3u8MediaSourceSet> M3u8RepresentationSet::getMediaSourceSet(const porting::string& labelledBitrate, const bool trickSpeedEnabled) const {
    BaseContainer::const_iterator representationIter = BaseContainer::begin();
    bool found = false;
    size_t i = 0;
    while (representationIter != BaseContainer::end() && !found) {
        for (i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
            if (representationIter->m3u8RepresentationSetItems[i]->getLabel() == labelledBitrate) {
                // Only get I-Frame playlists for trick speed enabled
                if ((trickSpeedEnabled && representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) ||
                    (!trickSpeedEnabled && representationIter->m3u8RepresentationSetItems[i]->getType() != M3u8Representation::EXT_I_FRAME_STREAM_INF)) {
                    found = true;
                    break;
                }
            }
        }
        if (!found) {
            ++representationIter;
        }
    }
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    if (!found) {
        // no matching bitrate was found
        mediaSources.reset(new M3u8MediaSourceSet());
        if(!labelledBitrate.empty()) {
            if(trickSpeedEnabled) {
                LOG_WARNING("Could not recover trick-speed media sources for bandwidth '" + labelledBitrate + "'.");
            } else {
                LOG_WARNING("Could not recover media sources for bandwidth '" + labelledBitrate + "'.");
            }
        } else {
            LOG_MESSAGE("Could not recover media sources without labelled bitrate.");
        }
    } else {
        // get the media source set
        mediaSources = representationIter->m3u8RepresentationSetItems[i]->getMediaSourceSet();
    }
    return mediaSources;
}

int M3u8RepresentationSet::getMediaSourceSetSize(const bool trickSpeedEnabled) const {
    int mediaSourceSetSize = 0;
    for(BaseContainer::const_iterator representationIter = BaseContainer::begin(); representationIter != BaseContainer::end(); ++representationIter) {
        for (size_t i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
            // Only get I-Frame playlists for trick speed enabled
            if ((trickSpeedEnabled && representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) ||
                (!trickSpeedEnabled && representationIter->m3u8RepresentationSetItems[i]->getType() != M3u8Representation::EXT_I_FRAME_STREAM_INF)) {
                mediaSourceSetSize++;
            }
        }
    }
    return mediaSourceSetSize;
}

bool M3u8RepresentationSet::findAudioCodecByGroup(const porting::string &group,porting::string & codec) const
{
    bool found = false;
    codec.clear();

    for (BaseContainer::const_iterator representationIter = begin(); ((representationIter != end()) && !found) ; representationIter++) {
        for (size_t i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
            if (representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_STREAM_INF) {
                const M3u8ExtStreamInfRepresentation *extStreamRep =
                    static_cast<const M3u8ExtStreamInfRepresentation *>(representationIter->m3u8RepresentationSetItems[i].get());
                if ((extStreamRep->getAudioGroup() == group) && (!extStreamRep->getAudioCodec().empty())) {
                    codec = extStreamRep->getAudioCodec();
                    found = true;
                    break;
                }
            }
        }
    }
    return found;
}

void M3u8RepresentationSet::updateAudioCodecs()
{
    porting::string codec;

    for (BaseContainer::iterator representationIter = begin(); representationIter != end(); representationIter++) {
        for (size_t i = 0; i < representationIter->m3u8RepresentationSetItems.size(); ++i) {
            if (representationIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_MEDIA) {
                M3u8ExtMediaRepresentation *extMedia = static_cast<M3u8ExtMediaRepresentation *>(representationIter->m3u8RepresentationSetItems[i].get());
                if (extMedia->GetExtMediaData().getStreamType() == ABR_STREAM_AUDIO) {
                    if (findAudioCodecByGroup(extMedia->GetExtMediaData().getGroupId(), codec))
                    {
                        extMedia->setCodec(codec);
                    }
                }
            }
        }
    }
}

int M3u8RepresentationSet::getSize() {
    return static_cast<int>(size());
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
