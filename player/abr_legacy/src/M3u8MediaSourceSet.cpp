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

namespace legacy_abr {

namespace m3u8 {

M3u8MediaSourceSet::M3u8MediaSourceSet(const DurationMs targetDurationMs, int versionNumber, bool iframesOnly)
    : m_targetDurationMs(targetDurationMs)
    , m_versionNumber(versionNumber)
    , m_iframesOnly(iframesOnly) {
}

DurationMs M3u8MediaSourceSet::getTargetDurationMs() const {
    return m_targetDurationMs;
}

bool M3u8MediaSourceSet::isIFrameOnly() const {
    return m_iframesOnly;
}

void M3u8MediaSourceSet::toTextFile (ProcessTextRepr& processFunctor, const porting::string &path, unsigned long chunkNumber) {
    porting::vector<M3u8MediaSource>::const_iterator sourceIter = begin();
    const M3u8MediaSource* lastDone = NULL;
    if (sourceIter != end()) {
        porting::string playlist;
        bool isLastSegment = chunkNumber == back().m_mediaSequenceNo;
        playlist += porting::string("#EXTM3U\n");
        playlist += porting::string("#EXT-X-VERSION:") + porting::lexical_cast<porting::string>(getVersionNumber()) +"\n";
        playlist += porting::string("#EXT-X-TARGETDURATION:") + porting::lexical_cast<porting::string>(getTargetDurationMs()/1000) + "\n";
        playlist += porting::string("#EXT-X-MEDIA-SEQUENCE:") +   porting::lexical_cast<porting::string>(sourceIter->m_mediaSequenceNo) +"\n";
        if (!isLastSegment) {
            playlist += porting::string("#EXT-X-PLAYLIST-TYPE:EVENT\n");
        } else {
            playlist += porting::string("#EXT-X-PLAYLIST-TYPE:VOD\n");
        }
        if(m_iframesOnly) {
            playlist += porting::string("#EXT-X-I-FRAMES-ONLY\n");
        }
        for (; sourceIter != end(); ++sourceIter) {
            porting::string& hostUrl = processFunctor.hostMapping()[sourceIter->getAdjustedRelativeUrl()];
            playlist += sourceIter->toText(chunkNumber,lastDone,m_versionNumber,hostUrl) + "\n";
            lastDone = &(*sourceIter);
        }
        if (isLastSegment) {
            playlist += "#EXT-X-ENDLIST\n";
        }
        processFunctor(playlist,path);
    }

}

} // namespace m3u8

} // namespace legacy_abr

#endif

