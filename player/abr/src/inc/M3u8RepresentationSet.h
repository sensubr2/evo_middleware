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
#ifndef M3U8REPRESENTATIONSET_H
#define M3U8REPRESENTATIONSET_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8Representation.h"
#include "PortableObjects.h"
#include "FileParserBase.h"

namespace abr {

namespace m3u8 {
    
typedef porting::map<Uri, ABR_STREAM_TYPE> MediaPlaylistsUris;

class M3u8ContentLoader;
typedef M3u8Representation::SHARED_PTR M3u8RepresentationSetItemType;

typedef struct _M3u8RepresentationSetPerUri  {
    Uri absoluteUri;
    porting::vector<M3u8RepresentationSetItemType> m3u8RepresentationSetItems;
    
    _M3u8RepresentationSetPerUri(const Uri& _absoluteUri) 
        : absoluteUri(_absoluteUri) {}
} M3u8RepresentationSetPerUri;

/**
 * Stores all of the representations described in a master m3u8 playlist.
 */
class M3u8RepresentationSet : public porting::vector<M3u8RepresentationSetPerUri> {
    /// Typedef for the base type.
    typedef porting::vector<M3u8RepresentationSetPerUri> BaseContainer;
public:

    /**
     * Return the first representation in all of the representations that 
     * describes at least one media source.
     * @param trickSpeedEnabled is true if the trick modes option is enabled
     * @return A pointer to the first representation with content, or 0 if none
     *         found.
     */
    const M3u8Representation *getFirstNonEmptyRepresentation(const bool trickSpeedEnabled) const;

    /**
     * Return the media source of a representation with the given bitrate
     * @param labelledBitrate is the required bitrate
     * @param trickSpeedEnabled is true if the trick modes option is enabled
     * @return A pointer to the media source of the representation with the given bitrate
     */
    const porting::shared_ptr<M3u8MediaSourceSet> getMediaSourceOfRepresentation(const abr::porting::string& labelledBitrate, const bool trickSpeedEnabled) const;

    /**
     * Returns a vector representing representations as a subchannel collection.
     * @param trickSpeedEnabled is true if trick modes option is enabled.
     * @return a vector representing representations as a subchannel collection.
     */
    porting::vector<ABR_SUBCHANNEL_DETAIL> getSubchannelCollection(const bool trickSpeedEnabled) const;

    /**
     * Populates first video stream details.
     * @param streamDetailsForRefreshing[in, out] video stream details.
     */
    void populateFirstVideoSourceData(porting::vector<ABR_STREAM_DETAIL> &streamDetailsForRefreshing) const;

    /**
     * Populate the representation of the supplied url with the parsed content from
     * the content downloader
     * @param filePath the url of the Representation to populate
     * @param lastBitrate is the bitrate of the selected media playlist
     * @param contentLoader the ContentLoader containing a parsed MediaSourceSet
     * @return true if the representation was found in the set of representations
     */
    bool populateRepresentation(const porting::string &filePath, const porting::string& lastBitrate, M3u8ContentLoader &contentLoader);

    /**
    * Returns the Url for the playlist with the specific bitrate, absolute path and relative to the parent playlist.
    * @param[in] labelledBitrate The bitrate of the Url we want.
    * @param[in] trickSpeedEnabled is true is trick mode is enabled. False otherwise.
    * @return The pair of Urls for the playlist with the bitrate that is passed in.
    */
    UriPair getPlaylistUrl(const porting::string& labelledBitrate, const bool trickSpeedEnabled = false) const;

    /**
    * Returns a list of the urls of all the available media playlists.
    * @param[out] playlists a map of urls and types of the available media playlists.
    */
    void getPlaylistsUrls(MediaPlaylistsUris& playlists);

    /**
     * Return the MediaSourceSet of the specified bitrate
     * @param labelledBitrate the bitrate of the required Representation
     * @param trickSpeedEnabled is true if the trick modes option is enabled
     * @return A smart pointer to the media source set of the specified representation or 0 if it doesn't exist
     */
    const porting::shared_ptr<M3u8MediaSourceSet> getMediaSourceSet(const porting::string& labelledBitrate, const bool trickSpeedEnabled) const;

     /**
     * Get a vector representing the representations as a subchannel collection.
     * @param[out] extMediaData result list of media data (cureently subtitles) 
     */
    void getExtMediaCollection(porting::vector<ExtMediaStreamData> &extMediaData) const;
    /**
     * update the audio codecs value of all the EXT-X-MEDIA representation, according to the 
     * values in the EXT-STREAM-INF representations of the same group
     */
    void  updateAudioCodecs();

    /**
     * @brief setRemoteUri
     * @param remoteUri, the uri of the manifest this information cames from. Once this manifest is serialized
     * and locally stored, we will still need the original 'remote' uri.
     */
    void setRemoteUri(porting::string remoteUri) {
        m_remoteUri = remoteUri;
    }

    /**
     * @brief getRemoteUri
     * @return
     */
    const porting::string& getRemoteUri() const {
        return m_remoteUri;
    }
    /**
     * @brief getVersion
     * @return
     */
    int getVersion() const {
        return m_version;
    }
    /**
     * @brief setVersion
     * @param version
     */
    void setVersion(int version) {
        m_version = version;
    }

    /**
     * @brief gets the number of the media sources (I-Frame and not)
     * @return the number of the media sources
     */
    int getSize();

    /**
     * @brief gets the number of the media sources given the trick speed mode
     * @param trickSpeedEnabled true if the trick speed mode is enabled. False otherwise.
     * @return the number of the media sources given the trick speed mode
     */
    int getMediaSourceSetSize(const bool trickSpeedEnabled) const;

private:

    /**
     * find the codec values from EXT-STREAM-INF representation by the audio group name
     * @param[in] group group name for search.
     * @param[out] codec result.
     * @return true if codec was found
     */
    bool findAudioCodecByGroup(const porting::string &group,porting::string & codec) const;

    /**
     * @brief m_remoteUri
     */
    porting::string m_remoteUri;
    /**
     * @brief m_version
     */
    Primitive<int,-1> m_version;

};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // #define M3U8REPRESENTATIONSET_H
