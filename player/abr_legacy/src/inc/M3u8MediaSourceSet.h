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

#include "AssetDetailTypes.h"
#include "M3u8MediaSource.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace legacy_abr {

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
    explicit M3u8MediaSourceSet(const DurationMs targetDurationMs = DEFAULT_DURATION, int versionNumber = DEFAULT_VERSION, bool iframesOnly = false);

    /**
     * Return the configured target duration of the contained media sources.
     * @return The configured target duration of the contained media sources.
     */
    DurationMs getTargetDurationMs() const;

    /**
     * Indicates if it contains the EXT-X-I-FRAMES-ONLY tag or not.
     * @return true is it contains the EXT-X-I-FRAMES-ONLY tag. False otherwise.
     */
    bool isIFrameOnly() const;

    int getVersionNumber() const {
        return m_versionNumber;
    }

    void toTextFile (ProcessTextRepr& processFunctor, const porting::string& path, unsigned long chunkNumber);


private:
    /// The Target duration of the media sources in the set in milliseconds.
    const DurationMs m_targetDurationMs;

    /// The version number read from the EXT-X-VERSION tag. -1 not set
    int m_versionNumber;

    /// Flag set to true if EXT-X-I-FRAMES-ONLY tag is present
    bool m_iframesOnly;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
