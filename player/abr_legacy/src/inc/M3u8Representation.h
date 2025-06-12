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
#ifndef M3U8REPRESENTATION_H
#define M3U8REPRESENTATION_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8MediaSource.h"
#include "M3u8MediaSourceSet.h"
#include "M3u8Tag.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "ByteRangeUri.h"

namespace legacy_abr {

namespace m3u8 {

class M3u8ContentLoader;

/**
 * A representation found in an M3u8 playlist.
 */

class M3u8Representation {
public:

    enum TYPE {
        EXT_STREAM_INF,
        EXT_I_FRAME_STREAM_INF,
        EXT_MEDIA
    };

    typedef porting::shared_ptr<M3u8Representation> SHARED_PTR;
    virtual ~M3u8Representation() {}


    /**
     * Return a referenced media source by media sequence number.
     * @param mediaSequenceNo The sequence number of the media source to find.
     * @return A pointer to the media source referenced, or 0 if not found.
     */
    const M3u8MediaSource *getMediaSourceBySequenceId(const unsigned long mediaSequenceNo) const;


    /**
     * Returns the friendly subchannel name of this representation.
     * @return The friendly subchannel name of this representation.
     */
    const porting::string& getName() const;

    /**
     * Returns the type of this asset.
     * @return The type of this asset.
     */
    DEPRECATED_ABR_ASSET_TYPE getAssetType() const;

    /**
     * If the media source set is loaded from network, then return it, else return 0.
     * @return The media source set.
     */
    //const M3u8MediaSourceSet *getMediaSourceSet() const;
    const porting::shared_ptr<M3u8MediaSourceSet> getMediaSourceSet() const;

    /**
     * Returns the Target Duration.  If no target
     * duration was found then zero will be returned
     * @return the target duration
     */
    unsigned long getTargetDuration() const;

    /**
     * Performs a comparison with the m_uri member
     * @param uri to perform the comparison with
     * @return true if the strings match
     */
    bool operator==(const porting::string &uri) const;

    /**
     * Populates m_mediaSources with parsed information from an M3u8ContentLoader
     * @param contentLoader the ContentLoader containing a parsed MediaSourceSet
     */
    void populateMediaSet(M3u8ContentLoader &contentLoader);

    /**
     * Returns the absolute URI.
     * @return the absolute URI of the playlist describing the contents of this representation.
     */
    const Uri& getAbsoluteUri() const;
    /**
     * Returns the relative URI.
     * @return the relative URI of the playlist describing the contents of this representation.
     */
    const Uri& getRelativeUri() const;

    /**
     * Returns the stream label.
     * @return the stream label used to identify the representation.
     */
    virtual const porting::string getLabel() const;
 
    /**
     * Returns the type.
     * @Returns the type of the representation (this will be the type of the instantiated subclass).
     */	
    virtual TYPE getType() const = 0;


    /**
     * @brief toText
     * @return return a text representation
     */
    virtual porting::string toText() const = 0 ;
 

protected:

     /**
     * Construct a new representation, with a playlist referenced by URL.
     * The playlist will be downloaded and parsed when the representation is first used.
     * @param uri The full URI of the playlist describing the contents of this representation.
     * @param name The friendly name of this representation.
     * @param tagMap The map of tags and their tag details to use when parsing this representation.
     * @param mediaSources The media sources referenced in this file.
     * @param id A unique identifier for each stream.
     * @param assetType The asset type referenced in this file.
     * @param targetDuration The target duration referenced in this file.
     */
    M3u8Representation(
        const porting::shared_ptr<ByteRangeUri>& uriDetails,
        const porting::string &name,
        M3u8Tag::TagMapType &tagMap,
        porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
        int16_t id,
        DEPRECATED_ABR_ASSET_TYPE assetType = DEPRECATED_ABR_ASSET_TYPE_LIVE,
        unsigned long targetDuration = 0);

    /// The URI details for the playlist describing the contents of this representation.
    porting::shared_ptr<ByteRangeUri> m_uriDetails;

    /// The friendly name of this representation.
    porting::string m_name;
    /// Map of M3u8 tags.
    M3u8Tag::TagMapType *m_tagMap;
    /// The content of all media sources referenced in the referenced playlist.
    mutable porting::shared_ptr<M3u8MediaSourceSet> m_mediaSources;
    /// The type of this asset.
    mutable Primitive<DEPRECATED_ABR_ASSET_TYPE, DEPRECATED_ABR_ASSET_TYPE_LIVE> m_assetType;
    /// The maximum media file duration.
    mutable Primitive<unsigned long> m_targetDuration;
    /// The label used to identify the stream related to this representation
    porting::string m_label;
    /// This is a unique id idetifies this data stream.
    Primitive<int> m_streamUniqueId;
 
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
