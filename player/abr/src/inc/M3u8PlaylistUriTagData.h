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
#ifndef M3U8PLAYLISTURITAGDATA_H
#define M3U8PLAYLISTURITAGDATA_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8Tag.h"
#include "M3u8RepresentationSet.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "Uri.h"
#include "ExtMediaStreamData.h"

namespace abr {


namespace m3u8 {

/// Forward declaration of referenced M3u8ParserErrorHandler.
struct M3u8ParserErrorHandler;

/**
 * Stores information to be associated with an M3u8 media source URI.
 */
class M3u8PlaylistUriTagData : private porting::noncopyable {
public:
    /**
     * Create a new tag data instance.
     * @param representationSet The set of representations to add this URI to.
     * @param errorHandler The error handler to associate with this tag.
     * @param tagMap The map of supported tags and their details.
     */
    M3u8PlaylistUriTagData(M3u8RepresentationSet &representationSet, M3u8ParserErrorHandler &errorHandler, M3u8Tag::TagMapType &tagMap);
    
    /**
     * Set the program ID of this playlist.
     * @param programId The program of for this playlist.
     */
    void setProgramId(const int programId);

    /**
     * Set the bandwidth of this playlist.
     * @param bandwidth The bandwidth of this playlist.
     */
    void setBandwidth(const int bandwidth);

    /**
     * Set the codecs used for this playlist.
     * @param codecs The codecs used for this playlist.
     */
    void setCodecs(const porting::string &codecs);

    /**
     * Set the published resolution for this playlist.
     * @param resolution The horizontal and vertical resolution.
     */
    void setResolution(const porting::pair<int, int> &resolution);

    /**
     * Set the audio rendition for this representation.
     * @param audioRendition The audio rendition for this representation.
     */
    void setAudioRendition(const porting::string &audioRendition);

    /**
     * Set the video rendition for this representation.
     * @param videoRendition The video rendition for this representation.
     */
    void setVideoRendition(const porting::string &videoRendition);

    /**
     * Set the subtitle rendition for this representation.
     * @param subtitleRendition The subtitle rendition for this representation.
     */
    void setSubtitleRendition(const porting::string &subtitleRendition);

    /**
     * Set the friendly subchannel name for this representation.
     * @param name The friendly subchannel name for this representation.
     */
    void setName(const porting::string &name);
    
    /**
     * Commit this playlist URI.
     * @param uri The URI representing this playlist.
     * @param versionNumber is the protocol's version number.
     */
    void commit(porting::shared_ptr<ByteRangeUri>& uriDetails, const int versionNumber);

    /**
     * Returns true if the representation set is unused and empty.
     * @return true if the representation set is unused and empty.
     */
    bool empty() const;

    /**
     * Setter method for the extMediaData memeber.
     * @param data the ExtMediaData value to get
     */
    void setExtMediaData(const ExtMediaStreamData &data);
    /**
     * Getter method for the extMediaData memeber.
     * @return the ext media data member
     */
    const ExtMediaStreamData &getExtMediaData() const;

    /**
     * Getter method for the I-Frame representation URI attribute.
     * @return the uri information
     */
    const UriPair& getUri() const;
    /**
     * Set the uri for this representation via a URI attribute.
     * Currently only used for I-Frame representation, sets m_iframeOnly as a side-effect
     * @param absoluteUri The absolute uri for this representation.
     * @param uri The relative uri for this representation.
     */
    void setUri(const Uri& absoluteUri, const Uri& uri);

private:
    /// resets all the state used for the commit function
    void resetTagData();
    /// The program id associated with this playlist.
    Primitive<int> m_programId;
    /// The bandwidth associated with this playlist.
    Primitive<int> m_bandwidth;
    /// The codecs associated with this playlist.
    porting::string m_codecs;
    /// The resolution associated with this playlist.
    porting::pair<int, int> m_resolution;
    /// The audio rendition of this playlist.
    porting::string m_audioRendition;
    /// The video rendition of this playlist.
    porting::string m_videoRendition;
    /// The subtitles rendition of this playlist.
    porting::string m_subtitleRendition;
    /// The friendly name of the subchannel.
    porting::string m_name;
    /// The representation set to publish the play list ot.
    M3u8RepresentationSet &m_representationSet;
    /// The error handler for parser error publication.
    M3u8ParserErrorHandler &m_errorHandler;
    /// The tag map associated with this parse.
    M3u8Tag::TagMapType &m_tagMap;

    /// The Uri specified in a tag attribute, not the main playlist uri
    UriPair m_uri;
    /// true if this is an I Frame playlist
    Primitive<bool> m_iframeOnly;

    /// m_isExtMedia = true if it is media ext info 
    Primitive<bool> m_isExtMedia;
    /// the ext media data parsed values
    ExtMediaStreamData m_extMediaData;

    /**
     * base number to asign unique ids from.
     * ie start point of binary 0100 0000 0000 0000, too big to be actual pid, but still positive.
     */
    Primitive<uint16_t, 16384> m_streamIdCounter;

    /**
     * base number to asign unique ids from for audio streams that are in the main video chunk
     * - this is a legal PID value but not the real PID being used by the audio!
     * - if TS demux is being used then details for this stream should be merged with the demux version before it is exposed to the Host
     * Clashing values are not a problem for us as this is only used for naming the stream and telling the Host about the existance of audio in the main video stream.
     * Even if demux is being used we will not download or deliver data based on this identifier.
     */
    Primitive<uint16_t, 4096> m_internalIdCounter;

    /**
     * Adds a representation to the representations container
     * @param[in] representation is the new representation to add to the container
     */
    void addRepresentation(const M3u8RepresentationSetItemType& representation);
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif

