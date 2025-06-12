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
#ifndef M3U8MEDIASOURCESET_H
#define M3U8MEDIASOURCESET_H

#include "M3u8MediaSource.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

namespace m3u8 {

class  ProcessTextRepr {
public:
    typedef porting::map<porting::string,porting::string> hostUrlMapping;
    ProcessTextRepr(hostUrlMapping& mapping) : m_hostMapping(mapping){}
    virtual void operator ()(const porting::string&  m3u8file,const porting::string& path) = 0;

    hostUrlMapping& hostMapping() const {
        return m_hostMapping;
    }
private:
    hostUrlMapping& m_hostMapping;
};



/**
 * Represents a set of media sources for a single representation.
 */
struct M3u8MediaSourceSet : porting::vector<M3u8MediaSource> {

    /**
     * @brief DEFAULT_DURATION, for a segment
     */
    static const DurationMs DEFAULT_DURATION = 0;
    /**
     * @brief DEFAULT_VERSION for the m3u8 file
     */
    static const int DEFAULT_VERSION = 1;

    /**
     * Construct an empty media source set.
     * @param targetDurationMs The target duration of the contained media sources.
     * @param versionNumber The playlist version number.
     * @param iframesOnly The playlist flag indicating I-Frames only.
     */
    explicit M3u8MediaSourceSet(const DurationMs targetDurationMs = DEFAULT_DURATION,
                                int versionNumber = DEFAULT_VERSION,
                                bool iframesOnly = false);

    /**
     * Indicates if it contains the EXT-X-I-FRAMES-ONLY tag or not.
     * @return true is it contains the EXT-X-I-FRAMES-ONLY tag. False otherwise.
     */
    bool isIFrameOnly() const;

    /**
     * @returns version number
     */
    int getVersionNumber() const {
        return m_versionNumber;
    }

    /**
     * Indicates the playlist type.
     * @return Live/Vod/GrowningVod type.
     */
    ABR_ASSET_TYPE getAssetType() const {
        return m_assetType;
    }

    /**
     * Specifies the playlist type.
     * @param assetType Live/Vod/GrowningVod type.
     */
    void setAssetType(const ABR_ASSET_TYPE assetType) {
        m_assetType = assetType;
    }

    /**
     * If this playlist is known to be stale, due to transition
     * from Growing VOD to VOD, then it can be marked as needing
     * reload even if it has been loaded
     * @return true if forceReload(true) has been called
     */
    bool isReloadRequired() const {
        return m_reloadRequired;
    }

    /**
     * @param reloadRequired Flag for reload needed or not
     */
    void forceReload(bool reloadRequired) {
        m_reloadRequired = reloadRequired;
    }

    /**
     * Debug routine to write the contents of the source set to console.
     * Needs to be uncommented here and associated cpp file */
//     void dumpMediaSourceSet();

    /**
     * Remove all entries from the set start upto and including an
     * entry for the given sequence number.
     * @param seq Sequence number to remove up to.
     * @return true on success, false if the given sequence was not in the list at all.
     */
    bool trimToSequence( unsigned long seq );

private:
    /// The Target duration of the media sources in the set in milliseconds.
    const DurationMs m_targetDurationMs;

    /// The version number read from the EXT-X-VERSION tag. -1 not set
    int m_versionNumber;

    /// Flag set to true if EXT-X-I-FRAMES-ONLY tag is present
    bool m_iframesOnly;

    /// asset type last time we loaded this playlist
    ABR_ASSET_TYPE m_assetType;

    /// Flag set to force this playlist to be reloaded (staleness marker)
    bool m_reloadRequired;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
