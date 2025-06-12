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

namespace legacy_abr {

namespace m3u8 {


const M3u8Representation *M3u8RepresentationSet::getFirstNonEmptyRepresentation(const bool trickSpeedEnabled) const {
    porting::vector<M3u8RepresentationSetItemType>::const_iterator representationIter = BaseContainer::begin();
    
    while (representationIter != BaseContainer::end()) {
        if ((*representationIter)->getMediaSourceSet().get() && !(*representationIter)->getMediaSourceSet()->empty()) {
            if((trickSpeedEnabled && (*representationIter)->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) || !trickSpeedEnabled) {
                break;
            }
        }
        ++representationIter;
    }
    return representationIter == BaseContainer::end() ? 0 : representationIter->get();
}

const porting::shared_ptr<M3u8MediaSourceSet> M3u8RepresentationSet::getMediaSourceOfRepresentation(const legacy_abr::porting::string& labelledBitrate, const bool trickSpeedEnabled) const {

    if (labelledBitrate.empty()) {
        const M3u8Representation *const representation = getFirstNonEmptyRepresentation(trickSpeedEnabled);
        return  representation ? representation->getMediaSourceSet() : porting::shared_ptr<M3u8MediaSourceSet>();
    } else {
        return getMediaSourceSet(labelledBitrate, trickSpeedEnabled);
    }
}

bool M3u8RepresentationSet::populateRepresentation(const porting::string &filePath, M3u8ContentLoader &contentLoader) {
    bool valid = false;

    porting::vector<M3u8RepresentationSetItemType>::iterator representationIter = BaseContainer::begin();

    while (representationIter != BaseContainer::end() && !(*representationIter->get() == filePath)) {
        ++representationIter;
    }
    
    if (representationIter != BaseContainer::end()) {
        // a Representation has been found matching the url
        (*representationIter)->populateMediaSet(contentLoader);
        valid = true;
    }

    return valid;
}

porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> M3u8RepresentationSet::getSubchannelCollection(const bool trickSpeedEnabled) const {
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subChanCollection(0);

    subChanCollection.reserve(BaseContainer::size());

    for (BaseContainer::const_iterator representationIter = BaseContainer::begin(); representationIter != BaseContainer::end(); ++representationIter) {

        if((trickSpeedEnabled && (*representationIter)->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) // only the I-FRAME representations

        || (!trickSpeedEnabled && (*representationIter)->getType() == M3u8Representation::EXT_STREAM_INF)) { // only the non I-FRAME representations

            const M3u8ExtStreamInfRepresentation *representation = 
                static_cast<const M3u8ExtStreamInfRepresentation *>((*representationIter).get());                
            if(!representation->getAudioCodec().empty() && representation->getVideoCodec().empty()) {
                LOG_MESSAGE("Filtering out subchannel " + representation->getLabel() + " because it is audio-only");
            } else {
                DEPRECATED_ABR_SUBCHANNEL_DETAIL subChannelDetail;
                memset(&subChannelDetail, 0, sizeof(subChannelDetail));
                subChannelDetail._canBeSelected = 1;
                subChannelDetail._bitrate = representation->getBandwidth();
                subChannelDetail._horizontalRes = representation->getHorizontalResolution();
                subChannelDetail._verticalRes = representation->getVerticalResolution();
                if (!(*representationIter)->getName().empty()) {
                    subChannelDetail._name = (*representationIter)->getName().c_str();
                } else { // if the subchannel name is not set, it should be NULL
                    subChannelDetail._name = NULL;
                }
                subChanCollection.push_back(subChannelDetail);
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
        if ((*representationIter)->getType() == M3u8Representation::EXT_MEDIA){
            const M3u8ExtMediaRepresentation *representation = static_cast<const M3u8ExtMediaRepresentation *>((*representationIter).get());
            extMediaData.push_back(representation->GetExtMediaData());
              
        }
    }

}

UriPair M3u8RepresentationSet::getPlaylistUrl(const porting::string& labelledBitrate) const {
    porting::vector<M3u8RepresentationSetItemType>::const_iterator representationIter = BaseContainer::begin();

    while (representationIter != BaseContainer::end() && ((*representationIter)->getLabel() != labelledBitrate)) {
        ++representationIter;
    }

    UriPair urls;

    if (representationIter == BaseContainer::end()) {
        // no matching bitrate was found
        LOG_WARNING("Could not find representation for bandwidth '" + labelledBitrate + "'.");
    } else {
        urls.absoluteUri = (*representationIter)->getAbsoluteUri();
        urls.relativeUri = (*representationIter)->getRelativeUri();
    }

    return urls;
}

const porting::shared_ptr<M3u8MediaSourceSet> M3u8RepresentationSet::getMediaSourceSet(const porting::string& labelledBitrate, const bool trickSpeedEnabled) const {
    porting::vector<M3u8RepresentationSetItemType>::const_iterator representationIter = BaseContainer::begin();

    while (representationIter != BaseContainer::end()) { 
        if((*representationIter)->getLabel() == labelledBitrate) {
            if((trickSpeedEnabled && (*representationIter)->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) || !trickSpeedEnabled) {
                break;
            }
        }
        ++representationIter;
    }
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    if (representationIter == BaseContainer::end()) {
        // no matching bitrate was found
        mediaSources.reset(new M3u8MediaSourceSet());
        LOG_WARNING("Could not recover media sources for bandwidth '" + labelledBitrate + "'.");
    } else {
        // get the media source set
        mediaSources = (*representationIter)->getMediaSourceSet();
    }
    return mediaSources;
}

int M3u8RepresentationSet::getMediaSourceSetSize(const bool trickSpeedEnabled) const {
    int mediaSourceSetSize = 0;
    for(porting::vector<M3u8RepresentationSetItemType>::const_iterator representationIter = BaseContainer::begin();
        representationIter != BaseContainer::end(); ++representationIter) { 

        if(trickSpeedEnabled && (*representationIter)->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) {
            mediaSourceSetSize++;
        } else if (!trickSpeedEnabled) {
            mediaSourceSetSize++;
        } else {
            // MISRA compliance
        }
    }
    return mediaSourceSetSize;
}

bool M3u8RepresentationSet::findAudioCodecByGroup(const porting::string &group,porting::string & codec) const
{
    bool found = false;
    codec.clear();

    BaseContainer::const_iterator representationIter;

    for (representationIter = begin(); ((representationIter != end()) && !found) ; representationIter++)
    {
        if ((*representationIter)->getType() == M3u8Representation::EXT_STREAM_INF)
        {
            const M3u8ExtStreamInfRepresentation *extStreamRep = static_cast<const M3u8ExtStreamInfRepresentation *>((*representationIter).get());
            if ((extStreamRep->getAudioGroup() == group) && (!extStreamRep->getAudioCodec().empty()))
            {
                codec = extStreamRep->getAudioCodec();
                found = true;
            }
        }

    }
    return found;
}

void M3u8RepresentationSet::updateAudioCodecs()
{
    BaseContainer::iterator representationIter;
    porting::string codec;
 
    for (representationIter = begin(); representationIter != end(); representationIter++){
        if ((*representationIter)->getType() == M3u8Representation::EXT_MEDIA){
            M3u8ExtMediaRepresentation *extMedia = static_cast<M3u8ExtMediaRepresentation *>((*representationIter).get());
            if (extMedia->GetExtMediaData().getStreamType() == DEPRECATED_ABR_STREAM_AUDIO) {
                if (findAudioCodecByGroup(extMedia->GetExtMediaData().getGroupId(),codec))
                {
                    extMedia->setCodec(codec);
                }
            }
        }
    }
}

int M3u8RepresentationSet::getSize() {
    return size();
}

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
