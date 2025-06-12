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

#include "DownloadM3u8FileParser.h"
#include "LabelStreams.h"

namespace legacy_abr {

namespace m3u8 {


porting::string DownloadM3u8FileParser::MAIN_MANIFEST = "MainManifest";

DownloadM3u8FileParser::DownloadM3u8FileParser(
    const porting::string &fileLocation,
    const porting::string &fileName,
    const ParserRegister::TokenType manifestFileType,
    const unsigned long livePointGuardMs,
    const short ptsBurstAdaptationMs):
    M3u8FileParser(fileLocation,fileName,manifestFileType,livePointGuardMs,ptsBurstAdaptationMs){

}


porting::auto_ptr<M3u8ContentLoader> DownloadM3u8FileParser::getM3u8ContentLoader(const porting::vector<char> &doc, porting::shared_ptr<ByteRangeUri> fileDetails) {
    return porting::auto_ptr<M3u8ContentLoader>(
                new M3u8ContentLoaderExt(doc,
                                      fileDetails,
                                      m_tagMap));
}


void DownloadM3u8FileParser::toTextFile (ProcessTextRepr& processFunctor, porting::string &streamLabel, unsigned long chunkNumber) const{

    porting::string mainManifest;
    bool doMainManifest =  streamLabel.empty() || streamLabel==MAIN_MANIFEST;
    //
    // if streamLabel is empty, all representations (main Manifest and all media playList) will be processed. Up to chunNumber as local, beyond it as Remote.
    //
    if (doMainManifest) {
        mainManifest +="#EXTM3U\n";
        if (m_representations.getVersion() > 1 ){
            mainManifest += porting::string("#EXT-X-VERSION:") + porting::lexical_cast<porting::string>(m_representations.getVersion()) + "\n";
        }
        if ( m_representations.getRemoteUri().empty()) {
            mainManifest +=porting::string("#EXT-X-SOURCE:\"") + m_masterPlaylistFilename + "\"\n";
        } else {
             mainManifest +=porting::string("#EXT-X-SOURCE:\"") +  m_representations.getRemoteUri()+ "\"\n";
        }
    }
    for (M3u8RepresentationSet::const_iterator repIter = m_representations.begin();
        repIter != m_representations.end(); ++repIter) {
            const M3u8Representation *rep = repIter->get();
            const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = rep->getMediaSourceSet();
            // get the line for the main Manifest if it was asked ( streamLabel empty)
            if (doMainManifest) {
                porting::string sl = rep->getLabel();
                if ((!legacy_abr::Label::hasBitrate(sl)) ||
                    (legacy_abr::Label::hasBitrate(sl) && mediaSources.get() && mediaSources->size()>0)) {
                    mainManifest +=rep->toText() + "\n";
                    mainManifest += porting::string(rep->getRelativeUri()) + "\n";
                }
            }
            // generate a media play list representation if asked for it (the label matches) or no specific one was asked, that is generated all.
            if (streamLabel.empty() || rep->getLabel() == streamLabel) {
                if (mediaSources.get()) {
                    mediaSources->toTextFile (processFunctor,porting::string(rep->getAbsoluteUri()),chunkNumber);
                }
            }
    }
    if (doMainManifest) {
        processFunctor(mainManifest,m_masterPlaylistFilename);
    }

}


ByteRangeUri DownloadM3u8FileParser::generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
    porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const {

    // find the representation
    M3u8RepresentationSet::const_iterator i = m_representations.begin();
    while (i != m_representations.end() && (*i)->getLabel() != streamLabel) {
        ++i;
    }
    ByteRangeUri uriDetails;

    if (i != m_representations.end()) {
        // get the remote manifest uri
        UriPair urls;
        urls.absoluteUri = (*i)->getAbsoluteUri();
        urls.relativeUri = (*i)->getRelativeUri();
        if (!m_representations.getRemoteUri().empty()) {
            urls.absoluteUri = Uri(m_representations.getRemoteUri()).removeFilename() / urls.relativeUri;
        }
        manifestUri = urls.absoluteUri;
        Uri manifestUri_abs_path = Uri(manifestUri);
        manifestUri_abs_path = manifestUri_abs_path.removeFilename();
        const M3u8MediaSource *const mediaSource = (*i)->getMediaSourceBySequenceId(chunkNumber);

        if (mediaSource) {
            //let's see if the info we have is from a local segment or a remote (not already downloaded) one
            decryptionKey = mediaSource->m_decryptionKey;
            uriDetails = *mediaSource->m_uriDetails;
            if (mediaSource->isRemoteInfo()) {
                UriPair uri;
                // the inf we have in this point comes from EXT-X-REMOTE tag.
                // so let's update the uri's using the remote one.
                uri.relativeUri = *(mediaSource->m_remoteInfo.m_uri);
                // change the local uri for the remote uri.
                uri.absoluteUri = manifestUri_abs_path/uri.relativeUri;
                uriDetails.setUri(uri);
                porting::string relative_uri = mediaSource->m_decryptionKey->m_keyUri.getFileName();
                // update the uri for the decription key using the remote uri
                decryptionKey->m_keyUri = manifestUri_abs_path/relative_uri;
            }
        } else {
            LOG_ERROR(
                "Could not find media source for media sequence number " +
                porting::lexical_cast<porting::string>(chunkNumber) +
                " in representation '" +
                streamLabel +
                "'.");
        }
    } else {
        LOG_ERROR("Could not find representation for stream label '" + streamLabel + "'.  Cannot resolve chunk.");
    }
    return uriDetails;
}


int DownloadM3u8FileParser::getLastDownloadedSegment(const porting::string &labelledBitrate) const {

    int ret = -1;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, getTrickSpeedOption());

    if (mediaSources.get() && !mediaSources->empty()) {
        bool found = false;
        for (porting::vector<M3u8MediaSource>::iterator it = mediaSources->begin();!found && it != mediaSources->end();++it) {
            if (!it->isRemoteInfo()) {
                ret = it->m_mediaSequenceNo;
            } else {
                found = true;
            }
        }
    } else {
        LOG_ERROR("Cannot resolve the last segment downloaded. returning -1");
    }

    return ret;
}


} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT


